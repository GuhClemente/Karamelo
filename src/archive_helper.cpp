#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <spawn.h>
#include <sys/wait.h>
#include <signal.h>
#include <poll.h>
#include <unistd.h>
#include <fcntl.h>
extern char **environ;
#endif
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string>
#include <vector>
#include <filesystem>
#include <algorithm>
#include <cctype>
#include <fstream>
#include <functional>
#include <sstream>
#include <chrono>
#include <thread>

#include "archive_helper.h"
#include "menu.h"

namespace fs = std::filesystem;

// Extraction must run to completion. The old 15s cap returned while tar.exe was
// still writing, so callers scanned a half-extracted folder and then launched a
// second extractor on top of the first, corrupting the result.
#define EXTRACT_TIMEOUT_MS (10 * 60 * 1000) // 10 min, only to survive a wedged tool

// Runs argv[0] with the rest as arguments, no visible window, output
// discarded. Waits up to timeout_ms; on timeout the process is killed rather
// than left running in the background writing into a folder we are about to
// scan. Returns whether it exited with code 0.
#ifdef _WIN32
static std::string QuoteWinArgA(const std::string& arg)
{
	std::string out = "\"";
	size_t backslashes = 0;
	for (char c : arg)
	{
		if (c == '\\')
		{
			backslashes++;
		}
		else if (c == '"')
		{
			out.append(backslashes * 2 + 1, '\\');
			out += '"';
			backslashes = 0;
		}
		else
		{
			if (backslashes > 0) { out.append(backslashes, '\\'); backslashes = 0; }
			out += c;
		}
	}
	if (backslashes > 0) out.append(backslashes * 2, '\\');
	out += '"';
	return out;
}
#endif

static std::string ToLowerAscii(std::string s)
{
	for (char& c : s)
		c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
	return s;
}

// Runs an external extractor synchronously with a hard timeout, killing it if
// it stalls. Waiting for it to actually exit matters when we fall back to a
// second extractor: both tools must never write into dest_dir at once.
static bool RunHiddenCommand(const std::vector<std::string>& argv, uint32_t timeout_ms)
{
#ifdef _WIN32
	std::string cmd;
	for (size_t i = 0; i < argv.size(); i++)
	{
		if (i) cmd += ' ';
		cmd += QuoteWinArgA(argv[i]);
	}

	char cmd_buf[2048];
	if (cmd.size() >= sizeof(cmd_buf))
	{
		// strncpy_s below would silently truncate instead - dropping the
		// closing quote and the "-C dest_dir" argument off the end, which
		// makes the extractor misparse the line rather than fail loudly (a
		// long nested cache path built from a long ROM filename can get this
		// close to 2KB).
		return false;
	}
	strncpy_s(cmd_buf, cmd.c_str(), sizeof(cmd_buf) - 1);

	STARTUPINFOA si = { 0 };
	si.cb = sizeof(STARTUPINFOA);
	si.dwFlags = STARTF_USESHOWWINDOW;
	si.wShowWindow = SW_HIDE;
	PROCESS_INFORMATION pi = { 0 };

	if (!CreateProcessA(NULL, cmd_buf, NULL, NULL, FALSE, CREATE_NO_WINDOW, NULL, NULL, &si, &pi))
		return false;

	DWORD wait = WaitForSingleObject(pi.hProcess, timeout_ms);

	if (wait == WAIT_TIMEOUT)
	{
		TerminateProcess(pi.hProcess, 1);
		WaitForSingleObject(pi.hProcess, 5000);
		CloseHandle(pi.hProcess);
		CloseHandle(pi.hThread);
		return false;
	}

	DWORD exit_code = 1;
	GetExitCodeProcess(pi.hProcess, &exit_code);
	CloseHandle(pi.hProcess);
	CloseHandle(pi.hThread);
	return (exit_code == 0);
#else
	std::vector<char*> cargv;
	for (const auto& a : argv) cargv.push_back(const_cast<char*>(a.c_str()));
	cargv.push_back(nullptr);

	posix_spawn_file_actions_t fa;
	posix_spawn_file_actions_init(&fa);
	posix_spawn_file_actions_addopen(&fa, 0, "/dev/null", O_RDONLY, 0);
	posix_spawn_file_actions_addopen(&fa, 1, "/dev/null", O_WRONLY, 0);
	posix_spawn_file_actions_addopen(&fa, 2, "/dev/null", O_WRONLY, 0);

	pid_t pid;
	int rc = posix_spawnp(&pid, cargv[0], &fa, NULL, cargv.data(), environ);
	posix_spawn_file_actions_destroy(&fa);
	if (rc != 0) return false;

	unsigned elapsed_ms = 0;
	int status = 0;
	for (;;)
	{
		pid_t r = waitpid(pid, &status, WNOHANG);
		if (r == pid) break;
		if (r == -1)
		{
			if (errno == EINTR) continue;
			break;
		}
		if (elapsed_ms >= timeout_ms)
		{
			kill(pid, SIGKILL);
			waitpid(pid, &status, 0);
			return false;
		}
		usleep(50 * 1000);
		elapsed_ms += 50;
	}
	return WIFEXITED(status) && WEXITSTATUS(status) == 0;
#endif
}

// Repacks in the wild routinely ship a cue whose FILE entries do not match what
// is actually inside the archive: a data track saved under a different name,
// audio tracks that were never included. A core given such a cue refuses the
// whole disc and boots to its BIOS instead. Rather than give up, write a
// corrected cue beside it in the cache and hand the core that.
//
// Two repairs, in order of confidence:
//   1. The data track (first FILE) is missing but exactly one unreferenced
//      image file sits in the same folder -> it is that file, renamed.
//   2. An audio track is missing -> truncate there. Tracks on a real disc are
//      contiguous, so keeping later ones would renumber everything after the
//      gap and hand the game the wrong music.
static std::string CueQuotedName(const std::string& line)
{
	size_t open_quote = line.find('"');
	if (open_quote == std::string::npos) return "";
	size_t close_quote = line.find('"', open_quote + 1);
	if (close_quote == std::string::npos) return "";
	return line.substr(open_quote + 1, close_quote - open_quote - 1);
}

static bool LineIsFileEntry(const std::string& line)
{
	size_t i = line.find_first_not_of(" \t");
	if (i == std::string::npos) return false;
	return line.compare(i, 4, "FILE") == 0;
}

std::string CueBaseStem(const std::string& cue_filename)
{
	std::string name = fs::path(cue_filename).filename().string();
	auto ends_cue = [](const std::string& n) {
		return n.size() > 4 && ToLowerAscii(n.substr(n.size() - 4)) == ".cue";
	};
	// "X.cue" and the "X.cue.cue" some download sites ship both mean "X"
	while (ends_cue(name)) name.resize(name.size() - 4);
	return name;
}

