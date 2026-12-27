#ifndef CORE_KEYBOARD_H_INCLUDED
#define CORE_KEYBOARD_H_INCLUDED

#include <functional>
#include <stdint.h>
#include <vector>

// The keyboard of a core that is told about each key instead of asking for it
// (RETRO_ENVIRONMENT_SET_KEYBOARD_CALLBACK). DOSBox Pure works like that, and it also
// checks a key it was told about is still held (RETRO_DEVICE_KEYBOARD): the two answers
// have to agree, or it lets the key go at once and the game never sees it.

typedef void (*CoreKeyboardCallback)(bool down, unsigned keycode, uint32_t character, uint16_t modifiers);

struct CoreKeyEvent
{
	bool     down;
	unsigned key;        // RETROK_*
	uint16_t modifiers;  // RETROKMOD_*
};

// Windows virtual key for a RETROK_* code, 0 when there is none.
int RetroKeyToVK(unsigned id);

// Keys the app itself acts on while a game runs (save state, screenshot, fullscreen,
// menu). They stay out of the game: F8 would load a state and press F8 in it.
bool CoreKeyboardIsAppKey(int vk);

class CoreKeyboard
{
public:
	using IsDown   = std::function<bool(int vk)>;
	// What the key types on this machine's layout, without Shift; 0 = not known.
	using HostChar = std::function<char(int vk)>;

	CoreKeyboard();

	void Reset();

	// Once per frame. Not active (menu open, window in the background) lets every key go,
	// and a key still held when it becomes active again waits to be released first: the
	// Enter that picked the game in the menu must not reach the game.
	void Update(bool active, const IsDown& is_down, std::vector<CoreKeyEvent>& events);

	bool KeyIsDown(unsigned id) const { return id < kKeys && down_[id]; }

	// Punctuation goes by what is printed on the key, not by where it sits on a US
	// keyboard: on ABNT2 the "/" key is one a US layout does not even have.
	void SetLayout(const HostChar& host_char);

	// The host key behind a RETROK_* code, after SetLayout.
	int HostKey(unsigned id) const { return id < kKeys ? vk_[id] : 0; }

private:
	static const unsigned kKeys = 324;
	uint16_t vk_[kKeys];
	bool down_[kKeys];
	bool wait_release_[kKeys];
};

#endif
