#include "karamelo_math.h"
#include "test_framework.h"
#include "archive_helper.h"
#include "dos_content.h"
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

TEST_CASE(SolarusSystemResolverAndUpload)
{
    ASSERT_STR_EQ(ArchiveResolveCoreForPath("roms/Solarus/zsdx-v1.12.3.solarus", "roms/Solarus"), "cores/solarus.dll");
    ASSERT_STR_EQ(ArchiveResolveCoreForPath("D:/Outra Pasta/zsdx.SOLARUS", ""), "cores/solarus.dll");
    const SystemDef* sys = FindSystemById("Solarus");
    ASSERT_TRUE(sys != nullptr);
    ASSERT_STR_EQ(std::string(sys->rom_dir), "roms/Solarus");
    ASSERT_FALSE(SystemIsKeyboardComputer("Solarus"));
    ASSERT_TRUE(WebAdminIsAllowedTargetSystem("Solarus"));
    const uint8_t zip[] = { 'P', 'K', 3, 4, 0, 0, 0, 0 };
    const uint8_t exe[] = { 'M', 'Z', 0x90, 0, 3, 0, 0, 0 };
    ASSERT_TRUE(WebAdminValidateMagicAndContent("zsdx.solarus", zip, sizeof zip));
    ASSERT_FALSE(WebAdminValidateMagicAndContent("zsdx.solarus", exe, sizeof exe));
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

// A 24-frame CD made by "chdman createcd" (compressed). DOSBox Pure mounts nothing from
// one of these; it needs what "chdman copy -c none" makes of it, whose CRC is below.
static const unsigned char TINY_CHD[] = {
	77,67,111,109,112,114,72,68,0,0,0,124,0,0,0,5,99,100,108,122,99,100,122,108,99,100,102,108,
	0,0,0,0,0,0,0,0,0,0,229,128,0,0,0,0,0,0,2,57,0,0,0,0,0,0,0,124,
	0,0,76,128,0,0,9,144,64,186,125,160,88,128,88,177,151,28,124,110,234,60,78,134,11,173,17,152,
	202,166,150,202,245,188,123,220,198,5,81,142,18,4,40,53,135,171,24,149,0,0,0,0,0,0,0,0,
	0,0,0,0,0,0,0,0,0,0,0,0,67,72,84,50,1,0,0,89,0,0,0,0,0,0,0,0,
	84,82,65,67,75,58,49,32,84,89,80,69,58,77,79,68,69,49,95,82,65,87,32,83,85,66,84,89,
	80,69,58,78,79,78,69,32,70,82,65,77,69,83,58,50,52,32,80,82,69,71,65,80,58,48,32,80,
	71,84,89,80,69,58,77,79,68,69,49,32,80,71,83,85,66,58,78,79,78,69,32,80,79,83,84,71,
	65,80,58,48,0,0,0,101,237,196,89,10,130,0,20,0,64,211,32,53,40,19,74,133,180,160,13,108,
	1,91,238,127,181,78,240,110,48,243,49,201,44,205,230,137,36,73,146,162,138,114,185,200,37,73,146,20,
	86,175,214,213,70,146,36,73,97,187,166,237,182,146,36,73,10,59,28,247,253,32,73,146,164,176,211,249,
	114,189,73,146,36,41,236,241,124,141,119,73,146,36,133,253,166,247,231,43,73,146,164,176,63,99,96,24,
	5,163,96,228,2,0,0,0,102,237,196,75,10,130,0,20,0,192,107,101,6,165,65,89,80,42,164,5,
	89,129,165,208,239,254,91,79,240,110,48,179,152,100,158,46,102,137,36,73,146,162,242,245,114,149,73,146,
	36,41,108,179,45,118,123,73,146,36,133,149,85,125,56,74,146,36,41,236,114,106,218,179,36,73,146,194,
	186,219,253,113,149,36,73,82,216,48,246,207,151,36,73,146,194,222,159,239,239,47,73,146,164,176,9,99,
	96,24,5,163,96,228,2,0,0,0,101,237,196,89,10,130,0,20,0,192,43,155,6,169,65,153,80,42,
	164,5,109,96,11,216,114,207,78,240,110,48,243,49,105,54,79,102,169,36,73,146,162,150,139,188,40,37,
	73,146,20,182,174,54,245,74,146,36,73,97,109,183,221,53,146,36,73,10,219,247,195,225,40,73,146,164,
	176,203,245,118,58,75,146,36,41,236,53,222,31,79,73,146,36,133,189,63,223,223,36,73,146,164,176,63,
	99,96,24,5,163,96,228,2,0,0,0,0,12,0,0,0,0,0,229,186,107,7,0,0,0,1,17,11,
	28,74,204,249,72,203,241,28,175,
};
static const unsigned TINY_RAW_CRC = 0x18f87c31u;
static const size_t TINY_RAW_SIZE = 78336;

static std::string ReadAll(const std::filesystem::path& p)
{
	std::ifstream f(p, std::ios::binary);
	return std::string((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
}

static unsigned PlainCrc(const std::string& s)
{
	unsigned c = 0xFFFFFFFFu;
	for (unsigned char b : s)
	{
		c ^= b;
		for (int k = 0; k < 8; k++) c = (c >> 1) ^ (0xEDB88320u & (0u - (c & 1)));
	}
	return ~c;
}

// A partitioned FAT16 disk with Rayman installed, one sector per cluster. The game's
// directory takes two clusters, so the second one is only found through the FAT.
static std::string RaymanDiskImage(const std::string& autoexec)
{
	const unsigned start = 63, per_fat = 17, root = start + 1 + per_fat, data = root + 32, clusters = 4200;
	std::string d((size_t)(data + clusters) * 512, 0);
	auto put = [&](size_t at, unsigned v, int n) { for (int i = 0; i < n; i++) d[at + i] = (char)(v >> (i * 8)); };
	auto at = [&](unsigned c) { return (size_t)(data + c - 2) * 512; };
	auto entry = [&](size_t pos, const char* name, int attr, unsigned c, size_t size) {
		memcpy(&d[pos], name, 11);
		d[pos + 11] = (char)attr;
		put(pos + 26, c, 2);
		put(pos + 28, (unsigned)size, 4);
		put((size_t)(start + 1) * 512 + c * 2, 0xFFFF, 2);
	};
	auto file = [&](size_t pos, const char* name, unsigned c, const std::string& text) { entry(pos, name, 32, c, text.size()); d.replace(at(c), text.size(), text); };
	put(454, start, 4);
	put(510, 0xAA55, 2);
	const size_t b = (size_t)start * 512;
	put(b + 11, 512, 2); put(b + 13, 1, 1); put(b + 14, 1, 2); put(b + 16, 1, 1); put(b + 17, 512, 2);
	put(b + 19, 1 + per_fat + 32 + clusters, 2); put(b + 22, per_fat, 2);
	const size_t r = (size_t)root * 512;
	file(r, "AUTOEXECBAT", 2, autoexec);
	file(r + 32, "RAYMAN  BAT", 3, "rayman.exe save=C:\\RAYMAN\r\n");
	entry(r + 64, "RAYMAN     ", 16, 4, 0);
	for (int i = 0; i < 16; i++) memcpy(&d[at(4) + i * 32], "\xE5" "PAGADO  XXX", 11);
	put((size_t)(start + 1) * 512 + 4 * 2, 5, 2);
	file(at(5), "RAYMAN  EXE", 6, "MZ");
	file(at(5) + 32, "RAYMAN  CFG", 7, "cfg");
	file(at(5) + 64, "RUNGAME BAT", 8, "@echo off\r\nRAYMAN.EXE");
	return d;
}

static size_t CountOf(const std::string& s, const char* what)
{
	size_t n = 0;
	for (size_t at = s.find(what); at != std::string::npos; at = s.find(what, at + 1)) n++;
	return n;
}

TEST_CASE(DosRaymanStartsFromItsCd)
{
	namespace fs = std::filesystem;
	std::error_code ec;
	const fs::path root = fs::temp_directory_path() / "karamelo_test_rayman";
	fs::remove_all(root, ec);
	fs::create_directories(root / "jogo", ec);
	const std::string cache = (root / "cache").string();
	const char* const from_cd = "rayman.exe save=c:\\rayman\r\n";
	const std::string original = RaymanDiskImage("SET X=1\r\ncd RAYMAN\r\nRUNGAME.BAT\r\n");
	const fs::path disk = root / "jogo" / "Rayman.vhd";
	std::ofstream(disk, std::ios::binary) << original;
	std::ofstream(root / "jogo" / "Rayman.iso", std::ios::binary) << "cd";

	// Loose files: the copy is changed, the player's disk is not.
	std::string out;
	ASSERT_TRUE(DosPrepareContent(disk.string(), cache, out) == DosContent::Prepared);
	std::string made = ReadAll(fs::path(out).parent_path() / "Rayman.vhd");
	ASSERT_EQ(made.size(), original.size());
	ASSERT_EQ(CountOf(made, from_cd), (size_t)3);
	ASSERT_TRUE(ReadAll(disk) == original);
	ASSERT_TRUE(ReadAll(out).find((fs::path(out).parent_path() / "Rayman.vhd").string() + "\n") != std::string::npos);

	// In an archive, with an AUTOEXEC.BAT that is not about this game: that one stays.
	std::ofstream(disk, std::ios::binary | std::ios::trunc) << RaymanDiskImage("echo menu\r\n");
	const std::string zip = (root / "Rayman.7z").string(); // a .zip inside: 7z reads what it finds
	ASSERT_TRUE(DosWriteZip((root / "jogo").string(), zip));
	ASSERT_TRUE(DosPrepareContent(zip, cache, out) == DosContent::Prepared);
	const fs::path inside = fs::path(out).parent_path() / "x" / "Rayman.vhd";
	made = ReadAll(inside);
	ASSERT_EQ(CountOf(made, from_cd), (size_t)2);
	ASSERT_EQ(CountOf(made, "echo menu"), (size_t)1);

	// A copy left by an older version is fixed when it is opened again.
	std::ofstream(inside, std::ios::binary | std::ios::trunc) << original;
	ASSERT_TRUE(DosPrepareContent(zip, cache, out) == DosContent::Prepared);
	ASSERT_EQ(CountOf(ReadAll(inside), from_cd), (size_t)3);
	fs::remove_all(root, ec);
}

TEST_CASE(DosContentIsMadeReadableForDosbox)
{
	namespace fs = std::filesystem;
	std::error_code ec;
	const fs::path root = fs::temp_directory_path() / "karamelo_test_dos";
	fs::remove_all(root, ec);
	fs::create_directories(root / "jogo" / "media" / "vazia", ec);
	{
		std::ofstream(root / "jogo" / "media" / "cd.xxx", std::ios::binary).write((const char*)TINY_CHD, sizeof(TINY_CHD));
		std::ofstream(root / "jogo" / "GAME.EXE", std::ios::binary) << "MZ programa";
		std::ofstream(root / "solto.chd", std::ios::binary).write((const char*)TINY_CHD, sizeof(TINY_CHD));
		std::ofstream(root / "ruim.7z", std::ios::binary) << "isto nao e um 7z";
	}
	const std::string cache = (root / "cache").string();
	std::string out;
	int work = 0;
	auto on_work = [&] { work++; };

	// A loose disc: byte for byte what chdman writes, and only once.
	const std::string loose = (root / "solto.chd").string();
	ASSERT_TRUE(ChdIsCompressed(loose));
	ASSERT_TRUE(DosPrepareContent(loose, cache, out, on_work) == DosContent::Prepared);
	const std::string raw = ReadAll(out);
	ASSERT_EQ(raw.size(), TINY_RAW_SIZE);
	ASSERT_EQ(PlainCrc(raw), TINY_RAW_CRC);
	ASSERT_STR_EQ(fs::path(out).filename().string(), "solto.chd");
	const std::string ready = out;
	ASSERT_TRUE(DosPrepareContent(loose, cache, out, on_work) == DosContent::Prepared);
	ASSERT_EQ(work, 1);
	ASSERT_TRUE(DosPrepareContent(ready, cache, out, on_work) == DosContent::AsIs);
	ASSERT_STR_EQ(out, ready);

	// A .zip with a disc inside comes out with every file, the disc uncompressed.
	const std::string packed = (root / "Jogo Bom.zip").string();
	{
		// Zipped under another name, or DosWriteZip would uncompress it here already.
		ASSERT_TRUE(DosWriteZip((root / "jogo").string(), packed));
		std::string z = ReadAll(packed);
		for (size_t at = z.find("cd.xxx"); at != std::string::npos; at = z.find("cd.xxx", at + 1)) z.replace(at, 6, "cd.chd");
		std::ofstream(packed, std::ios::binary | std::ios::trunc) << z;
	}
	ASSERT_TRUE(DosPrepareContent(packed, cache, out, on_work) == DosContent::Prepared);
	ASSERT_EQ(work, 2);
	ASSERT_STR_EQ(fs::path(out).filename().string(), "Jogo Bom.zip");
	ASSERT_FALSE(fs::exists(fs::path(out).parent_path() / "x"));
	const std::string seen = (root / "visto").string();
	ASSERT_TRUE(ArchiveExtractAll(out, seen));
	ASSERT_EQ(PlainCrc(ReadAll(fs::path(seen) / "media" / "cd.chd")), TINY_RAW_CRC);
	ASSERT_STR_EQ(ReadAll(fs::path(seen) / "GAME.EXE"), "MZ programa");
	ASSERT_TRUE(fs::is_directory(fs::path(seen) / "media" / "vazia"));

	// A hard disk and its CD, in an archive or loose in a folder: the disk is C: (the
	// overlay), the CD of the same name comes first, the other disk stays in the list.
	const fs::path set = root / "par";
	fs::create_directories(set, ec);
	for (const char* n : { "a v1.vhd", "b v2.vhd" }) std::ofstream(set / n, std::ios::binary) << "disco";
	for (const char* n : { "a outro.xxx", "b v2.xxx" }) std::ofstream(set / n, std::ios::binary).write((const char*)TINY_CHD, sizeof(TINY_CHD));
	const std::string pair = (root / "Par.zip").string();
	ASSERT_TRUE(DosWriteZip(set.string(), pair));
	{
		std::string z = ReadAll(pair);
		for (size_t at = z.find(".xxx"); at != std::string::npos; at = z.find(".xxx", at + 1)) z.replace(at, 4, ".chd");
		std::ofstream(pair, std::ios::binary | std::ios::trunc) << z;
	}
	const std::string sep(1, (char)fs::path::preferred_separator);
	ASSERT_TRUE(DosPrepareContent(pair, cache, out, on_work) == DosContent::Prepared);
	ASSERT_STR_EQ(fs::path(out).filename().string(), "Par.m3u8");
	ASSERT_STR_EQ(ReadAll(out), "#EXT-DOSBOX-PURE-OVERLAY\nx" + sep + "b v2.vhd\nx" + sep + "b v2.chd\nx" + sep + "a outro.chd\nx" + sep + "a v1.vhd\n");
	ASSERT_EQ(PlainCrc(ReadAll(fs::path(out).parent_path() / "x" / "b v2.chd")), TINY_RAW_CRC);
	work = 0;
	ASSERT_TRUE(DosPrepareContent(pair, cache, out, on_work) == DosContent::Prepared);
	ASSERT_EQ(work, 0);

	fs::remove(set / "a v1.vhd", ec);
	fs::remove(set / "a outro.xxx", ec);
	const std::string disk = (set / "b v2.vhd").string();
	ASSERT_TRUE(DosPrepareContent(disk, cache, out, on_work) == DosContent::AsIs); // no CD there
	fs::rename(set / "b v2.xxx", set / "cd.chd", ec);
	ASSERT_TRUE(DosPrepareContent(disk, cache, out, on_work) == DosContent::Prepared);
	ASSERT_STR_EQ(fs::path(out).filename().string(), "b v2.m3u8");
	ASSERT_TRUE(ReadAll(out).find(fs::absolute(disk).string() + "\n") != std::string::npos);
	ASSERT_EQ(PlainCrc(ReadAll(fs::path(out).parent_path() / "cd.chd")), TINY_RAW_CRC);

	// Without a disc a .zip is DOSBox's own business; a broken .7z leaves nothing behind.
	fs::remove(root / "jogo" / "media" / "cd.xxx", ec);
	const std::string plain = (root / "Simples.zip").string();
	ASSERT_TRUE(DosWriteZip((root / "jogo").string(), plain));
	ASSERT_TRUE(DosPrepareContent(plain, cache, out, on_work) == DosContent::AsIs);
	const std::string bad = (root / "ruim.7z").string();
	ASSERT_TRUE(DosPrepareContent(bad, cache, out, on_work) == DosContent::Failed);
	ASSERT_STR_EQ(out, bad);

	// Stopping half way is not a copy.
	fs::remove_all(cache, ec);
	ASSERT_TRUE(DosPrepareContent(loose, cache, out, on_work, [] { return true; }) == DosContent::Failed);
	ASSERT_FALSE(fs::exists(ready));
	fs::remove_all(root, ec);
}
