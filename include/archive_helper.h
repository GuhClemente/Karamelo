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
unsigned ZeeboModuleIdForPath(const std::string& path);

bool CueResolveForLoad(const std::string& cue_path, const std::string& cache_dir,
                       std::string& out_load_path, std::string& out_missing);

#endif
