#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winhttp.h>
#include <shellapi.h>
#include <bcrypt.h>
#pragma comment(lib, "winhttp.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "bcrypt.lib")
#else
#include "compat_win32.h"
#include <spawn.h>
#include <sys/stat.h>
#ifdef __APPLE__
#include <sys/xattr.h>
#endif
#include <sys/wait.h>
#include <unistd.h>
extern char** environ;
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <vector>
#include <sstream>
#include <filesystem>
#include <algorithm>
#include <cctype>
#include <mutex>
#include <atomic>
#include <thread>
#include <condition_variable>
#include <chrono>

#include "updater.h"
#include "app_info.h"
#include "osd.h"

namespace fs = std::filesystem;

// Configuration
// O manifesto oficial vem do site. O fallback existe para o caso de o site
// estar fora do ar, e le a copia versionada do MESMO arquivo no GitHub -
// dist/version.json e a unica excecao dentro de /dist no .gitignore, exatamente
// por causa disto. Ele so fica atualizado se o commit do version.json for
// enviado depois de cada release; package_release.bat lembra disso no final.
// Ambos por https: o manifesto decide qual .exe sera baixado e executado, e em
// http puro qualquer um no caminho poderia trocar a URL e o hash.
static const char* UPDATE_MANIFEST_URL = "https://karamelo-emu.com/downloads/version.json";
static const char* UPDATE_FALLBACK_URL = "https://raw.githubusercontent.com/GuhClemente/Karamelo/main/dist/version.json";
#ifdef _WIN32
static const wchar_t* USER_AGENT = L"Karamelo-Updater/1.0";
#endif

// Internal State
static std::mutex              g_updater_lock;
static std::thread             g_updater_thread;
static std::condition_variable g_updater_cv;
static std::atomic<bool>       g_updater_thread_done{ false };
static std::atomic<bool>       g_updater_running{ false };

static UpdaterState     g_state = UPDATER_STATE_IDLE;
static UpdateInfo       g_info;
static int              g_progress = 0; // 0 to 100
static std::string      g_status_msg = "Pronto";
static bool             g_command_check = false;
static bool             g_command_download = false;
static bool             g_manual_check = false;

// Helpers for JSON Parsing
static std::string ExtractJsonString(const std::string& json, const std::string& key)
{
	std::string search = "\"" + key + "\"";
	size_t pos = json.find(search);
	if (pos == std::string::npos) return "";

	pos = json.find(':', pos + search.length());
	if (pos == std::string::npos) return "";

	pos = json.find('"', pos + 1);
	if (pos == std::string::npos) return "";

	size_t end = json.find('"', pos + 1);
	if (end == std::string::npos) return "";

	return json.substr(pos + 1, end - (pos + 1));
}

static size_t ExtractJsonNumber(const std::string& json, const std::string& key)
{
	std::string search = "\"" + key + "\"";
	size_t pos = json.find(search);
	if (pos == std::string::npos) return 0;

	pos = json.find(':', pos + search.length());
	if (pos == std::string::npos) return 0;

	pos = json.find_first_of("0123456789", pos + 1);
	if (pos == std::string::npos) return 0;

	size_t end = json.find_first_not_of("0123456789", pos);
	std::string num_str = json.substr(pos, (end == std::string::npos) ? std::string::npos : (end - pos));
	return (size_t)strtoull(num_str.c_str(), NULL, 10);
}

static bool ExtractJsonBool(const std::string& json, const std::string& key)
{
	std::string search = "\"" + key + "\"";
	size_t pos = json.find(search);
	if (pos == std::string::npos) return false;

	pos = json.find(':', pos + search.length());
	if (pos == std::string::npos) return false;

	size_t pos_true = json.find("true", pos);
	size_t pos_comma = json.find_first_of(",}\n", pos);

	if (pos_true != std::string::npos && (pos_comma == std::string::npos || pos_true < pos_comma))
		return true;

	return false;
}

bool UpdaterParseManifest(const std::string& json, const std::string& platform, UpdateInfo& out)
{
	out = UpdateInfo();
	out.version = ExtractJsonString(json, "version");
	if (out.version.empty()) return false;

	out.title = ExtractJsonString(json, "title");
	out.release_date = ExtractJsonString(json, "release_date");
	out.notes = ExtractJsonString(json, "notes");
	out.force_full_package = ExtractJsonBool(json, "force_full_package");

	// One manifest serves all three builds. Windows keeps the original
	// exe_* / zip_url keys; macOS and Linux have their own prefixed ones
	// (written by package_macos.sh / package_linux.sh). Reading exe_* on every
	// platform used to make a Mac or Linux build download Karamelo.exe.
	std::string bin, pkg;
	if (platform == "macos")      { bin = "macos_bin"; pkg = "macos_tar_url"; }
	else if (platform == "linux") { bin = "linux_bin"; pkg = "linux_tar_url"; }
	else                          { bin = "exe";       pkg = "zip_url"; }

	// Each build also carries its own version (exe_version, macos_bin_version,
	// linux_bin_version). "version" is the Windows release; a Mac or Linux
	// binary that was not rebuilt for it would otherwise be offered as the new
	// version, pass the hash check (it is the same old file) and be offered
	// again after every restart.
	std::string platform_version = ExtractJsonString(json, bin + "_version");
	if (!platform_version.empty()) out.version = platform_version;

	out.exe_url = ExtractJsonString(json, bin + "_url");
	out.exe_sha256 = ExtractJsonString(json, bin + "_sha256");
	out.exe_size = ExtractJsonNumber(json, bin + "_size");
	out.zip_url = ExtractJsonString(json, pkg);

	return true;
}

