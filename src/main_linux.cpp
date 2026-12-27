#include "compat_win32.h"
#include "karamelo_os.h"
#if defined(__APPLE__)
#include <CoreFoundation/CoreFoundation.h>
#endif
#include <SDL3/SDL.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>
#include <signal.h>
#include <string>
#include <vector>
#include <memory>
#include <atomic>
#include <thread>
#include <chrono>
#include <filesystem>
#include <algorithm>

namespace fs = std::filesystem;

#include "app_info.h"
#include "charrom.h"
#include "libretro.h"
#include "core_runner.h"
#include "menu.h"
#include "osd.h"
#include "gamepad_sdl.h"
#include "input_map.h"
#include "netplay.h"
#include "retroachievements.h"
#include "updater.h"
#include "port_runner.h"
#include "crash_reporter.h"
#include "telemetry.h"
#include "hw_render.h"
#include "hw_render_vulkan.h"
#include "hw_render_d3d11.h"
#include "karamelo_math.h"
#include "karamelo_icon_png.h"
#include "cloud_sync.h"
#include "web_admin.h"
#include "voice_chat.h"
#include "tray_manager.h"
#include "desktop_chat.h"
#include "dsu_client.h"

const int WINDOW_WIDTH = 1280;
const int WINDOW_HEIGHT = 720;
const int CANVAS_WIDTH = 640;
const int CANVAS_HEIGHT = 360;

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

static const ThemeColor THEMES[] = {
	{ 0xFFDFC4C1, 0xFF1E0808, 0xFF000000, 0xFF000000, 0xFFDFC4C1, 0xFF1E0808, 0xFF1E0808, 0xFF1E0808, 0xFFDFC4C1, 0xFF1E0808, 0xFFDFC4C1, 0xFFA09090 },
	{ 0xFFD0DEF4, 0xFF0E1428, 0xFF000000, 0xFF000000, 0xFFD0DEF4, 0xFF0E1428, 0xFF0E1428, 0xFF0E1428, 0xFFD0DEF4, 0xFF0E1428, 0xFFD0DEF4, 0xFF90A0B0 },
	{ 0xFFD0F4D8, 0xFF082010, 0xFF000000, 0xFF000000, 0xFFD0F4D8, 0xFF082010, 0xFF082010, 0xFF082010, 0xFFD0F4D8, 0xFF082010, 0xFFD0F4D8, 0xFF90B098 },
	{ 0xFFF8E8C8, 0xFF281808, 0xFF000000, 0xFF000000, 0xFFF8E8C8, 0xFF281808, 0xFF281808, 0xFF281808, 0xFFF8E8C8, 0xFF281808, 0xFFF8E8C8, 0xFFB8A890 },
	{ 0xFFE0E0E0, 0xFF181818, 0xFF000000, 0xFF000000, 0xFFE0E0E0, 0xFF181818, 0xFF181818, 0xFF181818, 0xFFE0E0E0, 0xFF181818, 0xFFE0E0E0, 0xFFA0A0A0 },
	{ 0xFFC8C8D4, 0xFF0E0E14, 0xFF000000, 0xFF000000, 0xFFC8C8D4, 0xFF0E0E14, 0xFF0E0E14, 0xFF0E0E14, 0xFFC8C8D4, 0xFF0E0E14, 0xFFC8C8D4, 0xFF9090A0 }
};

static uint32_t* pixel_buffer = nullptr;
static SDL_Window* g_window = nullptr;
static SDL_Renderer* g_renderer = nullptr;
static SDL_Texture* g_texture = nullptr;

SDL_Window* MainGetSdlWindow()
{
	return g_window;
}

#define PRESENT_MAX_W 3840
#define PRESENT_MAX_H 2160

static uint32_t* present_buffer = nullptr;
static SDL_Texture* g_present_texture = nullptr;
static int present_w = 0;
static int present_h = 0;
static bool g_use_present = false;

static bool EnsurePresentBuffer(int w, int h)
{
	if (w < 16 || h < 16) return false;
	if (w > PRESENT_MAX_W) w = PRESENT_MAX_W;
	if (h > PRESENT_MAX_H) h = PRESENT_MAX_H;

	if (present_buffer && g_present_texture && w == present_w && h == present_h) return true;

	if (g_present_texture) { SDL_DestroyTexture(g_present_texture); g_present_texture = nullptr; }
	delete[] present_buffer;
	present_buffer = nullptr;

	present_buffer = new (std::nothrow) uint32_t[w * h]();
	if (!present_buffer) return false;

	g_present_texture = SDL_CreateTexture(g_renderer, SDL_PIXELFORMAT_XRGB8888, SDL_TEXTUREACCESS_STREAMING, w, h);
	if (!g_present_texture)
	{
		delete[] present_buffer;
		present_buffer = nullptr;
		return false;
	}
	SDL_SetTextureBlendMode(g_present_texture, SDL_BLENDMODE_NONE);
	SDL_SetTextureScaleMode(g_present_texture, SDL_SCALEMODE_LINEAR);
	present_w = w;
	present_h = h;
	return true;
}

