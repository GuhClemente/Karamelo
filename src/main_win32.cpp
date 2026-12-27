#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mmsystem.h>
#include <xinput.h>
#include <dwmapi.h>
#include <winevt.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <math.h>
#include <stdarg.h>
#include <thread>
#include <memory>
#include <atomic>
#include <string>
#include <vector>

#pragma comment(lib, "wevtapi.lib")

#include "osd.h"
#include "menu.h"
#include "app_info.h"
#include <filesystem>
namespace fs = std::filesystem;
#include "charrom.h"
#include "libretro.h"
#include "core_runner.h"
#include "netplay.h"
#include "retroachievements.h"
#include "updater.h"
#include "port_runner.h"
#include "hw_render.h"
#include "hw_render_vulkan.h"
#include "hw_render_d3d11.h"
#include "resource.h"
#include "karamelo_math.h"
#include "gamepad_sdl.h"
#include "crash_reporter.h"
#include "telemetry.h"
#include "cloud_sync.h"
#include "web_admin.h"
#include "voice_chat.h"
#include "tray_manager.h"
#include "desktop_chat.h"
#include "dsu_client.h"

// dev-sdl3: first slice of the SDL3 migration. This only proves the vendored,
// statically-linked SDL3 build actually links and runs inside this exe - it
// does not replace any Win32 window/input/audio code yet. That happens
// incrementally in later commits on this branch.
//
// SDL_MAIN_HANDLED tells SDL_main.h not to #define main SDL_main / wrap the
// entry point - this app's entry point is its own WinMain, not something
// SDL should own. Only pulled in for the SDL_RegisterApp() declaration
// below (see its call site in WinMain for why it's needed).
#define SDL_MAIN_HANDLED
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#pragma comment(lib, "winmm.lib")
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "ws2_32.lib")
#pragma comment(lib, "dwmapi.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "crypt32.lib")

const int WINDOW_WIDTH = 1280;
const int WINDOW_HEIGHT = 720;

const int CANVAS_WIDTH = 640;
const int CANVAS_HEIGHT = 360;

// Color Theme Structure
struct ThemeColor
{
	uint32_t header_bg;
	uint32_t header_txt;
	uint32_t border_out;
	uint32_t border_in;
	uint32_t side_bg;
	uint32_t side_txt;
	uint32_t side_line;
	uint32_t menu_bg;
	uint32_t cursor_bg;
	uint32_t cursor_txt;
	uint32_t text_white;
	uint32_t text_dim;
};

// 0=Red/Burgundy (Screenshot Authentic), 1=Blue (Classic MiSTer), 2=Green, 3=Amber, 4=Gray, 5=Dark
static const ThemeColor THEMES[] = {
	// 0: Red / Warm Burgundy (Authentic MiSTer Screenshot Palette)
	{ 0x00DFC4C1, 0x001E0808, 0x00000000, 0x00000000, 0x00DFC4C1, 0x001E0808, 0x001E0808, 0x001E0808, 0x00DFC4C1, 0x001E0808, 0x00DFC4C1, 0x00A09090 },
	// 1: Blue (Classic MiSTer)
	{ 0x00D0DEF4, 0x000E1428, 0x00000000, 0x00000000, 0x00D0DEF4, 0x000E1428, 0x000E1428, 0x000E1428, 0x00D0DEF4, 0x000E1428, 0x00D0DEF4, 0x0090A0B0 },
	// 2: Green (Phosphor)
	{ 0x00D0F4D8, 0x00082010, 0x00000000, 0x00000000, 0x00D0F4D8, 0x00082010, 0x00082010, 0x00082010, 0x00D0F4D8, 0x00082010, 0x00D0F4D8, 0x0090B098 },
	// 3: Amber (Retro CRT Amber)
	{ 0x00F8E8C8, 0x00281808, 0x00000000, 0x00000000, 0x00F8E8C8, 0x00281808, 0x00281808, 0x00281808, 0x00F8E8C8, 0x00281808, 0x00F8E8C8, 0x00B8A890 },
	// 4: Gray (Arcade Monochrome)
	{ 0x00E0E0E0, 0x00181818, 0x00000000, 0x00000000, 0x00E0E0E0, 0x00181818, 0x00181818, 0x00181818, 0x00E0E0E0, 0x00181818, 0x00E0E0E0, 0x00A0A0A0 },
	// 5: Dark Obsidian
	{ 0x00C8C8D4, 0x000E0E14, 0x00000000, 0x00000000, 0x00C8C8D4, 0x000E0E14, 0x000E0E14, 0x000E0E14, 0x00C8C8D4, 0x000E0E14, 0x00C8C8D4, 0x009090A0 }
};

static uint32_t* pixel_buffer = nullptr;
static HBITMAP h_bitmap = nullptr;
static HDC h_mem_dc = nullptr;
static HWND g_hwnd = nullptr;
static SDL_Window* g_sdl_window = nullptr;
HWND MainGetHwnd() { return g_hwnd; }
// Cross-platform equivalent for callers (port_runner.cpp) that only need to
// minimize/restore/raise the main window, not a raw platform HWND.
SDL_Window* MainGetSdlWindow() { return g_sdl_window; }
static bool g_running = true;
static bool g_is_fullscreen = false;

static DWORD last_gamepad_packet = 0;
static uint32_t noise_seed = 0x12345678;

static inline uint32_t FastRand()
{
	noise_seed ^= noise_seed << 13;
	noise_seed ^= noise_seed >> 17;
	noise_seed ^= noise_seed << 5;
	return noise_seed;
}

static void InitBackbuffer(HDC hdc)
{
	BITMAPINFO bmi = { 0 };
	bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
	bmi.bmiHeader.biWidth = CANVAS_WIDTH;
	bmi.bmiHeader.biHeight = -CANVAS_HEIGHT;
	bmi.bmiHeader.biPlanes = 1;
	bmi.bmiHeader.biBitCount = 32;
	bmi.bmiHeader.biCompression = BI_RGB;

	h_mem_dc = CreateCompatibleDC(hdc);
	h_bitmap = CreateDIBSection(hdc, &bmi, DIB_RGB_COLORS, (void**)&pixel_buffer, NULL, 0);
	SelectObject(h_mem_dc, h_bitmap);
}

// -------------------------------------------------------------
// Full-resolution presentation buffer.
//
// The 640x360 canvas above is the OSD's native size and stays as it is. But
// routing gameplay through it meant a 640x480 N64 frame was squeezed to 480x360
// and then blown back up to the window - two resamples and a hard quality loss.
// While a game is running with no OSD on screen we scale the core's framebuffer
// straight to the window size instead, so there is only one resample.
// -------------------------------------------------------------
#define PRESENT_MAX_W 3840
#define PRESENT_MAX_H 2160

static uint32_t* present_buffer = nullptr;
static HBITMAP   h_present_bitmap = nullptr;
static HDC       h_present_dc = nullptr;
static int       present_w = 0;
static int       present_h = 0;
static bool      g_use_present = false;

// When the OSD is open we still show the game at native resolution and blit only
// the OSD card over it, instead of dropping the whole picture back to 640x360.
static RECT      g_osd_rect = { 0, 0, 0, 0 };
static bool      g_osd_rect_valid = false;

static bool EnsurePresentBuffer(int w, int h)
{
	if (w < 16 || h < 16) return false;
	if (w > PRESENT_MAX_W) w = PRESENT_MAX_W;
	if (h > PRESENT_MAX_H) h = PRESENT_MAX_H;

	if (present_buffer && w == present_w && h == present_h) return true;

	if (h_present_dc) { DeleteDC(h_present_dc); h_present_dc = nullptr; }
	if (h_present_bitmap) { DeleteObject(h_present_bitmap); h_present_bitmap = nullptr; }
	present_buffer = nullptr;

	HDC hdc = GetDC(g_hwnd);
	if (!hdc) return false;

	BITMAPINFO bmi = { 0 };
	bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
	bmi.bmiHeader.biWidth = w;
	bmi.bmiHeader.biHeight = -h;
	bmi.bmiHeader.biPlanes = 1;
	bmi.bmiHeader.biBitCount = 32;
	bmi.bmiHeader.biCompression = BI_RGB;

	h_present_dc = CreateCompatibleDC(hdc);
	h_present_bitmap = CreateDIBSection(hdc, &bmi, DIB_RGB_COLORS, (void**)&present_buffer, NULL, 0);
	ReleaseDC(g_hwnd, hdc);

	if (!h_present_dc || !h_present_bitmap || !present_buffer)
	{
		if (h_present_dc) { DeleteDC(h_present_dc); h_present_dc = nullptr; }
		if (h_present_bitmap) { DeleteObject(h_present_bitmap); h_present_bitmap = nullptr; }
		present_buffer = nullptr;
		return false;
	}

	SelectObject(h_present_dc, h_present_bitmap);
	present_w = w;
	present_h = h;
	memset(present_buffer, 0, (size_t)w * h * sizeof(uint32_t));
	return true;
}

static void DrawCharTo(uint32_t* buf, int bw, int bh, int x, int y, char c, uint32_t color)
{
	if (!buf) return;
	const unsigned char* p = &charfont[(unsigned char)c][0];
	for (int col = 0; col < 8; col++)
	{
		unsigned char b = p[col];
		for (int row = 0; row < 8; row++)
		{
			if (b & (1 << row))
			{
				int px = x + col;
				int py = y + row;
				if (px >= 0 && px < bw && py >= 0 && py < bh)
				{
					buf[py * bw + px] = color;
				}
			}
		}
	}
}

static void DrawRotatedCharTo(uint32_t* buf, int bw, int bh, int x, int y, char c, uint32_t color)
{
	if (!buf) return;
	const unsigned char* p = &charfont[(unsigned char)c][0];
	for (int col = 0; col < 8; col++)
	{
		unsigned char b = p[col];
		for (int row = 0; row < 8; row++)
		{
			if (b & (1 << row))
			{
				int px = x + row;
				int py = y + (7 - col);
				if (px >= 0 && px < bw && py >= 0 && py < bh)
				{
					buf[py * bw + px] = color;
				}
			}
		}
	}
}

static void DrawStringTo(uint32_t* buf, int bw, int bh, int x, int y, const char* str, uint32_t color)
{
	while (*str)
	{
		DrawCharTo(buf, bw, bh, x, y, *str++, color);
		x += 8;
	}
}

// Integer-scaled variants. The 8x8 font is sized for the 640x360 canvas; on a
// buffer at the display's native resolution it needs multiplying up or it
// comes out a few millimetres tall.
static void DrawCharToScaled(uint32_t* buf, int bw, int bh, int x, int y, char c, uint32_t color, int scale)
{
	if (!buf || scale < 1) return;
	const unsigned char* p = &charfont[(unsigned char)c][0];
	for (int col = 0; col < 8; col++)
	{
		unsigned char b = p[col];
		for (int row = 0; row < 8; row++)
		{
			if (!(b & (1 << row))) continue;
			for (int sy = 0; sy < scale; sy++)
			{
				int py = y + row * scale + sy;
				if (py < 0 || py >= bh) continue;
				uint32_t* dst = buf + (size_t)py * bw;
				for (int sx = 0; sx < scale; sx++)
				{
					int px = x + col * scale + sx;
					if (px >= 0 && px < bw) dst[px] = color;
				}
			}
		}
	}
}

static void DrawStringToScaled(uint32_t* buf, int bw, int bh, int x, int y, const char* str, uint32_t color, int scale)
{
	while (*str)
	{
		DrawCharToScaled(buf, bw, bh, x, y, *str++, color, scale);
		x += 8 * scale;
	}
}

static void DrawChar(int x, int y, char c, uint32_t color)
{
	DrawCharTo(pixel_buffer, CANVAS_WIDTH, CANVAS_HEIGHT, x, y, c, color);
}

static void DrawString(int x, int y, const char* str, uint32_t color)
{
	DrawStringTo(pixel_buffer, CANVAS_WIDTH, CANVAS_HEIGHT, x, y, str, color);
}

// Drawn into whichever buffer is being presented, so a save-state toast does
// not knock the picture back down to the 640x360 canvas for two seconds.
static void DrawToast(uint32_t* buf, int bw, int bh, const ThemeColor& theme)
{
	const char* msg = CoreGetToast();
	int msg_len = (int)strlen(msg);
	if (msg_len <= 0) return;

	// Sized against the buffer, not in fixed pixels: this is drawn into the
	// presented frame at the display's native resolution, so a fixed 18px bar
	// shrinks to a sliver on a 1440p screen. 360 is the design canvas height.
	int scale = bh / 360;
	if (scale < 1) scale = 1;
	else if (scale > 6) scale = 6;

	// A long message - an achievement line carries the whole game title - must
	// still fit across the width, so give scale back until it does.
	while (scale > 1 && msg_len * 8 * scale + 24 * scale > bw) scale--;

	int tw = msg_len * 8 * scale + 24 * scale;
	int th = 18 * scale;
	int tx = (bw - tw) / 2;
	int ty = bh / 24;
	int sh = 2 * scale;

	for (int y = ty + sh; y < ty + th + sh; y++)
		for (int x = tx + sh; x < tx + tw + sh; x++)
			if (x >= 0 && x < bw && y >= 0 && y < bh) buf[y * bw + x] = 0x00020308;

	for (int y = ty - scale; y < ty + th + scale; y++)
		for (int x = tx - scale; x < tx + tw + scale; x++)
			if (x >= 0 && x < bw && y >= 0 && y < bh) buf[y * bw + x] = theme.border_out;

	for (int y = ty; y < ty + th; y++)
		for (int x = tx; x < tx + tw; x++)
			if (x >= 0 && x < bw && y >= 0 && y < bh) buf[y * bw + x] = theme.menu_bg;

	DrawStringToScaled(buf, bw, bh, tx + 12 * scale, ty + 5 * scale, msg, theme.text_white, scale);
}