// out_dir empty: the corrected copy goes beside the cue (an extracted archive
// in the cache). Otherwise into out_dir, with every FILE as an absolute path,
// so a cue in the user's own roms folder is never written to.
static bool SanitizeCue(const fs::path& cue_path, std::string& out_cue_path,
                        const fs::path& out_dir = fs::path(), std::string* out_missing = nullptr)
{
	out_cue_path = cue_path.string();
	if (out_missing) out_missing->clear();

	std::ifstream in(cue_path);
	if (!in) return false;

	std::vector<std::string> lines;
	std::string line;
	while (std::getline(in, line))
	{
		if (!line.empty() && line.back() == '\r') line.pop_back();
		lines.push_back(line);
	}
	in.close();
	if (lines.empty()) return false;

	const fs::path dir = cue_path.parent_path();

	// Split into a header plus one block per FILE entry.
	std::vector<std::string> header;
	std::vector<std::vector<std::string>> blocks;

	for (const auto& l : lines)
	{
		if (LineIsFileEntry(l)) blocks.push_back({ l });
		else if (blocks.empty()) header.push_back(l);
		else blocks.back().push_back(l);
	}

	if (blocks.empty()) return false;

	// Names the cue already refers to, so a substitution never steals one.
	std::vector<std::string> referenced;
	for (const auto& b : blocks)
	{
		std::string n = CueQuotedName(b[0]);
		std::transform(n.begin(), n.end(), n.begin(), ::tolower);
		if (!n.empty()) referenced.push_back(n);
	}

	bool modified = false;
	size_t keep = blocks.size();

	for (size_t i = 0; i < blocks.size(); i++)
	{
		std::string name = CueQuotedName(blocks[i][0]);
		if (!name.empty() && fs::exists(dir / name)) continue;
		if (out_missing && out_missing->empty()) *out_missing = name;

		if (i == 0)
		{
			// Repair 1: the image named like the cue itself ("X.cue" -> "X.bin",
			// a renamed download whose cue still names the original). Failing
			// that, the one image file nothing else claims.
			std::string candidate;
			int candidate_count = 0;

			const std::string base = ToLowerAscii(CueBaseStem(cue_path.filename().string()));
			try
			{
				for (const auto& entry : fs::directory_iterator(dir))
				{
					if (entry.is_directory()) continue;
					const std::string lower = ToLowerAscii(entry.path().filename().string());
					if (lower == base + ".bin" || lower == base + ".img" || lower == base + ".iso")
					{
						candidate = entry.path().filename().string();
						candidate_count = 1;
						break;
					}
				}
			}
			catch (...) {}

			if (candidate_count == 0)
			try
			{
				for (const auto& entry : fs::directory_iterator(dir))
				{
					if (entry.is_directory()) continue;

					std::string ext = entry.path().extension().string();
					std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
					if (ext != ".iso" && ext != ".bin" && ext != ".img") continue;

					std::string fname = entry.path().filename().string();
					std::string lower = fname;
					std::transform(lower.begin(), lower.end(), lower.begin(), ::tolower);

					if (std::find(referenced.begin(), referenced.end(), lower) != referenced.end())
						continue;

					candidate = fname;
					candidate_count++;
				}
			}
			catch (...) {}

			if (candidate_count != 1) return false; // ambiguous: leave it alone

			// A FILE line with no closing quote (or no quotes at all) leaves
			// close_quote at npos; substr(npos) throws std::out_of_range,
			// which nothing here catches - it used to propagate out of this
			// function entirely. Same treatment as an ambiguous match above:
			// leave the line alone rather than fail the whole repair.
			size_t open_quote = blocks[i][0].find('"');
			size_t close_quote = (open_quote == std::string::npos)
				? std::string::npos : blocks[i][0].find('"', open_quote + 1);
			if (open_quote == std::string::npos || close_quote == std::string::npos)
				return false;
			blocks[i][0] = blocks[i][0].substr(0, open_quote + 1) + candidate +
						   blocks[i][0].substr(close_quote);
			modified = true;
			continue;
		}

		// Repair 2: first missing audio track ends the disc.
		keep = i;
		modified = true;
		break;
	}

	if (!modified) return true; // cue was fine as shipped
	if (keep == 0) return false;

	fs::path fixed = out_dir.empty() ? dir / "karamelo_fixed.cue" : out_dir / cue_path.filename();
	std::error_code mk_ec;
	if (!out_dir.empty()) fs::create_directories(out_dir, mk_ec);
	std::ofstream out(fixed, std::ios::binary);
	if (!out) return false;

	for (const auto& l : header) out << l << "\r\n";
	for (size_t i = 0; i < keep; i++)
		for (size_t j = 0; j < blocks[i].size(); j++)
		{
			std::string l = blocks[i][j];
			if (j == 0 && !out_dir.empty())
			{
				const size_t q1 = l.find('"');
				const size_t q2 = (q1 == std::string::npos) ? q1 : l.find('"', q1 + 1);
				if (q2 != std::string::npos)
					l = l.substr(0, q1 + 1) + fs::absolute(dir / l.substr(q1 + 1, q2 - q1 - 1)).string() + l.substr(q2);
			}
			out << l << "\r\n";
		}
	out.close();

	out_cue_path = fixed.string();
	return true;
}

bool CueResolveForLoad(const std::string& cue_path, const std::string& cache_dir,
                       std::string& out_load_path, std::string& out_missing)
{
	out_load_path = cue_path;
	out_missing.clear();
	try
	{
		return SanitizeCue(fs::path(cue_path), out_load_path, fs::path(cache_dir), &out_missing);
	}
	catch (...)
	{
		out_load_path = cue_path;
		return true; // let the core try it as is
	}
}

bool ArchiveIsCompressed(const std::string& filepath)
{
	fs::path p(filepath);
	std::string ext = p.extension().string();
	std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);

	return (ext == ".zip" || ext == ".7z" || ext == ".rar" || ext == ".tar" || ext == ".gz");
}

