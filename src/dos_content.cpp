#include "dos_content.h"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <system_error>
#include <vector>

#include "archive_helper.h"
#include "libchdr/chd.h"

namespace fs = std::filesystem;

typedef std::function<bool(const void*, size_t)> Sink;

static bool Cancelled(const std::function<bool()>& cancelled) { return cancelled && cancelled(); }

static std::string LowerExt(const fs::path& p)
{
	std::string e = p.extension().string();
	std::transform(e.begin(), e.end(), e.begin(), [](unsigned char c) { return (char)tolower(c); });
	return e;
}

static void PutBE(std::vector<uint8_t>& v, uint64_t n, int bytes)
{
	for (int i = bytes - 1; i >= 0; i--) v.push_back((uint8_t)(n >> (i * 8)));
}

static void PutLE(std::vector<uint8_t>& v, uint64_t n, int bytes)
{
	for (int i = 0; i < bytes; i++) v.push_back((uint8_t)(n >> (i * 8)));
}

// ---------------------------------------------------------------------------
// CHD
// ---------------------------------------------------------------------------

struct ChdCloser { chd_file* f = nullptr; ~ChdCloser() { if (f) chd_close(f); } };

bool ChdIsCompressed(const std::string& path)
{
	ChdCloser c;
	if (chd_open(path.c_str(), CHD_OPEN_READ, nullptr, &c.f) != CHDERR_NONE) return false;
	const chd_header* h = chd_get_header(c.f);
	return h->version < 5 || h->compression[0] != CHD_CODEC_NONE;
}

// Layout: header, one 4-byte entry per hunk (its position, in hunks), metadata, padding,
// then every hunk in order. The same file "chdman copy -c none" writes.
static bool ChdStreamUncompressed(const std::string& from, const Sink& out, const std::function<bool()>& cancelled)
{
	ChdCloser c;
	if (chd_open(from.c_str(), CHD_OPEN_READ, nullptr, &c.f) != CHDERR_NONE) return false;
	const chd_header* h = chd_get_header(c.f);
	const uint32_t hunk = h->hunkbytes, count = h->totalhunks;
	// Limits before anything is allocated from a file nobody vouches for.
	if (hunk < 512 || hunk > 16u * 1024u * 1024u || !count || h->logicalbytes > (uint64_t)hunk * count ||
	    (uint64_t)hunk * count > 64ull << 30) return false;

	struct Meta { uint32_t tag; uint8_t flags; std::vector<uint8_t> data; };
	std::vector<Meta> metas;
	for (uint32_t i = 0; i < 1024; i++)
	{
		std::vector<uint8_t> buf(4096);
		uint32_t len = 0, tag = 0;
		uint8_t flags = 0;
		if (chd_get_metadata(c.f, CHDMETATAG_WILDCARD, i, buf.data(), (uint32_t)buf.size(), &len, &tag, &flags) != CHDERR_NONE) break;
		if (len > buf.size())
		{
			if (len > 1u << 20) return false;
			buf.resize(len);
			if (chd_get_metadata(c.f, CHDMETATAG_WILDCARD, i, buf.data(), len, &len, &tag, &flags) != CHDERR_NONE) return false;
		}
		buf.resize(len);
		metas.push_back({ tag, flags, std::move(buf) });
	}

	const uint64_t map_at = 124, meta_at = map_at + (uint64_t)count * 4;
	uint64_t meta_end = meta_at;
	for (const Meta& m : metas) meta_end += 16 + m.data.size();
	const uint64_t first = (meta_end + hunk - 1) / hunk;

	std::vector<uint8_t> head;
	head.reserve((size_t)(first * hunk));
	head.insert(head.end(), { 'M', 'C', 'o', 'm', 'p', 'r', 'H', 'D' });
	PutBE(head, 124, 4);
	PutBE(head, 5, 4);
	PutBE(head, 0, 16); // four codecs: none
	PutBE(head, h->logicalbytes, 8);
	PutBE(head, map_at, 8);
	PutBE(head, metas.empty() ? 0 : meta_at, 8);
	PutBE(head, hunk, 4);
	PutBE(head, h->unitbytes ? h->unitbytes : (hunk % 2448 == 0 ? 2448 : 512), 4);
	head.resize(124, 0); // SHA-1s: left empty, as chdman does here
	for (uint32_t i = 0; i < count; i++) PutBE(head, first + i, 4);
	for (size_t i = 0; i < metas.size(); i++)
	{
		const uint64_t next = head.size() + 16 + metas[i].data.size();
		PutBE(head, metas[i].tag, 4);
		PutBE(head, ((uint32_t)metas[i].flags << 24) | (uint32_t)metas[i].data.size(), 4);
		PutBE(head, i + 1 < metas.size() ? next : 0, 8);
		head.insert(head.end(), metas[i].data.begin(), metas[i].data.end());
	}
	head.resize((size_t)(first * hunk), 0);
	if (!out(head.data(), head.size())) return false;

	std::vector<uint8_t> data(hunk);
	for (uint32_t i = 0; i < count; i++)
	{
		if ((i & 31) == 0 && Cancelled(cancelled)) return false;
		if (chd_read(c.f, i, data.data()) != CHDERR_NONE || !out(data.data(), hunk)) return false;
	}
	return true;
}