static bool ParseManifestJson(const std::string& json, UpdateInfo& out)
{
#if defined(_WIN32)
	return UpdaterParseManifest(json, "windows", out);
#elif defined(__APPLE__)
	return UpdaterParseManifest(json, "macos", out);
#else
	return UpdaterParseManifest(json, "linux", out);
#endif
}

// Version Comparison
// Handles both 3-part semver (0.9.79) and Karamelo's 0.9x / 0.9xx decimal minor
// series (0.98 == 0.980 < 0.981 < ... < 0.989 < 0.99 == 0.990 < 1.0).
static std::vector<int> ParseVersionComponents(const std::string& ver)
{
	std::vector<std::string> raw;
	std::string clean;
	for (char c : ver)
	{
		if (isdigit((unsigned char)c) || c == '.') clean += c;
	}

	std::stringstream ss(clean);
	std::string item;
	while (std::getline(ss, item, '.'))
	{
		if (!item.empty()) raw.push_back(item);
	}

	std::vector<int> parts;
	parts.reserve(4);
	for (size_t i = 0; i < raw.size(); ++i)
	{
		if (i == 1 && raw.size() == 2 && !parts.empty() && parts[0] == 0 && raw[1].size() < 3)
		{
			std::string padded = raw[1];
			while (padded.size() < 3) padded.push_back('0');
			parts.push_back(atoi(padded.c_str()));
		}
		else
		{
			parts.push_back(atoi(raw[i].c_str()));
		}
	}
	while (parts.size() < 4) parts.push_back(0);
	return parts;
}

bool UpdaterIsNewerVersion(const std::string& current_ver, const std::string& remote_ver)
{
	std::vector<int> cur = ParseVersionComponents(current_ver);
	std::vector<int> rem = ParseVersionComponents(remote_ver);

	for (size_t i = 0; i < cur.size() && i < rem.size(); i++)
	{
		if (rem[i] > cur[i]) return true;
		if (rem[i] < cur[i]) return false;
	}
	return false;
}

#ifdef _WIN32
static std::string WideToUtf8Path(const wchar_t* w)
{
	if (!w || !w[0]) return "";
	int len = WideCharToMultiByte(CP_UTF8, 0, w, -1, NULL, 0, NULL, NULL);
	if (len <= 1) return "";
	std::string out((size_t)(len - 1), '\0');
	WideCharToMultiByte(CP_UTF8, 0, w, -1, out.data(), len, NULL, NULL);
	return out;
}

static FILE* OpenUtf8File(const std::string& utf8_path, const wchar_t* mode)
{
	if (utf8_path.empty()) return NULL;
	int wlen = MultiByteToWideChar(CP_UTF8, 0, utf8_path.c_str(), -1, NULL, 0);
	if (wlen > 0)
	{
		std::wstring wpath((size_t)wlen, L'\0');
		MultiByteToWideChar(CP_UTF8, 0, utf8_path.c_str(), -1, wpath.data(), wlen);
		FILE* f = _wfopen(wpath.c_str(), mode);
		if (f) return f;
	}
	return fopen(utf8_path.c_str(), (mode && mode[0] == L'w') ? "wb" : "rb");
}
#endif

// Path Helpers
static std::string GetExecutableDirectory()
{
#ifdef _WIN32
	wchar_t wpath[2048] = { 0 };
	DWORD n = GetModuleFileNameW(NULL, wpath, 2048);
	std::string full_path = (n > 0 && n < 2048) ? WideToUtf8Path(wpath) : "";
	if (full_path.empty())
	{
		char path[MAX_PATH] = { 0 };
		GetModuleFileNameA(NULL, path, MAX_PATH);
		full_path = path;
	}
#else
	char path[MAX_PATH] = { 0 };
	GetModuleFileNameA(NULL, path, MAX_PATH);
	std::string full_path(path);
#endif
	size_t last_slash = full_path.find_last_of("\\/");
	if (last_slash != std::string::npos)
		return full_path.substr(0, last_slash);
	return ".";
}

static std::string GetCurrentExecutablePath()
{
#ifdef _WIN32
	wchar_t wpath[2048] = { 0 };
	DWORD n = GetModuleFileNameW(NULL, wpath, 2048);
	if (n > 0 && n < 2048)
	{
		std::string utf8 = WideToUtf8Path(wpath);
		if (!utf8.empty()) return utf8;
	}
#endif
	char path[MAX_PATH] = { 0 };
	GetModuleFileNameA(NULL, path, MAX_PATH);
	return std::string(path);
}

// Where a downloaded update waits until it is applied.
static std::string GetNewExePath()
{
#ifdef _WIN32
	return GetExecutableDirectory() + "\\Karamelo.new";
#else
	return GetExecutableDirectory() + "/Karamelo.new";
#endif
}

