#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include "compat_win32.h"
#endif
#include <string.h>

#include "core_keyboard.h"

int RetroKeyToVK(unsigned id)
{
	if (id >= 'a' && id <= 'z') return 'A' + (id - 'a');
	if (id >= '0' && id <= '9') return '0' + (id - '0');
	switch (id)
	{
	case 8:   return VK_BACK;      // RETROK_BACKSPACE
	case 9:   return VK_TAB;       // RETROK_TAB
	case 12:  return VK_CLEAR;     // RETROK_CLEAR
	case 13:  return VK_RETURN;    // RETROK_RETURN
	case 19:  return VK_PAUSE;     // RETROK_PAUSE
	case 27:  return VK_ESCAPE;    // RETROK_ESCAPE
	case 32:  return VK_SPACE;     // RETROK_SPACE
	case 39:  return VK_OEM_7;     // RETROK_QUOTE (')
	case 44:  return VK_OEM_COMMA; // RETROK_COMMA (,)
	case 45:  return VK_OEM_MINUS; // RETROK_MINUS (-)
	case 46:  return VK_OEM_PERIOD;// RETROK_PERIOD (.)
	case 47:  return VK_OEM_2;     // RETROK_SLASH (/)
	case 59:  return VK_OEM_1;     // RETROK_SEMICOLON (;)
	case 61:  return VK_OEM_PLUS;  // RETROK_EQUALS (=)
	case 91:  return VK_OEM_4;     // RETROK_LEFTBRACKET ([)
	case 92:  return VK_OEM_5;     // RETROK_BACKSLASH (\)
	case 93:  return VK_OEM_6;     // RETROK_RIGHTBRACKET (])
	case 96:  return VK_OEM_3;     // RETROK_BACKQUOTE (`)
	case 127: return VK_DELETE;    // RETROK_DELETE

	// Keypad
	case 256: return VK_NUMPAD0;
	case 257: return VK_NUMPAD1;
	case 258: return VK_NUMPAD2;
	case 259: return VK_NUMPAD3;
	case 260: return VK_NUMPAD4;
	case 261: return VK_NUMPAD5;
	case 262: return VK_NUMPAD6;
	case 263: return VK_NUMPAD7;
	case 264: return VK_NUMPAD8;
	case 265: return VK_NUMPAD9;
	case 266: return VK_DECIMAL;
	case 267: return VK_DIVIDE;
	case 268: return VK_MULTIPLY;
	case 269: return VK_SUBTRACT;
	case 270: return VK_ADD;
	case 271: return VK_RETURN;

	// Arrows & Navigation
	case 273: return VK_UP;        // RETROK_UP
	case 274: return VK_DOWN;      // RETROK_DOWN
	case 275: return VK_RIGHT;     // RETROK_RIGHT
	case 276: return VK_LEFT;      // RETROK_LEFT
	case 277: return VK_INSERT;    // RETROK_INSERT
	case 278: return VK_HOME;      // RETROK_HOME
	case 279: return VK_END;       // RETROK_END
	case 280: return VK_PRIOR;     // RETROK_PAGEUP
	case 281: return VK_NEXT;      // RETROK_PAGEDOWN

	// Function keys
	case 282: return VK_F1;
	case 283: return VK_F2;
	case 284: return VK_F3;
	case 285: return VK_F4;
	case 286: return VK_F5;
	case 287: return VK_F6;
	case 288: return VK_F7;
	case 289: return VK_F8;
	case 290: return VK_F9;
	case 291: return VK_F10;
	case 292: return VK_F11;
	case 293: return VK_F12;

	// Modifiers
	case 300: return VK_NUMLOCK;
	case 301: return VK_CAPITAL;   // RETROK_CAPSLOCK
	case 302: return VK_SCROLL;
	case 303: return VK_RSHIFT;
	case 304: return VK_LSHIFT;
	case 305: return VK_RCONTROL;
	case 306: return VK_LCONTROL;
	case 307: return VK_RMENU;     // RETROK_RALT
	case 308: return VK_LMENU;     // RETROK_LALT
	case 311: return VK_LWIN;
	case 312: return VK_RWIN;
	default:  return 0;
	}
}

// Not in every header: the extra key of ISO keyboards and the "/" of ABNT2.
static const int kVkOem102  = 0xE2;
static const int kVkAbntC1  = 0xC1;