// ---------------------------------------------------------------------------
// Output files: written under another name, so a half-made one is never opened
// ---------------------------------------------------------------------------

struct OutFile
{
	std::ofstream f;
	std::string final_path, tmp_path;
	uint64_t pos = 0;
	bool done = false;
	explicit OutFile(const std::string& path) : final_path(path), tmp_path(path + ".tmp")
	{
		f.open(fs::path(tmp_path), std::ios::binary | std::ios::trunc);
	}
	bool Write(const void* p, size_t n)
	{
		f.write((const char*)p, (std::streamsize)n);
		pos += n;
		return (bool)f;
	}
	bool Commit()
	{
		f.close();
		std::error_code ec;
		if (f.fail()) return false;
		fs::rename(fs::path(tmp_path), fs::path(final_path), ec);
		return done = !ec;
	}
	~OutFile()
	{
		if (done) return;
		if (f.is_open()) f.close();
		std::error_code ec;
		fs::remove(fs::path(tmp_path), ec);
	}
};

bool ChdWriteUncompressed(const std::string& from, const std::string& to, const std::function<bool()>& cancelled)
{
	OutFile o(to);
	if (!o.f) return false;
	return ChdStreamUncompressed(from, [&](const void* p, size_t n) { return o.Write(p, n); }, cancelled) && o.Commit();
}

// ---------------------------------------------------------------------------
// ZIP, stored: DOSBox reads discs at random, so compressing them would only cost
// ---------------------------------------------------------------------------

