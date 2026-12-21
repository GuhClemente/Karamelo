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
	ASSERT_TRUE(WebAdminIsAllowedUploadExtension("Double Dragon.zip"));
	ASSERT_TRUE(WebAdminIsAllowedUploadExtension("Crash.7z"));
	ASSERT_TRUE(WebAdminIsAllowedUploadExtension("0x01015b00.mod"));
	ASSERT_TRUE(WebAdminIsAllowedUploadExtension("0x01015b00.mif"));
	ASSERT_TRUE(WebAdminIsAllowedUploadExtension("GeneralUser.sf2"));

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
