#include "karamelo_math.h"
#include "test_framework.h"
#include "archive_helper.h"
#include "app_info.h"
#include "system_registry.h"
#include "web_admin.h"
#include "libretro.h"
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#else
#include <dlfcn.h>
#endif

// Calls the shipped implementation. This used to be a private copy that never
// touched ArchiveIsCompressed, so the test could not have caught a change in it.
static bool CheckIsCompressedByExtension(const std::string& path)
{
	return ArchiveIsCompressed(path);
}

TEST_CASE(ArchiveExtensionDetection)
{
	ASSERT_TRUE(CheckIsCompressedByExtension("roms/MegaCD/Sonic_CD.zip"));
	ASSERT_TRUE(CheckIsCompressedByExtension("roms/PlayStation/Tekken_3.7z"));
	ASSERT_TRUE(CheckIsCompressedByExtension("roms/NeoGeo/mslug.rar"));
	ASSERT_TRUE(CheckIsCompressedByExtension("game.ZIP"));
	ASSERT_TRUE(CheckIsCompressedByExtension("archive.7Z"));

	ASSERT_FALSE(CheckIsCompressedByExtension("roms/Genesis/Sonic.bin"));
	ASSERT_FALSE(CheckIsCompressedByExtension("roms/SNES/Mario.sfc"));
	ASSERT_FALSE(CheckIsCompressedByExtension("roms/NES/Zelda.nes"));
	ASSERT_FALSE(CheckIsCompressedByExtension("roms/PlayStation/game.cue"));
	ASSERT_FALSE(CheckIsCompressedByExtension("roms/NeoGeo/game.chd"));
}

TEST_CASE(ArchiveMagicBytes)
{
	// ZIP: PK\x03\x04
	const uint8_t zip_hdr[4] = { 0x50, 0x4B, 0x03, 0x04 };
	bool is_zip = (zip_hdr[0] == 'P' && zip_hdr[1] == 'K' && zip_hdr[2] == 0x03 && zip_hdr[3] == 0x04);
	ASSERT_TRUE(is_zip);

	// 7z: 7z\xBC\xAF\x27\x1C
	const uint8_t sz_hdr[6] = { '7', 'z', 0xBC, 0xAF, 0x27, 0x1C };
	bool is_7z = (sz_hdr[0] == '7' && sz_hdr[1] == 'z' && sz_hdr[2] == 0xBC);
	ASSERT_TRUE(is_7z);

	// RAR: Rar!\x1A\x07
	const uint8_t rar_hdr[6] = { 'R', 'a', 'r', '!', 0x1A, 0x07 };
	bool is_rar = (rar_hdr[0] == 'R' && rar_hdr[1] == 'a' && rar_hdr[2] == 'r' && rar_hdr[3] == '!');
	ASSERT_TRUE(is_rar);
}