static uint32_t Crc32(uint32_t crc, const uint8_t* p, size_t n)
{
	static const std::vector<uint32_t> t = [] {
		std::vector<uint32_t> v(8 * 256);
		for (uint32_t i = 0; i < 256; i++)
		{
			uint32_t c = i;
			for (int k = 0; k < 8; k++) c = (c >> 1) ^ (0xEDB88320u & (0u - (c & 1)));
			v[i] = c;
		}
		for (size_t s = 1; s < 8; s++)
			for (size_t i = 0; i < 256; i++) v[s * 256 + i] = (v[(s - 1) * 256 + i] >> 8) ^ v[v[(s - 1) * 256 + i] & 255];
		return v;
	}();
	crc = ~crc;
	for (; n >= 8; n -= 8, p += 8)
	{
		const uint32_t a = crc ^ ((uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24);
		crc = t[7 * 256 + (a & 255)] ^ t[6 * 256 + ((a >> 8) & 255)] ^ t[5 * 256 + ((a >> 16) & 255)] ^ t[4 * 256 + (a >> 24)] ^
		      t[3 * 256 + p[4]] ^ t[2 * 256 + p[5]] ^ t[256 + p[6]] ^ t[p[7]];
	}
	for (; n; n--, p++) crc = (crc >> 8) ^ t[(crc ^ *p) & 255];
	return ~crc;
}

bool DosWriteZip(const std::string& dir, const std::string& zip_path, const std::function<bool()>& cancelled)
{
	std::error_code ec;
	std::vector<fs::path> paths;
	for (fs::recursive_directory_iterator it(fs::path(dir), ec), end; !ec && it != end; it.increment(ec))
	{
		std::error_code sec;
		if (!it->is_symlink(sec)) paths.push_back(it->path());
	}
	if (ec || paths.empty() || paths.size() > 65000) return false;
	std::sort(paths.begin(), paths.end());

	OutFile o(zip_path);
	if (!o.f) return false;
	std::vector<uint8_t> central;
	std::vector<char> buf(1 << 20);
	for (const fs::path& p : paths)
	{
		if (Cancelled(cancelled)) return false;
		const bool is_dir = fs::is_directory(p, ec);
		const std::string name = p.lexically_relative(fs::path(dir)).generic_string() + (is_dir ? "/" : "");
		if (name.size() > 1000 || o.pos > 0xFFFFFFFFull) return false;
		const uint64_t at = o.pos;
		const bool ascii = std::all_of(name.begin(), name.end(), [](char c) { return (unsigned char)c < 128; });

		uint32_t crc = 0;
		uint64_t size = 0;
		auto fields = [&] {
			std::vector<uint8_t> v;
			PutLE(v, 20, 2);
			PutLE(v, ascii ? 0 : 0x800, 2);  // names are UTF-8
			PutLE(v, 0, 2);                  // stored
			PutLE(v, 0, 2);
			PutLE(v, (1995 - 1980) << 9 | 1 << 5 | 1, 2);
			PutLE(v, crc, 4);
			PutLE(v, size, 4);
			PutLE(v, size, 4);
			PutLE(v, name.size(), 2);
			PutLE(v, 0, 2);
			return v;
		};
		auto local = [&] {
			std::vector<uint8_t> v;
			PutLE(v, 0x04034b50, 4);
			const std::vector<uint8_t> f = fields();
			v.insert(v.end(), f.begin(), f.end());
			v.insert(v.end(), name.begin(), name.end());
			return v;
		};
		std::vector<uint8_t> head = local();
		if (!o.Write(head.data(), head.size())) return false;

		if (!is_dir)
		{
			auto put = [&](const void* d, size_t n) {
				crc = Crc32(crc, (const uint8_t*)d, n);
				size += n;
				return size <= 0xFFFFFFFFull && o.Write(d, n);
			};
			if (LowerExt(p) == ".chd" && ChdIsCompressed(p.string()))
			{
				if (!ChdStreamUncompressed(p.string(), put, cancelled)) return false;
			}
			else
			{
				std::ifstream in(p, std::ios::binary);
				if (!in) return false;
				while (in)
				{
					if (Cancelled(cancelled)) return false;
					in.read(buf.data(), (std::streamsize)buf.size());
					if (in.gcount() > 0 && !put(buf.data(), (size_t)in.gcount())) return false;
				}
				if (in.bad()) return false;
			}
			// Size and CRC are only known now.
			head = local();
			o.f.seekp((std::streamoff)at);
			o.f.write((const char*)head.data(), (std::streamsize)head.size());
			o.f.seekp(0, std::ios::end);
			if (!o.f) return false;
		}

		PutLE(central, 0x02014b50, 4);
		PutLE(central, 20, 2);
		const std::vector<uint8_t> f = fields();
		central.insert(central.end(), f.begin(), f.end());
		PutLE(central, 0, 2);                  // comment
		PutLE(central, 0, 2);                  // disk
		PutLE(central, 0, 2);
		PutLE(central, is_dir ? 0x10 : 0, 4);
		PutLE(central, at, 4);
		central.insert(central.end(), name.begin(), name.end());
	}
	const uint64_t cd_at = o.pos;
	if (cd_at + central.size() > 0xFFFFFFFFull) return false;
	std::vector<uint8_t> tail;
	PutLE(tail, 0x06054b50, 4);
	PutLE(tail, 0, 4);
	PutLE(tail, paths.size(), 2);
	PutLE(tail, paths.size(), 2);
	PutLE(tail, central.size(), 4);
	PutLE(tail, cd_at, 4);
	PutLE(tail, 0, 2);
	return o.Write(central.data(), central.size()) && o.Write(tail.data(), tail.size()) && o.Commit();
}

// Looks for a .chd in the names of a .zip's directory, without extracting. A file it
// cannot make sense of is left for DOSBox to judge.
static bool ZipHasChd(const std::string& path)
{
	std::ifstream f(fs::path(path), std::ios::binary | std::ios::ate);
	if (!f) return false;
	const std::streamoff size = f.tellg();
	if (size < 22) return false;
	auto le = [](const uint8_t* b, int n) { uint32_t v = 0; for (int i = n - 1; i >= 0; i--) v = v << 8 | b[i]; return v; };
	std::vector<uint8_t> t((size_t)std::min<std::streamoff>(size, 65557));
	f.seekg(size - (std::streamoff)t.size());
	if (!f.read((char*)t.data(), (std::streamsize)t.size())) return false;
	size_t e = t.size() - 22;
	while (e && le(&t[e], 4) != 0x06054b50) e--;
	if (le(&t[e], 4) != 0x06054b50) return false;
	const uint32_t cd_size = le(&t[e + 12], 4), cd_at = le(&t[e + 16], 4);
	if ((std::streamoff)cd_at + cd_size > size || cd_size > 32u << 20) return false;
	std::vector<uint8_t> cd(cd_size);
	f.seekg(cd_at);
	if (!cd_size || !f.read((char*)cd.data(), cd_size)) return false;
	for (size_t i = 0; i + 46 <= cd.size() && le(&cd[i], 4) == 0x02014b50;)
	{
		const size_t n = le(&cd[i + 28], 2);
		if (i + 46 + n > cd.size()) break;
		if (LowerExt(fs::path(std::string((const char*)&cd[i + 46], n))) == ".chd") return true;
		i += 46 + n + le(&cd[i + 30], 2) + le(&cd[i + 32], 2);
	}
	return false;
}

static bool IsCd(const std::string& ext) { return ext == ".chd" || ext == ".cue" || ext == ".iso"; }

static bool IsHardDisk(const fs::path& p)
{
	const std::string ext = LowerExt(p);
	std::error_code ec;
	return ext == ".vhd" || (ext == ".img" && fs::file_size(p, ec) >= 8u << 20 && !ec); // smaller: a floppy
}

static std::string LowerStem(const fs::path& p)
{
	std::string s = p.stem().string();
	std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return (char)tolower(c); });
	return s;
}