#ifdef _WIN32
// SHA-256 of a file on disk, lowercase hex - via BCrypt (CNG), built into
// Windows since Vista, no third-party crypto dependency needed. Returns
// empty on any failure (missing file, API error) so the caller treats that
// the same as "hash unknown" rather than crashing on a malformed digest.
static std::string Sha256File(const std::string& path)
{
	std::string result;

	FILE* f = OpenUtf8File(path, L"rb");
	if (!f) return result;

	BCRYPT_ALG_HANDLE alg = NULL;
	BCRYPT_HASH_HANDLE hash = NULL;
	std::vector<uint8_t> hash_obj;
	bool ok = false;

	if (BCryptOpenAlgorithmProvider(&alg, BCRYPT_SHA256_ALGORITHM, NULL, 0) == 0)
	{
		DWORD obj_len = 0, cb = 0;
		BCryptGetProperty(alg, BCRYPT_OBJECT_LENGTH, (PUCHAR)&obj_len, sizeof(obj_len), &cb, 0);
		hash_obj.resize(obj_len ? obj_len : 256);

		if (BCryptCreateHash(alg, &hash, hash_obj.data(), (ULONG)hash_obj.size(), NULL, 0, 0) == 0)
		{
			std::vector<uint8_t> buf(65536);
			size_t n;
			ok = true;
			while ((n = fread(buf.data(), 1, buf.size(), f)) > 0)
			{
				if (BCryptHashData(hash, buf.data(), (ULONG)n, 0) != 0) { ok = false; break; }
			}

			if (ok)
			{
				uint8_t digest[32];
				if (BCryptFinishHash(hash, digest, sizeof(digest), 0) == 0)
				{
					char hex[65];
					for (int i = 0; i < 32; i++) snprintf(hex + i * 2, 3, "%02x", digest[i]);
					result.assign(hex, 64);
				}
			}
			BCryptDestroyHash(hash);
		}
	}
	if (alg) BCryptCloseAlgorithmProvider(alg, 0);
	fclose(f);
	return result;
}