// dev-sdl3: the window itself is now created and owned by SDL3 (see WinMain),
// so toggling its style bits directly via SetWindowLong/SetWindowPos - as this
// function used to - would change the real Win32 window out from under SDL's
// own internal state cache without SDL ever finding out, desyncing anything
// that later asks SDL for the window's flags/size. SDL_SetWindowFullscreen is
// the API that keeps both in agreement; the (void)hwnd is here only because
// PollGamepad-era callers still pass one - the SDL window is the actual
// source of truth now.
static void ToggleFullscreen(HWND hwnd)
{
	(void)hwnd;
	g_is_fullscreen = !g_is_fullscreen;
	SDL_SetWindowFullscreen(g_sdl_window, g_is_fullscreen);
	SDL_SyncWindow(g_sdl_window);
	MenuSetFullscreen(g_is_fullscreen);
}

// One presented frame: menu logic, drawing, and the blit.
// -------------------------------------------------------------
// -------------------------------------------------------------
// Accurate Hardware Display Refresh Rate Detection
// -------------------------------------------------------------
// Accurate Hardware Display Refresh Rate Detection
// SnapToStandardRate now lives in karamelo_math.cpp so the tests can reach it.
// -------------------------------------------------------------
static double DetectDisplayRefreshRate(HWND hwnd, bool* out_dwm_ok = nullptr)
{
	double display_fps = 60.0;
	bool dwm_timing_ok = false;

	// 1. Try DwmGetCompositionTimingInfo (precise desktop compositor rate)
	BOOL dwm_enabled = FALSE;
	DwmIsCompositionEnabled(&dwm_enabled);
	if (dwm_enabled)
	{
		DWM_TIMING_INFO ti;
		memset(&ti, 0, sizeof(ti));
		ti.cbSize = sizeof(ti);
		if (SUCCEEDED(DwmGetCompositionTimingInfo(NULL, &ti)) && ti.rateRefresh.uiDenominator > 0)
		{
			double raw = (double)ti.rateRefresh.uiNumerator / (double)ti.rateRefresh.uiDenominator;
			if (raw >= 24.0 && raw <= 400.0)
			{
				display_fps = SnapToStandardRate(raw);
				dwm_timing_ok = true;

				// DWM can report the cadence of a virtual display adapter
				// rather than the panel. If the display mode disagrees by more
				// than 2%, trust the mode: it comes from the driver.
				DEVMODEA dm;
				memset(&dm, 0, sizeof(dm));
				dm.dmSize = sizeof(dm);
				if (EnumDisplaySettingsA(NULL, ENUM_CURRENT_SETTINGS, &dm) &&
					dm.dmDisplayFrequency >= 24 && dm.dmDisplayFrequency <= 400)
				{
					double mode_fps = SnapToStandardRate((double)dm.dmDisplayFrequency);
					if (fabs(mode_fps - display_fps) / mode_fps > 0.02)
						display_fps = mode_fps;
				}
			}
		}
	}

	// 2. If DWM timing not available or invalid, check EnumDisplaySettings
	if (!dwm_timing_ok)
	{
		DEVMODEA dm;
		memset(&dm, 0, sizeof(dm));
		dm.dmSize = sizeof(dm);
		if (EnumDisplaySettingsA(NULL, ENUM_CURRENT_SETTINGS, &dm) && dm.dmDisplayFrequency >= 24 && dm.dmDisplayFrequency <= 400)
		{
			display_fps = SnapToStandardRate((double)dm.dmDisplayFrequency);
		}
		else
		{
			HDC dc = hwnd ? GetDC(hwnd) : NULL;
			int v = dc ? GetDeviceCaps(dc, VREFRESH) : 0;
			if (dc) ReleaseDC(hwnd, dc);
			if (v >= 24 && v <= 400) display_fps = SnapToStandardRate((double)v);
		}
	}

	if (out_dwm_ok) *out_dwm_ok = dwm_timing_ok;
	if (display_fps < 24.0 || display_fps > 400.0) display_fps = 60.0;
	return display_fps;
}

static void PresentFrame(HWND hwnd);

// Last-resort crash reporter: writes the faulting address as an offset into
// the executable, which maps straight to a function in the .map file.
static DWORD g_main_thread_id = 0;

static LONG WINAPI CrashHandler(EXCEPTION_POINTERS* ep)
{
	HMODULE base = GetModuleHandleA(NULL);
	void* addr = ep->ExceptionRecord->ExceptionAddress;

	// Name the module that actually faulted. An RVA outside our executable only
	// says "not us"; the module name says which core, and the thread id says
	// whether the fault is even on a thread we control - our SEH guards only
	// cover the thread running them, and cores spawn their own.
	char module[MAX_PATH] = "?";
	HMODULE fault_mod = NULL;
	if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
			GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
			(LPCSTR)addr, &fault_mod) && fault_mod)
	{
		char full[MAX_PATH];
		if (GetModuleFileNameA(fault_mod, full, MAX_PATH))
		{
			const char* slash = strrchr(full, 92);
			strncpy_s(module, sizeof(module), slash ? slash + 1 : full, _TRUNCATE);
		}
	}

	FILE* f = fopen("karamelo.log", "a");
	if (f)
	{
		fprintf(f, "[ERROR] [CRASH] codigo=0x%08lX modulo=%s offset=0x%llX thread=%lu\n",
			ep->ExceptionRecord->ExceptionCode, module,
			fault_mod ? (unsigned long long)((uintptr_t)addr - (uintptr_t)fault_mod)
			          : (unsigned long long)((uintptr_t)addr - (uintptr_t)base),
			GetCurrentThreadId());

		if (ep->ExceptionRecord->ExceptionCode == EXCEPTION_ACCESS_VIOLATION &&
			ep->ExceptionRecord->NumberParameters >= 2)
		{
			fprintf(f, "[ERROR] [CRASH] %s no endereco 0x%llX\n",
				ep->ExceptionRecord->ExceptionInformation[0] ? "escrita" : "leitura",
				(unsigned long long)ep->ExceptionRecord->ExceptionInformation[1]);
		}
		// Crude stack walk: scan upward from RSP for values that land inside our
		// own code section. Enough to identify the caller without dbghelp.
		// .text runs to roughly +0x80000 in this build; anything in that range
		// on the stack is a return address into our own code.
		uintptr_t lo = (uintptr_t)base + 0x1000;
		uintptr_t hi = (uintptr_t)base + 0x80000;

		uintptr_t* sp = (uintptr_t*)ep->ContextRecord->Rsp;
		fprintf(f, "[ERROR] [CRASH] pilha (RVAs no executavel):");

		std::string stack_rvas = "";
		int found = 0;
		for (int i = 0; i < 4096 && found < 12; i++)
		{
			uintptr_t v = 0;
			// Was IsBadReadPtr, which is documented as broken for exactly this:
			// it probes the address and in doing so consumes the stack guard
			// page, corrupting the very stack we are trying to walk. VirtualQuery
			// asks the same question without touching the memory.
			MEMORY_BASIC_INFORMATION mbi;
			if (!VirtualQuery(&sp[i], &mbi, sizeof(mbi))) break;
			if (mbi.State != MEM_COMMIT) break;
			if (mbi.Protect & (PAGE_NOACCESS | PAGE_GUARD)) break;
			v = sp[i];
			if (v > lo && v < hi) {
				char rva_buf[32];
				snprintf(rva_buf, sizeof(rva_buf), "0x%llX ", (unsigned long long)(v - (uintptr_t)base));
				stack_rvas += rva_buf;
				fprintf(f, " 0x%llX", (unsigned long long)(v - (uintptr_t)base));
				found++;
			}
		}
		fprintf(f, "\n");

		fclose(f);

		CrashReporterWriteDump(
			(ep->ExceptionRecord->ExceptionCode == EXCEPTION_ACCESS_VIOLATION) ? "EXCEPTION_ACCESS_VIOLATION" : "SEH_EXCEPTION",
			ep->ExceptionRecord->ExceptionCode, module,
			fault_mod ? (uintptr_t)((uintptr_t)addr - (uintptr_t)fault_mod)
			          : (uintptr_t)((uintptr_t)addr - (uintptr_t)base),
			stack_rvas);
	}

	// A fault whose address lands inside a loaded module that is not this
	// executable is, by construction, not on our own core thread: every call
	// this app makes into a core's retro_* entry points already runs behind
	// its own __try/__except (RunOneFrameGuarded and friends in
	// core_runner.cpp), so a crash from inside a core DLL that reaches this
	// top-level, process-wide handler has to be on a thread the core spawned
	// for itself - confirmed in the field with PPSSPP's own background
	// cleanup threads (a different thread id logged on every occurrence),
	// crashing on a null read deep in its own shutdown path well after our
	// side had already finished unloading it. Terminating the whole process
	// for a background worker thread dying in a third-party DLL is a bigger
	// loss than the resources that thread leaks by not unwinding cleanly -
	// kill just this thread and let the app (UI, core thread, everything
	// else already running) keep going.
	// NEVER TerminateThread the main UI thread — only third-party core worker
	// threads faulting outside our executable may be terminated to keep the UI alive.
	if (fault_mod && fault_mod != base &&
	    g_main_thread_id != 0 && GetCurrentThreadId() != g_main_thread_id)
	{
		CoreRecoverLocksHeldByThread(GetCurrentThreadId());
		TerminateThread(GetCurrentThread(), 1);
	}

	return EXCEPTION_EXECUTE_HANDLER;
}

// Pulls a <Data Name="key">value</Data> field out of a WER crash event's
// rendered XML. Not a real parser - the Application Error event schema is
// fixed and simple enough that this is fine, and pulling in an XML library
// for eight fields once per startup is not.
static std::wstring ExtractWerField(const std::wstring& xml, const wchar_t* key)
{
	std::wstring needle = L"Name='";
	needle += key;
	needle += L"'>";
	size_t pos = xml.find(needle);
	if (pos == std::wstring::npos)
	{
		needle = L"Name=\"";
		needle += key;
		needle += L"\">";
		pos = xml.find(needle);
		if (pos == std::wstring::npos) return L"";
	}
	pos += needle.size();
	size_t end = xml.find(L"<", pos);
	if (end == std::wstring::npos) return L"";
	return xml.substr(pos, end - pos);
}