// DOSBox gives every image the letter D:, so of a game installed on a hard disk that also
// needs its CD only one was in at a time. In a playlist the "overlay" one becomes C: and
// the CD is D:, as on the PC (or the MiSTer) the disk was made for.
static bool WriteDiskAndCdList(const fs::path& list, std::vector<fs::path> disks, std::vector<fs::path> cds, bool relative)
{
	std::sort(disks.begin(), disks.end());
	std::sort(cds.begin(), cds.end());
	// Two versions of a game in one archive: the disk whose CD is there, by name.
	size_t disk = 0, cd = 0;
	for (size_t d = disks.size(); d-- > 0;)
		for (size_t c = cds.size(); c-- > 0;)
			if (LowerStem(disks[d]) == LowerStem(cds[c])) { disk = d; cd = c; }
	std::rotate(disks.begin(), disks.begin() + disk, disks.begin() + disk + 1);
	std::rotate(cds.begin(), cds.begin() + cd, cds.begin() + cd + 1);
	std::ofstream f(list, std::ios::binary | std::ios::trunc);
	auto line = [&](const fs::path& p) { return (relative ? p.lexically_relative(list.parent_path()) : p).string() + "\n"; };
	f << "#EXT-DOSBOX-PURE-OVERLAY\n" << line(disks[0]);
	for (const fs::path& p : cds) f << line(p);
	for (size_t i = 1; i < disks.size(); i++) f << line(disks[i]); // in the menu's list of discs
	f.close();
	return !f.fail();
}