// WinHTTP Helper
static bool HttpFetchData(const std::string& url, std::string* out_str, std::vector<uint8_t>* out_bin,
                          size_t* total_size_out, size_t known_total_size, bool track_progress,
                          const std::string* dest_path_override = NULL)
{
	wchar_t wurl[2048];
	if (MultiByteToWideChar(CP_UTF8, 0, url.c_str(), -1, wurl, 2048) <= 0)
		return false;

	URL_COMPONENTS uc = { 0 };
	wchar_t host[256] = { 0 };
	wchar_t path[1536] = { 0 };
	uc.dwStructSize = sizeof(uc);
	uc.lpszHostName = host; uc.dwHostNameLength = 256;
	uc.lpszUrlPath = path;  uc.dwUrlPathLength = 1536;

	if (!WinHttpCrackUrl(wurl, 0, 0, &uc))
		return false;

	HINTERNET session = WinHttpOpen(USER_AGENT,
		WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
		WINHTTP_NO_PROXY_NAME,
		WINHTTP_NO_PROXY_BYPASS, 0);
	if (!session) return false;

	WinHttpSetTimeouts(session, 10000, 10000, 30000, 30000);

	bool success = false;
	HINTERNET connect = WinHttpConnect(session, host, uc.nPort, 0);
	if (connect)
	{
		if (uc.nScheme != INTERNET_SCHEME_HTTPS)
		{
			WinHttpCloseHandle(connect);
			WinHttpCloseHandle(session);
			return false;
		}
		DWORD flags = WINHTTP_FLAG_SECURE;
		HINTERNET request = WinHttpOpenRequest(connect, L"GET", path, NULL,
			WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, flags);

		if (request)
		{
			// Follow HTTPS redirects only (disallow HTTPS->HTTP downgrade)
			DWORD opt = WINHTTP_OPTION_REDIRECT_POLICY_DISALLOW_HTTPS_TO_HTTP;
			WinHttpSetOption(request, WINHTTP_OPTION_REDIRECT_POLICY, &opt, sizeof(opt));

			// GITHUB_TOKEN, when the environment has one, authenticates calls to
			// the GitHub API. Only CI sets it (the ports validation installs
			// ports on shared runners, where the anonymous limit of 60 calls an
			// hour runs out); a player's machine has none and nothing changes.
			std::wstring extra_headers;
			const char* gh_token = getenv("GITHUB_TOKEN");
			if (gh_token && gh_token[0] && wcscmp(host, L"api.github.com") == 0)
			{
				extra_headers = L"Authorization: Bearer ";
				for (const char* t = gh_token; *t; t++) extra_headers += (wchar_t)(unsigned char)*t;
				extra_headers += L"\r\n";
			}
			BOOL sent = WinHttpSendRequest(request,
				extra_headers.empty() ? WINHTTP_NO_ADDITIONAL_HEADERS : extra_headers.c_str(),
				extra_headers.empty() ? 0 : (DWORD)-1L,
				WINHTTP_NO_REQUEST_DATA, 0, 0, 0);

			if (sent && WinHttpReceiveResponse(request, NULL))
			{
				DWORD status_code = 0, code_len = sizeof(status_code);
				WinHttpQueryHeaders(request, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
					WINHTTP_HEADER_NAME_BY_INDEX, &status_code, &code_len, WINHTTP_NO_HEADER_INDEX);

				if (status_code == 200)
				{
					size_t header_content_len = 0;
					wchar_t clen_str[64] = { 0 };
					DWORD clen_size = sizeof(clen_str);
					if (WinHttpQueryHeaders(request, WINHTTP_QUERY_CONTENT_LENGTH,
						WINHTTP_HEADER_NAME_BY_INDEX, clen_str, &clen_size, WINHTTP_NO_HEADER_INDEX))
					{
						unsigned long long parsed_len = _wcstoui64(clen_str, NULL, 10);
						if (parsed_len > 0)
						{
							header_content_len = (size_t)parsed_len;
							if (total_size_out) *total_size_out = header_content_len;
						}
					}
					else if (known_total_size > 0 && total_size_out)
					{
						*total_size_out = known_total_size;
					}

					size_t expected_total = header_content_len > 0 ? header_content_len
					                                               : (total_size_out ? *total_size_out : known_total_size);
					size_t downloaded = 0;

					FILE* dest_file = NULL;
					std::string temp_new_path;
					bool need_dest_file = (dest_path_override != NULL) ||
					                      (out_bin == NULL && out_str == NULL && track_progress);
					if (need_dest_file)
					{
						temp_new_path = dest_path_override ? *dest_path_override
						                                   : (GetExecutableDirectory() + "\\Karamelo.new");
						wchar_t wdest[2048] = { 0 };
						if (MultiByteToWideChar(CP_UTF8, 0, temp_new_path.c_str(), -1, wdest, 2048) > 0)
							dest_file = _wfopen(wdest, L"wb");
						else
							dest_file = fopen(temp_new_path.c_str(), "wb");
						if (!dest_file)
						{
							// Nothing to write the download into (read-only install
							// dir, AV lock, full disk) - without this check every
							// downloaded byte below was silently discarded (none of
							// the dest_file/out_bin/out_str branches matched) while
							// the function still reported success at the end, since
							// dest_file being NULL also skips the size/read_ok check
							// that would otherwise have caught it.
							WinHttpCloseHandle(request);
							WinHttpCloseHandle(connect);
							WinHttpCloseHandle(session);
							return false;
						}
					}

					DWORD avail = 0;
					bool read_ok = true;
					for (;;)
					{
						if (!WinHttpQueryDataAvailable(request, &avail))
						{
							read_ok = false;
							break;
						}
						if (avail == 0) break;
						std::vector<char> buffer(avail);
						DWORD read_bytes = 0;
						if (!WinHttpReadData(request, buffer.data(), avail, &read_bytes) || read_bytes == 0)
						{
							read_ok = false;
							break;
						}

						if (dest_file)
						{
							if (fwrite(buffer.data(), 1, read_bytes, dest_file) != read_bytes)
							{
								read_ok = false;
								break;
							}
						}
						else if (out_bin)
						{
							out_bin->insert(out_bin->end(), buffer.begin(), buffer.begin() + read_bytes);
						}
						else if (out_str)
						{
							out_str->append(buffer.data(), read_bytes);
						}

						downloaded += read_bytes;

						if (track_progress && expected_total > 0)
						{
							int pct = (int)((downloaded * 100) / expected_total);
							if (pct > 99) pct = 99; // 100% when file finishes
							std::lock_guard<std::mutex> lock(g_updater_lock);
							g_progress = pct;
						}
					}

					if (dest_file)
					{
						fclose(dest_file);
						// A dropped connection just stops WinHttpQueryDataAvailable
						// returning more data - read_ok stays true and downloaded
						// was merely "more than 1024 bytes", which a truncated
						// download clears easily. Require it to match the size the
						// server (or the manifest) actually promised whenever that
						// size is known, so a partial file can't be applied as if
						// it were the complete update.
						bool size_ok = (expected_total > 0) ? (downloaded >= expected_total)
						                                     : (dest_path_override ? (downloaded > 0) : (downloaded > 1024));
						if (read_ok && size_ok)
						{
							success = true;
							if (track_progress)
							{
								std::lock_guard<std::mutex> lock(g_updater_lock);
								g_progress = 100;
							}
						}
						else
						{
							remove(temp_new_path.c_str());
						}
					}
					else if (read_ok)
					{
						success = true;
					}
				}
			}
			WinHttpCloseHandle(request);
		}
		WinHttpCloseHandle(connect);
	}
	WinHttpCloseHandle(session);
	return success;
}
#else
// Runs argv (no shell) and waits for it. When track_file is set, the size of
// that file drives g_progress against expected_size while the process runs.
static bool RunAndWait(const std::vector<std::string>& args, const std::string& track_file,
                       size_t expected_size, bool stop_with_updater)
{
	std::vector<char*> argv;
	for (const auto& a : args) argv.push_back(const_cast<char*>(a.c_str()));
	argv.push_back(nullptr);

	pid_t pid = 0;
	if (posix_spawnp(&pid, argv[0], NULL, NULL, argv.data(), environ) != 0) return false;

	int status = 0;
	for (;;)
	{
		if (stop_with_updater && !g_updater_running.load())
		{
			kill(pid, SIGTERM);
			waitpid(pid, &status, 0);
			return false;
		}
		pid_t r = waitpid(pid, &status, WNOHANG);
		if (r == pid) break;
		if (r < 0)
		{
			if (errno == EINTR) continue;
			return false;
		}
		if (!track_file.empty() && expected_size > 0)
		{
			struct stat st;
			if (stat(track_file.c_str(), &st) == 0)
			{
				int pct = (int)(((size_t)st.st_size * 100) / expected_size);
				if (pct > 99) pct = 99;
				std::lock_guard<std::mutex> lock(g_updater_lock);
				g_progress = pct;
			}
		}
		std::this_thread::sleep_for(std::chrono::milliseconds(100));
	}
	return WIFEXITED(status) && WEXITSTATUS(status) == 0;
}