TEST_CASE(ArchiveResolveCoreIntelligentRouting)
{
	// 1. Direct extensions
	ASSERT_STR_EQ(ArchiveResolveCoreForPath("roms/GBA/pokemon.gba", ""), "cores/gba.dll");
	ASSERT_STR_EQ(ArchiveResolveCoreForPath("roms/GameBoy/resident_evil.gbc", ""), "cores/gb.dll");
	ASSERT_STR_EQ(ArchiveResolveCoreForPath("roms/Genesis/streets_of_rage.md", ""), "cores/genesis.dll");
	ASSERT_STR_EQ(ArchiveResolveCoreForPath("roms/NDS/mario.nds", ""), "cores/nds.dll");
	ASSERT_STR_EQ(ArchiveResolveCoreForPath("roms/3DS/zelda.3ds", ""), "cores/3ds.dll");
	ASSERT_STR_EQ(ArchiveResolveCoreForPath("roms/Amiga/lemmings.adf", ""), "cores/amiga.dll");
	ASSERT_STR_EQ(ArchiveResolveCoreForPath("roms/C64/gianna.d64", ""), "cores/c64.dll");

	// 2. Intelligent Arcade Auto-Routing
	ASSERT_STR_EQ(ArchiveResolveCoreForPath("roms/Arcade/swracer.zip", "roms/Arcade"), "cores/hikaru.dll");
	ASSERT_STR_EQ(ArchiveResolveCoreForPath("roms/Arcade/pharrier.zip", "roms/Arcade"), "cores/hikaru.dll");
	ASSERT_STR_EQ(ArchiveResolveCoreForPath("roms/Arcade/smashdrv.zip", "roms/Arcade"), "cores/hikaru.dll");
	ASSERT_STR_EQ(ArchiveResolveCoreForPath("roms/Arcade/daytona.zip", "roms/Arcade"), "cores/sm2.dll");
	ASSERT_STR_EQ(ArchiveResolveCoreForPath("roms/Arcade/vf2.zip", "roms/Arcade"), "cores/sm2.dll");
	ASSERT_STR_EQ(ArchiveResolveCoreForPath("roms/Arcade/mvsc2.zip", "roms/Arcade"), "cores/dreamcast.dll");
	ASSERT_STR_EQ(ArchiveResolveCoreForPath("roms/Arcade/mslug6.zip", "roms/Arcade"), "cores/dreamcast.dll");
	ASSERT_STR_EQ(ArchiveResolveCoreForPath("roms/Arcade/mk.zip", "roms/Arcade"), "cores/mame2003.dll");
	ASSERT_STR_EQ(ArchiveResolveCoreForPath("roms/Arcade/umk3.zip", "roms/Arcade"), "cores/mame2003.dll");
	ASSERT_STR_EQ(ArchiveResolveCoreForPath("roms/Arcade/nbajam.zip", "roms/Arcade"), "cores/mame2003.dll");
	ASSERT_STR_EQ(ArchiveResolveCoreForPath("roms/Arcade/tekken3.zip", "roms/Arcade"), "cores/mame2010.dll");
	ASSERT_STR_EQ(ArchiveResolveCoreForPath("roms/Arcade/captcomm.zip", "roms/Arcade"), "cores/arcade_fbneo.dll");
	ASSERT_STR_EQ(ArchiveResolveCoreForPath("roms/Arcade/sfiii3.zip", "roms/Arcade"), "cores/arcade_fbneo.dll");

	// 3. Folder based archives
	ASSERT_STR_EQ(ArchiveResolveCoreForPath("roms/SNES/Chrono_Trigger.zip", "roms/SNES"), "cores/snes.dll");
	ASSERT_STR_EQ(ArchiveResolveCoreForPath("roms/MegaCD/Sonic_CD.7z", "roms/MegaCD"), "cores/genesis.dll");
	ASSERT_STR_EQ(ArchiveResolveCoreForPath("roms/PlayStation/Crash.zip", "roms/PlayStation"), "cores/psx.dll");

	// 4. Nintendo 64 formats & archives
	ASSERT_STR_EQ(ArchiveResolveCoreForPath("roms/Nintendo64/mario.z64", "roms/Nintendo64"), "cores/n64.dll");
	ASSERT_STR_EQ(ArchiveResolveCoreForPath("roms/Nintendo64/zelda.n64", "roms/Nintendo64"), "cores/n64.dll");
	ASSERT_STR_EQ(ArchiveResolveCoreForPath("roms/Nintendo64/starfox.v64", "roms/Nintendo64"), "cores/n64.dll");
	ASSERT_STR_EQ(ArchiveResolveCoreForPath("roms/Nintendo64/game.zip", "roms/Nintendo64"), "cores/n64.dll");
	ASSERT_STR_EQ(ArchiveResolveCoreForPath("roms/Nintendo64/game.7z", "roms/Nintendo64"), "cores/n64.dll");

	// 5. OpenBOR packages (.pak / .bor)
	ASSERT_STR_EQ(ArchiveResolveCoreForPath("roms/OpenBOR/game.pak", "roms/OpenBOR"), "cores/anybor.dll");
	ASSERT_STR_EQ(ArchiveResolveCoreForPath("roms/OpenBOR/game.bor", "roms/OpenBOR"), "cores/anybor.dll");
	ASSERT_STR_EQ(ArchiveResolveCoreForPath("roms/OpenBOR/mod.zip", "roms/OpenBOR"), "cores/anybor.dll");

	// 6. Audit regression checks: SNES .bin vs NES, PC98/FMTowns .bin/.dsk, Genesis .smd, NeoGeoPocket vs NeoGeo
	ASSERT_STR_EQ(ArchiveResolveCoreForPath("roms/SNES/game.bin", "roms/SNES"), "cores/snes.dll");
	ASSERT_STR_EQ(ArchiveResolveCoreForPath("roms/NES/game.bin", "roms/NES"), "cores/nes.dll");
	ASSERT_STR_EQ(ArchiveResolveCoreForPath("roms/PC98/game.dsk", "roms/PC98"), "cores/pc98.dll");
	ASSERT_STR_EQ(ArchiveResolveCoreForPath("roms/FMTowns/game.bin", "roms/FMTowns"), "cores/fmtowns.dll");
	ASSERT_STR_EQ(ArchiveResolveCoreForPath("roms/Genesis/sonic.smd", "roms/Genesis"), "cores/genesis.dll");
	ASSERT_STR_EQ(ArchiveResolveCoreForPath("roms/NeoGeoPocket/snk.zip", "roms/NeoGeoPocket"), "cores/ngp.dll");

	// 7. TecToy Zeebo packages (.zip / .7z / .mod) -> Zeebx (cores/zeebo.dll)
	ASSERT_STR_EQ(ArchiveResolveCoreForPath("roms/Zeebo/Double Dragon (Brazil).zip", "roms/Zeebo"), "cores/zeebo.dll");
	ASSERT_STR_EQ(ArchiveResolveCoreForPath("roms/Zeebo/Crash Bandicoot Nitro Kart 3D.7z", "roms/Zeebo"), "cores/zeebo.dll");
	ASSERT_STR_EQ(ArchiveResolveCoreForPath("roms/Zeebo/0x01015b00.mod", ""), "cores/zeebo.dll");
}