enum : unsigned
{
	KEY_RETURN = 13, KEY_KP_ENTER = 271,
	KEY_RSHIFT = 303, KEY_LSHIFT, KEY_RCTRL, KEY_LCTRL, KEY_RALT, KEY_LALT,
	KEY_LSUPER = 311, KEY_RSUPER
};
enum : uint16_t { RMOD_SHIFT = 1, RMOD_CTRL = 2, RMOD_ALT = 4 };

static bool IsModifier(unsigned id) { return id >= KEY_RSHIFT && id <= KEY_LALT; }

bool CoreKeyboardIsAppKey(int vk)
{
	return vk == VK_F2 || (vk >= VK_F4 && vk <= VK_F9) || vk == VK_F11 || vk == VK_F12;
}

CoreKeyboard::CoreKeyboard()
{
	SetLayout({});
	Reset();
}

void CoreKeyboard::Reset()
{
	memset(down_, 0, sizeof(down_));
	// Whatever is held when a game starts was pressed for something else.
	for (bool& w : wait_release_) w = true;
}

void CoreKeyboard::SetLayout(const HostChar& host_char)
{
	for (unsigned id = 0; id < kKeys; id++)
	{
		int vk = RetroKeyToVK(id);
		// Both Enters are the same virtual key: one press is one Enter. The Windows key
		// belongs to the system.
		if (id == KEY_KP_ENTER || id == KEY_LSUPER || id == KEY_RSUPER || CoreKeyboardIsAppKey(vk)) vk = 0;
		vk_[id] = (uint16_t)vk;
	}
	if (!host_char) return;

	static const unsigned kPunct[] = { '\'', ',', '-', '.', '/', ';', '=', '[', '\\', ']', '`' };
	static const int kHost[] = { VK_OEM_1, VK_OEM_2, VK_OEM_3, VK_OEM_4, VK_OEM_5, VK_OEM_6, VK_OEM_7,
	                             VK_OEM_PLUS, VK_OEM_COMMA, VK_OEM_MINUS, VK_OEM_PERIOD, kVkOem102, kVkAbntC1 };
	bool used[256] = {};
	uint16_t us[256] = {};
	for (unsigned id : kPunct) { us[id] = vk_[id]; vk_[id] = 0; }
	for (int vk : kHost)
	{
		unsigned ch = (unsigned char)host_char(vk);
		if (ch == '~') ch = '`';
		for (unsigned id : kPunct)
			if (id == ch && !vk_[id]) { vk_[id] = (uint16_t)vk; used[vk] = true; }
	}
	// A character this layout has on no key of its own keeps the US position, if free.
	for (unsigned id : kPunct)
		if (!vk_[id] && !used[us[id]]) { vk_[id] = us[id]; used[us[id]] = true; }
}

void CoreKeyboard::Update(bool active, const IsDown& is_down, std::vector<CoreKeyEvent>& events)
{
	events.clear();
	bool now[kKeys] = {};
	for (unsigned id = 0; id < kKeys; id++)
	{
		if (!vk_[id]) continue;
		const bool held = is_down(vk_[id]);
		if (!active) wait_release_[id] = held;
		else if (!held) wait_release_[id] = false;
		now[id] = active && held && !wait_release_[id];
	}
	// Alt+Enter is the app's fullscreen.
	if ((now[KEY_LALT] || now[KEY_RALT]) && now[KEY_RETURN] && !down_[KEY_RETURN])
	{
		now[KEY_RETURN] = false;
		wait_release_[KEY_RETURN] = true;
	}

	uint16_t mods = 0;
	auto send = [&](unsigned id)
	{
		down_[id] = now[id];
		mods = 0;
		if (down_[KEY_LSHIFT] || down_[KEY_RSHIFT]) mods |= RMOD_SHIFT;
		if (down_[KEY_LCTRL] || down_[KEY_RCTRL]) mods |= RMOD_CTRL;
		if (down_[KEY_LALT] || down_[KEY_RALT]) mods |= RMOD_ALT;
		events.push_back({ now[id], id, mods });
	};
	// Within a frame: releases, then Shift/Ctrl/Alt, then presses - "A" typed quickly
	// must find its Shift already there.
	for (unsigned id = 0; id < kKeys; id++) if (!IsModifier(id) && down_[id] && !now[id]) send(id);
	for (unsigned id = 0; id < kKeys; id++) if (IsModifier(id) && down_[id] != now[id]) send(id);
	for (unsigned id = 0; id < kKeys; id++) if (!IsModifier(id) && !down_[id] && now[id]) send(id);
}