// Downloads straight to dest_path: HTTPS only (redirects included), a non-2xx
// answer is a failure instead of an error page saved as the new binary, and a
// stalled transfer gives up after a minute rather than hanging the updater.
static bool CurlToFile(const std::string& url, const std::string& dest_path,
                       size_t expected_size, bool stop_with_updater)
{
	if (url.rfind("https://", 0) != 0) return false;
	remove(dest_path.c_str());
	bool ok = RunAndWait({ "curl", "-sSL", "--fail", "--proto", "=https", "--proto-redir", "=https",
	                       "--connect-timeout", "15", "--speed-limit", "1", "--speed-time", "60",
	                       "-o", dest_path, "--", url }, dest_path, expected_size, stop_with_updater);
	struct stat st;
	if (ok && stat(dest_path.c_str(), &st) == 0)
	{
		size_t got = (size_t)st.st_size;
		if (expected_size > 0 ? got == expected_size : got > 0) return true;
	}
	remove(dest_path.c_str());
	return false;
}

// Quotes a path for popen's /bin/sh: inside single quotes nothing expands, so
// only a single quote itself needs escaping.
static std::string ShellQuote(const std::string& s)
{
	std::string out = "'";
	for (char c : s)
	{
		if (c == '\'') out += "'\\''";
		else out += c;
	}
	return out + "'";
}

static std::string Sha256File(const std::string& path)
{
	// sha256sum only ships with macOS 14 and later; shasum is on every macOS.
#ifdef __APPLE__
	std::string cmd = "shasum -a 256 " + ShellQuote(path) + " 2>/dev/null";
#else
	std::string cmd = "sha256sum " + ShellQuote(path) + " 2>/dev/null";
#endif
	FILE* pipe = popen(cmd.c_str(), "r");
	if (!pipe) return "";
	char buf[128] = { 0 };
	std::string res;
	if (fgets(buf, sizeof(buf), pipe))
	{
		char hex[65] = { 0 };
		if (sscanf(buf, "%64s", hex) == 1) res = hex;
	}
	pclose(pipe);
	return res;
}

static bool HttpFetchData(const std::string& url, std::string* out_str, std::vector<uint8_t>* out_bin,
                          size_t* total_size_out, size_t known_total_size, bool track_progress,
                          const std::string* dest_path_override = NULL)
{
	(void)known_total_size;
	(void)track_progress;
	// The URL is single-quoted: inside double quotes $(...) and backticks still
	// expand, and port download URLs come from third-party feeds (Foxhollow's
	// own JSON, GitHub asset names). --fail turns a 404 into a failure instead
	// of an error page returned as the body - same contract as the WinHTTP
	// path, which only accepts a 200.
	if (url.rfind("https://", 0) != 0) return false;
	std::string cmd = "curl -sSL --fail --proto =https --proto-redir =https --connect-timeout 15 "
	                  "--speed-limit 1 --speed-time 60 ";
	// Pass GITHUB_TOKEN (CI only) via a private 0600 curl config file instead of
	// argv so local processes cannot read the secret from /proc/<pid>/cmdline.
	std::string hdr_cfg;
	const char* gh_token = getenv("GITHUB_TOKEN");
	if (gh_token && gh_token[0] && url.rfind("https://api.github.com/", 0) == 0)
	{
		char tmpl[] = "/tmp/karamelo_gh_hdr_XXXXXX";
		int fd = mkstemp(tmpl);
		if (fd >= 0)
		{
			fchmod(fd, 0600);
			std::string line = std::string("header = \"Authorization: Bearer ") + gh_token + "\"\n";
			ssize_t w = write(fd, line.data(), line.size());
			close(fd);
			if (w == (ssize_t)line.size())
			{
				hdr_cfg = tmpl;
				cmd += "-K " + ShellQuote(hdr_cfg) + " ";
			}
			else
			{
				unlink(tmpl);
			}
		}
	}
	cmd += "-- " + ShellQuote(url) + " 2>/dev/null";
	FILE* pipe = popen(cmd.c_str(), "r");
	if (!pipe)
	{
		if (!hdr_cfg.empty()) unlink(hdr_cfg.c_str());
		return false;
	}
	std::vector<uint8_t> data;
	uint8_t chunk[4096];
	size_t n;
	while ((n = fread(chunk, 1, sizeof(chunk), pipe)) > 0)
	{
		data.insert(data.end(), chunk, chunk + n);
	}
	int status = pclose(pipe);
	if (!hdr_cfg.empty()) unlink(hdr_cfg.c_str());
	if (status == -1 || !WIFEXITED(status) || WEXITSTATUS(status) != 0) return false;
	if (data.empty()) return false;
	if (total_size_out) *total_size_out = data.size();
	if (out_str)
	{
		out_str->assign((const char*)data.data(), data.size());
	}
	if (out_bin)
	{
		*out_bin = std::move(data);
	}
	return true;
}
#endif

bool UpdaterHttpGetString(const std::string& url, std::string& out_body)
{
	out_body.clear();
	return HttpFetchData(url, &out_body, NULL, NULL, 0, false);
}

bool UpdaterHttpDownloadToFile(const std::string& url, const std::string& dest_path)
{
#ifdef _WIN32
	size_t total_size = 0;
	return HttpFetchData(url, NULL, NULL, &total_size, 0, false, &dest_path);
#else
	return CurlToFile(url, dest_path, 0, false);
#endif
}