TEST_CASE(ZeeboSystemRegistryWebAdminAndRomEntry)
{
	// Registry count must stay locked to APP_SYSTEM_COUNT + 1 (Ports & Recomp).
	ASSERT_EQ(kSystemRegistryCount, (size_t)(APP_SYSTEM_COUNT + 1));

	const SystemDef* sys = FindSystemByActionId(139);
	ASSERT_TRUE(sys != nullptr);
	ASSERT_STR_EQ(std::string(sys->id), "Zeebo");
	ASSERT_STR_EQ(std::string(sys->rom_dir), "roms/Zeebo");
	ASSERT_STR_EQ(std::string(sys->core_name), "Zeebx");
	ASSERT_STR_EQ(std::string(sys->category), "Consoles");
	ASSERT_TRUE(FindSystemById("Zeebo") == sys);
	ASSERT_FALSE(SystemIsKeyboardComputer("Zeebo"));

	// Web Studio LAN upload rules for Zeebo ROMs & optional SoundFont.
	ASSERT_TRUE(WebAdminIsAllowedTargetSystem("Zeebo"));
	ASSERT_TRUE(WebAdminIsAllowedTargetSystem("bios/zeebx/aparelho/soundfonts"));
	ASSERT_TRUE(WebAdminIsAllowedTargetSystem("bios/zeebx/aparelho/shared/fonts"));
	ASSERT_TRUE(WebAdminIsAllowedUploadExtension("Double Dragon.zip"));
	ASSERT_TRUE(WebAdminIsAllowedUploadExtension("Crash.7z"));
	ASSERT_TRUE(WebAdminIsAllowedUploadExtension("0x01015b00.mod"));
	ASSERT_TRUE(WebAdminIsAllowedUploadExtension("0x01015b00.mif"));
	ASSERT_TRUE(WebAdminIsAllowedUploadExtension("GeneralUser.sf2"));
	ASSERT_TRUE(WebAdminIsAllowedUploadExtension("tectoy.ttf"));

	// In an extracted BREW folder, .mod and .zip count as games while sibling .mif
	// manifests must NOT appear as duplicate ROM rows.
	namespace fs = std::filesystem;
	fs::path tmp = fs::temp_directory_path() / "karamelo_zeebo_entry_test";
	std::error_code ec;
	fs::remove_all(tmp, ec);
	fs::create_directories(tmp, ec);
	{ std::ofstream(tmp / "Double Dragon.zip") << "PK"; }
	{ std::ofstream(tmp / "0x01015b00.mod") << "BREW"; }
	{ std::ofstream(tmp / "0x01015b00.mif") << "MIF"; }
	{ std::ofstream(tmp / "LEIA-ME.txt") << "guide"; }
	ASSERT_EQ(CountGamesInDirectory(tmp, false), 2);
	fs::remove_all(tmp, ec);
}

namespace {
static bool g_zeebo_saw_rasterizer_opt = false;
static bool g_zeebo_saw_res_opt = false;

static bool ZeeboTestEnvCb(unsigned cmd, void* data)
{
	const unsigned base = cmd & ~0x10000u;
	if (base == RETRO_ENVIRONMENT_GET_CORE_OPTIONS_VERSION && data)
	{
		*(unsigned*)data = 0;
		return true;
	}
	if (base == RETRO_ENVIRONMENT_SET_VARIABLES && data)
	{
		const struct retro_variable* v = (const struct retro_variable*)data;
		for (int i = 0; v[i].key != nullptr; ++i)
		{
			if (std::strcmp(v[i].key, "zeebx_rasterizador") == 0) g_zeebo_saw_rasterizer_opt = true;
			if (std::strcmp(v[i].key, "zeebx_resolucao_interna") == 0) g_zeebo_saw_res_opt = true;
		}
		return true;
	}
	return false;
}
} // namespace