// ---------------------------------------------------------------------------
// Rayman installed on a hard disk
// ---------------------------------------------------------------------------

// The installer stores a sum of the PC's BIOS in RAYMAN.CFG. Started from C: on any other
// machine the game shows "Limited version / Install Rayman with CDROM" over every level.
// Started from its CD, the way its own minimal install does, it does not look: so the
// batch files of the disk start that one, with the saves where they were, on C:.
static const char RAYMAN_BAT[] =
	"@echo off\r\nif not exist d:\\rayman\\rayman.exe goto c\r\n"
	"d:\r\ncd \\rayman\r\nrayman.exe save=c:\\rayman\r\nc:\r\ngoto end\r\n"
	":c\r\nc:\r\ncd \\rayman\r\nrayman.exe\r\n:end\r\n";

// The first partition of a disk image, when it is FAT16. Reads what it needs, in place.
struct Fat16
{
	struct Entry { uint64_t at = 0; uint32_t cluster = 0, size = 0; bool dir = false; };
	std::fstream f;
	uint64_t fat = 0, root = 0, data = 0;
	uint32_t root_bytes = 0, cluster_bytes = 0, clusters = 0;

	static uint32_t Le(const uint8_t* b, int n) { uint32_t v = 0; while (n--) v = v << 8 | b[n]; return v; }
	bool Read(uint64_t at, void* p, size_t n) { f.clear(); f.seekg((std::streamoff)at); return (bool)f.read((char*)p, (std::streamsize)n); }
	bool Write(uint64_t at, const void* p, size_t n) { f.clear(); f.seekp((std::streamoff)at); return (bool)f.write((const char*)p, (std::streamsize)n); }
	bool Valid(uint32_t c) const { return c >= 2 && c < clusters + 2; }
	uint64_t At(uint32_t c) const { return data + (uint64_t)(c - 2) * cluster_bytes; }

	bool Open(const fs::path& path, bool write)
	{
		f.open(path, std::ios::binary | std::ios::in | (write ? std::ios::out : std::ios::openmode{}));
		uint8_t b[512];
		if (!f || !Read(0, b, 512) || b[510] != 0x55 || b[511] != 0xAA) return false;
		const uint64_t start = (uint64_t)Le(b + 454, 4) * 512;
		if (!start || !Read(start, b, 512) || Le(b + 11, 2) != 512) return false;
		const uint32_t spc = b[13], reserved = Le(b + 14, 2), fats = b[16], entries = Le(b + 17, 2), per_fat = Le(b + 22, 2);
		const uint32_t total = Le(b + 19, 2) ? Le(b + 19, 2) : Le(b + 32, 4);
		const uint64_t before = reserved + (uint64_t)fats * per_fat + (entries * 32 + 511) / 512;
		if (!spc || spc > 64 || !reserved || !fats || fats > 2 || !entries || !per_fat || total <= before) return false;
		root_bytes = entries * 32;
		cluster_bytes = spc * 512;
		clusters = (uint32_t)((total - before) / spc);
		fat = start + (uint64_t)reserved * 512;
		root = fat + (uint64_t)fats * per_fat * 512;
		data = start + before * 512;
		return clusters >= 4085 && clusters < 65525 && (clusters + 2) * 2 <= per_fat * 512;
	}

	// name is as on the disk: eight letters and three, padded. dir 0 is the root.
	bool Find(uint32_t dir, const char* name, Entry& out)
	{
		std::vector<uint8_t> d(dir ? cluster_bytes : root_bytes);
		for (int links = 0; links < 256; links++)
		{
			const uint64_t at = dir ? At(dir) : root;
			if ((dir && !Valid(dir)) || !Read(at, d.data(), d.size())) return false;
			for (size_t i = 0; i + 32 <= d.size(); i += 32)
			{
				if (!d[i]) return false;
				if (d[i] == 0xE5 || (d[i + 11] & 8) || memcmp(&d[i], name, 11)) continue;
				out = { at + i, Le(&d[i + 26], 2), Le(&d[i + 28], 4), (d[i + 11] & 16) != 0 };
				return Valid(out.cluster);
			}
			uint8_t next[2];
			if (!dir || !Read(fat + dir * 2ull, next, 2)) return false;
			dir = Le(next, 2);
		}
		return false;
	}