// Some faults never reach CrashHandler above at all - STATUS_HEAP_CORRUPTION
// (0xC0000374) chief among them. Windows raises that one via __fastfail,
// which is documented to bypass every user-mode handler (SEH, vectored, this
// process's SetUnhandledExceptionFilter, all of it) specifically so a
// corrupted heap can never get attacker-controlled code to run in a "handler".
// The only place that kind of fault is ever visible is Windows' own crash
// report in the Application event log - so read it back on the next launch
// and fold whatever is new into our own log, instead of a crash silently
// leaving no trace here at all and someone having to run Get-WinEvent by
// hand to find out it happened.
static void CheckWindowsCrashReportsOnStartup()
{
	const char* state_path = "last_wer_check.txt";
	std::string last_check;
	{
		FILE* sf = fopen(state_path, "r");
		if (sf)
		{
			char buf[64] = { 0 };
			if (fgets(buf, sizeof(buf), sf)) last_check = buf;
			fclose(sf);
		}
	}

	EVT_HANDLE hResults = EvtQuery(NULL, L"Application",
		L"*[System[Provider[@Name='Application Error']]]",
		EvtQueryChannelPath | EvtQueryReverseDirection);
	if (!hResults) return;

	std::string newest_seen = last_check;
	EVT_HANDLE events[10] = { 0 };
	DWORD returned = 0;

	if (EvtNext(hResults, 10, events, 2000, 0, &returned))
	{
		FILE* lf = fopen("karamelo.log", "a");

		for (DWORD i = 0; i < returned; i++)
		{
			DWORD used = 0, prop_count = 0;
			EvtRender(NULL, events[i], EvtRenderEventXml, 0, NULL, &used, &prop_count);
			if (used > 0)
			{
				std::vector<wchar_t> buf(used / sizeof(wchar_t) + 1, 0);
				if (EvtRender(NULL, events[i], EvtRenderEventXml,
					(DWORD)(buf.size() * sizeof(wchar_t)), buf.data(), &used, &prop_count))
				{
					std::wstring xml(buf.data());

					std::wstring app_path = ExtractWerField(xml, L"AppPath");
					if (app_path.find(L"Karamelo.exe") == std::wstring::npos)
					{
						EvtClose(events[i]);
						continue;
					}

					// ISO 8601 UTC timestamps sort correctly as plain strings,
					// so no date parsing is needed to compare or track "newest".
					size_t tpos = xml.find(L"TimeCreated SystemTime='");
					if (tpos == std::wstring::npos) tpos = xml.find(L"TimeCreated SystemTime=\"");
					std::wstring time_str;
					if (tpos != std::wstring::npos)
					{
						tpos = xml.find(L"'", tpos);
						if (tpos == std::wstring::npos) tpos = xml.find(L"\"", xml.find(L"TimeCreated"));
						size_t qend = xml.find_first_of(L"'\"", tpos + 1);
						if (tpos != std::wstring::npos && qend != std::wstring::npos)
							time_str = xml.substr(tpos + 1, qend - tpos - 1);
					}
					char time_utf8[64] = { 0 };
					WideCharToMultiByte(CP_UTF8, 0, time_str.c_str(), -1, time_utf8, sizeof(time_utf8), NULL, NULL);

					if (!last_check.empty() && time_utf8 <= last_check)
					{
						EvtClose(events[i]);
						continue;
					}
					if (std::string(time_utf8) > newest_seen) newest_seen = time_utf8;

					std::wstring exc_code = ExtractWerField(xml, L"ExceptionCode");
					std::wstring mod_name = ExtractWerField(xml, L"ModuleName");
					std::wstring fault_offset = ExtractWerField(xml, L"FaultingOffset");

					char exc_utf8[32] = { 0 }, mod_utf8[128] = { 0 }, off_utf8[32] = { 0 };
					WideCharToMultiByte(CP_UTF8, 0, exc_code.c_str(), -1, exc_utf8, sizeof(exc_utf8), NULL, NULL);
					WideCharToMultiByte(CP_UTF8, 0, mod_name.c_str(), -1, mod_utf8, sizeof(mod_utf8), NULL, NULL);
					WideCharToMultiByte(CP_UTF8, 0, fault_offset.c_str(), -1, off_utf8, sizeof(off_utf8), NULL, NULL);

					if (lf)
					{
						fprintf(lf,
							"[ERROR] [CRASH-WER] %s codigo=%s modulo=%s offset=%s"
							" (relatorio do Windows - o processo morreu antes do nosso handler rodar)\n",
							time_utf8, exc_utf8, mod_utf8, off_utf8);
					}
				}
			}
			EvtClose(events[i]);
		}

		if (lf) fclose(lf);
	}

	EvtClose(hResults);

	if (newest_seen != last_check)
	{
		FILE* sf = fopen(state_path, "w");
		if (sf) { fputs(newest_seen.c_str(), sf); fclose(sf); }
	}
}

static void RenderFrame()
{
	if (!pixel_buffer) return;

	int theme_idx = MenuGetOsdTheme();
	if (theme_idx < 0 || theme_idx >= 6) theme_idx = 0;
	const ThemeColor& theme = THEMES[theme_idx];

	// Gameplay with nothing overlaid: scale the core framebuffer straight to
	// the window. Anything that needs the OSD layer falls through to the
	// 640x360 canvas path below, unchanged.
	g_use_present = false;
	g_osd_rect_valid = false;

	if (CoreIsRunning() && !CoreIsLoading())
	{
		RECT client;
		GetClientRect(g_hwnd, &client);
		int cw = client.right - client.left;
		int ch = client.bottom - client.top;

		if (EnsurePresentBuffer(cw, ch))
		{
			CoreRender(present_buffer, present_w, present_h, MenuGetAspectMode(), MenuGetFilterMode());
			g_use_present = true;

			if (!OsdIsEnabled())
			{
				if (CoreIsToastActive()) DrawToast(present_buffer, present_w, present_h, theme);
				return;
			}

			// The OSD card has soft shadow corners that let the picture behind
			// show through, so the small canvas still needs the game drawn on
			// it as a backdrop. Only the card's rectangle is blitted on top.
			CoreRender(pixel_buffer, CANVAS_WIDTH, CANVAS_HEIGHT, MenuGetAspectMode(), MenuGetFilterMode());
		}
	}

	if (CoreIsLoading())
	{
		// The core thread is busy extracting / opening the disc. Keep painting
		// so the window stays responsive instead of going grey.
		for (int y = 0; y < CANVAS_HEIGHT; y++)
			for (int x = 0; x < CANVAS_WIDTH; x++)
				pixel_buffer[y * CANVAS_WIDTH + x] = 0x00020308;

		static int spin = 0;
		spin++;
		const char* dots = (spin / 20) % 3 == 0 ? "." : ((spin / 20) % 3 == 1 ? ".." : "...");

		char line[64];
		snprintf(line, sizeof(line), Tr("CARREGANDO%s", "LOADING%s"), dots);
		DrawString((CANVAS_WIDTH - (int)strlen(line) * 8) / 2, CANVAS_HEIGHT / 2 - 4, line, theme.text_white);

		return;
	}

	if (CoreIsRunning())
	{
		// The core runs on its own thread; here we only present its framebuffer.
		if (!g_use_present)
			CoreRender(pixel_buffer, CANVAS_WIDTH, CANVAS_HEIGHT, MenuGetAspectMode(), MenuGetFilterMode());
	}
	else
	{
		int wall_mode = MenuGetWallpaperMode();

		static uint32_t custom_wall[CANVAS_WIDTH * CANVAS_HEIGHT] = { 0 };
		static int loaded_custom_mode = -1;

		if (wall_mode == 1) // TV Static Noise (From National MiSTer Screenshots!)
		{
			for (int i = 0; i < CANVAS_WIDTH * CANVAS_HEIGHT; i++)
			{
				uint32_t r = FastRand();
				uint8_t grain = (r & 0xFF) > 130 ? ((r >> 8) & 0xC0) : ((r >> 16) & 0x30);
				pixel_buffer[i] = (grain << 16) | (grain << 8) | grain;
			}
		}
		else if (wall_mode == 2) // 128 Parallax Stars
		{
			for (int i = 0; i < CANVAS_WIDTH * CANVAS_HEIGHT; i++)
			{
				pixel_buffer[i] = 0x00040710;
			}

			int star_count = 0;
			const StarPoint* stars = OsdGetStars(&star_count);
			for (int i = 0; i < star_count; i++)
			{
				int sx = stars[i].x;
				int sy = stars[i].y;
				if (sx >= 0 && sx < CANVAS_WIDTH && sy >= 0 && sy < CANVAS_HEIGHT)
				{
					uint8_t br = stars[i].brightness;
					uint32_t col = (br << 16) | (br << 8) | (br < 220 ? (br + 25) : 255);
					pixel_buffer[sy * CANVAS_WIDTH + sx] = col;
					if (stars[i].speed >= 3 && sx + 1 < CANVAS_WIDTH)
					{
						pixel_buffer[sy * CANVAS_WIDTH + sx + 1] = col;
					}
				}
			}
		}
		else if (wall_mode == 3) // Cyber Grid
		{
			for (int y = 0; y < CANVAS_HEIGHT; y++)
			{
				for (int x = 0; x < CANVAS_WIDTH; x++)
				{
					if (y > 180 && (y % 16 == 0 || (x + y * 2) % 32 == 0))
					{
						pixel_buffer[y * CANVAS_WIDTH + x] = 0x00006080;
					}
					else
					{
						pixel_buffer[y * CANVAS_WIDTH + x] = 0x00080814;
					}
				}
			}
		}
		else if (wall_mode >= 4) // Custom .raw wallpapers
		{
			if (wall_mode != loaded_custom_mode)
			{
				memset(custom_wall, 0, sizeof(custom_wall));
				const char* wall_path = MenuGetWallpaperCustomPath(wall_mode - 4);
				if (wall_path && wall_path[0])
				{
					FILE* fw = fopen(wall_path, "rb");
					if (fw)
					{
						size_t read_bytes = fread(custom_wall, sizeof(uint32_t), CANVAS_WIDTH * CANVAS_HEIGHT, fw);
						(void)read_bytes;
						fclose(fw);
					}
				}
				loaded_custom_mode = wall_mode;
			}
			memcpy(pixel_buffer, custom_wall, CANVAS_WIDTH * CANVAS_HEIGHT * sizeof(uint32_t));
		}
		else // None (Pure Deep Black)
		{
			for (int i = 0; i < CANVAS_WIDTH * CANVAS_HEIGHT; i++)
			{
				pixel_buffer[i] = 0x00000000;
			}
		}
	}

	// Drawn regardless of whether the core is running. A failed load never
	// reaches CoreIsRunning()==true, so gating this on that (as it used to be)
	// meant every failure - missing BIOS, unsupported format, absent core,
	// encrypted ROM - set a real toast message that was then never drawn: the
	// menu just silently reappeared over the wallpaper with no explanation.
	if (CoreIsToastActive())
	{
		DrawToast(pixel_buffer, CANVAS_WIDTH, CANVAS_HEIGHT, theme);
	}

	// Render Centered OSD Card + Floating Header
	if (OsdIsEnabled())
	{
		const uint8_t* osd = OsdGetBuffer();
		const uint8_t* invert_map = OsdGetInvertMap();
		int osd_lines = OsdGetSize();
		if (osd_lines <= 0) osd_lines = 15;

		const int OSD_ROW_H = 12;
		const int side_w = 18;
		int osd_w = 232;
		int osd_h = osd_lines * OSD_ROW_H;

		int ox = (CANVAS_WIDTH - osd_w) / 2;
		int hdr_h = 14;
		int gap = 12;
		int total_h = hdr_h + gap + osd_h;
		int hdr_y = (CANVAS_HEIGHT - total_h) / 2;
		int oy = hdr_y + hdr_h + gap;

		// Bounds of everything this block paints: floating header + card + 1px border.
		// WM_PAINT blits exactly this region over the native-res game.
		g_osd_rect.left   = ox - 2;
		g_osd_rect.top    = hdr_y - 2;
		g_osd_rect.right  = ox + osd_w + 2;
		g_osd_rect.bottom = oy + osd_h + 2;
		if (g_osd_rect.left < 0) g_osd_rect.left = 0;
		if (g_osd_rect.top < 0) g_osd_rect.top = 0;
		if (g_osd_rect.right > CANVAS_WIDTH) g_osd_rect.right = CANVAS_WIDTH;
		if (g_osd_rect.bottom > CANVAS_HEIGHT) g_osd_rect.bottom = CANVAS_HEIGHT;
		g_osd_rect_valid = true;

		// 1. Floating Header Outer Border (1px)
		for (int y = hdr_y - 1; y < hdr_y + hdr_h + 1; y++)
		{
			for (int x = ox - 1; x < ox + osd_w + 1; x++)
			{
				if (x >= 0 && x < CANVAS_WIDTH && y >= 0 && y < CANVAS_HEIGHT)
					pixel_buffer[y * CANVAS_WIDTH + x] = theme.border_out;
			}
		}

		// 2. Floating Header Background
		for (int y = hdr_y; y < hdr_y + hdr_h; y++)
		{
			for (int x = ox; x < ox + osd_w; x++)
			{
				if (x >= 0 && x < CANVAS_WIDTH && y >= 0 && y < CANVAS_HEIGHT)
					pixel_buffer[y * CANVAS_WIDTH + x] = theme.header_bg;
			}
		}

		// 3. Floating Header Text (Left: Karamelo, Right: Date/Time)
		int txt_y = hdr_y + (hdr_h - 8) / 2;
		DrawString(ox + 6, txt_y, APP_NAME, theme.header_txt);

		time_t now = time(NULL);
		struct tm* tm_now = localtime(&now);
		if (tm_now)
		{
			static const char* MONTHS_EN[] = { "Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec" };
			// The header date follows the menu language like every other text on screen.
			static const char* MONTHS_PT[] = { "Jan", "Fev", "Mar", "Abr", "Mai", "Jun", "Jul", "Ago", "Set", "Out", "Nov", "Dez" };
			const char* const* MONTHS = (MenuGetLanguage() == 1) ? MONTHS_EN : MONTHS_PT;

			char date_str[64];
			snprintf(date_str, sizeof(date_str), "%s %02d %02d:%02d",
				MONTHS[tm_now->tm_mon], tm_now->tm_mday,
				tm_now->tm_hour, tm_now->tm_min);
			int date_w = (int)strlen(date_str) * 8;
			int date_x = ox + osd_w - date_w - 6;
			int title_w = (int)strlen(APP_NAME) * 8;
			if (date_x > ox + 6 + title_w + 4)
			{
				DrawString(date_x, txt_y, date_str, theme.header_txt);
			}
		}

		// 4. Main OSD Card Outer Border (1px)
		for (int y = oy - 1; y < oy + osd_h + 1; y++)
		{
			for (int x = ox - 1; x < ox + osd_w + 1; x++)
			{
				if (x >= 0 && x < CANVAS_WIDTH && y >= 0 && y < CANVAS_HEIGHT)
					pixel_buffer[y * CANVAS_WIDTH + x] = theme.border_out;
			}
		}

		// 5. Main OSD Card Backgrounds (Left Sidebar + Rows)
		for (int y = oy; y < oy + osd_h; y++)
		{
			int rel_y = y - oy;
			int row = rel_y / OSD_ROW_H;
			bool is_row_inverted = (row < 32 && invert_map[row] != 0);

			for (int x = ox; x < ox + osd_w; x++)
			{
				int rel_x = x - ox;
				if (rel_x < side_w)
				{
					pixel_buffer[y * CANVAS_WIDTH + x] = theme.header_bg;
				}
				else if (rel_x == side_w)
				{
					pixel_buffer[y * CANVAS_WIDTH + x] = theme.border_out;
				}
				else
				{
					pixel_buffer[y * CANVAS_WIDTH + x] = is_row_inverted ? theme.header_bg : theme.menu_bg;
				}
			}
		}

		// 6. Vertical Title in Left Sidebar (Authentic MiSTer FPGA: 'M' at bottom, 'r' at top)
		const char* title = MenuGetTitle();
		if (!title || !*title) title = APP_NAME;
		int tlen = (int)strlen(title);
		int th = tlen * 8;
		int title_start_y = oy + (osd_h - th) / 2;
		int title_x = ox + (side_w - 8) / 2;
		for (int i = 0; i < tlen; i++)
		{
			// i = 0 ('M') at the bottom, i = tlen - 1 ('r') at the top
			int char_y = title_start_y + (tlen - 1 - i) * 8;
			DrawRotatedCharTo(pixel_buffer, CANVAS_WIDTH, CANVAS_HEIGHT, title_x, char_y, title[i], theme.header_txt);
		}

		// 7. Render Text Glyphs for Each Row
		for (int row = 0; row < osd_lines; row++)
		{
			int row_y = oy + row * OSD_ROW_H;
			int font_y = row_y + (OSD_ROW_H - 8) / 2;
			bool is_row_inverted = (row < 32 && invert_map[row] != 0);
			uint32_t text_col = is_row_inverted ? theme.menu_bg : theme.header_bg;
			int base_idx = row * 256;

			for (int c = 22; c < 256; c++)
			{
				int px = ox + side_w + 1 + (c - 22);
				if (px >= ox + side_w + 1 && px < ox + osd_w - 1)
				{
					uint8_t byte_val = osd[base_idx + c];
					for (int bit = 0; bit < 8; bit++)
					{
						bool is_glyph = is_row_inverted ? ((byte_val & (1 << bit)) == 0) : ((byte_val & (1 << bit)) != 0);
						if (is_glyph)
						{
							int py = font_y + bit;
							if (py >= 0 && py < CANVAS_HEIGHT)
							{
								pixel_buffer[py * CANVAS_WIDTH + px] = text_col;
							}
						}
					}
				}
			}
		}

		// Composite OSD directly into the offscreen present buffer if game is running.
		// This guarantees that WM_PAINT performs ONE single atomic BitBlt to the screen,
		// completely eliminating OSD menu flickering.
		if (g_use_present && h_present_dc && h_mem_dc && g_osd_rect_valid)
		{
			int sx = g_osd_rect.left;
			int sy = g_osd_rect.top;
			int sw = g_osd_rect.right - g_osd_rect.left;
			int sh = g_osd_rect.bottom - g_osd_rect.top;

			if (sw > 0 && sh > 0)
			{
				int dx = MulDiv(sx, present_w, CANVAS_WIDTH);
				int dy = MulDiv(sy, present_h, CANVAS_HEIGHT);
				int dw = MulDiv(sw, present_w, CANVAS_WIDTH);
				int dh = MulDiv(sh, present_h, CANVAS_HEIGHT);

				SetStretchBltMode(h_present_dc, COLORONCOLOR);
				StretchBlt(h_present_dc, dx, dy, dw, dh, h_mem_dc, sx, sy, sw, sh, SRCCOPY);
			}
		}
	}
}