TEST_CASE(ZeeboCoreBinaryAbiAndOptionsProbe)
{
	namespace fs = std::filesystem;
#if defined(_WIN32)
	const char* rel = "cores/zeebo.dll";
	const char* rel_app = "app/cores/zeebo.dll";
#elif defined(__APPLE__)
	const char* rel = "cores/zeebo.dylib";
	const char* rel_app = "app/cores/zeebo.dylib";
#else
	const char* rel = "cores/zeebo.so";
	const char* rel_app = "app/cores/zeebo.so";
#endif
	std::string path = fs::exists(rel) ? rel : (fs::exists(rel_app) ? rel_app : "");
	if (path.empty())
		return; // Core binaries are gitignored on clean CI checkouts without download_cores

#ifdef _WIN32
	HMODULE mod = LoadLibraryA(path.c_str());
	ASSERT_TRUE(mod != NULL);
	auto sym = [mod](const char* name) -> void* { return (void*)GetProcAddress(mod, name); };
#else
	void* mod = dlopen(path.c_str(), RTLD_NOW | RTLD_LOCAL);
	ASSERT_TRUE(mod != nullptr);
	auto sym = [mod](const char* name) -> void* { return dlsym(mod, name); };
#endif

	auto fn_api = (unsigned (*)(void))sym("retro_api_version");
	auto fn_info = (void (*)(struct retro_system_info*))sym("retro_get_system_info");
	auto fn_setenv = (void (*)(retro_environment_t))sym("retro_set_environment");
	auto fn_init = (void (*)(void))sym("retro_init");
	auto fn_deinit = (void (*)(void))sym("retro_deinit");
	ASSERT_TRUE(fn_api != nullptr && fn_info != nullptr && fn_setenv != nullptr && fn_init != nullptr && fn_deinit != nullptr);
	ASSERT_TRUE(sym("retro_load_game") != nullptr && sym("retro_unload_game") != nullptr && sym("retro_run") != nullptr);
	ASSERT_TRUE(sym("retro_serialize_size") != nullptr && sym("retro_serialize") != nullptr && sym("retro_unserialize") != nullptr);
	ASSERT_TRUE(sym("retro_set_controller_port_device") != nullptr);

	ASSERT_EQ(fn_api(), 1u);

	struct retro_system_info info{};
	fn_info(&info);
	ASSERT_TRUE(info.library_name != nullptr);
	ASSERT_STR_EQ(std::string(info.library_name), "Zeebx");
	ASSERT_TRUE(info.need_fullpath);
	ASSERT_TRUE(info.block_extract);
	std::string exts = info.valid_extensions ? info.valid_extensions : "";
	ASSERT_TRUE(exts.find("mod") != std::string::npos);
	ASSERT_TRUE(exts.find("zip") != std::string::npos);
	ASSERT_TRUE(exts.find("7z") != std::string::npos);

	g_zeebo_saw_rasterizer_opt = false;
	g_zeebo_saw_res_opt = false;
	fn_setenv(ZeeboTestEnvCb);
	fn_init();
	fn_deinit();
	ASSERT_TRUE(g_zeebo_saw_rasterizer_opt);
	ASSERT_TRUE(g_zeebo_saw_res_opt);

#ifdef _WIN32
	FreeLibrary(mod);
#else
	dlclose(mod);
#endif
}