// Background Worker Thread
static void UpdaterThreadProc()
{
	while (g_updater_running.load())
	{
		{
			std::unique_lock<std::mutex> lock(g_updater_lock);
			g_updater_cv.wait_for(lock, std::chrono::milliseconds(100));
		}

		bool do_check = false;
		bool do_download = false;

		{
			std::lock_guard<std::mutex> lock(g_updater_lock);
			if (g_command_check)
			{
				do_check = true;
				g_command_check = false;
			}
			if (g_command_download)
			{
				do_download = true;
				g_command_download = false;
			}
		}

		if (do_check)
		{
			{
				std::lock_guard<std::mutex> lock(g_updater_lock);
				g_state = UPDATER_STATE_CHECKING;
				g_status_msg = "Consultando servidor...";
			}

			std::string json_body;
			bool ok = HttpFetchData(UPDATE_MANIFEST_URL, &json_body, NULL, NULL, 0, false);
			if (!ok)
			{
				// Site fora do ar: tenta a copia versionada no GitHub.
				ok = HttpFetchData(UPDATE_FALLBACK_URL, &json_body, NULL, NULL, 0, false);
			}

			if (ok)
			{
				UpdateInfo parsed_info;
				if (ParseManifestJson(json_body, parsed_info))
				{
					std::lock_guard<std::mutex> lock(g_updater_lock);
					g_info = parsed_info;
					if (UpdaterIsNewerVersion(APP_VERSION, parsed_info.version))
					{
						g_state = UPDATER_STATE_AVAILABLE;
						g_status_msg = "Nova versao " + parsed_info.version + " disponivel!";
					}
					else
					{
						g_state = UPDATER_STATE_UP_TO_DATE;
						g_status_msg = "Voce ja esta na versao mais recente (" APP_VERSION ")";
					}
				}
				else
				{
					std::lock_guard<std::mutex> lock(g_updater_lock);
					g_state = UPDATER_STATE_ERROR;
					g_status_msg = "Manifesto de versao corrompido.";
				}
			}
			else
			{
				std::lock_guard<std::mutex> lock(g_updater_lock);
				g_state = UPDATER_STATE_ERROR;
				g_status_msg = "Falha ao conectar com o servidor.";
			}
		}

		if (do_download)
		{
			std::string dl_url, expected_sha256;
			size_t expected_size;
			{
				std::lock_guard<std::mutex> lock(g_updater_lock);
				g_state = UPDATER_STATE_DOWNLOADING;
				g_progress = 0;
				g_status_msg = "Baixando nova versao...";
				dl_url = g_info.exe_url;
				expected_sha256 = g_info.exe_sha256;
				expected_size = g_info.exe_size;
			}

#ifdef _WIN32
			if (dl_url.empty())
			{
				dl_url = "https://karamelo-emu.com/downloads/Karamelo.exe";
			}

			// Same rule as below for macOS/Linux: never apply a binary there is
			// no hash to check against.
			size_t total_size = 0;
			bool dl_ok = !expected_sha256.empty() &&
			             HttpFetchData(dl_url, NULL, NULL, &total_size, expected_size, true);
#else
			// No default URL here: the only fallback that ever existed is the
			// Windows .exe. And a binary is only ever applied with a hash to
			// check it against.
			bool dl_ok = !dl_url.empty() && !expected_sha256.empty() &&
			             CurlToFile(dl_url, GetNewExePath(), expected_size, true);
#endif

			// The manifest's exe_sha256 was parsed but never checked against
			// what actually landed on disk - a MITM'd plain-HTTP fallback
			// manifest, or a compromised/misconfigured server, could point
			// exe_url at a tampered binary and this would apply it purely
			// because a file existed. Verify whenever the manifest supplied a
			// hash to check against.
			std::string new_exe_path;
			if (dl_ok && !expected_sha256.empty())
			{
				new_exe_path = GetNewExePath();
				std::string actual_sha256 = Sha256File(new_exe_path);

				std::string expected_lower = expected_sha256, actual_lower = actual_sha256;
				std::transform(expected_lower.begin(), expected_lower.end(), expected_lower.begin(), [](unsigned char c){ return (char)std::tolower(c); });
				std::transform(actual_lower.begin(), actual_lower.end(), actual_lower.begin(), [](unsigned char c){ return (char)std::tolower(c); });

				if (actual_lower.empty() || actual_lower != expected_lower)
				{
					dl_ok = false;
					remove(new_exe_path.c_str());
				}
			}

			std::lock_guard<std::mutex> lock(g_updater_lock);
			if (dl_ok)
			{
				g_state = UPDATER_STATE_READY;
				g_progress = 100;
				g_status_msg = "Download concluido com sucesso!";
			}
			else
			{
				g_state = UPDATER_STATE_ERROR;
				g_status_msg = "Erro ao baixar arquivo executavel.";
			}
		}
	}
	g_updater_thread_done.store(true);
}

void UpdaterInit()
{
	// Clean up any leftover temporary files from a previous update
#ifdef _WIN32
	std::error_code ec;
	std::string app_dir = GetExecutableDirectory();
	std::string cur_exe = GetCurrentExecutablePath();
	fs::remove(app_dir + "\\_update_apply.bat", ec);
	fs::remove(app_dir + "\\Karamelo.exe.old", ec);
	if (!cur_exe.empty()) fs::remove(cur_exe + ".old", ec);
	fs::remove(app_dir + "\\Karamelo.new", ec);
#else
	// The previous binary kept by the last update, and a download that was
	// never applied (the "ready" state does not survive a restart).
	std::error_code ec;
	fs::remove(GetCurrentExecutablePath() + ".old", ec);
	fs::remove(GetNewExePath(), ec);
#endif

	g_updater_running.store(true);
	g_updater_thread = std::thread(UpdaterThreadProc);
}