std::string ArchiveResolveCoreForPath(const std::string& file_path, const std::string& dir_hint)
{
	std::string ext = fs::path(file_path).extension().string();
	std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);

	const std::string& hint = dir_hint.empty() ? file_path : dir_hint;
	auto in = [&hint](const char* needle) {
		return hint.find(needle) != std::string::npos;
	};

	if (ext == ".z64" || ext == ".n64" || ext == ".v64") return "cores/n64.dll";
	if (ext == ".nes" || ext == ".fds") return "cores/nes.dll";
	if (ext == ".sfc" || ext == ".smc") return "cores/snes.dll";
	if (ext == ".md" || ext == ".gen" || ext == ".smd") return "cores/genesis.dll";
	if (ext == ".sms" || ext == ".gg" || ext == ".sg") return "cores/sms.dll";
	if (ext == ".pce" || ext == ".sgx") return "cores/pce.dll";
	if (ext == ".neo") return "cores/neogeo.dll";
	if (ext == ".a26") return "cores/atari2600.dll";
	if (ext == ".a52") return "cores/atari5200.dll";
	if (ext == ".a78") return "cores/atari7800.dll";
	if (ext == ".nds") return "cores/nds.dll";
	if (ext == ".3ds" || ext == ".cia") return "cores/3ds.dll";
	if (ext == ".gdi" || ext == ".cdi") return "cores/dreamcast.dll";
	if (ext == ".gcm" || ext == ".rvz" || ext == ".wbfs") return "cores/gamecube.dll";
	if (ext == ".gba") return "cores/gba.dll";
	if (ext == ".gb" || ext == ".gbc") return "cores/gb.dll";
	if (ext == ".ngp" || ext == ".ngc") return "cores/ngp.dll";
	if (ext == ".ws" || ext == ".wsc") return "cores/wswan.dll";
	if (ext == ".lnx") return "cores/lynx.dll";
	if (ext == ".32x") return "cores/32x.dll";
	if (ext == ".j64" || ext == ".jag") return "cores/jaguar.dll";
	if (ext == ".col") return "cores/coleco.dll";
	if (ext == ".adf" || ext == ".hdf" || ext == ".lha") return "cores/amiga.dll";
	if (ext == ".d64" || ext == ".t64" || ext == ".prg" || ext == ".crt") return "cores/c64.dll";
	if (ext == ".tzx" || ext == ".tap" || ext == ".z80" || ext == ".sna") return "cores/spectrum.dll";
	if (ext == ".pcfx") return "cores/pcfx.dll";
	if (ext == ".cso") return "cores/psp.dll";
	if (ext == ".pak" || ext == ".bor") return "cores/anybor.dll";
	if (ext == ".mod") return "cores/zeebo.dll";
	if (ext == ".solarus") return "cores/solarus.dll";
	// Same table as MenuResolveCoreForPath in menu.cpp - .hdd is decided by the
	// folder there too, so a game resolves to one core however it is opened.
	if (ext == ".hdd") return (in("FMTowns") || in("Towns") || in("Marty")) ? "cores/fmtowns.dll" : "cores/pc98.dll";
	if (ext == ".hdi" || ext == ".d88" || ext == ".88d" || ext == ".d98" || ext == ".98d" ||
		ext == ".fdi" || ext == ".fdd" || ext == ".2hd" || ext == ".tfd" || ext == ".nfd" ||
		ext == ".dup" || ext == ".cmd" || ext == ".nhd" || ext == ".thd" || ext == ".hdm" ||
		ext == ".xdf") return "cores/pc98.dll";
	if (ext == ".d77" || ext == ".h0" || ext == ".h1" || ext == ".h2" || ext == ".h3" ||
		ext == ".h4" || ext == ".h5" || ext == ".h6") return "cores/fmtowns.dll";

	if (ext == ".chd" || ext == ".cue" || ext == ".iso" || ext == ".m3u" ||
		ext == ".pbp" || ext == ".toc")
	{
		if (in("Arcade"))
		{
			std::string f_lower = file_path;
			std::transform(f_lower.begin(), f_lower.end(), f_lower.begin(), ::tolower);
			if (f_lower.find("gdl-") != std::string::npos || f_lower.find("cvs2") != std::string::npos ||
				f_lower.find("mvsc2") != std::string::npos || f_lower.find("naomi") != std::string::npos)
			{
				return "cores/dreamcast.dll";
			}
			return "cores/arcade_fbneo.dll";
		}
		if (in("NeoGeo")) return "cores/neocd_alt.dll";
		if (in("Saturn")) return "cores/saturn.dll";
		if (in("MegaCD")) return "cores/genesis.dll";
		if (in("TurboGrafx") || in("PCE")) return "cores/pce.dll";
		if (in("Dreamcast")) return "cores/dreamcast.dll";
		if (in("GameCube")) return "cores/gamecube.dll";
		if (in("PlayStation2") || in("PS2")) return "cores/ps2.dll";
		if (in("PSP")) return "cores/psp.dll";
		if (in("3DO")) return "cores/3do.dll";
		if (in("Amiga") || in("CD32")) return "cores/amiga.dll";
		if (in("PCFX") || in("PC-FX")) return "cores/pcfx.dll";
		if (in("FMTowns") || in("FM-Towns") || in("Towns")) return "cores/fmtowns.dll";
		if (in("PC98") || in("PC-98")) return "cores/pc98.dll";
		return "cores/psx.dll";
	}

	if (ext == ".mx1" || ext == ".mx2") return "cores/msx.dll";

	if (ext == ".bin" || ext == ".rom" || ext == ".dsk" || ext == ".cas")
	{
		if (in("NeoGeo") && !in("NeoGeoPocket")) return "cores/neogeo.dll";
		if (in("Atari5200")) return "cores/atari5200.dll";
		if (in("Atari7800")) return "cores/atari7800.dll";
		if (in("Atari")) return "cores/atari2600.dll";
		if (in("Genesis")) return "cores/genesis.dll";
		if (in("32X")) return "cores/32x.dll";
		if (in("SNES")) return "cores/snes.dll";
		if (in("NES")) return "cores/nes.dll";
		if (in("Saturn")) return "cores/saturn.dll";
		if (in("PlayStation2") || in("PS2")) return "cores/ps2.dll";
		if (in("PlayStation")) return "cores/psx.dll";
		if (in("Dreamcast")) return "cores/dreamcast.dll";
		if (in("MSX")) return "cores/msx.dll";
		if (in("Amiga")) return "cores/amiga.dll";
		if (in("3DO")) return "cores/3do.dll";
		if (in("Coleco")) return "cores/coleco.dll";
		if (in("FMTowns") || in("FM-Towns") || in("Towns")) return "cores/fmtowns.dll";
		if (in("PC98") || in("PC-98")) return "cores/pc98.dll";
		return "cores/genesis.dll";
	}

	if (ext == ".zip" || ext == ".7z" || ext == ".rar")
	{
		if (in("Arcade"))
		{
			std::string stem = fs::path(file_path).stem().string();
			std::transform(stem.begin(), stem.end(), stem.begin(), ::tolower);

			// 0. Sega Hikaru & Gaelco 3D arcade games -> Odin (hikaru.dll)
			if (stem == "swracer" || stem == "pharrier" || stem == "von4" ||
				stem == "airtrix" || stem == "airtrixo" || stem == "braveff" ||
				stem == "sgnascar" || stem == "sgnascaro" ||
				stem == "smashdrv" || stem == "smashdrvb" || stem == "smashdrvs" ||
				stem == "atvtrack" || stem == "atvtracka" || stem == "gfootbal") {
				return "cores/hikaru.dll";
			}

			// 0b. Sega Model 1 & Model 2 arcade games -> SM2-EMU (cores/sm2.dll)
			if (stem == "daytona" || stem == "daytonam" || stem == "daytonas" || stem == "daytonase" || stem == "daytonat" ||
				stem == "srallyc" || stem == "srallycb" || stem == "vf2" || stem == "vf2a" || stem == "vf2o" ||
				stem == "vf" || stem == "vformula" || stem == "vr" || stem == "swar" || stem == "wingwar" ||
				stem == "motoraid" || stem == "manxtt" || stem == "manxttc" || stem == "waverunr" ||
				stem == "sgt24h" || stem == "indy500" || stem == "topskater" || stem == "desert" ||
				stem == "overrev" || stem == "zerfgt" || stem == "stwing" || stem == "dynamite" ||
				stem == "houseatt" || stem == "vsgolf" || stem == "schamp" || stem == "pilotids") {
				return "cores/sm2.dll";
			}

			// 1. Sega NAOMI / Sammy Atomiswave 3D arcade games -> Flycast
			if (stem == "mvsc2" || stem == "cvs2" || stem == "cvs2mf" || stem == "cvs2gd" || stem == "cvs2gd-chd" ||
				stem == "mslug6" || stem == "slasho" || stem == "hokuto" || stem == "fotns" ||
				stem == "ikaruga" || stem == "dolphinblue" || stem == "kofnw" || stem == "kofxi" ||
				stem == "ngbc" || stem == "ggx" || stem == "ggxx" || stem == "ggxxac" ||
				stem == "monkeyba" || stem == "jambo" || stem == "dybb99" || stem == "samba" ||
				stem == "hotd2" || stem == "csmash" || stem == "senko" || stem == "radirgy" ||
				stem == "karous" || stem == "underdef" || stem == "trizeal" || stem == "mamoru" ||
				stem == "illvelo" || stem == "spkrnch" || stem == "virtuafg" || stem == "vf4" ||
				stem == "vf4evo" || stem == "vf4tuned" || stem == "vf4final" || stem == "ctrhunt" ||
				stem == "gwing2" || stem == "zerogun2" || stem == "spawn" || stem == "claychal" ||
				stem == "heavybox" || stem == "deathcml" || stem == "smarine" || stem == "alienfnt" ||
				stem == "pstone" || stem == "pstone2" || stem == "gundmvg" || stem == "gundmfl" ||
				stem == "meltyb" || stem == "meltyba" || stem == "capcsv" || stem == "toukon" ||
				stem == "demolish" || stem == "dirtdvls" || stem == "slashout" || stem == "crzytaxi" ||
				stem == "zombrvn" || stem == "18wheel" || stem == "airline" || stem == "alpilot" ||
				stem == "clubk" || stem == "wldkicks" || stem == "ringout" || stem == "giantgr") {
				return "cores/dreamcast.dll";
			}

			// 2. Midway Y/T-Unit & Williams games not supported in FBNeo -> MAME 2003
			if (stem == "mk" || stem == "mk2" || stem == "mk2r14" || stem == "mk2r20" ||
				stem == "mk2r21" || stem == "mk2r30" || stem == "mk2r31" || stem == "mk2r32" ||
				stem == "mk2r42" || stem == "mk2r91" || stem == "mk3" || stem == "mk3r10" ||
				stem == "mk3r20" || stem == "mk3r21" || stem == "mk3r22" || stem == "umk3" ||
				stem == "umk3r10" || stem == "umk3r11" || stem == "umk3r12" || stem == "nbajam" ||
				stem == "nbajamte" || stem == "nbajamr1" || stem == "nbajamr2" || stem == "nbahangt" ||
				stem == "kinst" || stem == "kinst2" || stem == "openice" || stem == "wwfmania" ||
				stem == "rampage" || stem == "ramprt" || stem == "tmnt" || stem == "tmnt2" ||
				stem == "trog" || stem == "smash_tv" || stem == "smashtv" || stem == "archrivl" ||
				stem == "crusnusa" || stem == "crusnwld" || stem == "crusnu40" || stem == "carnevil" ||
				stem == "mace" || stem == "wargods" || stem == "nbaonfl" || stem == "nflblitz" ||
				stem == "nflblitz99" || stem == "hydro" || stem == "offroad" || stem == "paperboy" ||
				stem == "gauntlet" || stem == "gaunt2" || stem == "marble" || stem == "joust" ||
				stem == "defender" || stem == "sinistar" || stem == "robotron" || stem == "tapper" ||
				stem == "timber" || stem == "rootbeer" || stem == "spyhunt" || stem == "twotigers" ||
				stem == "xenophobe" || stem == "pigskin" || stem == "highimp" || stem == "strkfc" ||
				stem == "blasted" || stem == "bmaster" || stem == "clowns") {
				return "cores/mame2003.dll";
			}

			// 3. Namco System 11/12 3D games -> MAME 2010
			if (stem == "tekken" || stem == "tekken2" || stem == "tekken3" || stem == "tekkenub" ||
				stem == "soulclbr" || stem == "souledge" || stem == "ridge4" || stem == "pointblk" ||
				stem == "pointbl2" || stem == "gunbarl" || stem == "timecris" || stem == "timecrs2" ||
				stem == "cryptkpr" || stem == "outfxies" || stem == "machbrkr" || stem == "sws97" ||
				stem == "aquarush" || stem == "liblrn" || stem == "tenkomor" || stem == "derbyqd" ||
				stem == "pacrev" || stem == "ehrgeiz" || stem == "dunkmnia") {
				return "cores/mame2010.dll";
			}

			return "cores/arcade_fbneo.dll";
		}
		// Checked before the plain "NeoGeo" match below - "NeoGeoPocket" contains
		// "NeoGeo" as a substring, so the generic check would always win first.
		if (in("NGP") || in("NeoGeoPocket")) return "cores/ngp.dll";
		if (in("NeoGeo")) return "cores/neogeo.dll";
		if (in("Atari5200")) return "cores/atari5200.dll";
		if (in("Atari7800")) return "cores/atari7800.dll";
		if (in("Atari")) return "cores/atari2600.dll";
		if (in("Jaguar")) return "cores/jaguar.dll";
		if (in("Lynx")) return "cores/lynx.dll";
		if (in("Coleco")) return "cores/coleco.dll";
		if (in("MasterSystem")) return "cores/sms.dll";
		if (in("MegaCD")) return "cores/genesis.dll";
		if (in("32X")) return "cores/32x.dll";
		if (in("Genesis")) return "cores/genesis.dll";
		if (in("SNES")) return "cores/snes.dll";
		if (in("NES")) return "cores/nes.dll";
		if (in("Nintendo64") || in("N64")) return "cores/n64.dll";
		if (in("GBA")) return "cores/gba.dll";
		if (in("GameBoy") || in("GB")) return "cores/gb.dll";
		if (in("NDS")) return "cores/nds.dll";
		if (in("3DS")) return "cores/3ds.dll";
		if (in("PSP")) return "cores/psp.dll";
		if (in("DOS") || in("MSDOS")) return "cores/dosbox_pure.dll";
		if (in("MSX")) return "cores/msx.dll";
		if (in("Amiga")) return "cores/amiga.dll";
		if (in("C64") || in("Commodore")) return "cores/c64.dll";
		if (in("Spectrum") || in("ZXSpectrum")) return "cores/spectrum.dll";
		if (in("3DO")) return "cores/3do.dll";
		if (in("WonderSwan") || in("WSwan")) return "cores/wswan.dll";
		if (in("PCFX") || in("PC-FX")) return "cores/pcfx.dll";
		if (in("FMTowns") || in("FM-Towns") || in("Towns")) return "cores/fmtowns.dll";
		if (in("PC98") || in("PC-98")) return "cores/pc98.dll";
		if (in("Saturn")) return "cores/saturn.dll";
		if (in("TurboGrafx")) return "cores/pce.dll";
		if (in("Dreamcast")) return "cores/dreamcast.dll";
		if (in("GameCube")) return "cores/gamecube.dll";
		if (in("PlayStation2") || in("PS2")) return "cores/ps2.dll";
		if (in("PlayStation")) return "cores/psx.dll";
		if (in("OpenBOR")) return "cores/anybor.dll";
		if (in("Zeebo") || in("Zeebx")) return "cores/zeebo.dll";
		if (in("Model1") || in("Model2")) return "cores/sm2.dll";
		return "cores/arcade_fbneo.dll";
	}

	return "";
}

