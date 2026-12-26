#ifndef ARCHIVE_HELPER_H_INCLUDED
#define ARCHIVE_HELPER_H_INCLUDED

#include <string>
#include <vector>

bool ArchiveIsCompressed(const std::string& filepath);
std::string ArchiveResolveCoreForPath(const std::string& file_path, const std::string& dir_hint);
bool ArchiveExtractRom(const std::string& archive_path, std::string& out_extracted_rom_path, std::string& out_core_dll);

// Extracts every file in the archive into dest_dir (creating it if needed),
// keeping the whole tree rather than picking out one ROM. Shared by
// ArchiveExtractRom and the ports installer, which needs the executable,
// its DLLs and its assets, not just a single known extension.
bool ArchiveExtractAll(const std::string& archive_path, const std::string& dest_dir);

// "X.cue" -> "X"; also "X.cue.cue", as some download sites name them. A cue's
// data track is usually this plus .bin/.img/.iso.
std::string CueBaseStem(const std::string& cue_filename);

// A loose .cue about to be loaded. When a track it names is missing but the
// image can be found (named like the cue, or the folder's only unclaimed one)
// a corrected copy is written to cache_dir and out_load_path points at it.
// Returns false when the disc cannot be loaded; out_missing then names the
// first file the cue asks for that does not exist.
// The BREW module id of a Zeebo game: from a .zip's own entries (mif/<id>.mif
// or mod/<id>/), read from its central directory without extracting, or from
// the mod/<id>/ folder a loose .mod sits in. 0 when it cannot tell (a .7z, a
// broken zip).
// roms/<System>/<link>/game, where <link> is a symlink or junction to a collection on
// another disk: returns <System>. Empty for everything else, real subfolders included.
// The link's own name says nothing about the system and is often the same in all of them.
std::string LinkedFolderSystem(const std::string& rom_path);

// Saves made while the link's name was used as the system name (saves/<link>/, shared by
// every system). Copies what belongs to this game, and to its core's own folders, into
// saves/<System>/. Never deletes: a file it replaces is kept as "<name>.anterior".
// Returns how many files it copied.
int CopyLinkedFolderSaves(const std::string& saves_root, const std::string& link_name,
                          const std::string& system, const std::string& game_stem);

// Cores name the files they write after the file they open, and inside an archive that can
// be the same in many ("game.cue"; "karamelo_fixed.cue" for every repaired one). Gives an
// extracted disc or .nds the archive's name and returns the path to open; the path it was
// given when there is nothing to rename or it could not be done.
std::string NameExtractedAfterArchive(const std::string& archive_path, const std::string& extracted_path);

// Folder, under saves/, for the files the core writes by itself for a game that came out
// of an archive: the system's, or one of the game's own if core_path kept another name.
std::string ArchiveCoreSaveDir(const std::string& system, const std::string& archive_path,
                               const std::string& core_path);

// Saves of extracted games used to go to saves/<extraction folder>/, "_1" and so on when
// the first one was locked. Copies them to saves/<System>/<archive name>.*, with the rules
// of CopyLinkedFolderSaves. extracted_path is the name inside the archive, core_path the
// one the core opens. Returns how many files it copied.
int CopyArchiveSaves(const std::string& saves_root, const std::string& system,
                     const std::string& archive_path, const std::string& extracted_path,
                     const std::string& core_path);

// Cores that ask for the save folder while starting were given saves/ itself. Copies what
// they left there for this game to core_dir (relative to saves_root), same rules.
int CopyLooseSaves(const std::string& saves_root, const std::string& system, const std::string& core_dir,
                   const std::string& old_stem, const std::string& core_stem);

unsigned ZeeboModuleIdForPath(const std::string& path);

bool CueResolveForLoad(const std::string& cue_path, const std::string& cache_dir,
                       std::string& out_load_path, std::string& out_missing);

#endif