void UpdaterShutdown()
{
	if (g_updater_running.exchange(false))
	{
		g_updater_cv.notify_one();
		if (g_updater_thread.joinable())
		{
			// HttpFetchData sets a 30s WinHTTP send/receive timeout, so the
			// worker can legitimately still be inside a single WinHTTP call
			// (about to lock g_updater_lock) well past a short wait. Cover
			// that worst case rather than guessing low. std::thread has no
			// timed join, so poll the "finished" flag instead; if it is still
			// running past the deadline, detach rather than block forever -
			// the process is exiting either way, and the OS reclaims it.
			auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(31);
			while (!g_updater_thread_done.load() && std::chrono::steady_clock::now() < deadline)
				std::this_thread::sleep_for(std::chrono::milliseconds(20));

			if (g_updater_thread_done.load())
				g_updater_thread.join();
			else
				g_updater_thread.detach();
		}
	}
	else if (g_updater_thread.joinable())
	{
		if (g_updater_thread_done.load())
			g_updater_thread.join();
		else
			g_updater_thread.detach();
	}
}

void UpdaterCheckAsync(bool manual_trigger)
{
	{
		std::lock_guard<std::mutex> lock(g_updater_lock);
		g_command_check = true;
		g_manual_check = manual_trigger;
	}
	g_updater_cv.notify_one();
}

void UpdaterStartDownload()
{
	{
		std::lock_guard<std::mutex> lock(g_updater_lock);
		g_command_download = true;
	}
	g_updater_cv.notify_one();
}

#ifndef _WIN32
bool UpdaterApplyDownloaded()
{
	std::string target = GetCurrentExecutablePath();
	std::string new_exe = GetNewExePath();
	if (target.empty() || !fs::exists(new_exe)) return false;

	// Checked again right before it replaces the running binary, not only
	// when the download finished.
	std::string expected = UpdaterGetInfo().exe_sha256;
	std::string actual = Sha256File(new_exe);
	std::transform(expected.begin(), expected.end(), expected.begin(), [](unsigned char c){ return (char)std::tolower(c); });
	std::transform(actual.begin(), actual.end(), actual.begin(), [](unsigned char c){ return (char)std::tolower(c); });
	if (expected.empty() || actual != expected) return false;

	if (chmod(new_exe.c_str(), 0755) != 0) return false;

#ifdef __APPLE__
	// The Finder icon that package_macos.sh put on the binary lives in these
	// two xattrs; the downloaded file has none, so carry them over or the
	// update would leave a blank icon behind.
	for (const char* name : { "com.apple.FinderInfo", "com.apple.ResourceFork" })
	{
		ssize_t len = getxattr(target.c_str(), name, NULL, 0, 0, 0);
		if (len <= 0) continue;
		std::vector<char> value((size_t)len);
		if (getxattr(target.c_str(), name, value.data(), value.size(), 0, 0) == len)
			setxattr(new_exe.c_str(), name, value.data(), value.size(), 0, 0);
	}
#endif

	// Keep the running binary as <name>.old via a hard link, so the name never
	// points at nothing, then swap the new file in with one rename(): atomic,
	// and a new inode, which keeps macOS's code-signature check happy (writing
	// over a signed binary in place gets it killed on launch). The .old copy is
	// removed by UpdaterInit() on the next start.
	std::string backup = target + ".old";
	remove(backup.c_str());
	bool have_backup = (link(target.c_str(), backup.c_str()) == 0);
	if (rename(new_exe.c_str(), target.c_str()) != 0)
	{
		if (have_backup) remove(backup.c_str());
		return false;
	}
	return true;
}
#endif