// Hides the real Windows cursor for the whole app, not just gameplay: the
// OSD is a gamepad/keyboard menu with no mouse-driven controls of its own,
// so an OS arrow floating over it looked as out of place as it did doubled
// up over the DS/3DS stylus path's own on-screen touch indicator. Restored
// the moment another window takes focus. ShowCursor keeps an internal
// display counter, not a simple flag - calling it every frame in the same
// direction would decrement/increment it without bound, so this only calls
// it on the actual state transition.
static void SetCursorHidden(bool hidden)
{
	static bool s_hidden = false;
	if (hidden == s_hidden) return;
	ShowCursor(!hidden);
	s_hidden = hidden;
}

// Mouse as the DS/3DS stylus. Only while the left button is held and the
// cursor is over the picture, so it cannot interfere with anything else -
// and never while the OSD is up, where the mouse belongs to the menu.
static void PollMouseStylus()
{
	SetCursorHidden(GetForegroundWindow() == g_hwnd);

	if (!CoreIsRunning() || OsdIsEnabled()) { CoreSetPointer(0.0, 0.0, false); return; }
	if (GetForegroundWindow() != g_hwnd) { CoreSetPointer(0.0, 0.0, false); return; }

	// DualShock 4 / DualSense touchpad direct stylus
	bool tp_down = false;
	float tp_x = 0.0f, tp_y = 0.0f, tp_p = 0.0f;
	if (GamepadGetTouchpadFinger(0, 0, &tp_down, &tp_x, &tp_y, &tp_p) && tp_down)
	{
		CoreSetPointerDirect((double)tp_x, (double)tp_y, true);
		return;
	}

	POINT pt;
	if (!GetCursorPos(&pt) || !ScreenToClient(g_hwnd, &pt)) return;

	RECT client;
	if (!GetClientRect(g_hwnd, &client)) return;
	if (client.right <= 0 || client.bottom <= 0) return;

	const bool down = (GetAsyncKeyState(VK_LBUTTON) & 0x8000) != 0;
	CoreSetPointer((double)pt.x / (double)client.right,
	               (double)pt.y / (double)client.bottom, down);
}

static WORD s_prev_pad_buttons = 0;
static int s_prev_dpad_dir = 0; // 0=none, 1=up, 2=down, 3=left, 4=right
static DWORD s_dpad_first_press_tick = 0;
static DWORD s_dpad_last_repeat_tick = 0;
static bool s_prev_osd_enabled = false;
static DWORD s_pad_seen_tick[4] = {}; // when each slot appeared, 0 while it is empty

static void PollGamepad()
{
	static bool s_dsu_active = false;
	const bool want_dsu = MenuGetDsuEnabled();
	if (want_dsu && !s_dsu_active)
		s_dsu_active = DsuClientInit("127.0.0.1", 26760);
	else if (!want_dsu && s_dsu_active)
	{
		DsuClientShutdown();
		s_dsu_active = false;
	}
	if (s_dsu_active) DsuClientPoll();
	// Any connected pad drives the menu. Which one gets slot 0 depends on what Windows
	// found first, so after a restart the pad in the player's hands could be slot 1
	// and the menu did not react to it. Who plays as whom in a game is decided elsewhere.
	XINPUT_STATE state;
	ZeroMemory(&state, sizeof(XINPUT_STATE));
	bool any_pad = false;
	WORD settling_buttons = 0;
	for (int slot = 0; slot < 4; slot++)
	{
		XINPUT_STATE one;
		ZeroMemory(&one, sizeof(one));
		if (!GamepadGetState(slot, &one))
		{
			s_pad_seen_tick[slot] = 0;
			continue;
		}
		any_pad = true;
		state.Gamepad.wButtons |= one.Gamepad.wButtons;
		// A pad reads as all released until its first report arrives, so a button already
		// down when it connects looks like a fresh press. That confirmed the first item of
		// the menu by itself and opened Favoritos. Nothing counts until the pad has settled.
		const DWORD tick = GetTickCount();
		if (!s_pad_seen_tick[slot]) s_pad_seen_tick[slot] = tick ? tick : 1;
		if (tick - s_pad_seen_tick[slot] < 500) settling_buttons |= one.Gamepad.wButtons;
		if (abs((int)one.Gamepad.sThumbLX) > abs((int)state.Gamepad.sThumbLX)) state.Gamepad.sThumbLX = one.Gamepad.sThumbLX;
		if (abs((int)one.Gamepad.sThumbLY) > abs((int)state.Gamepad.sThumbLY)) state.Gamepad.sThumbLY = one.Gamepad.sThumbLY;
		// The triggers too: the menu pages and jumps by letter on them (an 8BitDo M30
		// sends its R shoulder and C as LT / RT), and they were left at zero here.
		if (one.Gamepad.bLeftTrigger > state.Gamepad.bLeftTrigger) state.Gamepad.bLeftTrigger = one.Gamepad.bLeftTrigger;
		if (one.Gamepad.bRightTrigger > state.Gamepad.bRightTrigger) state.Gamepad.bRightTrigger = one.Gamepad.bRightTrigger;
	}

	if (any_pad)
	{
		WORD wButtons = state.Gamepad.wButtons;
		SHORT sThumbY = state.Gamepad.sThumbLY;
		SHORT sThumbX = state.Gamepad.sThumbLX;

		int deadzone_val = (MenuGetDeadzone() * 32767) / 100;
		DWORD now = GetTickCount();

		bool osd_now = OsdIsEnabled();
		if (osd_now != s_prev_osd_enabled)
		{
			s_prev_osd_enabled = osd_now;
			s_prev_pad_buttons = wButtons; // Acknowledge button state upon open/close transition
			s_prev_dpad_dir = 0;
		}

		WORD wPressed = wButtons & ~(s_prev_pad_buttons | settling_buttons);
		s_prev_pad_buttons = wButtons;

		bool guide_now = false;
		for (int slot = 0; slot < 4; slot++)
		{
			if (GamepadGetGuideButton(slot)) guide_now = true;
		}
		// Guide/Home opens the menu only when tapped on its own, on release. Pads
		// with a turbo in their firmware set it with "hold a button + press the
		// turbo key", and an 8BitDo M30 sends that key as Guide - so the turbo
		// combo opened the menu over the game. Any other button (or trigger) down
		// while Guide is held makes it a combo, not a menu request.
		static bool s_prev_guide = false;
		static bool s_guide_combo = false;
		const bool others_down = state.Gamepad.wButtons != 0 ||
			state.Gamepad.bLeftTrigger > 50 || state.Gamepad.bRightTrigger > 50;
		if (guide_now && !s_prev_guide) s_guide_combo = others_down;
		else if (guide_now && others_down) s_guide_combo = true;
		// A pad's own turbo switching on/off, shown as a toast.
		MenuPadTurboWatch((unsigned)state.Gamepad.wButtons |
			(state.Gamepad.bLeftTrigger > 50 ? 0x0400u : 0u) |   // PAD_BTN_LT
			(state.Gamepad.bRightTrigger > 50 ? 0x0800u : 0u),   // PAD_BTN_RT
			(unsigned)GetTickCount());
		bool guide_pressed = !guide_now && s_prev_guide && !s_guide_combo;
		s_prev_guide = guide_now;
		if (settling_buttons != 0) guide_pressed = false;

		int toggle_mode = MenuGetPadMenuToggle();
		bool trigger_toggle = false;
		if ((toggle_mode == 0 || toggle_mode == 2) && guide_pressed)
		{
			trigger_toggle = true;
		}
		if ((toggle_mode == 0 || toggle_mode == 1) &&
		    (wButtons & XINPUT_GAMEPAD_START) && (wButtons & XINPUT_GAMEPAD_BACK))
		{
			if ((wPressed & (XINPUT_GAMEPAD_START | XINPUT_GAMEPAD_BACK)) != 0)
			{
				trigger_toggle = true;
			}
		}
		if (toggle_mode == 3 &&
		    (wButtons & XINPUT_GAMEPAD_LEFT_THUMB) && (wButtons & XINPUT_GAMEPAD_RIGHT_THUMB))
		{
			if ((wPressed & (XINPUT_GAMEPAD_LEFT_THUMB | XINPUT_GAMEPAD_RIGHT_THUMB)) != 0)
			{
				trigger_toggle = true;
			}
		}

		if (osd_now)
		{
			// Menu Navigation:
			// Shoulders and triggers: page and letter jumps (MenuPadShoulders).
			MenuPadShoulders((unsigned)wButtons |
				(state.Gamepad.bLeftTrigger > 50 ? 0x0400u : 0u) |   // PAD_BTN_LT
				(state.Gamepad.bRightTrigger > 50 ? 0x0800u : 0u),   // PAD_BTN_RT
				(unsigned)now);

			// Action buttons (Edge-triggered on press down only, never repeating while held)
			if (trigger_toggle || (wPressed & XINPUT_GAMEPAD_START))
			{
				MenuProcessKey(KEY_MENU_TOGGLE);
			}
			// A only: X sits right above A on a 6-button pad, and confirming with it
			// started games by accident.
			else if (wPressed & XINPUT_GAMEPAD_A)
			{
				MenuProcessKey(KEY_SELECT);
			}
			else if (wPressed & XINPUT_GAMEPAD_B)
			{
				MenuProcessKey(KEY_BACKSPACE);
			}
			else if (wPressed & XINPUT_GAMEPAD_Y)
			{
				MenuProcessKey(KEY_INFO);
			}

			// Directional navigation (D-Pad and Left Analog Stick)
			int cur_dir = 0;
			if ((wButtons & XINPUT_GAMEPAD_DPAD_UP) || (sThumbY > deadzone_val)) cur_dir = 1;
			else if ((wButtons & XINPUT_GAMEPAD_DPAD_DOWN) || (sThumbY < -deadzone_val)) cur_dir = 2;
			else if ((wButtons & XINPUT_GAMEPAD_DPAD_LEFT) || (sThumbX < -deadzone_val)) cur_dir = 3;
			else if ((wButtons & XINPUT_GAMEPAD_DPAD_RIGHT) || (sThumbX > deadzone_val)) cur_dir = 4;

			if (cur_dir != 0)
			{
				bool fire = false;
				if (cur_dir != s_prev_dpad_dir)
				{
					fire = true;
					s_dpad_first_press_tick = now;
					s_dpad_last_repeat_tick = now;
				}
				else if (unsigned every = MenuRepeatInterval((unsigned)(now - s_dpad_first_press_tick));
				         every && now - s_dpad_last_repeat_tick >= every)
				{
					fire = true;
					s_dpad_last_repeat_tick = now;
				}

				if (fire)
				{
					if (cur_dir == 1) MenuProcessKey(KEY_UP);
					else if (cur_dir == 2) MenuProcessKey(KEY_DOWN);
					else if (cur_dir == 3) MenuProcessKey(KEY_LEFT);
					else if (cur_dir == 4) MenuProcessKey(KEY_RIGHT);
				}
			}
			s_prev_dpad_dir = cur_dir;
		}
		else if (CoreIsRunning())
		{
			// Quick Save / Load via Gamepad: Select + R1 (Save), Select + L1 (Load)
			if ((wButtons & XINPUT_GAMEPAD_BACK) && (wPressed & XINPUT_GAMEPAD_RIGHT_SHOULDER))
			{
				CoreSaveState(CoreGetSelectedSlot());
			}
			else if ((wButtons & XINPUT_GAMEPAD_BACK) && (wPressed & XINPUT_GAMEPAD_LEFT_SHOULDER))
			{
				CoreLoadState(CoreGetSelectedSlot());
			}
			else if (trigger_toggle)
			{
				MenuProcessKey(KEY_MENU_TOGGLE);
			}
		}
		else
		{
			// Dashboard with menu hidden: toggle menu back on
			if (trigger_toggle)
			{
				MenuProcessKey(KEY_MENU_TOGGLE);
			}
		}
	}
	else
	{
		s_prev_pad_buttons = 0;
		s_prev_dpad_dir = 0;
	}
}