// Runs argv[0], no visible window, capturing combined stdout+stderr into
// out_output. Returns the exit code, or -1 if the process could not even be
// started - callers treat that the same as a nonzero exit code (fail
// closed), same shape as RunHiddenCommand above.
static int RunHiddenCommandCaptureOutput(const std::vector<std::string>& argv, uint32_t timeout_ms, std::string& out_output)
{
#ifdef _WIN32
	SECURITY_ATTRIBUTES sa = { sizeof(sa), NULL, TRUE };
	HANDLE read_pipe = NULL, write_pipe = NULL;
	if (!CreatePipe(&read_pipe, &write_pipe, &sa, 0)) return -1;
	SetHandleInformation(read_pipe, HANDLE_FLAG_INHERIT, 0);

	std::string cmd;
	for (size_t i = 0; i < argv.size(); i++)
	{
		if (i) cmd += ' ';
		cmd += QuoteWinArgA(argv[i]);
	}
	std::vector<char> cmd_buf(cmd.begin(), cmd.end());
	cmd_buf.push_back('\0');

	STARTUPINFOA si = { 0 };
	si.cb = sizeof(si);
	si.dwFlags = STARTF_USESHOWWINDOW | STARTF_USESTDHANDLES;
	si.wShowWindow = SW_HIDE;
	si.hStdOutput = write_pipe;
	si.hStdError = write_pipe;
	PROCESS_INFORMATION pi = { 0 };

	// Only the pipe's write end is inherited. bInheritHandles alone hands the
	// child every inheritable handle in the process - including the write end
	// of another capture running at the same time on another thread (a port
	// download and a ROM extraction), and while that copy stays open the other
	// reader never sees end-of-file.
	bool started = false;
	SIZE_T attr_size = 0;
	InitializeProcThreadAttributeList(NULL, 1, 0, &attr_size);
	std::vector<uint8_t> attr_buf(attr_size);
	auto* attrs = reinterpret_cast<LPPROC_THREAD_ATTRIBUTE_LIST>(attr_buf.data());
	if (InitializeProcThreadAttributeList(attrs, 1, 0, &attr_size))
	{
		if (UpdateProcThreadAttribute(attrs, 0, PROC_THREAD_ATTRIBUTE_HANDLE_LIST,
			&write_pipe, sizeof(write_pipe), NULL, NULL))
		{
			STARTUPINFOEXA six = {};
			six.StartupInfo = si;
			six.StartupInfo.cb = sizeof(six);
			six.lpAttributeList = attrs;
			started = CreateProcessA(NULL, cmd_buf.data(), NULL, NULL, TRUE,
				CREATE_NO_WINDOW | EXTENDED_STARTUPINFO_PRESENT, NULL, NULL, &six.StartupInfo, &pi) != FALSE;
		}
		DeleteProcThreadAttributeList(attrs);
	}
	CloseHandle(write_pipe);

	if (!started) { CloseHandle(read_pipe); return -1; }

	// Drain the pipe on a helper thread while waiting on the child with the
	// actual timeout; if the child stalls (e.g. password prompt), terminate it
	// so ReadFile sees EOF and never blocks indefinitely.
	std::thread reader([read_pipe, &out_output]() {
		char buf[4096];
		DWORD n = 0;
		while (ReadFile(read_pipe, buf, sizeof(buf), &n, NULL) && n > 0)
			out_output.append(buf, n);
	});

	DWORD wait = WaitForSingleObject(pi.hProcess, timeout_ms);
	bool timed_out = (wait == WAIT_TIMEOUT);
	if (timed_out)
	{
		TerminateProcess(pi.hProcess, 1);
		WaitForSingleObject(pi.hProcess, 2000);
	}
	if (reader.joinable()) reader.join();
	CloseHandle(read_pipe);

	DWORD exit_code = 1;
	if (!timed_out)
		GetExitCodeProcess(pi.hProcess, &exit_code);
	CloseHandle(pi.hProcess);
	CloseHandle(pi.hThread);
	return timed_out ? -1 : (int)exit_code;
#else
	std::vector<char*> cargv;
	for (const auto& a : argv) cargv.push_back(const_cast<char*>(a.c_str()));
	cargv.push_back(nullptr);

	int pipefd[2];
	if (pipe(pipefd) != 0) return -1;

	posix_spawn_file_actions_t fa;
	posix_spawn_file_actions_init(&fa);
	posix_spawn_file_actions_addopen(&fa, 0, "/dev/null", O_RDONLY, 0);
	posix_spawn_file_actions_adddup2(&fa, pipefd[1], 1);
	posix_spawn_file_actions_adddup2(&fa, pipefd[1], 2);
	posix_spawn_file_actions_addclose(&fa, pipefd[0]);
	posix_spawn_file_actions_addclose(&fa, pipefd[1]);

	pid_t pid;
	int rc = posix_spawnp(&pid, cargv[0], &fa, NULL, cargv.data(), environ);
	posix_spawn_file_actions_destroy(&fa);
	close(pipefd[1]);
	if (rc != 0) { close(pipefd[0]); return -1; }

	char buf[4096];
	// Non-blocking poll loop with monotonic deadline so a stalled extractor
	// cannot hang read() past timeout_ms and EINTR never truncates output.
	const auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(timeout_ms);
	bool timed_out = false;
	for (;;)
	{
		auto now = std::chrono::steady_clock::now();
		if (now >= deadline) { timed_out = true; break; }
		int rem_ms = (int)std::chrono::duration_cast<std::chrono::milliseconds>(deadline - now).count();
		if (rem_ms > 200) rem_ms = 200;
		struct pollfd pfd{};
		pfd.fd = pipefd[0];
		pfd.events = POLLIN | POLLHUP;
		int pr = poll(&pfd, 1, rem_ms);
		if (pr < 0)
		{
			if (errno == EINTR) continue;
			break;
		}
		if (pr == 0) continue;
		ssize_t n = read(pipefd[0], buf, sizeof(buf));
		if (n > 0)
		{
			out_output.append(buf, (size_t)n);
		}
		else if (n == 0)
		{
			break; // EOF
		}
		else if (errno != EINTR && errno != EAGAIN)
		{
			break;
		}
	}
	close(pipefd[0]);

	int status = 0;
	if (timed_out)
	{
		kill(pid, SIGKILL);
		while (waitpid(pid, &status, 0) == -1 && errno == EINTR) {}
		return -1;
	}
	for (;;)
	{
		pid_t r = waitpid(pid, &status, WNOHANG);
		if (r == pid) break;
		if (r == -1)
		{
			if (errno == EINTR) continue;
			break;
		}
		if (std::chrono::steady_clock::now() >= deadline)
		{
			kill(pid, SIGKILL);
			while (waitpid(pid, &status, 0) == -1 && errno == EINTR) {}
			return -1;
		}
		usleep(20 * 1000);
	}
	return WIFEXITED(status) ? WEXITSTATUS(status) : -1;
#endif
}