static void DrawCharTo(uint32_t* buf, int bw, int bh, int x, int y, char c, uint32_t color)
{
	if (!buf) return;
	color |= 0xFF000000;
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
	color |= 0xFF000000;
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

static void DrawCharToScaled(uint32_t* buf, int bw, int bh, int x, int y, char c, uint32_t color, int scale)
{
	if (!buf || scale < 1) return;
	color |= 0xFF000000;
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

static void DrawStringTo(uint32_t* buf, int bw, int bh, int x, int y, const char* str, uint32_t color)
{
	while (*str)
	{
		DrawCharTo(buf, bw, bh, x, y, *str++, color);
		x += 8;
	}
}

static void DrawString(int x, int y, const char* str, uint32_t color)
{
	DrawStringTo(pixel_buffer, CANVAS_WIDTH, CANVAS_HEIGHT, x, y, str, color);
}

static void DrawToast(uint32_t* buf, int bw, int bh, const ThemeColor& theme)
{
	const char* msg = CoreGetToast();
	int msg_len = (int)strlen(msg);
	if (msg_len <= 0) return;

	int scale = bh / 360;
	if (scale < 1) scale = 1;
	else if (scale > 6) scale = 6;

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

static void RenderFrame()
{
	if (!pixel_buffer) return;

	int theme_idx = MenuGetOsdTheme();
	if (theme_idx < 0 || theme_idx > 5) theme_idx = 0;
	const ThemeColor& theme = THEMES[theme_idx];

	static uint32_t noise_seed = 0x12345678;
	auto FastRand = [&]() -> uint32_t {
		noise_seed ^= noise_seed << 13;
		noise_seed ^= noise_seed >> 17;
		noise_seed ^= noise_seed << 5;
		return noise_seed;
	};

	g_use_present = false;
	if (CoreIsRunning() && !CoreIsLoading() && !OsdIsEnabled())
	{
		int win_w = 0, win_h = 0;
		SDL_GetWindowSizeInPixels(g_window, &win_w, &win_h);
		if (EnsurePresentBuffer(win_w, win_h))
		{
			CoreRender(present_buffer, present_w, present_h, MenuGetAspectMode(), MenuGetFilterMode());
			DesktopChatRenderOverlay(present_buffer, present_w, present_h);
			g_use_present = true;
			if (CoreIsToastActive())
			{
				DrawToast(present_buffer, present_w, present_h, theme);
			}
			return;
		}
	}

	if (CoreIsLoading())
	{
		for (int y = 0; y < CANVAS_HEIGHT; y++)
			for (int x = 0; x < CANVAS_WIDTH; x++)
				pixel_buffer[y * CANVAS_WIDTH + x] = 0xFF020308;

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
		CoreRender(pixel_buffer, CANVAS_WIDTH, CANVAS_HEIGHT, MenuGetAspectMode(), MenuGetFilterMode());
		for (int i = 0; i < CANVAS_WIDTH * CANVAS_HEIGHT; i++)
		{
			pixel_buffer[i] |= 0xFF000000;
		}
	}
	else
	{
		int wall_mode = MenuGetWallpaperMode();

		static uint32_t custom_wall[CANVAS_WIDTH * CANVAS_HEIGHT] = { 0 };
		static int loaded_custom_mode = -1;

		if (wall_mode == 1) // TV Static Noise
		{
			for (int i = 0; i < CANVAS_WIDTH * CANVAS_HEIGHT; i++)
			{
				uint32_t r = FastRand();
				uint8_t grain = (r & 0xFF) > 130 ? ((r >> 8) & 0xC0) : ((r >> 16) & 0x30);
				pixel_buffer[i] = 0xFF000000 | (grain << 16) | (grain << 8) | grain;
			}
		}
		else if (wall_mode == 2) // 128 Parallax Stars
		{
			for (int i = 0; i < CANVAS_WIDTH * CANVAS_HEIGHT; i++)
			{
				pixel_buffer[i] = 0xFF040710;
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
					pixel_buffer[sy * CANVAS_WIDTH + sx] = 0xFF000000 | col;
					if (stars[i].speed >= 3 && sx + 1 < CANVAS_WIDTH)
					{
						pixel_buffer[sy * CANVAS_WIDTH + sx + 1] = 0xFF000000 | col;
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
						pixel_buffer[y * CANVAS_WIDTH + x] = 0xFF006080;
					}
					else
					{
						pixel_buffer[y * CANVAS_WIDTH + x] = 0xFF080814;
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
			for (int i = 0; i < CANVAS_WIDTH * CANVAS_HEIGHT; i++)
			{
				pixel_buffer[i] = 0xFF000000 | custom_wall[i];
			}
		}
		else // None (Pure Deep Black)
		{
			for (int i = 0; i < CANVAS_WIDTH * CANVAS_HEIGHT; i++)
			{
				pixel_buffer[i] = 0xFF000000;
			}
		}
	}

	DesktopChatRenderOverlay(pixel_buffer, CANVAS_WIDTH, CANVAS_HEIGHT);
	if (CoreIsToastActive())
	{
		DrawToast(pixel_buffer, CANVAS_WIDTH, CANVAS_HEIGHT, theme);
	}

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

		// Floating Header Outer Border (1px)
		for (int y = hdr_y - 1; y < hdr_y + hdr_h + 1; y++)
		{
			for (int x = ox - 1; x < ox + osd_w + 1; x++)
			{
				if (x >= 0 && x < CANVAS_WIDTH && y >= 0 && y < CANVAS_HEIGHT)
					pixel_buffer[y * CANVAS_WIDTH + x] = 0xFF000000 | theme.border_out;
			}
		}

		// Floating Header Background
		for (int y = hdr_y; y < hdr_y + hdr_h; y++)
		{
			for (int x = ox; x < ox + osd_w; x++)
			{
				if (x >= 0 && x < CANVAS_WIDTH && y >= 0 && y < CANVAS_HEIGHT)
					pixel_buffer[y * CANVAS_WIDTH + x] = 0xFF000000 | theme.header_bg;
			}
		}

		// Floating Header Text (Left: Karamelo, Right: Date/Time)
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

		// Main OSD Card Outer Border (1px)
		for (int y = oy - 1; y < oy + osd_h + 1; y++)
		{
			for (int x = ox - 1; x < ox + osd_w + 1; x++)
			{
				if (x >= 0 && x < CANVAS_WIDTH && y >= 0 && y < CANVAS_HEIGHT)
					pixel_buffer[y * CANVAS_WIDTH + x] = 0xFF000000 | theme.border_out;
			}
		}

		// Main OSD Card Backgrounds (Left Sidebar + Rows)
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
					pixel_buffer[y * CANVAS_WIDTH + x] = 0xFF000000 | theme.header_bg;
				}
				else if (rel_x == side_w)
				{
					pixel_buffer[y * CANVAS_WIDTH + x] = 0xFF000000 | theme.border_out;
				}
				else
				{
					pixel_buffer[y * CANVAS_WIDTH + x] = 0xFF000000 | (is_row_inverted ? theme.header_bg : theme.menu_bg);
				}
			}
		}

		// Vertical Title in Left Sidebar
		const char* title = MenuGetTitle();
		if (!title || !*title) title = APP_NAME;
		int tlen = (int)strlen(title);
		int th = tlen * 8;
		int title_start_y = oy + (osd_h - th) / 2;
		int title_x = ox + (side_w - 8) / 2;
		for (int i = 0; i < tlen; i++)
		{
			int char_y = title_start_y + (tlen - 1 - i) * 8;
			DrawRotatedCharTo(pixel_buffer, CANVAS_WIDTH, CANVAS_HEIGHT, title_x, char_y, title[i], theme.header_txt);
		}

		// Render Text Glyphs for Each Row
		for (int row = 0; row < osd_lines; row++)
		{
			int row_y = oy + row * OSD_ROW_H;
			int font_y = row_y + (OSD_ROW_H - 8) / 2;
			bool is_row_inverted = (row < 32 && invert_map[row] != 0);
			uint32_t text_col = 0xFF000000 | (is_row_inverted ? theme.menu_bg : theme.header_bg);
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
	}
}

static void PollMouseStylus()
{
	const SDL_WindowFlags wflags = g_window ? SDL_GetWindowFlags(g_window) : 0;
	const bool win_focused = (wflags & SDL_WINDOW_INPUT_FOCUS) != 0;
	if (!CoreIsRunning() || OsdIsEnabled() || !win_focused)
	{
		CoreSetPointer(0.0, 0.0, false);
		if (!win_focused) CoreSetHostMouse(0, 0, 0);
		SDL_ShowCursor();
		return;
	}

	SDL_HideCursor();

	// DualShock 4 / DualSense touchpad direct stylus
	bool tp_down = false;
	float tp_x = 0.0f, tp_y = 0.0f, tp_p = 0.0f;
	if (GamepadGetTouchpadFinger(0, 0, &tp_down, &tp_x, &tp_y, &tp_p) && tp_down)
	{
		CoreSetPointerDirect((double)tp_x, (double)tp_y, true);
		return;
	}

	float mx = 0.0f, my = 0.0f;
	SDL_MouseButtonFlags btn = SDL_GetMouseState(&mx, &my);

	// SDL_GetMouseState returns logical window coordinates, which diverge from
	// SDL_GetWindowSizeInPixels on Retina / HiDPI displays.
	int win_w = 0, win_h = 0;
	SDL_GetWindowSize(g_window, &win_w, &win_h);
	if (win_w <= 0 || win_h <= 0) return;

	bool down = (btn & SDL_BUTTON_LMASK) != 0;
	CoreSetPointer((double)mx / (double)win_w, (double)my / (double)win_h, down);

	// The same mouse as a mouse, for cores that read one (FM Towns, DOS,
	// PC-98, Amiga): motion since the last call plus the buttons held.
	float rdx = 0.0f, rdy = 0.0f;
	SDL_GetRelativeMouseState(&rdx, &rdy);
	int buttons = 0;
	if (btn & SDL_BUTTON_LMASK) buttons |= 1;
	if (btn & SDL_BUTTON_RMASK) buttons |= 2;
	if (btn & SDL_BUTTON_MMASK) buttons |= 4;
	CoreSetHostMouse((int)rdx, (int)rdy, buttons);
}

static WORD s_prev_pad_buttons = 0;
static int s_prev_dpad_dir = 0;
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
	// Any connected pad drives the menu. Which one gets slot 0 depends on what the system
	// found first, so the pad in the player's hands could be slot 1 and do nothing here.
	XINPUT_STATE state;
	memset(&state, 0, sizeof(XINPUT_STATE));
	bool any_pad = false;
	WORD settling_buttons = 0;
	for (int slot = 0; slot < 4; slot++)
	{
		XINPUT_STATE one;
		memset(&one, 0, sizeof(one));
		if (!GamepadGetState(slot, &one))
		{
			s_pad_seen_tick[slot] = 0;
			continue;
		}
		any_pad = true;
		state.Gamepad.wButtons |= one.Gamepad.wButtons;
		// A pad reads as all released until its first report arrives, so a button already
		// down when it connects looks like a fresh press and confirms the first menu item.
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
			s_prev_pad_buttons = wButtons;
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
			// Shoulders and triggers: page and letter jumps (MenuPadShoulders).
			MenuPadShoulders((unsigned)wButtons |
				(state.Gamepad.bLeftTrigger > 50 ? 0x0400u : 0u) |   // PAD_BTN_LT
				(state.Gamepad.bRightTrigger > 50 ? 0x0800u : 0u),   // PAD_BTN_RT
				(unsigned)now);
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

// -------------------------------------------------------------
// App icon: the same drawing the Windows .exe carries (src/karamelo.ico, see
// tools/embed_icon.py). Neither Mach-O nor ELF has an icon resource, so it is
// applied to the window here - the Dock icon on macOS, the window/taskbar
// icon on Linux.
// -------------------------------------------------------------
#define KARAMELO_APP_ID "karamelo-emu"

static void ApplyWindowIcon(SDL_Window* window)
{
	SDL_IOStream* io = SDL_IOFromConstMem(KARAMELO_ICON_PNG, sizeof(KARAMELO_ICON_PNG));
	SDL_Surface* icon = io ? SDL_LoadPNG_IO(io, true) : NULL;
	if (!icon)
	{
		fprintf(stderr, "[WARN] [ICON] icone nao carregado: %s\n", SDL_GetError());
		return;
	}
	SDL_SetWindowIcon(window, icon);
	SDL_DestroySurface(icon);
}

#if !defined(__APPLE__)
// Writes path only when its content would change, so a normal start does not
// touch the disk.
static void WriteFileIfChanged(const std::string& path, const void* data, size_t size)
{
	std::error_code ec;
	if (fs::exists(path, ec) && fs::file_size(path, ec) == size)
	{
		std::vector<char> cur(size);
		FILE* f = fopen(path.c_str(), "rb");
		bool same = f && fread(cur.data(), 1, size, f) == size && memcmp(cur.data(), data, size) == 0;
		if (f) fclose(f);
		if (same) return;
	}
	FILE* f = fopen(path.c_str(), "wb");
	if (!f) return;
	fwrite(data, 1, size, f);
	fclose(f);
}

// Linux: an ELF file has no icon, and GNOME on Wayland ignores window icons
// altogether - what puts the Karamelo icon in the app menu, dock and taskbar
// is a .desktop entry whose name matches the window's app id. It lives in the
// user's own ~/.local/share (nothing system-wide, no root) and points at
// wherever this copy of Karamelo is, so it is rewritten if the folder moves.
static void InstallLinuxDesktopEntry()
{
	const char* home = getenv("HOME");
	if (!home || !*home) return;
	const char* xdg = getenv("XDG_DATA_HOME");
	std::string base = (xdg && *xdg) ? std::string(xdg) : std::string(home) + "/.local/share";

	char exe[PATH_MAX] = { 0 };
	ssize_t n = readlink("/proc/self/exe", exe, sizeof(exe) - 1);
	if (n <= 0) return;
	exe[n] = '\0';

	std::error_code ec;
	fs::create_directories(base + "/applications", ec);
	fs::create_directories(base + "/icons", ec);

	std::string icon_path = base + "/icons/" KARAMELO_APP_ID ".png";
	WriteFileIfChanged(icon_path, KARAMELO_ICON_PNG, sizeof(KARAMELO_ICON_PNG));

	// Exec is quoted per the Desktop Entry spec: inside double quotes, " ` $
	// and \ are escaped with a backslash, and every backslash is then doubled
	// once more because the whole value is itself a desktop-file string.
	std::string quoted = "\"";
	for (char c : std::string(exe))
	{
		if (c == '"' || c == '`' || c == '$' || c == '\\') quoted += "\\\\";
		quoted += c;
	}
	quoted += "\"";

	std::string entry =
		"[Desktop Entry]\n"
		"Type=Application\n"
		"Name=" APP_NAME_FULL "\n"
		"Comment=Frontend de emulacao e ports nativos\n"
		"Exec=" + quoted + "\n"
		"Path=" + fs::path(exe).parent_path().string() + "\n"
		"Icon=" + icon_path + "\n"
		"Terminal=false\n"
		"Categories=Game;Emulator;\n"
		"StartupWMClass=" KARAMELO_APP_ID "\n";
	WriteFileIfChanged(base + "/applications/" KARAMELO_APP_ID ".desktop", entry.data(), entry.size());
}
#endif

// After a core thread was stopped by force it is frozen inside the core's
// library, which is still loaded. A normal return from main runs that
// library's static destructors anyway, against the state the frozen thread
// owns - LRPS2 freed its "host memory for virtual systems" that way and glibc
// aborted the process on the corrupted heap ("corrupted size vs. prev_size"),
// after the game had loaded and closed fine. _exit() skips them; the log is
// written line by line, so nothing is lost.
static int LeaveMain(int code)
{
	if (CoreWasForceKilled())
	{
		fflush(nullptr);
		_exit(code);
	}
	return code;
}

int main(int argc, char* argv[])
{
#ifndef _WIN32
	signal(SIGPIPE, SIG_IGN);
#endif

	bool is_cli_mode = false;
	for (int i = 1; i < argc; i++)
	{
		if (argv[i] && argv[i][0] == '-' && argv[i][1] == '-')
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

	// bios/, cores/, saves/, Wallpapers/, Config/, roms/ and the log are all opened
	// by relative path, so the working directory has to be the executable's own folder
	// (matching Win32 main_win32.cpp lines 1362-1377).
	{
		char exe_path[PATH_MAX] = { 0 };
		DWORD len = GetModuleFileNameA(NULL, exe_path, sizeof(exe_path) - 1);
		if (len > 0)
		{
			exe_path[len] = '\0';
			char* slash = strrchr(exe_path, '/');
			if (slash)
			{
				*slash = '\0';
				if (chdir(exe_path) != 0) {}
			}
		}
	}

	// Fallback: If launched from the root repo and 'roms' is in 'app/roms'
	if (!fs::exists("roms") && fs::exists("app/roms"))
	{
		if (chdir("app") != 0) {}
	}

	// -------------------------------------------------------------
	// 0. CLI Help & Version
	// -------------------------------------------------------------
	if (argc > 1 && (strcmp(argv[1], "--version") == 0 || strcmp(argv[1], "-v") == 0))
	{
		printf("%s v%s (%s)\n", APP_NAME_FULL, APP_VERSION, APP_SITE);
		return 0;
	}

	if (argc > 1 && (strcmp(argv[1], "--help") == 0 || strcmp(argv[1], "-h") == 0))
	{
		printf("Uso: %s [OPCOES]\n", argv[0]);
		printf("  --version, -v                 Exibe a versao\n");
		printf("  --help, -h                    Exibe esta mensagem de ajuda\n");
		printf("  --core-selftest <core> <rom>  Executa teste de carregamento e encerramento de core\n");
		printf("  --core-stress <c> <r> [n]     Executa stress test de N ciclos (abrir/carregar/fechar)\n");
		printf("  --install-port <id>           Instala um port sem abrir a interface grafica\n");
		printf("  --prepare-port <id>           Instala e prepara o jogo (dump Xbox 360: so Windows)\n");
		printf("  --update                      Procura, baixa, confere e instala a versao nova\n");
		return 0;
	}

	// -------------------------------------------------------------
	// 0b. Headless self-update (--update): the same updater thread and steps
	// as the Update menu, minus the restart - it swaps the binary and exits.
	// -------------------------------------------------------------
	if (argc > 1 && strcasecmp(argv[1], "--update") == 0)
	{
		auto wait_while = [](std::initializer_list<UpdaterState> busy, int timeout_s) {
			auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(timeout_s);
			for (;;)
			{
				UpdaterState s = UpdaterGetState();
				if (std::find(busy.begin(), busy.end(), s) == busy.end()) return s;
				if (std::chrono::steady_clock::now() > deadline) return s;
				std::this_thread::sleep_for(std::chrono::milliseconds(100));
			}
		};

		printf("[UPDATE] Versao instalada: %s\n", APP_VERSION);
		UpdaterInit();
		UpdaterCheckAsync(true);
		UpdaterState s = wait_while({ UPDATER_STATE_IDLE, UPDATER_STATE_CHECKING }, 60);
		int rc = 1;
		if (s == UPDATER_STATE_UP_TO_DATE)
		{
			printf("[UPDATE] Ja esta na versao mais recente.\n");
			rc = 0;
		}
		else if (s == UPDATER_STATE_AVAILABLE)
		{
			UpdateInfo info = UpdaterGetInfo();
			printf("[UPDATE] Nova versao %s: %s\n", info.version.c_str(), info.exe_url.c_str());
			UpdaterStartDownload();
			s = wait_while({ UPDATER_STATE_AVAILABLE, UPDATER_STATE_DOWNLOADING }, 900);
			if (s == UPDATER_STATE_READY && UpdaterApplyDownloaded())
			{
				printf("[UPDATE] Atualizado para %s. Abra o Karamelo de novo.\n", info.version.c_str());
				rc = 0;
			}
			else
			{
				printf("[UPDATE] FALHA: %s\n", UpdaterGetStatusMessage().c_str());
			}
		}
		else
		{
			printf("[UPDATE] FALHA: %s\n", UpdaterGetStatusMessage().c_str());
		}
		UpdaterShutdown();
		return rc;
	}

	// -------------------------------------------------------------
	// 1. Headless Core Self-Test Mode (--core-selftest)
	// -------------------------------------------------------------
	// "--netplay-selftest host|guest <core> <rom> <ip> <port> <frames> <result>":
	// see tools/test_netplay.ps1.
	// "--social-selftest a|b <chat port> <result>" and "--voice-selftest <port>
	// <seconds> <result>": see tools/test_social.ps1.
	if (argc > 4 && strcmp(argv[1], "--social-selftest") == 0)
		_exit(SocialSelfTest(argv[2], atoi(argv[3]), 55435, argv[4]));
	if (argc > 6 && strcmp(argv[1], "--internet-chat-selftest") == 0)
		_exit(InternetChatSelfTest(argv[2], argv[3], argv[4], atoi(argv[5]), argv[6]));
	if (argc > 4 && strcmp(argv[1], "--voice-selftest") == 0)
	{
		SDL_Init(SDL_INIT_AUDIO);
		_exit(VoiceSelfTest(atoi(argv[2]), atoi(argv[3]), argv[4]));
	}
	if (argc > 8 && strcmp(argv[1], "--netplay-selftest") == 0)
	{
		if (!SDL_Init(SDL_INIT_GAMEPAD | SDL_INIT_AUDIO)) return 4;
		HwIsAvailable();
		HwReleaseCurrent();
		VkHwIsAvailable();
		MenuInit();
		int r = NetplaySelfTest(argv[2], argv[3], argv[4], argv[5], atoi(argv[6]), (unsigned)atoi(argv[7]), argv[8]);
		_exit(r);
	}

	if (argc > 3 && strcmp(argv[1], "--core-selftest") == 0)
	{
		CoreUseSelfTestSaves();
		FILE* lf = fopen("karamelo.log", "a");
		auto log = [&](const char* fmt, ...) {
			va_list ap;
			va_start(ap, fmt);
			printf("[INFO] [CORE-SELFTEST] ");
			vprintf(fmt, ap);
			printf("\n");
			va_end(ap);

			if (lf)
			{
				va_start(ap, fmt);
				fprintf(lf, "[INFO] [CORE-SELFTEST] ");
				vfprintf(lf, fmt, ap);
				fprintf(lf, "\n");
				va_end(ap);
				fflush(lf);
			}
		};

		static auto SelftestWait = [](DWORD ms) {
#if defined(__APPLE__)
			SDL_PumpEvents();
			CFRunLoopRunInMode(kCFRunLoopDefaultMode, ms / 1000.0, false);
#else
			Sleep(ms);
#endif
		};

		// Same parsing as main_win32.cpp: "--driver N" is taken out of the
		// positional list instead of being read as the recovery-check pair.
		SDL_Init(SDL_INIT_AUDIO | SDL_INIT_VIDEO);

		std::vector<const char*> pos;
		bool input_probe = false;
		std::string type_text;   // --type-text
		int run_seconds = 0;   // --run-seconds N: keep the game running N s before shutdown
		std::vector<std::string> opts_later;   // --opt-later key=value: set mid-game
		bool want_screenshot = false;
		int probe_delay_ms = 1500;
		for (int i = 2; i < argc; i++)
		{
			if (strcasecmp(argv[i], "--input-probe") == 0)
			{
				input_probe = true;
				continue;
			}
			if (strcasecmp(argv[i], "--type-text") == 0 && i + 1 < argc)
			{
				// Typed after --probe-delay seconds, one key at a time; "\\n" is Enter.
				type_text = argv[++i];
				for (size_t at; (at = type_text.find("\\n")) != std::string::npos; ) type_text.replace(at, 2, "\n");
				continue;
			}
			if (strcasecmp(argv[i], "--probe-delay") == 0 && i + 1 < argc)
			{
				// Seconds of play before the presses: a disc system (FM Towns) is still
				// booting a second after the first frame and reads no input yet.
				probe_delay_ms = atoi(argv[++i]) * 1000;
				continue;
			}
			if (strcasecmp(argv[i], "--opt") == 0 && i + 1 < argc)
			{
				std::string kv = argv[++i];
				const size_t eq = kv.find('=');
				if (eq != std::string::npos)
				{
					CoreSetOption(kv.substr(0, eq).c_str(), kv.substr(eq + 1).c_str());
					log("opcao forcada: %s", kv.c_str());
				}
				continue;
			}
			if (strcasecmp(argv[i], "--screenshot") == 0)
			{
				want_screenshot = true;
				continue;
			}
			if (strcasecmp(argv[i], "--opt-later") == 0 && i + 1 < argc)
			{
				opts_later.push_back(argv[++i]);
				continue;
			}
			if (strcasecmp(argv[i], "--run-seconds") == 0 && i + 1 < argc)
			{
				run_seconds = atoi(argv[++i]);
				continue;
			}
			if (strcasecmp(argv[i], "--driver") == 0 && i + 1 < argc)
			{
				int drv = atoi(argv[i + 1]);
				MenuSetVideoDriverForSelftest(drv);
				log("driver forcado para %d", drv);
				i++;
				continue;
			}
			pos.push_back(argv[i]);
		}
		if (pos.size() < 2)
		{
			log("uso: --core-selftest <core> <rom> [<core2> <rom2>] [--driver N] [--input-probe]");
			if (lf) fclose(lf);
			return 2;
		}
		const char* sel_dll = pos[0];
		const char* sel_rom = pos[1];
		const bool has_retry = pos.size() >= 4;

		// Same GPU probe the app runs at startup, on this (main) thread, so the
		// hidden GL window belongs to the main thread as it does in the app
		// instead of to whichever core thread happened to need it first. See
		// the same block in main_win32.cpp for what that broke on Windows.
		HwIsAvailable();
		HwReleaseCurrent();
		VkHwIsAvailable();

		DWORD t0 = GetTickCount();
		bool started = CoreRequestLoad(sel_rom, sel_dll);

		DWORD waited_ms = 0;
		while (started && (CoreIsLoading() || !CoreIsRunning()) && waited_ms < 20000)
		{
			SelftestWait(50);
			waited_ms += 50;
		}
		bool running = CoreIsRunning();
		log("load: dll=%s rom=%s started=%d running=%d load_ms=%u",
			sel_dll, sel_rom, started ? 1 : 0, running ? 1 : 0, GetTickCount() - t0);

		// See main_win32.cpp: a running core must also deliver video.
		long frames = 0;
		if (running)
		{
			DWORD fw = 0;
			while ((frames = CoreGetVideoFrameCount()) < 5 && CoreIsRunning() && fw < 10000)
			{
				SelftestWait(50);
				fw += 50;
			}
			running = CoreIsRunning();
			log("video: frames=%ld running=%d", frames, running ? 1 : 0);
		}
		const bool produced_video = running && frames >= 5;
		if (produced_video && run_seconds > 0)
		{
			if (!opts_later.empty())
			{
				SelftestWait((DWORD)run_seconds * 500);
				for (const std::string& kv : opts_later)
				{
					const size_t eq = kv.find('=');
					if (eq == std::string::npos) continue;
					CoreSetOption(kv.substr(0, eq).c_str(), kv.substr(eq + 1).c_str());
					log("opcao mudada com o jogo rodando: %s", kv.c_str());
				}
			}
			SelftestWait((DWORD)run_seconds * (opts_later.empty() ? 1000 : 500));
			log("rodou %d s: frames=%ld running=%d", run_seconds, CoreGetVideoFrameCount(), CoreIsRunning() ? 1 : 0);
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
		log("shutdown: ms=%u running_after=%d loading_after=%d",
			shutdown_ms, CoreIsRunning() ? 1 : 0, CoreIsLoading() ? 1 : 0);

		auto toast_done = std::make_shared<std::atomic<bool>>(false);
		std::thread([toast_done]() {
			CoreSetToast("core-selftest", 1);
			CoreGetToast();
			CoreIsToastActive();
			toast_done->store(true);
		}).detach();
		DWORD toast_wait = 0;
		while (!toast_done->load() && toast_wait < 2000) { Sleep(20); toast_wait += 20; }
		log("post-recovery lock check: toast_ok=%d (%ums)", toast_done->load() ? 1 : 0, toast_wait);

		bool retry_started = false, retry_running = false;
		if (has_retry)
		{
			DWORD t1 = GetTickCount();
			retry_started = CoreRequestLoad(pos[3], pos[2]);
			DWORD waited2 = 0;
			while (retry_started && (CoreIsLoading() || !CoreIsRunning()) && waited2 < 20000)
			{
				SelftestWait(50);
				waited2 += 50;
			}
			retry_running = CoreIsRunning();
			log("recovery-check load: dll=%s rom=%s started=%d running=%d load_ms=%u",
				pos[2], pos[3], retry_started ? 1 : 0, retry_running ? 1 : 0, GetTickCount() - t1);
			// Same bar as the first load: the reloaded game has to deliver video.
			if (retry_running)
			{
				long retry_frames = 0;
				DWORD fw2 = 0;
				while ((retry_frames = CoreGetVideoFrameCount()) < 5 && CoreIsRunning() && fw2 < 10000)
				{
					SelftestWait(50);
					fw2 += 50;
				}
				retry_running = CoreIsRunning() && retry_frames >= 5;
				log("recovery-check video: frames=%ld running=%d", retry_frames, retry_running ? 1 : 0);
			}
			if (retry_running)
			{
				DWORD t2 = GetTickCount();
				CoreShutdown();
				log("recovery-check shutdown: ms=%u", GetTickCount() - t2);
			}
		}

		bool pass = started && produced_video && (!has_retry || (retry_started && retry_running));
		log("RESULT=%s", pass ? (probe_result == PROBE_LEAK ? "INPUT-LEAK" : "PASS") : "FAIL");
		if (lf) fclose(lf);
		// 0 = ok, 1 = o core recusou, 5 = abriu mas um toque chegou como outra
		// coisa, 6 = abriu mas o core nao leu a entrada durante os toques (nao
		// testado - nao e aprovacao). As baterias leem estes codigos.
		return LeaveMain(pass ? (probe_result == PROBE_LEAK ? 5 : probe_result == PROBE_UNTESTED ? 6 : 0) : 1);
	}

	// -------------------------------------------------------------
	// 2. Headless Core Stress Mode (--core-stress)
	// -------------------------------------------------------------
	if (argc > 3 && strcmp(argv[1], "--core-stress") == 0)
	{
		const char* core_path = argv[2];
		const char* rom_path = argv[3];
		int iterations = (argc > 4) ? atoi(argv[4]) : 20;
		if (iterations <= 0) iterations = 20;

		printf("[STRESS] Iniciando stress test de %d ciclos para o core: %s (ROM: %s)\n",
			iterations, core_path, rom_path);
		int passed = 0;
		DWORD t_total = GetTickCount();

		for (int i = 1; i <= iterations; i++)
		{
			DWORD t0 = GetTickCount();
			bool started = CoreRequestLoad(rom_path, core_path);
			DWORD waited_ms = 0;
			while (started && (CoreIsLoading() || !CoreIsRunning()) && waited_ms < 5000)
			{
				Sleep(10);
				waited_ms += 10;
			}
			bool running = CoreIsRunning();
			if (running)
			{
				Sleep(40);
			}
			DWORD shutdown_t0 = GetTickCount();
			CoreShutdown();
			DWORD shutdown_ms = GetTickCount() - shutdown_t0;
			DWORD cycle_ms = GetTickCount() - t0;

			if (started && running)
			{
				passed++;
				printf("  [Ciclo %2d/%d] OK: load=%ums shutdown=%ums total=%ums\n",
					i, iterations, waited_ms, shutdown_ms, cycle_ms);
			}
			else
			{
				printf("  [Ciclo %2d/%d] FALHA: started=%d running=%d waited=%ums\n",
					i, iterations, started ? 1 : 0, running ? 1 : 0, waited_ms);
				break;
			}
		}
		DWORD elapsed = GetTickCount() - t_total;
		printf("[STRESS] Concluido: %d/%d ciclos com sucesso em %.2fs (media: %.1fms/ciclo)\n",
			passed, iterations, elapsed / 1000.0, elapsed / (double)iterations);
		return (passed == iterations) ? 0 : 1;
	}


	// --dump-port-catalog <file>: the loaded Ports & Recomp catalog as JSON.
	if (argc > 2 && strcasecmp(argv[1], "--dump-port-catalog") == 0)
		return PortDumpCatalog(argv[2]) ? 0 : 1;

	if (argc > 1 && strcasecmp(argv[1], "--list-ports") == 0)
	{
		PortInit();
		auto list = PortGetAvailableList();
		printf("[PORTS] Total: %zu\n", list.size());
		for (const auto& p : list) {
			printf("  - [%s] %s (installed=%d, exe=%s)\n",
				p.id.c_str(), p.name.c_str(), p.is_installed ? 1 : 0, p.exe_path.c_str());
		}
		PortShutdown();
		return 0;
	}

	// -------------------------------------------------------------
	// 2. Headless Port Installer Mode
	// -------------------------------------------------------------
	if (argc > 2 && strcasecmp(argv[1], "--install-port") == 0)
	{
		PortInit();
		const char* port_id = argv[2];
		printf("[INFO] [PORT-INSTALL] Baixando e instalando port: %s ...\n", port_id);
		std::string err;
		bool ok = PortInstallOnly(port_id, err);
		printf("[INFO] [PORT-INSTALL] Resultado: %s %s\n", ok ? "SUCESSO" : "FALHA", err.c_str());
		PortShutdown();
		return ok ? 0 : 1;
	}

	if (argc > 2 && strcasecmp(argv[1], "--prepare-port") == 0)
	{
		PortInit();
		std::string err;
		bool ok = PortPrepareOnly(argv[2], err);
		printf("[INFO] [PORT-PREPARE] Resultado: %s %s\n", ok ? "SUCESSO" : "FALHA", err.c_str());
		PortShutdown();
		return ok ? 0 : 1;
	}

	// -------------------------------------------------------------
	// 3. SDL3 Initialization & Window Creation
	// -------------------------------------------------------------
	CrashReporterInit();
	TelemetryInit();

	// The identifier is the Wayland app_id / X11 WM_CLASS, matched against the
	// karamelo-emu.desktop entry below so the desktop shows the right icon.
	SDL_SetAppMetadata(APP_NAME_FULL, APP_VERSION, KARAMELO_APP_ID);
#if !defined(__APPLE__)
	InstallLinuxDesktopEntry();
#endif

	// Keep reading gamepads even when another window has focus (Alt+Tab).
	SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
	// Hot swap notices ("8BitDo agora e P1") on screen, queued so they don't clobber startup/RA toasts.
	GamepadSetNoticeCallback([](const char* message) { CoreQueueToast(message, 150); });
	if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMEPAD))
	{
		fprintf(stderr, "[ERROR] [SDL3] SDL_Init falhou: %s\n", SDL_GetError());
		return 1;
	}

	g_window = SDL_CreateWindow(
		APP_NAME_FULL " v" APP_VERSION " " APP_ARCH " [" APP_SITE " | @GuhClemente]",
		WINDOW_WIDTH, WINDOW_HEIGHT,
		SDL_WINDOW_RESIZABLE);
	if (!g_window)
	{
		fprintf(stderr, "[ERROR] [SDL3] SDL_CreateWindow falhou: %s\n", SDL_GetError());
		SDL_Quit();
		return 1;
	}
	ApplyWindowIcon(g_window);
	InputRefreshHostKeyChars();

	bool start_fullscreen = false;
	const char* fs_env = getenv("KARAMELO_FULLSCREEN");
	if (fs_env && strcmp(fs_env, "0") != 0)
		start_fullscreen = true;
	for (int i = 1; i < argc; i++)
	{
		if (strcmp(argv[i], "--fullscreen") == 0 || strcmp(argv[i], "-f") == 0)
			start_fullscreen = true;
	}
	if (start_fullscreen)
	{
		SDL_SetWindowFullscreen(g_window, true);
	}

	g_renderer = SDL_CreateRenderer(g_window, NULL);
	if (!g_renderer)
	{
		fprintf(stderr, "[ERROR] [SDL3] SDL_CreateRenderer falhou: %s\n", SDL_GetError());
		SDL_DestroyWindow(g_window);
		SDL_Quit();
		return 1;
	}

	SDL_SetRenderLogicalPresentation(g_renderer, CANVAS_WIDTH, CANVAS_HEIGHT, SDL_LOGICAL_PRESENTATION_LETTERBOX);

	g_texture = SDL_CreateTexture(g_renderer, SDL_PIXELFORMAT_XRGB8888, SDL_TEXTUREACCESS_STREAMING, CANVAS_WIDTH, CANVAS_HEIGHT);
	if (!g_texture)
	{
		fprintf(stderr, "[ERROR] [SDL3] SDL_CreateTexture falhou: %s\n", SDL_GetError());
		SDL_DestroyRenderer(g_renderer);
		SDL_DestroyWindow(g_window);
		SDL_Quit();
		return 1;
	}
	SDL_SetTextureBlendMode(g_texture, SDL_BLENDMODE_NONE);
	SDL_SetTextureScaleMode(g_texture, SDL_SCALEMODE_NEAREST);

	pixel_buffer = new uint32_t[CANVAS_WIDTH * CANVAS_HEIGHT];
	memset(pixel_buffer, 0, CANVAS_WIDTH * CANVAS_HEIGHT * sizeof(uint32_t));

	MenuInit();
	TrayManagerInit(nullptr);
	for (int i = 1; i < argc; i++)
	{
		if (argv[i] && strcmp(argv[i], "--chat") == 0)
			DesktopChatShowWindow();
		else if (argv[i] && strcmp(argv[i], "--cloud-login") == 0)
			CloudSyncStartOAuthFlow();
	}

	if (start_fullscreen)
	{
		MenuSetFullscreen(true);
	}
	else if (MenuGetFullscreen())
	{
		start_fullscreen = true;
		SDL_SetWindowFullscreen(g_window, true);
	}
	bool s_is_fullscreen = start_fullscreen;

	double display_fps = 60.0;
	SDL_DisplayID display_id = SDL_GetDisplayForWindow(g_window);
	const SDL_DisplayMode* disp_mode = SDL_GetCurrentDisplayMode(display_id);
	if (disp_mode && disp_mode->refresh_rate > 20.0f)
	{
		display_fps = disp_mode->refresh_rate;
	}

	int last_sync_mode = MenuGetSyncMode();
	CoreSetDisplaySync(last_sync_mode == 1, display_fps);

	int last_vsync = MenuGetVsync();
	SDL_SetRenderVSync(g_renderer, last_vsync ? 1 : 0);

	HwIsAvailable();
	HwReleaseCurrent();
	VkHwIsAvailable();

	{
		bool has_record_arg = false;
		for (int i = 1; i < argc; i++)
			if (argv[i] && strcmp(argv[i], "--record") == 0) { has_record_arg = true; break; }
		if (!is_cli_mode && !has_record_arg)
			CoreQueueToast(APP_NAME " v" APP_VERSION " (" APP_ARCH ")", 180);
	}

	RaInit();
	UpdaterInit();
	PortInit();
	if (!is_cli_mode) PortStartCatalogRefresh();
	if (!is_cli_mode)
	{
		CrashReporterCheckAndDispatch();
		TelemetrySendHeartbeat();
	}

	std::string record_out_path = "";
	int record_target_seconds = 0;
	for (int i = 1; i < argc; i++)
	{
		if (strcmp(argv[i], "--n64-core") == 0 && i + 1 < argc)
		{
			MenuSetN64Core(atoi(argv[i + 1]));
		}
		if (strcmp(argv[i], "--upscale") == 0 && i + 1 < argc)
		{
			MenuSetN64Core(2); // Forca Gopher64
			MenuSetN64Upscale(atoi(argv[i + 1]));
		}
		if (strcmp(argv[i], "--filter") == 0 && i + 1 < argc)
		{
			MenuSetFilterMode(atoi(argv[i + 1]));
		}
		if (strcmp(argv[i], "--record") == 0 && i + 2 < argc)
		{
			record_out_path = argv[i + 1];
			record_target_seconds = atoi(argv[i + 2]);
			// The output path goes into a shell command: refuse anything that
			// could end the quoted string instead of trying to escape it.
			if (record_out_path.find_first_of("\"`$\\\n\r") != std::string::npos || record_target_seconds <= 0)
			{
				printf("[RECORD] Caminho ou duracao invalidos, gravacao desligada: %s\n", record_out_path.c_str());
				record_out_path.clear();
			}
		}
	}
	const char* record_ffmpeg_bin = "ffmpeg";

	if (argc > 1 && argv[1] && argv[1][0] != '\0' && argv[1][0] != '-')
	{
		std::string arg = argv[1];
		if (arg.rfind("app/", 0) == 0 && fs::exists(arg.substr(4)))
		{
			arg = arg.substr(4);
		}
		if (fs::exists(arg))
		{
			if (MenuLaunchGamePath(arg)) OsdDisable();
		}
	}

	// -------------------------------------------------------------
	// 4. Main Event & Rendering Loop
	// -------------------------------------------------------------
	bool running = true;
	static bool was_busy = false;
	static FILE* fp_rec_video = nullptr;
	static int rec_frames_captured = 0;
	static bool rec_started = false;

	while (running)
	{
		SDL_Event event;
		while (SDL_PollEvent(&event))
		{
			DesktopChatProcessSdlEvent(&event);
			GamepadHandleDeviceEvent(&event);

			if (event.type == SDL_EVENT_QUIT)
			{
				running = false;
				break;
			}
			else if (event.type == SDL_EVENT_KEYMAP_CHANGED)
			{
				InputRefreshHostKeyChars();
			}
			else if ((event.type == SDL_EVENT_WINDOW_FOCUS_GAINED ||
			          event.type == SDL_EVENT_WINDOW_FOCUS_LOST) &&
			         g_window && event.window.windowID == SDL_GetWindowID(g_window))
			{
				CoreSetHostFocus(event.type == SDL_EVENT_WINDOW_FOCUS_GAINED);
			}
			else if (event.type == SDL_EVENT_KEY_DOWN && g_window &&
			         event.key.windowID == SDL_GetWindowID(g_window))
			{
				SDL_Scancode sc = event.key.scancode;
				// One-shot hotkeys ignore auto-repeat: holding F2 used to save
				// over and over, F12 flickered the menu. Menu arrows still repeat.
				const bool key_repeat = event.key.repeat;

				if (sc == SDL_SCANCODE_F3 && KarameloIsAppliance())
				{
					// Same rule as F10: a computer game that reads the keyboard keeps F3.
					if (!key_repeat && !CoreGameUsesKeyboard())
					{
						FILE* fp = popen("/usr/local/bin/karamelo-audio-cycle next 2>/dev/null", "r");
						if (fp) {
							char line[256] = {0};
							while (fgets(line, sizeof(line), fp)) {
								char* p = strstr(line, "Saida ativa:");
								if (p) {
									p += 12;
									while (*p == ' ' || *p == '\t') p++;
									size_t len = strlen(p);
									while (len > 0 && (p[len-1] == '\r' || p[len-1] == '\n')) p[--len] = 0;
									char toast[256];
									snprintf(toast, sizeof(toast), "Audio: %s", p);
									CoreSetToast(toast, 120);
									break;
								}
							}
							pclose(fp);
						}
					}
				}
				else if (sc == SDL_SCANCODE_F10)
				{
					if (!key_repeat)
					{
						if (event.key.mod & SDL_KMOD_SHIFT)
							DesktopChatToggleWindow();
						else if (!CoreGameUsesKeyboard() || DesktopChatIsOverlayVisible())
							DesktopChatToggleOverlay();
					}
				}
				else if (sc == SDL_SCANCODE_F12)
				{
					if (!key_repeat) MenuProcessKey(KEY_MENU_TOGGLE);
				}
				else if (sc == SDL_SCANCODE_F11 || (sc == SDL_SCANCODE_RETURN && (event.key.mod & SDL_KMOD_ALT)))
				{
					if (!key_repeat)
					{
						bool new_full = (SDL_GetWindowFlags(g_window) & SDL_WINDOW_FULLSCREEN) == 0;
						SDL_SetWindowFullscreen(g_window, new_full);
						MenuSetFullscreen(new_full);
						s_is_fullscreen = new_full;
					}
				}
				else if (CoreIsRunning() && !OsdIsEnabled() && !key_repeat)
				{
					if (sc == SDL_SCANCODE_F5 || sc == SDL_SCANCODE_F2)
					{
						CoreSaveState(CoreGetSelectedSlot());
					}
					else if (sc == SDL_SCANCODE_F8 || sc == SDL_SCANCODE_F4)
					{
						CoreLoadState(CoreGetSelectedSlot());
					}
					else if (sc == SDL_SCANCODE_F6)
					{
						int s = (CoreGetSelectedSlot() + 9) % 10;
						CoreSetSelectedSlot(s);
					}
					else if (sc == SDL_SCANCODE_F7)
					{
						int s = (CoreGetSelectedSlot() + 1) % 10;
						CoreSetSelectedSlot(s);
					}
					else if (sc == SDL_SCANCODE_F9)
					{
						CoreTakeScreenshot();
					}
				}
				else if (OsdIsEnabled())
				{
					switch (sc)
					{
					case SDL_SCANCODE_UP:    MenuProcessKey(KEY_UP); break;
					case SDL_SCANCODE_DOWN:  MenuProcessKey(KEY_DOWN); break;
					case SDL_SCANCODE_LEFT:  MenuProcessKey(KEY_LEFT); break;
					case SDL_SCANCODE_RIGHT: MenuProcessKey(KEY_RIGHT); break;
					case SDL_SCANCODE_PAGEUP: MenuProcessKey(KEY_PAGEUP); break;
					case SDL_SCANCODE_PAGEDOWN: MenuProcessKey(KEY_PAGEDOWN); break;
					case SDL_SCANCODE_HOME:  MenuProcessKey(KEY_HOME); break;
					case SDL_SCANCODE_END:   MenuProcessKey(KEY_END); break;
					case SDL_SCANCODE_RETURN:
					case SDL_SCANCODE_SPACE: MenuProcessKey(KEY_SELECT); break;
					case SDL_SCANCODE_ESCAPE:
					MenuProcessKey(KEY_CANCEL); break;
					case SDL_SCANCODE_BACKSPACE: MenuProcessKey(KEY_BACKSPACE); break;
					case SDL_SCANCODE_F2:
					case SDL_SCANCODE_INSERT: MenuProcessKey(KEY_INFO); break;
					case SDL_SCANCODE_TAB:   MenuProcessKey(KEY_MENU_TOGGLE); break;
					default:
						if (sc >= SDL_SCANCODE_A && sc <= SDL_SCANCODE_Z)
						{
							MenuJumpToLetter((char)('A' + (sc - SDL_SCANCODE_A)));
						}
						else if (sc >= SDL_SCANCODE_1 && sc <= SDL_SCANCODE_9)
						{
							MenuJumpToLetter((char)('1' + (sc - SDL_SCANCODE_1)));
						}
						else if (sc == SDL_SCANCODE_0)
						{
							MenuJumpToLetter('0');
						}
						else if (sc >= SDL_SCANCODE_KP_1 && sc <= SDL_SCANCODE_KP_9)
						{
							MenuJumpToLetter((char)('1' + (sc - SDL_SCANCODE_KP_1)));
						}
						else if (sc == SDL_SCANCODE_KP_0)
						{
							MenuJumpToLetter('0');
						}
						break;
					}
				}
			}
		}

		if (g_window)
		{
			CoreSetHostFocus((SDL_GetWindowFlags(g_window) & SDL_WINDOW_INPUT_FOCUS) != 0);
		}
		PollGamepad();
		PollMouseStylus();
		PortPumpPendingLaunch();

		if (MenuGetFullscreen() != s_is_fullscreen)
		{
			s_is_fullscreen = MenuGetFullscreen();
			SDL_SetWindowFullscreen(g_window, s_is_fullscreen);
		}

		if (MenuGetSyncMode() != last_sync_mode)
		{
			last_sync_mode = MenuGetSyncMode();
			CoreSetDisplaySync(last_sync_mode == 1, display_fps);
		}

		if (MenuGetVsync() != last_vsync)
		{
			last_vsync = MenuGetVsync();
			SDL_SetRenderVSync(g_renderer, last_vsync ? 1 : 0);
		}

		CoreServiceZeeboWheel();
		bool busy = CoreIsLoading() || CoreIsRunning();
		if (was_busy && !busy && !OsdIsEnabled()) OsdEnable();
		was_busy = busy;

		MenuRun();
		if (MenuIsQuitRequested())
		{
			running = false;
			break;
		}
		RenderFrame();

		if (g_use_present && g_present_texture && present_buffer)
		{
			// present_w/present_h are the *buffer's* dimensions, capped at
			// PRESENT_MAX_W/H - on a window bigger than the cap (a maximized
			// window on a 1440p/4K display) they no longer match the real
			// window size. Stretching dst to the actual window here, instead
			// of reusing present_w/present_h, is what makes that still fill
			// the window instead of only covering a PRESENT_MAX_W x
			// PRESENT_MAX_H rectangle in the corner with black past it.
			int draw_w = 0, draw_h = 0;
			SDL_GetWindowSizeInPixels(g_window, &draw_w, &draw_h);
			if (draw_w <= 0 || draw_h <= 0) { draw_w = present_w; draw_h = present_h; }

			SDL_SetRenderLogicalPresentation(g_renderer, 0, 0, SDL_LOGICAL_PRESENTATION_DISABLED);
			SDL_UpdateTexture(g_present_texture, NULL, present_buffer, present_w * sizeof(uint32_t));
			SDL_SetRenderDrawColor(g_renderer, 0, 0, 0, 255);
			SDL_RenderClear(g_renderer);
			SDL_FRect dst = { 0.0f, 0.0f, (float)draw_w, (float)draw_h };
			SDL_RenderTexture(g_renderer, g_present_texture, NULL, &dst);
			SDL_RenderPresent(g_renderer);
		}
		else
		{
			SDL_SetRenderLogicalPresentation(g_renderer, CANVAS_WIDTH, CANVAS_HEIGHT, SDL_LOGICAL_PRESENTATION_LETTERBOX);
			SDL_UpdateTexture(g_texture, NULL, pixel_buffer, CANVAS_WIDTH * sizeof(uint32_t));
			SDL_SetRenderDrawColor(g_renderer, 0, 0, 0, 255);
			SDL_RenderClear(g_renderer);
			SDL_FRect dst = { 0.0f, 0.0f, (float)CANVAS_WIDTH, (float)CANVAS_HEIGHT };
			SDL_RenderTexture(g_renderer, g_texture, NULL, &dst);
			SDL_RenderPresent(g_renderer);
		}

		DesktopChatRenderSdlWindow();

		if (!record_out_path.empty())
		{
			if (CoreIsRunning() && !CoreIsLoading() && !OsdIsEnabled())
			{
				const int REC_W = 1440;
				const int REC_H = 1080;

				if (!rec_started)
				{
#if defined(__APPLE__)
					const char* ffmpeg_bin = (access("/opt/homebrew/bin/ffmpeg", X_OK) == 0) ? "/opt/homebrew/bin/ffmpeg" : "ffmpeg";
					const char* venc = "-c:v h264_videotoolbox -b:v 10M";
#else
					const char* ffmpeg_bin = "ffmpeg";
					const char* venc = "-c:v libx264 -preset veryfast -crf 18";
#endif
					record_ffmpeg_bin = ffmpeg_bin;
					char cmd[1024];
					snprintf(cmd, sizeof(cmd),
						"%s -y -f rawvideo -pixel_format bgr0 -video_size %dx%d -framerate 60 -i - %s -pix_fmt yuv420p rec_video_temp.mp4 >/dev/null 2>&1",
						ffmpeg_bin, REC_W, REC_H, venc);
					fp_rec_video = popen(cmd, "w");
					CoreStartAudioRecording("rec_audio_temp.raw");
					rec_started = true;
					printf("[RECORD] Gravacao iniciada: alvo=%ds (%d quadros) resolucao=%dx%d saida=%s\n",
						record_target_seconds, record_target_seconds * 60, REC_W, REC_H, record_out_path.c_str());
				}

				if (fp_rec_video)
				{
					static uint32_t rec_canvas[1440 * 1080];
					CoreRender(rec_canvas, REC_W, REC_H, 0, 0);
					fwrite(rec_canvas, sizeof(uint32_t), REC_W * REC_H, fp_rec_video);
					rec_frames_captured++;

					if (rec_frames_captured == 900 || rec_frames_captured == 2100)
					{
						int raw_w = 0, raw_h = 0;
						const uint32_t* raw_fb = CoreAcquireRawFrame(&raw_w, &raw_h);
						if (raw_fb && raw_w > 0 && raw_h > 0)
						{
							std::error_code dir_ec;
							fs::create_directories("screenshots", dir_ec);
							std::string stem = fs::path(record_out_path).stem().string();
							char snap_path[256];
							snprintf(snap_path, sizeof(snap_path), "screenshots/%s_%s_raw_%dx%d.bmp",
								stem.c_str(),
								(rec_frames_captured == 900 ? "title" : "race"), raw_w, raw_h);
							FILE* f_bmp = fopen(snap_path, "wb");
							if (f_bmp)
							{
								uint32_t width = (uint32_t)raw_w;
								uint32_t height = (uint32_t)raw_h;
								uint32_t row_bytes = width * 3;
								uint32_t pad = (4 - (row_bytes % 4)) % 4;
								uint32_t image_size = (row_bytes + pad) * height;
								unsigned char file_hdr[14] = { 'B', 'M', 0, 0, 0, 0, 0, 0, 0, 0, 54, 0, 0, 0 };
								uint32_t file_size = 54 + image_size;
								file_hdr[2] = (unsigned char)(file_size);
								file_hdr[3] = (unsigned char)(file_size >> 8);
								file_hdr[4] = (unsigned char)(file_size >> 16);
								file_hdr[5] = (unsigned char)(file_size >> 24);
								unsigned char info_hdr[40] = { 40, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 24, 0 };
								info_hdr[4] = (unsigned char)(width);
								info_hdr[5] = (unsigned char)(width >> 8);
								info_hdr[6] = (unsigned char)(width >> 16);
								info_hdr[7] = (unsigned char)(width >> 24);
								info_hdr[8] = (unsigned char)(height);
								info_hdr[9] = (unsigned char)(height >> 8);
								info_hdr[10] = (unsigned char)(height >> 16);
								info_hdr[11] = (unsigned char)(height >> 24);
								fwrite(file_hdr, 1, 14, f_bmp);
								fwrite(info_hdr, 1, 40, f_bmp);
								unsigned char pad_bytes[3] = { 0, 0, 0 };
								for (int y = (int)height - 1; y >= 0; y--)
								{
									for (unsigned x = 0; x < width; x++)
									{
										uint32_t rgb = raw_fb[y * width + x];
										unsigned char bgr[3] = { (unsigned char)(rgb & 0xFF), (unsigned char)((rgb >> 8) & 0xFF), (unsigned char)((rgb >> 16) & 0xFF) };
										fwrite(bgr, 1, 3, f_bmp);
									}
									if (pad > 0) fwrite(pad_bytes, 1, pad, f_bmp);
								}
								fclose(f_bmp);
								printf("[RECORD] Snapshot salvo: %s\n", snap_path);
							}
						}
					}

					if (rec_frames_captured >= record_target_seconds * 60)
					{
						printf("[RECORD] Concluindo gravacao de %d quadros...\n", rec_frames_captured);
						pclose(fp_rec_video);
						fp_rec_video = nullptr;
						CoreStopAudioRecording();

						char mux_cmd[1024];
						int rec_sr = CoreGetAudioSampleRate();
						if (rec_sr <= 0) rec_sr = 48000;
						snprintf(mux_cmd, sizeof(mux_cmd),
							"%s -y -i rec_video_temp.mp4 -f s16le -ar %d -ac 2 -i rec_audio_temp.raw -c:v copy -c:a aac -b:a 192k \"%s\" >/dev/null 2>&1 && rm -f rec_video_temp.mp4 rec_audio_temp.raw",
							record_ffmpeg_bin, rec_sr, record_out_path.c_str());
						int res = system(mux_cmd);
						printf("[RECORD] Gravacao finalizada com sucesso: %s (status=%d)\n", record_out_path.c_str(), res);
						running = false;
					}
				}
			}
		}

		if (PortIsRunning())
		{
			SDL_Delay(30);
		}
		else if (!last_vsync)
		{
			// Frame pacer when V-Sync is off using actual display refresh rate (not hardcoded 60 Hz).
			static uint64_t s_last_frame_ns = 0;
			uint64_t now_ns = SDL_GetTicksNS();
			double pace_hz = CoreGetDisplayFps();
			if (pace_hz < 24.0 || pace_hz > 360.0) pace_hz = 60.0;
			uint64_t target_ns = (uint64_t)(1000000000.0 / pace_hz);
			if (s_last_frame_ns > 0 && now_ns > s_last_frame_ns)
			{
				uint64_t elapsed = now_ns - s_last_frame_ns;
				if (elapsed < target_ns)
					SDL_DelayNS(target_ns - elapsed);
			}
			s_last_frame_ns = SDL_GetTicksNS();
		}
	}

	if (fp_rec_video)
	{
		pclose(fp_rec_video);
		fp_rec_video = nullptr;
		CoreStopAudioRecording();
	}

	// -------------------------------------------------------------
	// 5. Clean Teardown
	// -------------------------------------------------------------
	PortShutdown();
	CoreShutdown();
	GamepadShutdown();
	RaShutdown();
	UpdaterShutdown();
	DesktopChatShutdown();
	TrayManagerShutdown();
	WebAdminShutdown();
	VoiceChatShutdown();
	CloudSyncShutdown();
	HwShutdown();
	VkHwShutdown();

	if (present_buffer) { delete[] present_buffer; present_buffer = nullptr; }
	if (g_present_texture) { SDL_DestroyTexture(g_present_texture); g_present_texture = nullptr; }
	if (pixel_buffer) { delete[] pixel_buffer; pixel_buffer = nullptr; }
	if (g_texture) { SDL_DestroyTexture(g_texture); g_texture = nullptr; }
	if (g_renderer) { SDL_DestroyRenderer(g_renderer); g_renderer = nullptr; }
	if (g_window) { SDL_DestroyWindow(g_window); g_window = nullptr; }

	SDL_Quit();
	return LeaveMain(0);
}