	// What the file holds becomes text, that has to fit its first cluster.
	bool Replace(const Entry& e, const char* text, uint32_t n)
	{
		const uint8_t size[4] = { (uint8_t)n, (uint8_t)(n >> 8), 0, 0 };
		return n <= cluster_bytes && Write(At(e.cluster), text, n) && Write(e.at + 28, size, 4);
	}
};

// True for a disk with Rayman installed; with fix, one that starts the CD's from now on.
// Doing it again changes nothing.
static bool RaymanDisk(const fs::path& disk, bool fix)
{
	Fat16 d;
	Fat16::Entry dir, e;
	if (!d.Open(disk, fix) || !d.Find(0, "RAYMAN     ", dir) || !dir.dir ||
	    !d.Find(dir.cluster, "RAYMAN  EXE", e) || !d.Find(dir.cluster, "RAYMAN  CFG", e)) return false;
	if (!fix) return true;

	const uint32_t n = sizeof(RAYMAN_BAT) - 1;
	bool ok = true;
	if (d.Find(dir.cluster, "RUNGAME BAT", e)) ok = d.Replace(e, RAYMAN_BAT, n) && ok;
	if (d.Find(0, "RAYMAN  BAT", e)) ok = d.Replace(e, RAYMAN_BAT, n) && ok;
	// What DOSBox offers first. Only when it is there to start this game.
	if (d.Find(0, "AUTOEXECBAT", e))
	{
		std::string text(std::min(e.size, d.cluster_bytes), 0);
		ok = d.Read(d.At(e.cluster), text.data(), text.size()) && ok;
		std::transform(text.begin(), text.end(), text.begin(), [](unsigned char c) { return (char)tolower(c); });
		if (text.find("rayman") != std::string::npos) ok = d.Replace(e, RAYMAN_BAT, n) && ok;
	}
	d.f.close();
	return ok && !d.f.fail();
}