// A download whose cue still names the original image ("... (USA) (Disc 1).bin")
// after the image was renamed to match the cue, saved as "X.cue.cue": it must
// load from a corrected copy in the cache, and the roms folder stays untouched.
TEST_CASE(CueNamingMissingTrackLoadsCorrectedCopy)
{
    namespace fs = std::filesystem;
    const fs::path root = fs::temp_directory_path() / "karamelo_cue_test";
    std::error_code ec;
    fs::remove_all(root, ec);
    const fs::path roms = root / "roms";
    const fs::path cache = root / "cache";
    fs::create_directories(roms);

    ASSERT_STR_EQ(CueBaseStem("Game (CD1).cue.cue").c_str(), "Game (CD1)");
    ASSERT_STR_EQ(CueBaseStem("Game.CUE").c_str(), "Game");

    { std::ofstream(roms / "Game (CD1) (site).bin", std::ios::binary) << "data"; }
    { std::ofstream(roms / "Other.bin", std::ios::binary) << "data"; } // not the only image
    { std::ofstream(roms / "Game (CD1) (site).cue.cue") << "FILE \"Game (USA) (Disc 1).bin\" BINARY\r\n  TRACK 01 MODE2/2352\r\n    INDEX 01 00:00:00\r\n"; }

    std::string load, missing;
    ASSERT_TRUE(CueResolveForLoad((roms / "Game (CD1) (site).cue.cue").string(), cache.string(), load, missing));
    ASSERT_STR_EQ(missing.c_str(), "Game (USA) (Disc 1).bin");
    ASSERT_TRUE(fs::path(load).parent_path() == cache);
    std::ifstream fixed(load);
    std::string first;
    std::getline(fixed, first);
    ASSERT_TRUE(first.find((roms / "Game (CD1) (site).bin").string()) != std::string::npos);
    ASSERT_FALSE(fs::exists(roms / "karamelo_fixed.cue"));

    // A good cue loads as is
    { std::ofstream(roms / "Good.cue") << "FILE \"Other.bin\" BINARY\r\n  TRACK 01 MODE2/2352\r\n    INDEX 01 00:00:00\r\n"; }
    ASSERT_TRUE(CueResolveForLoad((roms / "Good.cue").string(), cache.string(), load, missing));
    ASSERT_STR_EQ(load.c_str(), (roms / "Good.cue").string().c_str());

    // Nothing to repair with: fails and names the missing file
    { std::ofstream(roms / "Lost.cue") << "FILE \"Gone.bin\" BINARY\r\n  TRACK 01 MODE2/2352\r\n    INDEX 01 00:00:00\r\n"; }
    ASSERT_FALSE(CueResolveForLoad((roms / "Lost.cue").string(), cache.string(), load, missing));
    ASSERT_STR_EQ(missing.c_str(), "Gone.bin");

    fixed.close();
    fs::remove_all(root, ec);
}

TEST_CASE(ZeeboModuleIdAndPhoneTable)
{
	namespace fs = std::filesystem;
	fs::path dir = fs::temp_directory_path() / "karamelo_zeebo_module_test";
	std::error_code ec;
	fs::remove_all(dir, ec);
	fs::create_directories(dir, ec);

	// A minimal stored .zip holding one empty entry, "Rally/mif/278282.mif":
	// local header, central directory, end of central directory.
	auto put16 = [](std::string& b, unsigned v) { b += (char)(v & 0xFF); b += (char)((v >> 8) & 0xFF); };
	auto put32 = [&](std::string& b, unsigned v) { put16(b, v & 0xFFFF); put16(b, v >> 16); };
	const std::string name = "Rally/mif/278282.mif";
	std::string z;
	put32(z, 0x04034b50); put16(z, 20); put16(z, 0); put16(z, 0); put16(z, 0); put16(z, 0);
	put32(z, 0); put32(z, 0); put32(z, 0); put16(z, (unsigned)name.size()); put16(z, 0); z += name;
	const unsigned cd_off = (unsigned)z.size();
	put32(z, 0x02014b50); put16(z, 20); put16(z, 20); put16(z, 0); put16(z, 0); put16(z, 0); put16(z, 0);
	put32(z, 0); put32(z, 0); put32(z, 0); put16(z, (unsigned)name.size()); put16(z, 0); put16(z, 0);
	put16(z, 0); put16(z, 0); put32(z, 0); put32(z, 0); z += name;
	const unsigned cd_size = (unsigned)z.size() - cd_off;
	put32(z, 0x06054b50); put16(z, 0); put16(z, 0); put16(z, 1); put16(z, 1);
	put32(z, cd_size); put32(z, cd_off); put16(z, 0);
	{
		std::ofstream out(dir / "Qualquer Nome.zip", std::ios::binary);
		out.write(z.data(), (std::streamsize)z.size());
	}
	ASSERT_EQ(278282u, ZeeboModuleIdForPath((dir / "Qualquer Nome.zip").string()));

	// A loose .mod is named by its mod/<id>/ folder.
	ASSERT_EQ(277380u, ZeeboModuleIdForPath((dir / "mod" / "277380" / "gof.mod").string()));
	ASSERT_EQ(0u, ZeeboModuleIdForPath((dir / "nada.7z").string()));
	ASSERT_EQ(0u, ZeeboModuleIdForPath((dir / "faltando.zip").string()));

	unsigned w = 0, h = 0;
	ASSERT_TRUE(ZeeboKnownPhoneSize(278282, &w, &h)); // Rally Master Pro
	ASSERT_EQ(480u, w);
	ASSERT_EQ(320u, h);
	ASSERT_TRUE(ZeeboKnownPhoneSize(277380, &w, &h)); // Galaxy on Fire
	ASSERT_TRUE(ZeeboKnownPhoneSize(280394, &w, &h)); // Reckless Racing
	ASSERT_FALSE(ZeeboKnownPhoneSize(276152, &w, &h)); // Ridge Racer: whole screen

	ASSERT_TRUE(ZeeboNeedsSoftwareRaster(276731));  // Tekken 2: fighter vanishes on the GPU
	ASSERT_TRUE(ZeeboNeedsSoftwareRaster(274802));  // Quake: squeezed into half the screen on the GPU
	ASSERT_FALSE(ZeeboNeedsSoftwareRaster(276153)); // Quake II: right on the GPU
	ASSERT_FALSE(ZeeboNeedsSoftwareRaster(0));      // id not found

	fs::remove_all(dir, ec);
}