// dev-sdl3: the window is now created by SDL3, which installs its own
// internal WndProc - this app no longer registers one of its own. SDL runs
// this hook for every raw Windows message before its own processing (see
// SDL_SetWindowsMessageHook in WinMain), which is the supported way to keep
// exactly this switch-statement's worth of custom handling working
// unmodified. The bool return replaces "return 0 to say handled" (false =
// drop it here, matching every explicit `return 0/1` case below) vs.
// "return DefWindowProc" (true = let SDL's own default handling continue).
static void BlitToDc(HDC hdc, HWND hwnd)
{
	RECT client;
	GetClientRect(hwnd, &client);

	// With the chat panel on, the frame and the panel are put together off screen.
	// Drawn straight to the window, the frame wiped the panel every time, and it
	// flickered for as long as it was open. Without it, this extra copy is not needed.
	static HDC s_compose_dc = NULL;
	static HBITMAP s_compose_bmp = NULL;
	static HGDIOBJ s_compose_old = NULL;
	static int s_compose_w = 0, s_compose_h = 0;
	HDC target = hdc;
	if (hwnd == g_hwnd && DesktopChatOverlayHasContent())
	{
		if (!s_compose_dc) s_compose_dc = CreateCompatibleDC(hdc);
		if (s_compose_dc && (!s_compose_bmp || s_compose_w != client.right || s_compose_h != client.bottom))
		{
			HBITMAP bmp = CreateCompatibleBitmap(hdc, client.right, client.bottom);
			if (bmp)
			{
				HGDIOBJ prev = SelectObject(s_compose_dc, bmp);
				if (!s_compose_old) s_compose_old = prev;
				if (s_compose_bmp) DeleteObject(s_compose_bmp);
				s_compose_bmp = bmp;
				s_compose_w = client.right;
				s_compose_h = client.bottom;
			}
		}
		if (s_compose_dc && s_compose_bmp) target = s_compose_dc;
	}

	SetStretchBltMode(target, COLORONCOLOR);

	if (g_use_present && h_present_dc)
	{
		if (present_w == client.right && present_h == client.bottom)
			BitBlt(target, 0, 0, client.right, client.bottom, h_present_dc, 0, 0, SRCCOPY);
		else
			StretchBlt(target, 0, 0, client.right, client.bottom,
				h_present_dc, 0, 0, present_w, present_h, SRCCOPY);
	}
	else
	{
		StretchBlt(
			target, 0, 0, client.right, client.bottom,
			h_mem_dc, 0, 0, CANVAS_WIDTH, CANVAS_HEIGHT,
			SRCCOPY
		);
	}

	if (hwnd == g_hwnd)
	{
		DesktopChatRenderOverlayWin32((void*)target, client.right, client.bottom);
	}
	if (target != hdc)
		BitBlt(hdc, 0, 0, client.right, client.bottom, target, 0, 0, SRCCOPY);
}

// dev-sdl3: PresentFrame calls this directly, once per frame, instead of the
// old InvalidateRect(hwnd)+UpdateWindow(hwnd) pair. UpdateWindow sends
// WM_PAINT straight to the window's WNDPROC, bypassing the message queue
// entirely (that is its documented, intentional behavior) - which meant it
// never passed through SDL_SetWindowsMessageHook at all, since that hook
// only fires for messages SDL's own pump actually retrieves from the queue.
// The window rendered solid black until this was found: PresentFrame kept
// running every frame with no crash and nothing in the log to explain it,
// because internally nothing WAS wrong - the paint code the whole rest of
// the frame's work was building towards simply never ran.
//
// GetDC/ReleaseDC, not BeginPaint/EndPaint: BeginPaint clips the returned DC
// to whatever the currently-pending invalid region happens to be, which can
// be empty outside of actually handling a real WM_PAINT - drawing would
// silently be clipped away instead of erroring. WM_PAINT's own case below,
// which IS a real response to that message, still uses BeginPaint/EndPaint
// correctly.
static void PaintNow(HWND hwnd)
{
	HDC hdc = GetDC(hwnd);
	if (!hdc) return;
	BlitToDc(hdc, hwnd);
	ReleaseDC(hwnd, hdc);
}

static bool SdlWindowsMsgHook(void* userdata, MSG* msg_ptr)
{
	(void)userdata;
	HWND hwnd = msg_ptr->hwnd;
	UINT msg = msg_ptr->message;
	WPARAM wParam = msg_ptr->wParam;
	LPARAM lParam = msg_ptr->lParam;

	if (TrayManagerHandleWin32Message(hwnd, msg, wParam, lParam))
	{
		return false;
	}

	// Never intercept messages aimed at auxiliary windows (such as the native
	// Steam/Battle.net-style Karamelo Social & Chat window).
	if (hwnd != g_hwnd)
	{
		return true;
	}

	// Bit 30: the key was already down - this WM_KEYDOWN is auto-repeat.
	// Holding F2 used to save the state over and over (F4 kept reloading it,
	// F9 filled screenshots/, F12 flickered the menu open and shut), so the
	// one-shot hotkeys only act on the first press. Menu arrows still repeat.
	const bool key_repeat = (lParam & (1 << 30)) != 0;

	switch (msg)
	{
	// Windows posts WM_SYSKEYDOWN, not WM_KEYDOWN, for any key pressed while
	// ALT is held down - Alt+Enter included. The check below lived inside
	// "case WM_KEYDOWN:" since long before this SDL3 branch (confirmed back
	// to this file's earliest committed version), so it could never have
	// fired: this is a pre-existing, unrelated bug this pass happened to
	// catch while testing fullscreen toggling, not a regression from the
	// SDL3 migration. Only VK_RETURN is handled here - everything else falls
	// through to `return true` so Alt+F4, Alt+Space (system menu) and F10
	// keep working exactly as Windows expects.
	case WM_SYSKEYDOWN:
		if (wParam == VK_RETURN && (GetKeyState(VK_MENU) & 0x8000) && !key_repeat)
		{
			ToggleFullscreen(hwnd);
			return false;
		}
		if (wParam == VK_F10 && !(GetKeyState(VK_MENU) & 0x8000) && !key_repeat)
		{
			if (GetKeyState(VK_SHIFT) & 0x8000)
				DesktopChatToggleWindow();
			else if (!CoreGameUsesKeyboard() || DesktopChatIsOverlayVisible())
				DesktopChatToggleOverlay();
			InvalidateRect(hwnd, NULL, FALSE);
			return false;
		}
		return true;

	case WM_KEYDOWN:
		if ((wParam == VK_RETURN && (GetKeyState(VK_MENU) & 0x8000)) || wParam == VK_F11)
		{
			if (!key_repeat) ToggleFullscreen(hwnd);
			return 0;
		}

		if (wParam == VK_F10)
		{
			if (!key_repeat)
			{
				if (GetKeyState(VK_SHIFT) & 0x8000)
					DesktopChatToggleWindow();
				else if (!CoreGameUsesKeyboard() || DesktopChatIsOverlayVisible())
					DesktopChatToggleOverlay();
			}
			InvalidateRect(hwnd, NULL, FALSE);
			return false;
		}

		if (wParam == VK_F12)
		{
			if (!key_repeat) MenuProcessKey(KEY_MENU_TOGGLE);
		}
		else if (CoreIsRunning() && !OsdIsEnabled() && !key_repeat)
		{
			// F12 only. Esc and Tab used to open the OSD here too, which meant a
			// game never saw them: pressing Esc in Doom under DOSBox opened our
			// menu instead of the game's. They are ordinary keys during play.
			// Esc still closes the OSD once it is open - there the game is not
			// reading input anyway.
			if (wParam == VK_F5 || wParam == VK_F2) // Quick Save State
			{
				CoreSaveState(CoreGetSelectedSlot());
			}
			else if (wParam == VK_F8 || wParam == VK_F4) // Quick Load State
			{
				CoreLoadState(CoreGetSelectedSlot());
			}
			else if (wParam == VK_F6) // Previous State Slot
			{
				int s = (CoreGetSelectedSlot() + 9) % 10;
				CoreSetSelectedSlot(s);
			}
			else if (wParam == VK_F7) // Next State Slot
			{
				int s = (CoreGetSelectedSlot() + 1) % 10;
				CoreSetSelectedSlot(s);
			}
			else if (wParam == VK_F9) // Quick Screenshot
			{
				CoreTakeScreenshot();
			}
		}
		else if (OsdIsEnabled())
		{
			switch (wParam)
			{
			case VK_UP: MenuProcessKey(KEY_UP); break;
			case VK_DOWN: MenuProcessKey(KEY_DOWN); break;
			case VK_LEFT: MenuProcessKey(KEY_LEFT); break;
			case VK_RIGHT: MenuProcessKey(KEY_RIGHT); break;
			case VK_PRIOR: MenuProcessKey(KEY_PAGEUP); break;
			case VK_NEXT: MenuProcessKey(KEY_PAGEDOWN); break;
			case VK_HOME: MenuProcessKey(KEY_HOME); break;
			case VK_END: MenuProcessKey(KEY_END); break;
			case VK_RETURN:
			case VK_SPACE: MenuProcessKey(KEY_SELECT); break;
			case VK_ESCAPE:
			MenuProcessKey(KEY_CANCEL); break;
			case VK_BACK: MenuProcessKey(KEY_BACKSPACE); break;
			case VK_F2:
			case VK_INSERT: MenuProcessKey(KEY_INFO); break;
			case VK_TAB: MenuProcessKey(KEY_MENU_TOGGLE); break;
			default:
				if ((wParam >= 'A' && wParam <= 'Z') || (wParam >= '0' && wParam <= '9'))
				{
					MenuJumpToLetter((char)wParam);
				}
				else if (wParam >= VK_NUMPAD0 && wParam <= VK_NUMPAD9)
				{
					MenuJumpToLetter((char)('0' + (wParam - VK_NUMPAD0)));
				}
				break;
			}
		}
		InvalidateRect(hwnd, NULL, FALSE);
		return false;

	case WM_KEYUP:
		// Nothing to do: the core thread samples the keyboard directly with
		// GetAsyncKeyState, so key-up needs no bookkeeping here.
		return false;

	case WM_PAINT:
	{
		// The frame-loop-driven redraw (PresentFrame, every frame) uses
		// PaintNow()/GetDC below instead of InvalidateRect+UpdateWindow - see
		// the comment on PaintNow for why. This case only remains to answer a
		// genuine OS-driven repaint request (another window dragged over
		// ours, restoring from minimize), which arrives as a real queued
		// message and so still reaches this hook normally; BeginPaint/
		// EndPaint is correct here specifically because it IS responding to
		// an actual WM_PAINT.
		PAINTSTRUCT ps;
		HDC hdc = BeginPaint(hwnd, &ps);
		BlitToDc(hdc, hwnd);
		EndPaint(hwnd, &ps);
		return false;
	}

	case WM_ERASEBKGND:
		// Dropping the message entirely (false) is the hook-model equivalent
		// of a WndProc returning nonzero here: either way, nothing ever
		// erases the background before WM_PAINT draws over it, which is the
		// whole point - it avoids the visible flicker a real erase causes.
		return false;
	}

	// Every other message (WM_DESTROY included - SDL's own handling of it is
	// what generates SDL_EVENT_QUIT on the last window closing, watched for
	// in WinMain's loop) continues on to SDL's default processing.
	return true;
}