DosContent DosPrepareContent(const std::string& path, const std::string& cache_root, std::string& out_path,
                             const std::function<void()>& on_work, const std::function<bool()>& cancelled)
{
	out_path = path;
	std::error_code ec;
	const fs::path src(path), full = fs::absolute(src, ec);
	const std::string ext = LowerExt(src);

	// A loose hard disk with its CD next to it, alone in the folder: they belong together.
	std::vector<fs::path> cds;
	if (ext == ".vhd")
	{
		int disks = 0;
		for (fs::directory_iterator it(full.parent_path(), ec), end; !ec && it != end; it.increment(ec))
		{
			if (IsHardDisk(it->path())) disks++;
			else if (IsCd(LowerExt(it->path()))) cds.push_back(it->path());
		}
		if (ec || disks != 1) cds.clear();
	}
	const bool loose_cd = ext == ".chd" && ChdIsCompressed(path);
	const bool archive = ArchiveIsCompressed(path) && (ext != ".zip" || ZipHasChd(path));
	if (cds.empty() && !loose_cd && !archive) return DosContent::AsIs;

	// One folder per source file: two games may share a name, and the copy has to keep it,
	// since DOSBox names the save after it. The note tells a file replaced by another; its
	// last line is the file to open.
	uint64_t id = 1469598103934665603ull;
	for (unsigned char c : full.generic_string()) id = (id ^ c) * 1099511628211ull;
	char hex[17];
	snprintf(hex, sizeof(hex), "%016llx", (unsigned long long)id);
	const fs::path dir = fs::absolute(fs::path(cache_root) / "dos" / hex, ec), note = dir / "origem.txt", work = dir / "x";
	const std::string stem = src.stem().string();
	std::string mark = "2\n";
	std::vector<fs::path> sources = cds;
	std::sort(sources.begin(), sources.end());
	sources.insert(sources.begin(), full);
	for (const fs::path& p : sources)
	{
		const uint64_t size = (uint64_t)fs::file_size(p, ec);
		if (ec) return DosContent::Failed;
		const auto stamp = fs::last_write_time(p, ec).time_since_epoch().count();
		mark += std::to_string(size) + " " + std::to_string((long long)stamp) + " " + p.generic_string() + "\n";
	}
	for (const char* e : { ".m3u8", ".zip", ".chd" })
	{
		std::ifstream f(note, std::ios::binary);
		const std::string had((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
		if (had != mark + e || !fs::exists(dir / (stem + e), ec)) continue;
		out_path = (dir / (stem + e)).string();
		// Copies made before Rayman was taken care of. Only disks in x are ours to change.
		std::ifstream list(dir / (stem + e), std::ios::binary);
		std::string disk;
		if (std::string(e) == ".m3u8" && std::getline(list, disk) && std::getline(list, disk) && disk.rfind("x", 0) == 0 && fs::path(disk).is_relative())
			RaymanDisk(dir / disk, true);
		return DosContent::Prepared;
	}

	if (on_work) on_work();
	fs::remove_all(dir, ec);
	fs::create_directories(dir, ec);
	bool ok = false;
	std::string made;
	if (loose_cd)
	{
		made = ".chd";
		ok = ChdWriteUncompressed(path, (dir / (stem + made)).string(), cancelled);
	}
	else if (!cds.empty())
	{
		made = ".m3u8";
		ok = true;
		for (size_t i = 0; ok && i < cds.size(); i++)
		{
			if (LowerExt(cds[i]) != ".chd" || !ChdIsCompressed(cds[i].string())) continue;
			const fs::path to = dir / cds[i].filename();
			ok = ChdWriteUncompressed(cds[i].string(), to.string(), cancelled);
			cds[i] = to;
		}
		fs::path disk = full;
		if (ok && RaymanDisk(full, false)) // the player's own file stays as it is
		{
			disk = dir / full.filename();
			ok = fs::copy_file(full, disk, ec) && RaymanDisk(disk, true);
		}
		ok = ok && WriteDiskAndCdList(dir / (stem + made), { disk }, cds, false);
	}
	else if (ArchiveExtractAll(path, work.string()))
	{
		std::vector<fs::path> disks;
		bool programs = false;
		for (fs::recursive_directory_iterator it(work, ec), end; !ec && it != end; it.increment(ec))
		{
			std::error_code sec;
			if (!it->is_regular_file(sec) || it->is_symlink(sec)) continue;
			const std::string e = LowerExt(it->path());
			if (IsHardDisk(it->path())) disks.push_back(it->path());
			else if (IsCd(e)) cds.push_back(it->path());
			else if (e == ".exe" || e == ".com" || e == ".bat") programs = true;
		}
		if (!ec && !disks.empty() && !cds.empty() && !programs)
		{
			made = ".m3u8";
			ok = true;
			for (size_t i = 0; ok && i < cds.size(); i++)
			{
				if (LowerExt(cds[i]) != ".chd" || !ChdIsCompressed(cds[i].string())) continue;
				const std::string from = cds[i].string() + ".orig";
				fs::rename(cds[i], from, ec);
				ok = !ec && ChdWriteUncompressed(from, cds[i].string(), cancelled);
				fs::remove(from, ec);
			}
			for (const fs::path& d : disks) RaymanDisk(d, true);
			ok = ok && WriteDiskAndCdList(dir / (stem + made), disks, cds, true);
		}
		else if (!ec)
		{
			made = ".zip";
			ok = DosWriteZip(work.string(), (dir / (stem + made)).string(), cancelled);
			fs::remove_all(work, ec);
		}
	}
	if (ok)
	{
		std::ofstream f(note, std::ios::binary | std::ios::trunc);
		f << mark << made;
		f.close();
		ok = !f.fail();
	}
	if (!ok)
	{
		fs::remove_all(dir, ec);
		return DosContent::Failed;
	}
	out_path = (dir / (stem + made)).string();
	return DosContent::Prepared;
}