// Rejects any archive whose listing contains path traversal (".."), absolute
// paths, drive letters, OR symlink/hardlink entries (Symlink Zip Slip).
static bool ArchiveHasUnsafeEntry(const std::string& archive_path)
{
	std::string output;
	bool check_tar_verbose_links = false;
#ifdef _WIN32
	// -tvf prints mode chars ('l' = symlink, 'h' = hardlink) + entry path
	int exit_code = RunHiddenCommandCaptureOutput({ "tar.exe", "-tvf", archive_path }, 30000, output);
	check_tar_verbose_links = (exit_code == 0);
	if (exit_code != 0)
	{
		output.clear();
		exit_code = RunHiddenCommandCaptureOutput({ "tar.exe", "-tf", archive_path }, 30000, output);
	}
#else
	int exit_code = -1;
	std::string ext = fs::path(archive_path).extension().string();
	std::transform(ext.begin(), ext.end(), ext.begin(), [](unsigned char c) { return (char)std::tolower(c); });
#ifdef __APPLE__
	if (ext == ".dmg")
	{
		return false;
	}
#endif
	if (ext == ".7z" || ext == ".rar")
	{
		std::string raw_output;
		exit_code = RunHiddenCommandCaptureOutput({ "7z", "l", "-slt", "--", archive_path }, 30000, raw_output);
		if (exit_code == 0)
		{
			std::stringstream ss(raw_output);
			std::string line;
			bool first_path = true;
			while (std::getline(ss, line))
			{
				if (!line.empty() && line.back() == '\r') line.pop_back();
				if (line.rfind("Symbolic Link = ", 0) == 0 && line.size() > 16) return true;
				if (line.rfind("Hard Link = ", 0) == 0 && line.size() > 12) return true;
				if (line.rfind("Path = ", 0) == 0)
				{
					if (first_path) { first_path = false; continue; }
					output += line.substr(7) + "\n";
				}
			}
		}
		if (exit_code != 0 && ext == ".rar")
		{
			output.clear();
			exit_code = RunHiddenCommandCaptureOutput({ "unrar", "lb", "--", archive_path }, 30000, output);
		}
		if (exit_code != 0)
		{
			output.clear();
			exit_code = RunHiddenCommandCaptureOutput({ "bsdtar", "-tvf", archive_path }, 30000, output);
			check_tar_verbose_links = (exit_code == 0);
		}
	}
	else if (ext == ".zip")
	{
		exit_code = RunHiddenCommandCaptureOutput({ "unzip", "-Z1", "--", archive_path }, 30000, output);
	}
	else
	{
		exit_code = RunHiddenCommandCaptureOutput({ "tar", "-tvf", archive_path }, 30000, output);
		check_tar_verbose_links = (exit_code == 0);
	}
#endif

	if (exit_code != 0) return true;

	auto has_dotdot_component = [](const std::string& p) {
		size_t i = 0;
		while (i < p.size())
		{
			size_t sep = p.find_first_of("/\\", i);
			std::string comp = (sep == std::string::npos) ? p.substr(i) : p.substr(i, sep - i);
			if (comp == "..") return true;
			if (sep == std::string::npos) break;
			i = sep + 1;
		}
		return false;
	};

	std::stringstream ss(output);
	std::string entry;
	while (std::getline(ss, entry))
	{
		if (!entry.empty() && entry.back() == '\r') entry.pop_back();
		if (entry.empty()) continue;

		if (check_tar_verbose_links)
		{
			// Reject symlink ('l') and hardlink ('h') entries from tar/bsdtar -tvf
			if (entry[0] == 'l' || entry[0] == 'h') return true;
			// Extract path field (after the 8 whitespace-separated columns of bsdtar/tar -tvf)
			size_t pos = 0;
			int cols = 0;
			while (pos < entry.size() && cols < 8)
			{
				while (pos < entry.size() && (entry[pos] == ' ' || entry[pos] == '\t')) pos++;
				if (pos >= entry.size()) break;
				while (pos < entry.size() && entry[pos] != ' ' && entry[pos] != '\t') pos++;
				cols++;
			}
			while (pos < entry.size() && (entry[pos] == ' ' || entry[pos] == '\t')) pos++;
			if (pos < entry.size()) entry = entry.substr(pos);
		}

		if (has_dotdot_component(entry)) return true;
		if (entry[0] == '/' || entry[0] == '\\') return true;
		if (entry.size() >= 2 && entry[1] == ':') return true; // drive-letter absolute path
	}
	return false;
}

// Post-extraction defense-in-depth: ensures no symlink escaped dest_dir
static bool ArchiveVerifyExtractedTree(const std::string& dest_dir)
{
	std::error_code ec;
	fs::path root = fs::weakly_canonical(fs::path(dest_dir), ec);
	if (ec || root.empty()) return false;
	std::string prefix = root.string();
	if (prefix.back() != '/' && prefix.back() != '\\')
		prefix.push_back((char)fs::path::preferred_separator);

	for (auto it = fs::recursive_directory_iterator(root, fs::directory_options::skip_permission_denied, ec);
	     !ec && it != fs::recursive_directory_iterator(); it.increment(ec))
	{
		std::error_code sec;
		if (it->is_symlink(sec))
		{
			fs::path target = fs::weakly_canonical(it->path(), sec);
			if (sec || target.string().rfind(prefix, 0) != 0)
				return false;
		}
	}
	return true;
}