static void PresentFrame(HWND hwnd)
{
	// A load that ended without a running core failed; bring the menu back so
	// the user is not left staring at the wallpaper.
	static bool was_busy = false;
	CoreServiceZeeboWheel();
	bool busy = CoreIsLoading() || CoreIsRunning();
	if (was_busy && !busy && !OsdIsEnabled()) OsdEnable();
	was_busy = busy;

	MenuRun();
	if (MenuIsQuitRequested())
	{
		PostMessage(hwnd, WM_CLOSE, 0, 0);
		return;
	}
	RenderFrame();

	PaintNow(hwnd);
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow)
{
	(void)hPrevInstance;


	SetUnhandledExceptionFilter(CrashHandler);

	// bios/, cores/, saves/, wallpapers/ and the log are all opened by relative
	// path, so the working directory has to be the executable's own folder.
	// Launched from a shortcut or another drive, none of them resolved.
	{
		char exe_path[MAX_PATH];
		DWORD n = GetModuleFileNameA(NULL, exe_path, MAX_PATH);
		if (n > 0 && n < MAX_PATH)
		{
			char* slash = strrchr(exe_path, '\\');
			if (slash)
			{
				*slash = '\0';
				SetCurrentDirectoryA(exe_path);
			}
		}
	}

	bool is_cli_mode = false;
	for (int i = 1; i < __argc; i++)
	{
		if (__argv[i] && __argv[i][0] == '-' && __argv[i][1] == '-')
		{
			is_cli_mode = true;
			break;
		}
	}
	if (is_cli_mode)
	{
		CrashReporterSetTransientDisable(true);
		TelemetrySetTransientDisable(true);
	}

	CrashReporterInit();
	TelemetryInit();
	CheckWindowsCrashReportsOnStartup();
	if (!is_cli_mode)
	{
		CrashReporterCheckAndDispatch();
		TelemetrySendHeartbeat();
	}

	// Root cause of a real crash: SDL_Init(SDL_INIT_VIDEO) registers a Win32
	// window class named "SDL_app" (SDL's own hardcoded default) under
	// GetModuleHandle(NULL) - which always resolves to THIS EXE's module
	// handle, even when the call originates inside a loaded DLL. gopher64
	// links its own, entirely separate, statically-linked copy of SDL3, and
	// when it calls its own SDL_Init(SDL_INIT_VIDEO) on the core thread
	// during retro_load_game(), it tries to register that exact same
	// (class name, hInstance) pair again. RegisterClassEx fails
	// (ERROR_CLASS_ALREADY_EXISTS) - and SDL's own WIN_CreateDevice()
	// ignores that failure's return value, leaving gopher64's copy of
	// SDL_Appname NULL. Its later SDL_CreateWindow(..., SDL_Appname, ...)
	// then fails with ERROR_INVALID_PARAMETER ("Parametro incorreto"),
	// panicking gopher64's Rust side. Registering our OWN class under a
	// name other than the default here, before SDL_Init ever runs, means
	// gopher64's later default "SDL_app" registration is the only one
	// under that name and succeeds cleanly instead of colliding with ours.
	SDL_RegisterApp("KarameloSDL", 0, NULL);

	// dev-sdl3 smoke test: confirms the statically-linked SDL3 build actually
	// initializes inside this exe before any of the real Win32 windowing/
	// input/audio code is touched. Nothing downstream depends on this yet.
	{
		FILE* lf = fopen("karamelo.log", "a");
		// Keep reading gamepads even when another window has focus (Alt+Tab).
		// Keyboard and mouse input remain gated by foreground focus in core_runner.cpp.
		SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
		// Hot swap notices ("8BitDo agora e P1") on screen, queued so they don't clobber startup/RA toasts.
		GamepadSetNoticeCallback([](const char* message) { CoreQueueToast(message, 150); });
		if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD | SDL_INIT_AUDIO))
		{
			if (lf) fprintf(lf, "[INFO] [SDL3] inicializado, versao=%d\n", SDL_GetVersion());
		}
		else if (lf)
		{
			fprintf(lf, "[ERROR] [SDL3] SDL_Init falhou: %s\n", SDL_GetError());
		}
		if (lf) fclose(lf);
	}

	// Headless port install: "Karamelo.exe --install-port <id>" downloads
	// and extracts a known port and exits, before any window is created, so
	// ports/ can be pre-populated (packaging, CI, or just getting ahead of a
	// slow download) without touching the menu UI at all.
	if (__argc > 2 && _stricmp(__argv[1], "--install-port") == 0)
	{
		PortInit();
		std::string install_error;
		bool ok = PortInstallOnly(__argv[2], install_error);
		FILE* lf = fopen("karamelo.log", "a");
		if (lf)
		{
			fprintf(lf, "[INFO] [PORT-INSTALL] %s -> %s%s%s\n", __argv[2],
				ok ? "OK" : "FALHOU", install_error.empty() ? "" : ": ", install_error.c_str());
			fclose(lf);
		}
		return ok ? 0 : 1;
	}

	// Headless Xbox 360 dump preparation: "Karamelo.exe --prepare-port <id>"
	// installs the port if needed and then does what the menu does right
	// before the first launch of an Xbox 360 recomp - extracts the user's ISO
	// from roms/Xbox360/ and builds basefile.exe/_uncrypted.xex, checked
	// against the digests the installed recomp enforces. Details go to
	// karamelo.log ([PORT-X360] lines).
	if (__argc > 2 && _stricmp(__argv[1], "--prepare-port") == 0)
	{
		PortInit();
		std::string prep_error;
		bool ok = PortPrepareOnly(__argv[2], prep_error);
		FILE* lf = fopen("karamelo.log", "a");
		if (lf)
		{
			fprintf(lf, "[INFO] [PORT-PREPARE] %s -> %s%s%s\n", __argv[2],
				ok ? "OK" : "FALHOU", prep_error.empty() ? "" : ": ", prep_error.c_str());
			fclose(lf);
		}
		return ok ? 0 : 1;
	}

	// Headless end-to-end test: "Karamelo.exe --launch-port <id>" calls
	// PortLaunch() exactly the way the "Ports & Recomp" menu entry does -
	// download-if-needed, then launch - and pumps PortPumpPendingLaunch()
	// itself since there is no window/message loop running yet to do it.
	// Exists to exercise that exact call path (including the background
	// install thread and the pending-launch handoff) without needing the
	// menu UI at all, since driving the actual menu risks stealing input
	// focus from whatever else is running on the machine.
	if (__argc > 2 && _stricmp(__argv[1], "--launch-port") == 0)
	{
		PortInit();
		bool started = PortLaunch(__argv[2]);
		FILE* lf = fopen("karamelo.log", "a");

		DWORD waited_ms = 0;
		while (started && !PortIsRunning() && waited_ms < 180000)
		{
			PortPumpPendingLaunch();
			Sleep(200);
			waited_ms += 200;
		}

		if (lf)
		{
			fprintf(lf, "[INFO] [PORT-LAUNCH-TEST] %s -> PortLaunch()=%s running_after_wait=%s (%lums)\n",
				__argv[2], started ? "true" : "false", PortIsRunning() ? "true" : "false", waited_ms);
			fclose(lf);
		}
		return (started && PortIsRunning()) ? 0 : 1;
	}

	// Diagnostic-only: logs what PortGetAvailableList() actually resolved for
	// every known port (id, exe path, installed state) and exits. Exists so
	// the executable-picking logic can be checked against real downloaded
	// files without spawning a game or going through the menu.
	// "Karamelo.exe --dump-port-catalog <file>": the Ports & Recomp catalog
	// this binary loaded, written as JSON (see port_catalog.h).
	if (__argc > 2 && _stricmp(__argv[1], "--dump-port-catalog") == 0)
	{
		return PortDumpCatalog(__argv[2]) ? 0 : 1;
	}

	if (__argc > 1 && _stricmp(__argv[1], "--list-ports") == 0)
	{
		PortInit();
		FILE* lf = fopen("karamelo.log", "a");
		if (lf)
		{
			for (const auto& p : PortGetAvailableList())
			{
				fprintf(lf, "[INFO] [PORT-LIST] %s installed=%d exe=%s\n",
					p.id.c_str(), p.is_installed ? 1 : 0, p.exe_path.c_str());
			}
			fclose(lf);
		}
		return 0;
	}

	// Headless core lifecycle smoke test: "Karamelo.exe --core-selftest
	// <core.dll> <rom_path>" loads a core+ROM through the exact same
	// CoreRequestLoad()/CoreShutdown() path the menu uses, with no window or
	// message loop needed - the core thread's own run loop and timers are
	// self-contained. Exists to exercise (and time) the crash-recovery path
	// in CoreShutdown()/RecoverAfterKilledCore() against a real hung core
	// DLL, and to confirm the engine can still load a *different* core
	// afterward instead of staying wedged - without needing to reproduce a
	// real core hang by hand.
	// "--netplay-selftest host|guest <core> <rom> <ip> <port> <frames> <result>":
	// see tools/test_netplay.ps1.
	// "--social-selftest a|b <chat port> <result>" and "--voice-selftest <port>
	// <seconds> <result>": see tools/test_social.ps1.
	if (__argc > 6 && strcmp(__argv[1], "--internet-chat-selftest") == 0)
	{
		int r = InternetChatSelfTest(__argv[2], __argv[3], __argv[4], atoi(__argv[5]), __argv[6]);
		TerminateProcess(GetCurrentProcess(), (UINT)r);
		return r;
	}
	if (__argc > 4 && _stricmp(__argv[1], "--social-selftest") == 0)
	{
		int r = SocialSelfTest(__argv[2], atoi(__argv[3]), 55435, __argv[4]);
		TerminateProcess(GetCurrentProcess(), (UINT)r);
		return r;
	}
	if (__argc > 4 && _stricmp(__argv[1], "--voice-selftest") == 0)
	{
		SDL_Init(SDL_INIT_AUDIO);
		int r = VoiceSelfTest(atoi(__argv[2]), atoi(__argv[3]), __argv[4]);
		TerminateProcess(GetCurrentProcess(), (UINT)r);
		return r;
	}
	if (__argc > 8 && _stricmp(__argv[1], "--netplay-selftest") == 0)
	{
		HwIsAvailable();
		HwReleaseCurrent();
		VkHwIsAvailable();
		D3D11HwIsAvailable();
		g_main_thread_id = GetCurrentThreadId();
	MenuInit();
		int r = NetplaySelfTest(__argv[2], __argv[3], __argv[4], __argv[5], atoi(__argv[6]), (unsigned)atoi(__argv[7]), __argv[8]);
		TerminateProcess(GetCurrentProcess(), (UINT)r);
		return r;
	}

	if (__argc > 3 && _stricmp(__argv[1], "--core-selftest") == 0)
	{
		CoreUseSelfTestSaves();
		FILE* lf = fopen("karamelo.log", "a");
		auto log = [&](const char* fmt, ...) {
			if (!lf) return;
			va_list ap; va_start(ap, fmt);
			fprintf(lf, "[INFO] [CORE-SELFTEST] ");
			vfprintf(lf, fmt, ap);
			fprintf(lf, "\n");
			va_end(ap);
			fflush(lf);
		};

		// --driver N em qualquer posicao: 0=Auto 1=OpenGL 2=Vulkan 3=DirectX 11
		// 4=Software. Sem ele o autoteste roda no padrao Auto, que nao e o que
		// o jogador tem configurado - e foi assim que a bateria passou meses
		// sem nunca exercitar Vulkan nem DirectX 11 em core nenhum.
		// The flag and its value are taken out of the positional list. They
		// used to stay in it, so "--core-selftest core rom --driver 2" read
		// "--driver"/"2" as the recovery-check core and ROM and reported FAIL
		// for a load that had worked.
		std::vector<const char*> pos;
		bool input_probe = false;
		std::string type_text;   // --type-text
		int run_seconds = 0;   // --run-seconds N: keep the game running N s before shutdown
		double min_fps = 0.0;  // --min-fps F: fail if sustained FPS during run_seconds is below F
		long max_underruns = -1; // --max-underruns N: fail if audio underruns during run_seconds exceed N
		std::vector<std::string> opts_later;   // --opt-later key=value: set mid-game (see below)
		bool want_screenshot = false;
		int probe_delay_ms = 1500;
		for (int i = 2; i < __argc; i++)
		{
			if (_stricmp(__argv[i], "--input-probe") == 0)
			{
				input_probe = true;
				continue;
			}
			if (_stricmp(__argv[i], "--type-text") == 0 && i + 1 < __argc)
			{
				// Typed after --probe-delay seconds, one key at a time; "\\n" is Enter.
				type_text = __argv[++i];
				for (size_t at; (at = type_text.find("\\n")) != std::string::npos; ) type_text.replace(at, 2, "\n");
				continue;
			}
			if (_stricmp(__argv[i], "--probe-delay") == 0 && i + 1 < __argc)
			{
				// Seconds of play before the presses: a disc system (FM Towns) is still
				// booting a second after the first frame and reads no input yet.
				probe_delay_ms = atoi(__argv[++i]) * 1000;
				continue;
			}
			// --opt key=value: a core option set before the load, as if the
			// player had chosen it (melonds_opengl_renderer=enabled, ...).
			if (_stricmp(__argv[i], "--opt") == 0 && i + 1 < __argc)
			{
				std::string kv = __argv[++i];
				const size_t eq = kv.find('=');
				if (eq != std::string::npos)
				{
					CoreSetOption(kv.substr(0, eq).c_str(), kv.substr(eq + 1).c_str());
					log("opcao forcada: %s", kv.c_str());
				}
				continue;
			}
			if (_stricmp(__argv[i], "--screenshot") == 0)
			{
				want_screenshot = true;   // a BMP of the last frame in screenshots/
				continue;
			}
			if (_stricmp(__argv[i], "--opt-later") == 0 && i + 1 < __argc)
			{
				opts_later.push_back(__argv[++i]);
				continue;
			}
			if (_stricmp(__argv[i], "--run-seconds") == 0 && i + 1 < __argc)
			{
				run_seconds = atoi(__argv[++i]);
				continue;
			}
			if (_stricmp(__argv[i], "--min-fps") == 0 && i + 1 < __argc)
			{
				min_fps = atof(__argv[++i]);
				continue;
			}
			if (_stricmp(__argv[i], "--max-underruns") == 0 && i + 1 < __argc)
			{
				max_underruns = atol(__argv[++i]);
				continue;
			}
			if (_stricmp(__argv[i], "--driver") == 0 && i + 1 < __argc)
			{
				int drv = atoi(__argv[i + 1]);
				MenuSetVideoDriverForSelftest(drv);
				log("driver forcado para %d", drv);
				i++;
				continue;
			}
			pos.push_back(__argv[i]);
		}
		if (pos.size() < 2)
		{
			log("uso: --core-selftest <core> <rom> [<core2> <rom2>] [--driver N] [--input-probe]");
			if (lf) fclose(lf);
			TerminateProcess(GetCurrentProcess(), 2);
			return 2;
		}
		const char* sel_dll = pos[0];
		const char* sel_rom = pos[1];
		const bool has_retry = pos.size() >= 4;

		// Same GPU probe the app runs at startup, on this (main) thread. Without
		// it the hidden GL window was created by the first core thread - and a
		// Windows window dies with the thread that created it, so the second
		// load in this test found no window: "SDL_GL_MakeCurrent falhou nesta
		// thread" and "formato do pixel invalido", failing PSP/3DS/PS2 here
		// while the same games load fine in the app.
		HwIsAvailable();
		HwReleaseCurrent();
		VkHwIsAvailable();
		D3D11HwIsAvailable();

		DWORD t0 = GetTickCount();
		bool started = CoreRequestLoad(sel_rom, sel_dll);

		DWORD waited_ms = 0;
		while (started && (CoreIsLoading() || !CoreIsRunning()) && waited_ms < 20000)
		{
			Sleep(50);
			waited_ms += 50;
		}
		bool running = CoreIsRunning();
		log("load: dll=%s rom=%s started=%d running=%d load_ms=%lu",
			sel_dll, sel_rom, started ? 1 : 0, running ? 1 : 0, GetTickCount() - t0);

		// "Running" only says retro_load_game accepted the file. A core can
		// say yes and then never hand back a single frame, which on screen is
		// the same dead game - so the core also has to deliver video.
		long frames = 0;
		if (running)
		{
			DWORD fw = 0;
			while ((frames = CoreGetVideoFrameCount()) < 5 && CoreIsRunning() && fw < 10000)
			{
				Sleep(50);
				fw += 50;
			}
			running = CoreIsRunning();
			log("video: frames=%ld running=%d", frames, running ? 1 : 0);
		}
		const bool produced_video = running && frames >= 5;
		bool perf_fps_ok = true;
		bool perf_audio_ok = true;
		if (produced_video && run_seconds > 0)
		{
			const long frames_start = CoreGetVideoFrameCount();
			const long underruns_start = CoreGetAudioUnderruns();
			const DWORD t_run0 = GetTickCount();
			// --opt-later: changed halfway through the run, the way a player
			// changes an option from the menu while the game is going.
			if (!opts_later.empty())
			{
				Sleep((DWORD)run_seconds * 500);
				for (const std::string& kv : opts_later)
				{
					const size_t eq = kv.find('=');
					if (eq == std::string::npos) continue;
					CoreSetOption(kv.substr(0, eq).c_str(), kv.substr(eq + 1).c_str());
					log("opcao mudada com o jogo rodando: %s", kv.c_str());
				}
			}
			Sleep((DWORD)run_seconds * (opts_later.empty() ? 1000 : 500));
			const double run_elapsed = (GetTickCount() - t_run0) / 1000.0;
			const long frames_end = CoreGetVideoFrameCount();
			const long underruns_delta = CoreGetAudioUnderruns() - underruns_start;
			const double avg_fps = run_elapsed > 0.0 ? (double)(frames_end - frames_start) / run_elapsed : 0.0;
			log("rodou %d s: frames=%ld running=%d avg_fps=%.1f underruns=%ld",
				run_seconds, frames_end, CoreIsRunning() ? 1 : 0, avg_fps, underruns_delta);
			if (min_fps > 0.0 && avg_fps < min_fps)
			{
				perf_fps_ok = false;
				log("PERF-FAIL: avg_fps=%.1f < min_fps=%.1f", avg_fps, min_fps);
			}
			if (max_underruns >= 0 && underruns_delta > max_underruns)
			{
				perf_audio_ok = false;
				log("AUDIO-FAIL: underruns=%ld > max_underruns=%ld", underruns_delta, max_underruns);
			}
			if (want_screenshot)
				log("screenshot: %s", CoreTakeScreenshot() ? "salvo em screenshots/" : "falhou");
		}

		// --input-probe: with the game up, press every button once and check
		// nothing else reached the core (CoreRunInputProbe). A second or so of
		// play first - some cores only start reading input after their boot.
		int probe_result = PROBE_OK;
		if (input_probe && produced_video)
		{
			// The app starts with the menu open, and with it open no input reaches
			// the game (by design). A player who picks a game closes it; this test
			// loads the game directly, so it has to close it too - without this the
			// probe pressed buttons into a closed door and passed every core.
			OsdDisable();
			Sleep(probe_delay_ms);
			std::string probe_report;
			probe_result = CoreRunInputProbe(probe_report);
			size_t at = 0;
			while (at < probe_report.size())
			{
				size_t nl = probe_report.find('\n', at);
				if (nl == std::string::npos) nl = probe_report.size();
				std::string line = probe_report.substr(at, nl - at);
				log("INPUT-PROBE %s%s", line.rfind("o core consultou", 0) == 0 ? "" : "vazou: ", line.c_str());
				at = nl + 1;
			}
			log("INPUT-PROBE %s", probe_result == PROBE_OK ? "ok - cada toque chegou so como deveria" :
			                      probe_result == PROBE_LEAK ? "FALHOU" : "NAO TESTADO - o core nao leu a entrada durante os toques");
		}

		if (!type_text.empty() && produced_video)
		{
			OsdDisable();
			Sleep(probe_delay_ms);
			const int typed = CoreTypeForSelfTest(type_text);
			log("TYPE-TEXT %d de %d teclas", typed, (int)type_text.size());
			Sleep(1500);
			if (want_screenshot)
				log("screenshot: %s", CoreTakeScreenshot() ? "salvo em screenshots/" : "falhou");
		}

		DWORD shutdown_t0 = GetTickCount();
		CoreShutdown();
		DWORD shutdown_ms = GetTickCount() - shutdown_t0;
		log("shutdown: ms=%lu running_after=%d loading_after=%d",
			shutdown_ms, CoreIsRunning() ? 1 : 0, CoreIsLoading() ? 1 : 0);

		// If toast_lock (or any other lock RecoverAfterKilledCore resets) was
		// left stuck by the kill above, this deadlocks - on a worker thread
		// with its own timeout, so a stuck lock is reported instead of
		// hanging this whole self-test forever.
		// A flag vive no heap e a thread carrega uma referencia contada dela, em
		// vez de apontar para a pilha desta funcao.
		//
		// Do jeito anterior a thread capturava &toast_done, uma variavel local,
		// e era destacada. No caminho feliz nao dava em nada; no caminho que
		// esta verificacao existe para detectar - o lock preso - a espera de 2s
		// desistia, esta funcao seguia, a variavel saia de escopo e a thread
		// escrevia nela depois. Escrita em pilha ja liberada, exatamente na
		// falha que se queria diagnosticar.
		auto toast_done = std::make_shared<std::atomic<bool>>(false);
		std::thread([toast_done]() {
			CoreSetToast("core-selftest", 1);
			CoreGetToast();
			CoreIsToastActive();
			toast_done->store(true);
		}).detach();
		DWORD toast_wait = 0;
		while (!toast_done->load() && toast_wait < 2000) { Sleep(20); toast_wait += 20; }
		log("post-recovery lock check: toast_ok=%d (%lums)", toast_done->load() ? 1 : 0, toast_wait);

		// The real proof a hung core didn't leave the engine wedged: load a
		// second, different core+ROM right after, with its own timeout.
		bool retry_started = false, retry_running = false;
		if (has_retry)
		{
			DWORD t1 = GetTickCount();
			retry_started = CoreRequestLoad(pos[3], pos[2]);
			DWORD waited2 = 0;
			while (retry_started && (CoreIsLoading() || !CoreIsRunning()) && waited2 < 20000)
			{
				Sleep(50);
				waited2 += 50;
			}
			retry_running = CoreIsRunning();
			log("recovery-check load: dll=%s rom=%s started=%d running=%d load_ms=%lu",
				pos[2], pos[3], retry_started ? 1 : 0, retry_running ? 1 : 0, GetTickCount() - t1);
			// Same bar as the first load: the reloaded game has to deliver video.
			if (retry_running)
			{
				long retry_frames = 0;
				DWORD fw2 = 0;
				while ((retry_frames = CoreGetVideoFrameCount()) < 5 && CoreIsRunning() && fw2 < 10000)
				{
					Sleep(50);
					fw2 += 50;
				}
				retry_running = CoreIsRunning() && retry_frames >= 5;
				log("recovery-check video: frames=%ld running=%d", retry_frames, retry_running ? 1 : 0);
			}
			if (retry_running)
			{
				DWORD t2 = GetTickCount();
				CoreShutdown();
				log("recovery-check shutdown: ms=%lu", GetTickCount() - t2);
			}
		}

		bool pass = started && produced_video && perf_fps_ok && perf_audio_ok && (!has_retry || (retry_started && retry_running));
		const char* result_str = !started || !produced_video || (has_retry && (!retry_started || !retry_running)) ? "FAIL"
			: !perf_fps_ok ? "SLOW"
			: !perf_audio_ok ? "AUDIO-UNDERRUN"
			: (probe_result == PROBE_LEAK ? "INPUT-LEAK" : "PASS");
		log("RESULT=%s", result_str);
		if (lf) fclose(lf);
		// 0 = ok, 1 = o core recusou, 5 = abriu mas um toque chegou como outra
		// coisa, 6 = abriu mas o core nao leu a entrada durante os toques (nao
		// testado - nao e aprovacao), 7 = FPS abaixo de --min-fps, 8 = underruns
		// acima de --max-underruns. A bateria le estes codigos.
		const int code = (!started || !produced_video || (has_retry && (!retry_started || !retry_running))) ? 1
			: !perf_fps_ok ? 7
			: !perf_audio_ok ? 8
			: (probe_result == PROBE_LEAK ? 5 : probe_result == PROBE_UNTESTED ? 6 : 0);
		// Mesmo motivo do fim do WinMain: a destruicao estatica da DLL do core
		// derruba o processo depois do teste terminar, e a bateria leria isso
		// como crash de um teste que passou. O codigo de saida e preservado,
		// que e o que ela le.
		TerminateProcess(GetCurrentProcess(), code);
		return code;
	}

	// dev-sdl3: window creation and the message pump are now SDL3's - see
	// SdlWindowsMsgHook above for where the old WndProc's switch statement
	// moved to, and ToggleFullscreen for why that one specifically had to be
	// rewritten (not just relocated) once SDL owned the window. Everything
	// else downstream (GDI blit in the paint handler, WGL in hw_render.cpp,
	// XInput/GetAsyncKeyState polling, mouse-as-stylus) still operates on the
	// real HWND pulled out of the SDL window below, unchanged.
	//
	// SDL_CreateWindow's w/h size the client area directly - the manual
	// AdjustWindowRect dance the old CreateWindowEx call needed to make its
	// *outer* window rect produce a WINDOW_WIDTH x WINDOW_HEIGHT *client*
	// area is not needed here.
	// Created hidden: MenuInit() below (which loads the saved window rect)
	// has to run before the geometry below can be applied, and there is no
	// point flashing the default 1280x720 centered window for one frame only
	// to jump to the restored size/position immediately after. Shown once
	// that geometry has been applied.
	g_sdl_window = SDL_CreateWindow(
		APP_NAME_FULL " v" APP_VERSION " " APP_ARCH " [" APP_SITE " | @GuhClemente]",
		WINDOW_WIDTH, WINDOW_HEIGHT,
		SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIDDEN);
	if (!g_sdl_window) return 1;

	SDL_PropertiesID win_props = SDL_GetWindowProperties(g_sdl_window);
	g_hwnd = (HWND)SDL_GetPointerProperty(win_props, SDL_PROP_WINDOW_WIN32_HWND_POINTER, NULL);
	if (!g_hwnd) return 1;

	// SDL has no idea this exe carries its own icon resource (src\resource.rc)
	// - the old WNDCLASSEX registration set it via wc.hIcon/hIconSm, which no
	// longer exists. WM_SETICON on the real HWND is the direct equivalent.
	HICON h_icon_big = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_APP_ICON));
	HICON h_icon_small = (HICON)LoadImage(hInstance, MAKEINTRESOURCE(IDI_APP_ICON), IMAGE_ICON, 16, 16, 0);
	SendMessage(g_hwnd, WM_SETICON, ICON_BIG, (LPARAM)h_icon_big);
	SendMessage(g_hwnd, WM_SETICON, ICON_SMALL, (LPARAM)h_icon_small);

	SDL_SetWindowsMessageHook(SdlWindowsMsgHook, NULL);

	// Kept so the rest of this function - written for the old CreateWindowEx
	// local of the same name - did not need touching line by line.
	HWND hwnd = g_hwnd;

	HDC hdc = GetDC(hwnd);
	InitBackbuffer(hdc);
	ReleaseDC(hwnd, hdc);

	g_main_thread_id = GetCurrentThreadId();
	MenuInit();
	TrayManagerInit(hwnd);
	for (int i = 1; i < __argc; i++)
	{
		if (__argv[i] && _stricmp(__argv[i], "--chat") == 0)
			DesktopChatShowWindow();
		else if (__argv[i] && _stricmp(__argv[i], "--cloud-login") == 0)
			CloudSyncStartOAuthFlow();
	}

	// Restore the windowed-mode size/position saved on a previous exit, now
	// that MenuInit() has loaded it. Guards against a monitor that is no
	// longer connected (laptop undocked, a second monitor unplugged): if the
	// saved rect's center would not land on any currently-connected display,
	// only the size is restored and the position stays at SDL's own default
	// (centered on the primary display) instead of placing the window
	// somewhere the user cannot see or reach it.
	{
		int wx, wy, ww, wh;
		if (MenuGetWindowRect(&wx, &wy, &ww, &wh))
		{
			bool visible_on_a_display = false;
			int display_count = 0;
			SDL_DisplayID* displays = SDL_GetDisplays(&display_count);
			if (displays)
			{
				SDL_Point center = { wx + ww / 2, wy + wh / 2 };
				for (int i = 0; i < display_count; i++)
				{
					SDL_Rect bounds;
					if (SDL_GetDisplayBounds(displays[i], &bounds) && SDL_PointInRect(&center, &bounds))
					{
						visible_on_a_display = true;
						break;
					}
				}
				SDL_free(displays);
			}

			SDL_SetWindowSize(g_sdl_window, ww, wh);
			if (visible_on_a_display)
				SDL_SetWindowPosition(g_sdl_window, wx, wy);
		}
	}
	SDL_ShowWindow(g_sdl_window);

	// Probe OpenGL once, here on the main thread. Doing it lazily from a core
	// callback created a window on the core thread, which is a bad place for one.
	//
	// Then hand the context back: it can only be current on one thread, and the
	// core thread is the one that needs it. Holding it here made every GL call
	// from the core thread do nothing at all.
	HwIsAvailable();
	HwReleaseCurrent();
	VkHwIsAvailable();
	D3D11HwIsAvailable();

	// Queue version toast before async subsystems (RetroAchievements, Cloud,
	// Gamepad) start firing notifications so the player always reads it first.
	CoreQueueToast(APP_NAME " v" APP_VERSION " (" APP_ARCH ")", 180);

	RaInit();
	UpdaterInit();
	PortInit();
	PortStartCatalogRefresh();

	// A path on the command line loads that game straight away. Useful for file
	// associations and drag-and-drop, and it removes menu navigation as a
	// variable when reproducing a core-specific crash.
	//
	// This used to run twice - once here and once right after MenuInit() - which
	// queued two loads and let the second tear down the first mid-flight. The
	// surviving copy is this one on purpose: it sits after the OpenGL probe has
	// released the context and after RaInit(), so a game opened from the command
	// line gets the same GL handover and achievement session as one opened from
	// the menu. __argv is used over lpCmdLine because the CRT has already parsed
	// the quoting.
	if (__argc > 1 && __argv[1] && __argv[1][0] != '\0')
	{
		std::string arg = __argv[1];
		if (fs::exists(arg))
		{
			if (MenuLaunchGamePath(arg)) OsdDisable();
		}
	}

	if (MenuGetFullscreen())
	{
		ToggleFullscreen(hwnd);
	}

	timeBeginPeriod(1);

	BOOL dwm_enabled = FALSE;
	DwmIsCompositionEnabled(&dwm_enabled);

	bool dwm_timing_ok = false;
	double display_fps = DetectDisplayRefreshRate(hwnd, &dwm_timing_ok);

	{
		// Written to the log so display cadence diagnosis is clear.
		FILE* lf = fopen("karamelo.log", "a");
		if (lf)
		{
			fprintf(lf, "[INFO] [DISPLAY] composicao DWM=%s taxa=%.3f Hz (fonte=%s)\n",
				dwm_enabled ? "ativa" : "INATIVA", display_fps,
				dwm_timing_ok ? "DwmGetCompositionTimingInfo" : "EnumDisplaySettings/GDI");
			fclose(lf);
		}
	}

	int last_sync_mode = MenuGetSyncMode();
	CoreSetDisplaySync(last_sync_mode == 1, display_fps);

	LARGE_INTEGER freq, curr_time;
	QueryPerformanceFrequency(&freq);

	double target_frame_time = 1.0 / display_fps;
	LONGLONG target_ticks = (LONGLONG)(target_frame_time * (double)freq.QuadPart);

	LARGE_INTEGER next_frame;
	QueryPerformanceCounter(&next_frame);
	next_frame.QuadPart += target_ticks;

	SDL_Event sdl_event;
	while (g_running)
	{
		// SDL_PollEvent pumps the real Win32 message queue internally (via
		// PeekMessage/TranslateMessage/DispatchMessage) - SdlWindowsMsgHook
		// above still fires for every one of those raw messages exactly as
		// it did as a real WndProc. SDL_EVENT_QUIT is what SDL raises once
		// its own WM_DESTROY handling notices the last window closed.
		while (SDL_PollEvent(&sdl_event))
		{
			if (sdl_event.type == SDL_EVENT_QUIT)
			{
				g_running = false;
				break;
			}
			GamepadHandleDeviceEvent(&sdl_event);
		}

		HWND cur_fg = GetForegroundWindow();
		CoreSetHostFocus(!cur_fg || cur_fg == g_hwnd);
		PollGamepad();
		PollMouseStylus();
		PortPumpPendingLaunch();

		if (MenuGetFullscreen() != g_is_fullscreen)
		{
			ToggleFullscreen(hwnd);
		}

		if (MenuGetSyncMode() != last_sync_mode)
		{
			last_sync_mode = MenuGetSyncMode();
			CoreSetDisplaySync(last_sync_mode == 1, display_fps);
		}

		// Intelligent V-Sync and Frame Pacer
		bool vsync_active = (MenuGetVsync() != 0) && !IsIconic(hwnd);

		if (vsync_active && dwm_enabled)
		{
			PresentFrame(hwnd);
			DwmFlush();

			// Resynchronize baseline clock so transient hiccups never cause frame pacing stalls
			QueryPerformanceCounter(&curr_time);
			next_frame = curr_time;
			next_frame.QuadPart += target_ticks;
		}
		else
		{
			QueryPerformanceCounter(&curr_time);
			LONGLONG remaining = next_frame.QuadPart - curr_time.QuadPart;

			if (remaining > 0)
			{
				double ms = ((double)remaining * 1000.0) / (double)freq.QuadPart;
				if (ms > 2.0)
				{
					Sleep((DWORD)(ms - 1.5));
				}
				do
				{
					YieldProcessor();
					QueryPerformanceCounter(&curr_time);
				} while (curr_time.QuadPart < next_frame.QuadPart);
			}

			PresentFrame(hwnd);

			next_frame.QuadPart += target_ticks;
			QueryPerformanceCounter(&curr_time);

			// Prevent accumulator lag if a long hitch occurred (drag window, disc read, etc)
			if (curr_time.QuadPart > next_frame.QuadPart + target_ticks * 2)
			{
				next_frame = curr_time;
				next_frame.QuadPart += target_ticks;
			}
		}
	}

	timeEndPeriod(1);

	// Before CoreShutdown(): a hung core's recovery path (RecoverAfterKilledCore)
	// deletes and recreates toast_lock on the assumption nothing else is using
	// it, which is false while a port's background thread could still be
	// calling CoreSetToast() through it.
	PortShutdown();
	CoreShutdown();
	RaShutdown();
	UpdaterShutdown();
	DesktopChatShutdown();
	TrayManagerShutdown();
	WebAdminShutdown();
	VoiceChatShutdown();
	CloudSyncShutdown();

	// CoreShutdown() has already joined the core thread, so nothing else can
	// be holding the GL context current at this point - safe to tear it down
	// here even though HwInit()/HwMakeCurrent() are otherwise core-thread-only.
	//
	// All three backends, not just OpenGL: VkHwShutdown/D3D11HwShutdown had no
	// call site anywhere, so the VkInstance/VkDevice/command pool/staging buffer
	// and the ID3D11Device/Context/staging texture were never released, and
	// their g_*_ready flags stayed true for the life of the process. Same
	// reasoning as HwShutdown() above applies to both: the core thread is
	// already joined, so nothing can still be issuing GPU work through them.
	HwShutdown();
	VkHwShutdown();
	D3D11HwShutdown();

	// Save the windowed-mode geometry for MenuGetWindowRect to restore next
	// launch. Skipped while fullscreen (SDL reports the fullscreen rect, not
	// the windowed one it would return to) or minimized (Windows reports a
	// minimized window's position as roughly -32000,-32000, which would
	// otherwise get saved as if it were a real, deliberate position).
	if (!g_is_fullscreen && !(SDL_GetWindowFlags(g_sdl_window) & SDL_WINDOW_MINIMIZED))
	{
		int wx = 0, wy = 0, ww = 0, wh = 0;
		SDL_GetWindowPosition(g_sdl_window, &wx, &wy);
		SDL_GetWindowSize(g_sdl_window, &ww, &wh);
		if (ww > 0 && wh > 0)
			MenuSetWindowRect(wx, wy, ww, wh);
	}

	GamepadShutdown();
	SDL_Quit();

	if (h_mem_dc) DeleteDC(h_mem_dc);
	if (h_bitmap) DeleteObject(h_bitmap);
	if (h_present_dc) DeleteDC(h_present_dc);
	if (h_present_bitmap) DeleteObject(h_present_bitmap);

	// Sai sem devolver o controle ao runtime do C, de proposito.
	//
	// Um core mantido mapeado roda os destrutores estaticos dele no fim do
	// processo, e o PPSSPP nao sobrevive a isso: medido, o processo terminava
	// com 0xC0000409 (fast-fail de estouro de pilha) **depois** de o jogo
	// carregar, rodar, descarregar e o log fechar - todo o trabalho ja feito,
	// e ainda assim uma janela de erro do Windows na cara do jogador.
	//
	// Aqui nao ha mais nada a preservar: as configuracoes sao gravadas quando
	// mudam (MenuSaveSettings) e a geometria da janela foi gravada logo acima,
	// e o log e aberto e fechado a cada escrita, sem buffer pendente. O que
	// TerminateProcess pula e exatamente a parte que quebra.
	//
	// Se um dia algo passar a depender de limpeza no fim do processo, este e o
	// ponto que vai engoli-la em silencio.
	TerminateProcess(GetCurrentProcess(), 0);
	return 0;
}