// A collection on another disk is a link inside roms/<System>/, often with the same
// name in every system: "Lemmings" on SNES and on Genesis shared one save file.
TEST_CASE(LinkedFolderSavesGoToTheirSystem)
{
	namespace fs = std::filesystem;
	std::error_code ec;
	const fs::path base = fs::temp_directory_path() / "karamelo_test_linked";
	fs::remove_all(base, ec);
	fs::create_directories(base / "disk");
	fs::create_directories(base / "roms" / "SNES" / "Real");
	const fs::path link = base / "roms" / "SNES" / "HD";
#ifdef _WIN32
	const std::string cmd = "cmd /c mklink /J \"" + link.string() + "\" \"" + (base / "disk").string() + "\" >nul 2>&1";
	ASSERT_EQ(0, system(cmd.c_str()));
#else
	fs::create_directory_symlink(base / "disk", link);
#endif
	ASSERT_TRUE(LinkedFolderSystem((link / "Lemmings.smc").string()) == "SNES");
	ASSERT_TRUE(LinkedFolderSystem((base / "roms" / "SNES" / "Real" / "Lemmings.smc").string()).empty());
	ASSERT_TRUE(LinkedFolderSystem((base / "roms" / "SNES" / "Lemmings.smc").string()).empty());
	ASSERT_TRUE(LinkedFolderSystem("Lemmings.smc").empty());

	auto put = [](const fs::path& p, const char* text, int age_minutes) {
		fs::create_directories(p.parent_path());
		{ std::ofstream f(p, std::ios::binary); f << text; }
		fs::last_write_time(p, fs::file_time_type::clock::now() - std::chrono::minutes(age_minutes));
	};
	auto get = [](const fs::path& p) {
		std::ifstream f(p, std::ios::binary);
		return std::string((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
	};
	const fs::path saves = base / "saves", hd = saves / "HD", snes = saves / "SNES";
	put(hd / "Lemmings.srm", "new", 5);
	put(hd / "Lemmings.state0", "state", 5);
	put(hd / "Lemmings 2.srm", "other game", 5);
	put(hd / "zeebx" / "a" / "b.sav", "zeebo", 5);
	put(snes / "Lemmings.srm", "old", 60);

	ASSERT_EQ(2, CopyLinkedFolderSaves(saves.string(), "HD", "SNES", "Lemmings"));
	ASSERT_TRUE(get(snes / "Lemmings.srm") == "new");
	ASSERT_TRUE(get(snes / "Lemmings.srm.anterior") == "old");
	ASSERT_TRUE(get(snes / "Lemmings.state0") == "state");
	ASSERT_FALSE(fs::exists(snes / "Lemmings 2.srm"));
	ASSERT_FALSE(fs::exists(snes / "zeebx"));
	ASSERT_TRUE(get(hd / "Lemmings.srm") == "new"); // the original stays

	// Opening it again copies nothing, and never goes over progress made since.
	ASSERT_EQ(0, CopyLinkedFolderSaves(saves.string(), "HD", "SNES", "Lemmings"));
	put(snes / "Lemmings.srm", "played", 0);
	ASSERT_EQ(0, CopyLinkedFolderSaves(saves.string(), "HD", "SNES", "Lemmings"));
	ASSERT_TRUE(get(snes / "Lemmings.srm") == "played");

	ASSERT_EQ(1, CopyLinkedFolderSaves(saves.string(), "HD", "Zeebo", "Zenonia"));
	ASSERT_TRUE(get(saves / "Zeebo" / "zeebx" / "a" / "b.sav") == "zeebo");

	fs::remove(link, ec); // the link first, so the cleanup never walks into it
	fs::remove_all(base, ec);
}

// Zipped games saved to saves/<extraction folder>/, and lost sight of the save when that
// folder was locked and the game came out in "<name>_1" instead.
TEST_CASE(ArchiveSavesGoToTheirSystem)
{
	namespace fs = std::filesystem;
	std::error_code ec;
	const fs::path base = fs::temp_directory_path() / "karamelo_test_zipsaves";
	fs::remove_all(base, ec);
	fs::create_directories(base / "roms" / "Saturn");
	auto put = [](const fs::path& p, const char* text, int age_minutes) {
		fs::create_directories(p.parent_path());
		{ std::ofstream f(p, std::ios::binary); f << text; }
		fs::last_write_time(p, fs::file_time_type::clock::now() - std::chrono::minutes(age_minutes));
	};
	auto get = [](const fs::path& p) {
		std::ifstream f(p, std::ios::binary);
		return std::string((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
	};
	const fs::path saves = base / "saves";
	const std::string heat = (base / "roms" / "PCFX" / "Heat.zip").string();
	const std::string heat_in = (base / "cache" / "Heat_1" / "Heat.cue").string();
	const std::string a = (base / "roms" / "Saturn" / "A.zip").string(), b = (base / "roms" / "Saturn" / "B.zip").string();
	const std::string a_in = (base / "cache" / "A" / "game.cue").string(), b_in = (base / "cache" / "B" / "CD" / "game.cue").string();

	ASSERT_TRUE(ArchiveCoreSaveDir("PCFX", heat, heat_in) == "PCFX");
	ASSERT_TRUE(ArchiveCoreSaveDir("Saturn", a, a_in) == "Saturn/A");
	ASSERT_TRUE(ArchiveCoreSaveDir("Saturn", b, b_in) == "Saturn/B");

	// Two copies of the same game's save: the newest wins, the other is kept.
	put(saves / "Heat" / "Heat.srm", "old", 60);
	put(saves / "Heat_1" / "Heat.srm", "new", 5);
	put(saves / "Heat_1" / "Other.srm", "not ours", 5);
	ASSERT_EQ(2, CopyArchiveSaves(saves.string(), "PCFX", heat, heat_in, heat_in));
	ASSERT_TRUE(get(saves / "PCFX" / "Heat.srm") == "new");
	ASSERT_TRUE(get(saves / "PCFX" / "Heat.srm.anterior") == "old");
	ASSERT_FALSE(fs::exists(saves / "PCFX" / "Other.srm"));
	ASSERT_TRUE(get(saves / "Heat" / "Heat.srm") == "old");
	ASSERT_EQ(0, CopyArchiveSaves(saves.string(), "PCFX", heat, heat_in, heat_in));

	// Same file name inside two archives: nothing is shared.
	put(saves / "A" / "game.srm", "a", 5);
	put(saves / "A" / "game.state3", "a3", 5);
	put(saves / "A" / "game.bcr", "a cart", 5);
	put(saves / "A" / "sub" / "x.dat", "a sub", 5);
	put(saves / "CD" / "game.srm", "b", 5);
	put(saves / "CD" / "disc.srm", "other", 5);
	ASSERT_EQ(4, CopyArchiveSaves(saves.string(), "Saturn", a, a_in, a_in));
	ASSERT_EQ(1, CopyArchiveSaves(saves.string(), "Saturn", b, b_in, b_in));
	ASSERT_TRUE(get(saves / "Saturn" / "A.srm") == "a");
	ASSERT_TRUE(get(saves / "Saturn" / "A.state3") == "a3");
	ASSERT_TRUE(get(saves / "Saturn" / "A" / "game.bcr") == "a cart");
	ASSERT_TRUE(get(saves / "Saturn" / "A" / "sub" / "x.dat") == "a sub");
	ASSERT_TRUE(get(saves / "Saturn" / "B.srm") == "b");

	// An archive named like a system must not take that system's saves.
	put(saves / "Saturn" / "Z.srm", "z", 5);
	ASSERT_EQ(0, CopyArchiveSaves(saves.string(), "PCFX", (base / "roms" / "PCFX" / "Saturn.zip").string(), (base / "cache" / "Saturn" / "Z.cue").string(), (base / "cache" / "Saturn" / "Z.cue").string()));
	fs::remove_all(base, ec);
}

// Two archives with the same disc name inside, and what older versions left behind.
TEST_CASE(ArchiveDiscTakesTheArchiveName)
{
	namespace fs = std::filesystem;
	std::error_code ec;
	const fs::path base = fs::temp_directory_path() / "karamelo_test_discname";
	fs::remove_all(base, ec);
	auto put = [](const fs::path& p, const char* text) {
		fs::create_directories(p.parent_path());
		{ std::ofstream f(p, std::ios::binary); f << text; }
		fs::last_write_time(p, fs::file_time_type::clock::now() - std::chrono::minutes(5));
	};
	auto get = [](const fs::path& p) {
		std::ifstream f(p, std::ios::binary);
		return std::string((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
	};
	const fs::path dir = base / "cache" / "A", saves = base / "saves";
	const std::string a = (base / "roms" / "Saturn" / "A.v1.zip").string(), in = (dir / "game.cue").string();
	put(in, "FILE \"game.bin\" BINARY");
	put(dir / "game.bin", "data");
	put(dir / "game.sbi", "sbi");
	put(dir / "rom.md", "cart");
	put(dir / "disc.chd", "chd");

	const std::string out = NameExtractedAfterArchive(a, in);
	ASSERT_TRUE(fs::path(out).filename().string() == "A.v1.cue");
	ASSERT_TRUE(get(out) == get(in)); // same text, and the track it names is still there
	ASSERT_TRUE(fs::exists(dir / "game.bin"));
	ASSERT_TRUE(get(dir / "A.v1.sbi") == "sbi");
	ASSERT_TRUE(NameExtractedAfterArchive(a, in) == in); // the name is taken: left alone
	ASSERT_TRUE(NameExtractedAfterArchive(a, (dir / "rom.md").string()) == (dir / "rom.md").string());
	const std::string chd = NameExtractedAfterArchive(a, (dir / "disc.chd").string());
	ASSERT_TRUE(fs::path(chd).filename().string() == "A.v1.chd" && get(chd) == "chd" && !fs::exists(dir / "disc.chd"));

	// Left in saves/ itself, in the system's folder and in the archive's old folder.
	put(saves / "game.bcr", "loose");
	put(saves / "Saturn" / "game.smpc", "clock");
	put(saves / "Saturn" / "game.srm", "someone else's");
	put(saves / "A.v1" / "opera" / "per_game" / "game.0.srm", "3do");
	const std::string sys_dir = ArchiveCoreSaveDir("Saturn", a, out);
	ASSERT_TRUE(sys_dir == "Saturn");
	ASSERT_EQ(1, CopyLooseSaves(saves.string(), "Saturn", sys_dir, "game", "A.v1"));
	ASSERT_EQ(2, CopyArchiveSaves(saves.string(), "Saturn", a, in, out));
	ASSERT_TRUE(get(saves / "Saturn" / "A.v1.bcr") == "loose");
	ASSERT_TRUE(get(saves / "Saturn" / "A.v1.smpc") == "clock");
	ASSERT_TRUE(get(saves / "Saturn" / "opera" / "per_game" / "A.v1.0.srm") == "3do");
	ASSERT_FALSE(fs::exists(saves / "Saturn" / "A.v1.srm"));
	ASSERT_TRUE(get(saves / "game.bcr") == "loose");
	ASSERT_EQ(0, CopyLooseSaves(saves.string(), "Saturn", sys_dir, "game", "A.v1"));
	ASSERT_EQ(0, CopyArchiveSaves(saves.string(), "Saturn", a, in, out));

	put(saves / "mame" / "nvram" / "mk" / "nvram", "scores");
	put(saves / "model1_2.geartowns.cmos", "cmos");
	ASSERT_EQ(0, CopyLooseSaves(saves.string(), "SNES", "SNES", "mk", "mk"));
	ASSERT_EQ(1, CopyLooseSaves(saves.string(), "Arcade", "Arcade", "mk", "mk"));
	ASSERT_EQ(1, CopyLooseSaves(saves.string(), "FMTowns", "FMTowns", "x", "x"));
	ASSERT_TRUE(get(saves / "Arcade" / "mame" / "nvram" / "mk" / "nvram") == "scores");
	fs::remove_all(base, ec);
}