bool ArchiveExtractAll(const std::string& archive_path, const std::string& dest_dir)
{
	// Non-throwing overloads throughout: this runs on the core thread and on
	// port worker threads, where an escaping filesystem_error ends the process.
	std::error_code fs_ec;
	if (!fs::exists(archive_path, fs_ec)) return false;
	if (ArchiveHasUnsafeEntry(archive_path)) return false;
	fs::create_directories(dest_dir, fs_ec);

#ifdef _WIN32
	// 1. Try Windows tar.exe (fast native extractor)
	bool ok = RunHiddenCommand({ "tar.exe", "-xf", archive_path, "-C", dest_dir }, EXTRACT_TIMEOUT_MS);

	// 2. Only if tar genuinely failed (RAR, or a format it cannot read) fall
	//    back to PowerShell. Running both against the same folder corrupts the
	//    result. RunHiddenCommand now guarantees tar is no longer alive here.
	if (!ok)
	{
		// A single quote inside the path closes the PowerShell string early, so a
		// ROM named after "Marvel's ..." or "Tony Hawk's ..." never extracted.
		// Doubling it is how PowerShell escapes a quote inside a literal string.
		auto ps_quote = [](const std::string& s) {
			std::string out;
			for (char c : s) { out += c; if (c == '\'') out += c; }
			return out;
		};
		std::string ps_script = "$ErrorActionPreference = 'Stop'; Expand-Archive -LiteralPath '" + ps_quote(archive_path) +
			"' -DestinationPath '" + ps_quote(dest_dir) + "' -Force";
		ok = RunHiddenCommand({ "powershell.exe", "-NoProfile", "-NonInteractive", "-Command", ps_script }, EXTRACT_TIMEOUT_MS);
	}
	if (!ok) return false;
#else
	bool ok = false;
	std::string ext = fs::path(archive_path).extension().string();
	std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
#ifdef __APPLE__
	if (ext == ".dmg")
	{
		std::string mount_dir = "/tmp/km_dmg_" + std::to_string(std::chrono::system_clock::now().time_since_epoch().count());
		std::error_code ec;
		fs::create_directories(mount_dir, ec);
		bool attached = RunHiddenCommand({ "hdiutil", "attach", "-nobrowse", "-readonly", "-noautoopen", "-mountpoint", mount_dir, archive_path, "-quiet" }, EXTRACT_TIMEOUT_MS);
		if (attached)
		{
			// Copy entry by entry, skipping the volume's own dot-entries: a
			// Finder-made image carries .Trashes and .TemporaryItems as
			// d-wx--x--t, so "cp -a <volume>/." exited 1 on them after the
			// .app had already landed - Sonic 3 A.I.R.'s .dmg failed install
			// that way. None of those entries (.fseventsd, .background,
			// .DS_Store, ...) are ever part of the game. "Applications" is the
			// drag-to-install shortcut, a symlink or a Finder alias file.
			bool copied_any = false;
			bool copy_failed = false;
			for (const auto& e : fs::directory_iterator(mount_dir, ec))
			{
				std::string name = e.path().filename().string();
				if (name.empty() || name[0] == '.') continue;
				if (name == "Applications" && (e.is_symlink(ec) || !e.is_directory(ec))) continue;
				if (RunHiddenCommand({ "cp", "-a", e.path().string(), dest_dir + "/" }, EXTRACT_TIMEOUT_MS))
					copied_any = true;
				else
					copy_failed = true;
			}
			ok = copied_any && !copy_failed;
			RunHiddenCommand({ "hdiutil", "detach", mount_dir, "-force", "-quiet" }, EXTRACT_TIMEOUT_MS);
		}
		fs::remove_all(mount_dir, ec);
	}
	else
#endif
	if (ext == ".7z" || ext == ".rar")
	{
		// 7z is not enough on its own. Ubuntu 24.04's "7zip" package is the
		// build without the RAR codec: it lists a .rar fine and then fails on
		// every file ("Sub items Errors"), leaving empty files behind - PC-98
		// games distributed as .rar never opened on Linux. macOS has no 7z at
		// all. So: 7z, then unrar for RAR, then bsdtar (libarchive, macOS's own
		// tar), each starting from an empty folder.
		auto reset_dest = [&]() {
			fs::remove_all(dest_dir, fs_ec);
			fs::create_directories(dest_dir, fs_ec);
		};
		ok = RunHiddenCommand({ "7z", "x", "-y", "-o" + dest_dir, archive_path }, EXTRACT_TIMEOUT_MS);
		if (!ok && ext == ".rar")
		{
			reset_dest();
			ok = RunHiddenCommand({ "unrar", "x", "-o+", "-y", archive_path, dest_dir + "/" }, EXTRACT_TIMEOUT_MS);
		}
		if (!ok)
		{
			reset_dest();
			ok = RunHiddenCommand({ "bsdtar", "-xf", archive_path, "-C", dest_dir }, EXTRACT_TIMEOUT_MS);
		}
	}
	else if (ext == ".zip")
	{
		ok = RunHiddenCommand({ "unzip", "-o", archive_path, "-d", dest_dir }, EXTRACT_TIMEOUT_MS);
		if (!ok)
		{
			ok = RunHiddenCommand({ "7z", "x", "-y", "-o" + dest_dir, archive_path }, EXTRACT_TIMEOUT_MS);
		}
	}
	else
	{
		ok = RunHiddenCommand({ "tar", "-xf", archive_path, "-C", dest_dir }, EXTRACT_TIMEOUT_MS);
		if (!ok)
		{
			ok = RunHiddenCommand({ "7z", "x", "-y", "-o" + dest_dir, archive_path }, EXTRACT_TIMEOUT_MS);
		}
	}

	if (!ok) return false;
#endif

	if (!fs::exists(dest_dir, fs_ec) || fs::is_empty(dest_dir, fs_ec))
		return false;
	if (!ArchiveVerifyExtractedTree(dest_dir))
	{
		fs::remove_all(dest_dir, fs_ec);
		return false;
	}
	return true;
}

bool ArchiveExtractRom(const std::string& archive_path, std::string& out_extracted_rom_path, std::string& out_core_dll)
{
	fs::path arch_path(archive_path);
	std::error_code fs_ec;
	if (!fs::exists(arch_path, fs_ec)) return false;

	std::string stem = arch_path.stem().string();
	std::string ext = ToLowerAscii(arch_path.extension().string());

	// Special case: NeoGeo Arcade ROM sets (.zip) loaded directly by FBNeo/Geolith
	// Exclude NeoGeoPocket so roms/NeoGeoPocket/*.zip is never misrouted to neogeo.dll!
	if (archive_path.find("NeoGeo") != std::string::npos &&
	    archive_path.find("NeoGeoPocket") == std::string::npos &&
	    ext == ".zip")
	{
		out_extracted_rom_path = archive_path;
		out_core_dll = "cores/neogeo.dll";
		return true;
	}

	// Sanitize stem so filenames like "...zip" (stem == "..") or "..zip"
	// (stem == ".") can never escape cache/ and trigger remove_all on cwd!
	std::string safe_stem;
	safe_stem.reserve(stem.size());
	for (unsigned char c : stem)
	{
		if (c == '/' || c == '\\' || c == ':' || c < 0x20)
			safe_stem.push_back('_');
		else
			safe_stem.push_back(static_cast<char>(c));
	}
	if (safe_stem.empty() || safe_stem == "." || safe_stem == "..")
	{
		size_t h = std::hash<std::string>{}(archive_path);
		safe_stem = "rom_" + std::to_string(h);
	}

	fs::path cache_root = fs::current_path(fs_ec) / "cache";
	if (fs_ec) return false;
	fs::path cache_path = cache_root / safe_stem;
	std::error_code c_ec1, c_ec2;
	fs::path canon_root = fs::weakly_canonical(cache_root, c_ec1);
	fs::path canon_target = fs::weakly_canonical(cache_path, c_ec2);
	if (c_ec1 || c_ec2 || canon_target == canon_root) return false;
	std::string root_str = canon_root.string();
	std::string target_str = canon_target.string();
	if (root_str.empty()) return false;
	if (root_str.back() != '/' && root_str.back() != '\\')
		root_str.push_back(fs::path::preferred_separator);
	if (target_str.rfind(root_str, 0) != 0) return false;

	std::string cache_dir = cache_path.string();
	// Emptied first. The folder is named after the archive's stem alone, so
	// roms/SNES/Aladdin.zip and roms/Genesis/Aladdin.zip share it - and the
	// scan below ranks .sfc above .md, so opening the Genesis one after the
	// SNES one found the leftover .sfc and booted the wrong game.
	// If a previously unloaded core (e.g. Beetle PC-FX) leaked an OS file handle
	// inside cache_dir, remove_all cannot clear it and tar.exe would fail trying
	// to overwrite the locked file; step to a fresh sibling folder under cache/.
	fs::remove_all(cache_dir, fs_ec);
	if (fs::exists(cache_path, fs_ec))
	{
		for (int attempt = 1; attempt <= 16; attempt++)
		{
			fs::path alt = cache_root / (safe_stem + "_" + std::to_string(attempt));
			fs_ec.clear();
			fs::remove_all(alt, fs_ec);
			if (!fs::exists(alt, fs_ec))
			{
				cache_path = alt;
				cache_dir = cache_path.string();
				break;
			}
		}
	}
	if (!ArchiveExtractAll(archive_path, cache_dir)) return false;

	// 3. Scan the extracted directory. Ordered by priority, not by whatever the
	//    filesystem happens to return first: a multi-track disc set contains a
	//    playlist, a cue AND its raw tracks, and picking the wrong one boots a
	//    core with no game.
	static const std::vector<std::string> KNOWN_EXTS = {
		".m3u",                          // multi-disc playlist wins outright
		".cue", ".chd", ".toc", ".iso", ".gdi", ".cdi", ".gcm", ".rvz", ".wbfs", ".cso", ".pbp",  // disc images
		".hdi", ".d88", ".88d", ".d98", ".98d", ".fdi", ".fdd", ".2hd", ".tfd", ".nfd", ".dup", ".cmd", ".nhd",
		".d77", ".h0", ".h1", ".h2", ".h3", ".h4", ".h5", ".h6", ".hdd", ".hdm", ".xdf",
		".z64", ".n64", ".v64",
		".sfc", ".smc",
		".nes", ".fds",
		".md", ".gen", ".smd",
		".sms", ".gg", ".sg",
		".pce", ".sgx", ".pcfx",
		".neo",
		".gb", ".gbc", ".gba",
		".nds", ".3ds", ".cia",
		".32x",
		".a26", ".a52", ".a78", ".j64", ".jag", ".lnx", ".col",
		".ws", ".wsc", ".ngp", ".ngc",
		".adf", ".hdf", ".lha", ".d64", ".t64", ".prg", ".crt",
		".tzx", ".tap", ".z80", ".sna", ".dsk", ".cas",
		".mx1", ".mx2",
		".bin", ".rom"
	};

	// Collect once, then pick by priority.
	std::vector<fs::path> found;
	try
	{
		for (const auto& entry : fs::recursive_directory_iterator(cache_dir))
		{
			if (!entry.is_directory()) found.push_back(entry.path());
		}
	}
	catch (...)
	{
		return false;
	}

	try
	{
		for (const auto& target_ext : KNOWN_EXTS)
		{
			for (const auto& entry_path : found)
			{
				std::string f_ext = entry_path.extension().string();
				std::transform(f_ext.begin(), f_ext.end(), f_ext.begin(), ::tolower);

				if (f_ext == target_ext)
				{
					// A cue whose tracks do not all resolve makes the core boot
					// to its BIOS with no disc. Repair what can be repaired and
					// hand over the corrected copy.
					std::string usable_path = entry_path.string();
					if (f_ext == ".cue" && !SanitizeCue(entry_path, usable_path))
						continue;

					out_extracted_rom_path = usable_path;
					out_core_dll = ArchiveResolveCoreForPath(usable_path, archive_path);
					if (!out_core_dll.empty())
						return true;
				}
			}
		}
	}
	catch (...)
	{
		return false;
	}

	return false;
}