bool UpdaterApplyAndRestart()
{
#ifdef _WIN32
	std::string app_dir = GetExecutableDirectory();
	std::string target_exe = GetCurrentExecutablePath();
	std::string new_exe = app_dir + "\\Karamelo.new";

	if (!fs::exists(new_exe))
	{
		return false;
	}

	// Checked again right before it replaces the running binary, as the
	// macOS/Linux UpdaterApplyDownloaded() does - not only when the download
	// finished.
	std::string expected = UpdaterGetInfo().exe_sha256;
	std::string actual = Sha256File(new_exe);
	std::transform(expected.begin(), expected.end(), expected.begin(), [](unsigned char c){ return (char)std::tolower(c); });
	std::transform(actual.begin(), actual.end(), actual.begin(), [](unsigned char c){ return (char)std::tolower(c); });
	if (expected.empty() || actual != expected)
	{
		std::error_code ec;
		fs::remove(new_exe, ec);
		return false;
	}

	// Write self-replacing trampoline batch
	std::string bat_path = app_dir + "\\_update_apply.bat";
	FILE* f = fopen(bat_path.c_str(), "w");
	if (!f) return false;

	std::string old_exe = target_exe + ".old";

	fprintf(f, "@echo off\r\n");
	fprintf(f, "timeout /t 1 /nobreak >nul\r\n");
	// Rename (not copy) the live exe out of the way first, ONCE, outside the
	// retry loop below - a rename is a near-instant metadata change, not a
	// byte-by-byte overwrite, so a crash or power loss right after it leaves
	// the ORIGINAL exe intact and recoverable at "%s.old" instead of target_exe
	// itself ending up half-overwritten with no working copy anywhere.
	// Retrying this same del+ren every loop (the old structure) would delete
	// that backup again on iteration 2 while target_exe was already gone
	// (renamed on iteration 1), destroying the one safety net this exists
	// for the moment a single copy attempt failed.
	fprintf(f, "set RETRY_RENAME_COUNT=0\r\n");
	fprintf(f, ":retry_rename\r\n");
	fprintf(f, "if not exist \"%s\" goto renamed\r\n", target_exe.c_str());
	fprintf(f, "del /f /q \"%s\" >nul 2>&1\r\n", old_exe.c_str());
	fprintf(f, "ren \"%s\" \"%s\" >nul 2>&1\r\n", target_exe.c_str(),
		(fs::path(old_exe).filename().string()).c_str());
	fprintf(f, "if exist \"%s\" (\r\n", target_exe.c_str());
	// A persistent AV lock/handle on the live exe could in principle hold this
	// forever too - give up after 30s rather than leave an invisible cmd.exe
	// spinning. target_exe still exists in this branch by definition, so
	// giving up here is safe: the running install is untouched, just not
	// updated this time.
	fprintf(f, "    set /a RETRY_RENAME_COUNT+=1\r\n");
	fprintf(f, "    if %%RETRY_RENAME_COUNT%% geq 30 (\r\n");
	fprintf(f, "        del \"%%~f0\" >nul 2>&1\r\n");
	fprintf(f, "        goto :eof\r\n");
	fprintf(f, "    )\r\n");
	fprintf(f, "    timeout /t 1 /nobreak >nul\r\n");
	fprintf(f, "    goto retry_rename\r\n");
	fprintf(f, ")\r\n");
	fprintf(f, ":renamed\r\n");
	// The C++ fs::exists(new_exe) check above and this copy running are
	// seconds apart (the timeout at the top of the script, plus whatever
	// delay there was before the user/app called this function at all) - an
	// AV quarantine or a concurrent re-download can make new_exe vanish in
	// that window. Without a cap, target_exe is already gone (renamed to
	// .old above) and this loop retried forever with nothing to copy,
	// leaving the install with neither exe in place and a hidden cmd.exe
	// spinning unnoticed for good.
	fprintf(f, "set RETRY_COPY_COUNT=0\r\n");
	fprintf(f, ":retry_copy\r\n");
	fprintf(f, "copy /y \"%s\" \"%s\" >nul 2>&1\r\n", new_exe.c_str(), target_exe.c_str());
	fprintf(f, "if not exist \"%s\" (\r\n", target_exe.c_str());
	fprintf(f, "    set /a RETRY_COPY_COUNT+=1\r\n");
	fprintf(f, "    if %%RETRY_COPY_COUNT%% geq 15 goto copy_failed\r\n");
	fprintf(f, "    timeout /t 1 /nobreak >nul\r\n");
	fprintf(f, "    goto retry_copy\r\n");
	fprintf(f, ")\r\n");
	fprintf(f, "del /f /q \"%s\" >nul 2>&1\r\n", new_exe.c_str());
	fprintf(f, "start \"\" \"%s\"\r\n", target_exe.c_str());
	fprintf(f, "del \"%%~f0\" >nul 2>&1\r\n");
	fprintf(f, "goto :eof\r\n");
	fprintf(f, "\r\n");
	fprintf(f, ":copy_failed\r\n");
	// Neither exe may exist at this point (target_exe was already renamed
	// away, new_exe never showed up or never copied cleanly) - restore the
	// backup so the install is not left completely broken, even though the
	// update itself did not apply.
	fprintf(f, "if exist \"%s\" ren \"%s\" \"%s\" >nul 2>&1\r\n",
		old_exe.c_str(), old_exe.c_str(),
		(fs::path(target_exe).filename().string()).c_str());
	fprintf(f, "if exist \"%s\" start \"\" \"%s\"\r\n", target_exe.c_str(), target_exe.c_str());
	fprintf(f, "del \"%%~f0\" >nul 2>&1\r\n");
	fclose(f);

	// Launch trampoline silently and exit
	HINSTANCE res = ShellExecuteA(NULL, "open", bat_path.c_str(), NULL, app_dir.c_str(), SW_HIDE);
	if ((INT_PTR)res > 32)
	{
		ExitProcess(0);
		return true;
	}
	return false;
#else
	if (!UpdaterApplyDownloaded()) return false;
	// Same as Windows: the new version starts with no arguments, back at the
	// menu. exec keeps the pid and the terminal it was started from.
	std::string target = GetCurrentExecutablePath();
	execl(target.c_str(), target.c_str(), (char*)NULL);
	return false; // exec failed; the new binary is in place for the next start
#endif
}

UpdaterState UpdaterGetState()
{
	std::lock_guard<std::mutex> lock(g_updater_lock);
	return g_state;
}

int UpdaterGetProgress()
{
	std::lock_guard<std::mutex> lock(g_updater_lock);
	return g_progress;
}

UpdateInfo UpdaterGetInfo()
{
	// Copy while the lock is held and return the copy, not a reference/pointer
	// into the live global - the previous version released the lock and then
	// handed back exactly that, so the lock protected nothing at all: a
	// caller reading info.version/info.notes could still race
	// UpdaterThreadProc's "g_info = parsed_info;" and see a torn std::string.
	std::lock_guard<std::mutex> lock(g_updater_lock);
	return g_info;
}

std::string UpdaterGetStatusMessage()
{
	// Same fix as UpdaterGetInfo() above: the old const char* pointed straight
	// into g_status_msg's buffer after the lock was already released, and a
	// concurrent reassignment of g_status_msg could free that buffer out from
	// under the caller. Returning a copy closes that window.
	std::lock_guard<std::mutex> lock(g_updater_lock);
	return g_status_msg;
}

// The same SHA-256 the auto-update checks its download with, for anyone else
// that has to vouch for a file on disk (the Ports & Recomp installer).
std::string UpdaterSha256File(const std::string& path)
{
	return Sha256File(path);
}
