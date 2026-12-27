#include "test_framework.h"
#include "core_keyboard.h"
#include "compat_win32.h"

#include <set>
#include <string>

// Typing in DOS did nothing: DOSBox is told about each key, and the app never told it.
namespace
{
struct Hands
{
	CoreKeyboard kb;
	std::set<int> held;
	std::vector<CoreKeyEvent> events;
	std::string Frame(bool active = true)
	{
		kb.Update(active, [this](int vk) { return held.count(vk) != 0; }, events);
		std::string s;
		for (const CoreKeyEvent& e : events) s += (e.down ? "+" : "-") + std::to_string(e.key) + " ";
		return s;
	}
};

char Abnt2(int vk)
{
	switch (vk)
	{
	case VK_OEM_2: return ';';
	case VK_OEM_3: return '\'';
	case VK_OEM_5: return ']';
	case VK_OEM_6: return '[';
	case VK_OEM_7: return '~';
	case VK_OEM_PLUS: return '=';
	case VK_OEM_COMMA: return ',';
	case VK_OEM_MINUS: return '-';
	case VK_OEM_PERIOD: return '.';
	case 0xE2: return '\\';
	case 0xC1: return '/';
	default: return 0;   // VK_OEM_1 is c-cedilla, VK_OEM_4 the dead acute
	}
}
}

TEST_CASE(CoreKeyboardPressAndRelease)
{
	Hands h;
	ASSERT_TRUE(h.Frame() == "");
	h.held = { 'A' };
	ASSERT_TRUE(h.Frame() == "+97 ");
	ASSERT_TRUE(h.kb.KeyIsDown(97));   // what DOSBox checks right after being told
	ASSERT_TRUE(h.Frame() == "");      // held: said once
	h.held.clear();
	ASSERT_TRUE(h.Frame() == "-97 ");
	ASSERT_TRUE(!h.kb.KeyIsDown(97));
}

TEST_CASE(CoreKeyboardShiftComesBeforeTheLetter)
{
	Hands h;
	h.Frame();
	h.held = { 'A', VK_LSHIFT };
	ASSERT_TRUE(h.Frame() == "+304 +97 ");
	ASSERT_EQ((int)h.events[1].modifiers, 1);
	h.held = { 'B' };
	ASSERT_TRUE(h.Frame() == "-97 -304 +98 ");
	ASSERT_EQ((int)h.events[2].modifiers, 0);
}

TEST_CASE(CoreKeyboardMenuEnterStaysOut)
{
	Hands h;
	h.held = { VK_RETURN };            // picked the game with Enter, still held
	ASSERT_TRUE(h.Frame() == "");
	h.held.clear();
	h.Frame();
	h.held = { VK_RETURN };
	ASSERT_TRUE(h.Frame() == "+13 ");  // one Enter, not the keypad's as well
	ASSERT_TRUE(h.Frame(false) == "-13 ");   // menu opened: the game lets go
	ASSERT_TRUE(h.Frame(true) == "");        // closed with the key still held
	h.held.clear();
	h.Frame();
	h.held = { VK_RETURN };
	ASSERT_TRUE(h.Frame() == "+13 ");
}

TEST_CASE(CoreKeyboardAppKeysStayInTheApp)
{
	Hands h;
	h.Frame();
	h.held = { VK_F2, VK_F4, VK_F5, VK_F6, VK_F7, VK_F8, VK_F9, VK_F11, VK_F12, VK_LWIN };
	ASSERT_TRUE(h.Frame() == "");
	h.held = { VK_F1, VK_F10, VK_ESCAPE };
	ASSERT_TRUE(h.Frame() == "+27 +282 +291 ");
	h.held = { VK_LMENU };
	h.Frame();
	h.held = { VK_LMENU, VK_RETURN };  // Alt+Enter is fullscreen
	ASSERT_TRUE(h.Frame() == "");
}

TEST_CASE(CoreKeyboardFollowsTheLayout)
{
	Hands us, br;
	ASSERT_EQ(us.kb.HostKey('/'), VK_OEM_2);
	br.kb.SetLayout(Abnt2);
	ASSERT_EQ(br.kb.HostKey('/'), 0xC1);
	ASSERT_EQ(br.kb.HostKey(';'), VK_OEM_2);
	ASSERT_EQ(br.kb.HostKey('\''), VK_OEM_3);
	ASSERT_EQ(br.kb.HostKey('\\'), 0xE2);
	ASSERT_EQ(br.kb.HostKey('['), VK_OEM_6);
	ASSERT_EQ(br.kb.HostKey(']'), VK_OEM_5);
	ASSERT_EQ(br.kb.HostKey('`'), VK_OEM_7);
	ASSERT_EQ(br.kb.HostKey('q'), 'Q');
	// No layout known: every key still has its US place.
	br.kb.SetLayout([](int) { return (char)0; });
	ASSERT_EQ(br.kb.HostKey('/'), VK_OEM_2);
	ASSERT_EQ(br.kb.HostKey('`'), VK_OEM_3);
}

TEST_CASE(CoreKeyboardEveryLetterAndDigit)
{
	Hands h;
	h.Frame();
	for (const char* p = "abcdefghijklmnopqrstuvwxyz0123456789"; *p; p++)
	{
		h.held = { *p >= 'a' ? *p - 32 : *p };
		ASSERT_TRUE(h.Frame() == "+" + std::to_string((int)*p) + " ");
		h.held.clear();
		h.Frame();
	}
}