static unsigned LeadingDigits(const std::string& s, size_t at, size_t* end = nullptr)
{
	unsigned v = 0; size_t i = at; int n = 0;
	while (i < s.size() && s[i] >= '0' && s[i] <= '9' && n < 9) { v = v * 10 + (unsigned)(s[i] - '0'); i++; n++; }
	if (end) *end = i;
	return n ? v : 0;
}

unsigned ZeeboModuleIdForPath(const std::string& path)
{
	namespace fs = std::filesystem;
	std::error_code ec;
	const fs::path p(path);
	const std::string ext = ToLowerAscii(p.extension().string());
	if (ext == ".mod")
	{
		const std::string dir = p.parent_path().filename().string();
		size_t end = 0;
		const unsigned id = LeadingDigits(dir, 0, &end);
		return (id && end == dir.size()) ? id : 0;
	}
	if (ext != ".zip") return 0;

	std::ifstream f(p, std::ios::binary);
	if (!f) return 0;
	f.seekg(0, std::ios::end);
	const std::streamoff size = f.tellg();
	if (size < 22) return 0;
	// End of central directory: the last 22 bytes, plus a comment of up to 64 KB.
	const std::streamoff tail = size < 65557 ? size : 65557;
	std::vector<unsigned char> t((size_t)tail);
	f.seekg(size - tail);
	if (!f.read((char*)t.data(), tail)) return 0;
	auto u16 = [](const unsigned char* b) { return (unsigned)b[0] | ((unsigned)b[1] << 8); };
	auto u32 = [](const unsigned char* b) { return (unsigned)b[0] | ((unsigned)b[1] << 8) | ((unsigned)b[2] << 16) | ((unsigned)b[3] << 24); };
	long eocd = -1;
	for (long i = (long)tail - 22; i >= 0; i--)
		if (u32(&t[(size_t)i]) == 0x06054b50u) { eocd = i; break; }
	if (eocd < 0) return 0;
	const unsigned cd_size = u32(&t[(size_t)eocd + 12]);
	const unsigned cd_off = u32(&t[(size_t)eocd + 16]);
	if (cd_off == 0xFFFFFFFFu || cd_size > 16u * 1024u * 1024u || (std::streamoff)cd_off + cd_size > size) return 0;
	std::vector<unsigned char> cd(cd_size);
	f.seekg(cd_off);
	if (!f.read((char*)cd.data(), cd_size)) return 0;
	for (size_t i = 0; i + 46 <= cd.size();)
	{
		if (u32(&cd[i]) != 0x02014b50u) break;
		const size_t name_len = u16(&cd[i + 28]), extra = u16(&cd[i + 30]), comment = u16(&cd[i + 32]);
		if (i + 46 + name_len > cd.size()) break;
		std::string name = ToLowerAscii(std::string((const char*)&cd[i + 46], name_len));
		std::replace(name.begin(), name.end(), '\\', '/');
		for (const char* key : { "mif/", "mod/" })
		{
			const size_t at = name.find(key);
			if (at == std::string::npos || (at > 0 && name[at - 1] != '/')) continue;
			size_t end = 0;
			const unsigned id = LeadingDigits(name, at + 4, &end);
			if (!id) continue;
			if ((key[1] == 'i' && name.compare(end, std::string::npos, ".mif") == 0) ||
			    (key[1] == 'o' && end < name.size() && name[end] == '/'))
				return id;
		}
		i += 46 + name_len + extra + comment;
	}
	return 0;
}

std::string LinkedFolderSystem(const std::string& rom_path)
{
	namespace fs = std::filesystem;
	const fs::path folder = fs::path(rom_path).parent_path();
	const fs::path system = folder.parent_path();
	if (folder.empty() || system.empty()) return "";
	if (ToLowerAscii(system.parent_path().filename().string()) != "roms") return "";
	std::error_code ec;
	// A junction has a type of its own on Windows, so ask what it is not.
	const fs::file_type type = fs::symlink_status(folder, ec).type();
	if (ec || type == fs::file_type::directory || type == fs::file_type::not_found || type == fs::file_type::none) return "";
	return system.filename().string();
}

static bool CopySaveIfNewer(const std::filesystem::path& from, const std::filesystem::path& to)
{
	namespace fs = std::filesystem;
	std::error_code ec;
	const auto from_time = fs::last_write_time(from, ec);
	if (ec) return false;
	if (fs::exists(to, ec))
	{
		const auto to_time = fs::last_write_time(to, ec);
		if (ec || from_time <= to_time) return false;
		fs::path backup = to;
		backup += ".anterior";
		fs::copy_file(to, backup, fs::copy_options::overwrite_existing, ec);
		if (ec) return false; // no backup, no replacing
	}
	fs::create_directories(to.parent_path(), ec);
	fs::path tmp = to;
	tmp += ".tmp";
	fs::copy_file(from, tmp, fs::copy_options::overwrite_existing, ec);
	if (!ec) fs::last_write_time(tmp, from_time, ec); // or the next load would copy it again
	if (!ec) fs::rename(tmp, to, ec);
	if (!ec) return true;
	std::error_code ignored;
	fs::remove(tmp, ignored);
	return false;
}

