#ifndef DOS_CONTENT_H_INCLUDED
#define DOS_CONTENT_H_INCLUDED

#include <functional>
#include <string>

// DOSBox Pure reads .zip but not .7z/.rar, and .chd only when it is not compressed: a
// compressed one shows up in its menu and mounts nothing ("No executable file found").
// It also puts a game's hard disk and its CD on the same letter, one or the other. These
// turn all of it into something it opens, kept in cache/dos so it is done once.

enum class DosContent
{
	AsIs,       // DOSBox opens it by itself; out_path is path
	Prepared,   // out_path is the copy to open
	Failed      // could not be prepared (broken file, no disk space); out_path is path
};

// on_work is called once, right before anything slow; cancelled is polled during it.
DosContent DosPrepareContent(const std::string& path, const std::string& cache_root, std::string& out_path,
                             const std::function<void()>& on_work = {},
                             const std::function<bool()>& cancelled = {});

// True for a .chd whose data is compressed, whatever the version.
bool ChdIsCompressed(const std::string& path);

// Same disc, tracks and all, as an uncompressed version 5 .chd.
bool ChdWriteUncompressed(const std::string& from, const std::string& to,
                          const std::function<bool()>& cancelled = {});

// Every file and folder under dir, stored; compressed .chd files go in uncompressed.
bool DosWriteZip(const std::string& dir, const std::string& zip_path,
                 const std::function<bool()>& cancelled = {});

#endif