int CopyLinkedFolderSaves(const std::string& saves_root, const std::string& link_name,
                          const std::string& system, const std::string& game_stem)
{
	namespace fs = std::filesystem;
	if (link_name.empty() || system.empty() || game_stem.empty() || link_name == system) return 0;
	const fs::path from = fs::path(saves_root) / link_name, to = fs::path(saves_root) / system;
	std::error_code ec;
	if (!fs::is_directory(from, ec)) return 0;

	// Folders the cores make for themselves. The shared folder has every system's.
	static const struct { const char* system; const char* folder; } kCoreFolders[] = {
		{ "Zeebo", "zeebx" }, { "3DS", "Citra" }, { "3DO", "opera" }, { "GameCube", "User" },
		{ "Arcade", "fbneo" }, { "Arcade", "mame" }, { "Arcade", "mame2003" }, { "Arcade", "mame2003-plus" },
		{ "Arcade", "mame2010" }, { "Arcade", "reicast" }, { "NeoGeo", "fbneo" },
		{ "PSP", "PSP" }, { "PSP", "NAND" }, { "PSP", "PPSSPP_STATE" }, { "PSP", "SAVEDATA" }, { "PSP", "SYSTEM" },
	};

	int copied = 0;
	const std::string prefix = game_stem + ".";
	for (fs::directory_iterator it(from, fs::directory_options::skip_permission_denied, ec), end; !ec && it != end; it.increment(ec))
	{
		std::error_code entry_ec;
		const std::string name = it->path().filename().string();
		if (it->is_regular_file(entry_ec))
		{
			// The Dreamcast's memory cards belong to the console, not to one game.
			const bool vmu = system == "Dreamcast" && ToLowerAscii(name).rfind("vmu", 0) == 0;
			if ((name.rfind(prefix, 0) == 0 || vmu) && CopySaveIfNewer(it->path(), to / name)) copied++;
			continue;
		}
		if (!it->is_directory(entry_ec)) continue;
		for (const auto& cf : kCoreFolders)
		{
			if (system != cf.system || name != cf.folder) continue;
			std::error_code tree_ec;
			for (fs::recursive_directory_iterator f(it->path(), fs::directory_options::skip_permission_denied, tree_ec), fend;
			     !tree_ec && f != fend; f.increment(tree_ec))
			{
				std::error_code file_ec;
				if (!f->is_regular_file(file_ec)) continue;
				if (CopySaveIfNewer(f->path(), to / name / f->path().lexically_relative(it->path()))) copied++;
			}
		}
	}
	return copied;
}

std::string NameExtractedAfterArchive(const std::string& archive_path, const std::string& extracted_path)
{
	namespace fs = std::filesystem;
	const fs::path from(extracted_path);
	const std::string archive = fs::path(archive_path).stem().string();
	const std::string ext = ToLowerAscii(from.extension().string());
	// These name other files in their text, so the original may be needed too: copied.
	const bool list = ext == ".cue" || ext == ".m3u" || ext == ".toc";
	const bool image = ext == ".chd" || ext == ".iso" || ext == ".pbp" || ext == ".cso" || ext == ".nds";
	if ((!list && !image) || archive.empty() || archive == from.stem().string()) return extracted_path;

	const fs::path to = from.parent_path() / (archive + from.extension().string());
	std::error_code ec;
	if (fs::exists(to, ec) || ec) return extracted_path; // another file of the same archive
	if (list) fs::copy_file(from, to, ec);
	else fs::rename(from, to, ec);
	if (ec) return extracted_path;
	// Copy-protection data the PlayStation core finds by the disc's name.
	fs::path sbi = from, sbi_to = to;
	sbi.replace_extension(".sbi");
	sbi_to.replace_extension(".sbi");
	std::error_code ignored;
	if (fs::exists(sbi, ignored)) fs::copy_file(sbi, sbi_to, ignored);
	return to.string();
}

std::string ArchiveCoreSaveDir(const std::string& system, const std::string& archive_path,
                               const std::string& core_path)
{
	namespace fs = std::filesystem;
	const std::string archive = fs::path(archive_path).stem().string();
	if (ToLowerAscii(archive) == ToLowerAscii(fs::path(core_path).stem().string())) return system;
	return system + "/" + archive;
}

int CopyArchiveSaves(const std::string& saves_root, const std::string& system,
                     const std::string& archive_path, const std::string& extracted_path,
                     const std::string& core_path)
{
	namespace fs = std::filesystem;
	const std::string archive = fs::path(archive_path).stem().string();
	const std::string inner = fs::path(extracted_path).stem().string();
	const std::string core_stem = fs::path(core_path).stem().string();
	if (system.empty() || archive.empty() || inner.empty() || core_stem.empty()) return 0;
	const fs::path root(saves_root), system_dir = root / system;
	const fs::path core_dir = root / ArchiveCoreSaveDir(system, archive_path, core_path);
	int copied = 0;

	// whole: the folder was this archive's alone, so everything in it is copied. In the
	// others only the files named after the game are certain to be its own.
	auto copy_from = [&](const std::string& folder, bool whole) {
		std::error_code ec;
		if (folder.empty() || folder == "." || folder == ".." || folder == system) return;
		// An archive called like a system: that folder holds the system's saves.
		if (fs::is_directory(root / ".." / "roms" / folder, ec)) return;
		const fs::path from = root / folder;
		if (!fs::is_directory(from, ec)) return;
		for (fs::recursive_directory_iterator it(from, fs::directory_options::skip_permission_denied, ec), end;
		     !ec && it != end; it.increment(ec))
		{
			std::error_code file_ec;
			if (!it->is_regular_file(file_ec)) continue;
			const std::string name = it->path().filename().string();
			const std::string ext = ToLowerAscii(it->path().extension().string());
			if (ext == ".tmp" || ext == ".anterior") continue;
			const bool top = it.depth() == 0, named = name.rfind(inner + ".", 0) == 0;
			if (!whole && !(top && named)) continue;
			// .srm and .stateN are Karamelo's own and follow the archive's name.
			const std::string rest = named ? name.substr(inner.size()) : "";
			const bool ours = top && (rest == ".srm" || (rest.rfind(".state", 0) == 0 && rest.size() == 7));
			fs::path to = core_dir / it->path().lexically_relative(from);
			if (ours) to = system_dir / (archive + rest);
			else if (named) to.replace_filename(core_stem + rest);
			if (CopySaveIfNewer(it->path(), to)) copied++;
		}
	};

	copy_from(archive, true);
	for (int n = 1; n <= 16; n++) copy_from(archive + "_" + std::to_string(n), false);
	// The game may have been in a folder inside the archive, which gave the name then.
	const std::string parent = fs::path(extracted_path).parent_path().filename().string();
	if (parent != archive) copy_from(parent, false);

	// Files the core wrote in the system's folder under the inner name. An unpacked game
	// may be using them, so they only fill in what this one does not have yet.
	if (inner != core_stem)
	{
		for (const char* sub : { "", "opera/per_game" })
		{
			std::error_code ec;
			for (fs::directory_iterator it(system_dir / sub, ec), end; !ec && it != end; it.increment(ec))
			{
				std::error_code file_ec;
				const std::string name = it->path().filename().string();
				if (!it->is_regular_file(file_ec) || name.rfind(inner + ".", 0) != 0) continue;
				const std::string rest = name.substr(inner.size());
				const std::string ext = ToLowerAscii(it->path().extension().string());
				if (ext == ".tmp" || ext == ".anterior") continue;
				if (!*sub && (rest == ".srm" || rest.rfind(".state", 0) == 0)) continue;
				const fs::path to = core_dir / sub / (core_stem + rest);
				if (!fs::exists(to, file_ec) && CopySaveIfNewer(it->path(), to)) copied++;
			}
		}
	}
	return copied;
}

int CopyLooseSaves(const std::string& saves_root, const std::string& system, const std::string& core_dir,
                   const std::string& old_stem, const std::string& core_stem)
{
	namespace fs = std::filesystem;
	if (system.empty() || core_dir.empty() || old_stem.empty() || core_stem.empty()) return 0;
	const fs::path root(saves_root), to_dir = root / core_dir;
	int copied = 0;
	std::error_code ec;
	for (fs::directory_iterator it(root, fs::directory_options::skip_permission_denied, ec), end; !ec && it != end; it.increment(ec))
	{
		std::error_code entry_ec;
		const std::string name = it->path().filename().string();
		if (it->is_regular_file(entry_ec))
		{
			const std::string ext = ToLowerAscii(it->path().extension().string());
			if (ext == ".tmp" || ext == ".anterior") continue;
			if (name.rfind(old_stem + ".", 0) == 0)
			{
				if (CopySaveIfNewer(it->path(), to_dir / (core_stem + name.substr(old_stem.size())))) copied++;
			}
			// The FM Towns machine's own settings, one file per model.
			else if (system == "FMTowns" && name.find(".geartowns.cmos") != std::string::npos)
			{
				if (CopySaveIfNewer(it->path(), to_dir / name)) copied++;
			}
			continue;
		}
		if (system != "Arcade" || !it->is_directory(entry_ec)) continue;
		if (name != "mame" && name != "mame2003" && name != "mame2003-plus" && name != "mame2010" &&
		    name != "fbneo" && name != "reicast") continue;
		std::error_code tree_ec;
		for (fs::recursive_directory_iterator f(it->path(), fs::directory_options::skip_permission_denied, tree_ec), fend;
		     !tree_ec && f != fend; f.increment(tree_ec))
		{
			std::error_code file_ec;
			if (f->is_regular_file(file_ec) && CopySaveIfNewer(f->path(), to_dir / name / f->path().lexically_relative(it->path()))) copied++;
		}
	}
	return copied;
}
