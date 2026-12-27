#ifndef INPUT_MAP_H_INCLUDED
#define INPUT_MAP_H_INCLUDED

// Player 1 keyboard and gamepad bindings.
//
// The keys and gamepad buttons live in tables here, which the input poll reads
// and the menu writes.

// Index into the table. Ordered the way the menu lists them.
enum InputBind
{
	BIND_UP = 0,
	BIND_DOWN,
	BIND_LEFT,
	BIND_RIGHT,
	BIND_B,
	BIND_A,
	BIND_Y,
	BIND_X,
	BIND_L,
	BIND_R,
	BIND_START,
	BIND_SELECT,
	// Everything below was added after the first twelve. New entries go at the
	// end: the index is what the config file stores, so reordering would
	// silently reassign a player's saved bindings.
	BIND_L2,
	BIND_R2,
	BIND_L3,
	BIND_R3,
	// Analog stick directions. These exist so a keyboard (or a d-pad) can
	// drive the sticks - a physical stick feeds the axes directly and does not
	// go through these. Without them nothing can move in a game that walks on
	// the analog stick only, which is most 3D-era software.
	BIND_LSTICK_UP,
	BIND_LSTICK_DOWN,
	BIND_LSTICK_LEFT,
	BIND_LSTICK_RIGHT,
	BIND_RSTICK_UP,
	BIND_RSTICK_DOWN,
	BIND_RSTICK_LEFT,
	BIND_RSTICK_RIGHT,
	BIND_COUNT
};

// Gamepad button bitmask codes (compatible with XInput button masks)
enum PadButtonCode
{
	PAD_BTN_NONE       = 0,
	PAD_BTN_DPAD_UP    = 0x0001,
	PAD_BTN_DPAD_DOWN  = 0x0002,
	PAD_BTN_DPAD_LEFT  = 0x0004,
	PAD_BTN_DPAD_RIGHT = 0x0008,
	PAD_BTN_START      = 0x0010,
	PAD_BTN_BACK       = 0x0020,
	PAD_BTN_L3         = 0x0040,
	PAD_BTN_R3         = 0x0080,
	PAD_BTN_LB         = 0x0100,
	PAD_BTN_RB         = 0x0200,
	PAD_BTN_LT         = 0x0400,
	PAD_BTN_RT         = 0x0800,
	PAD_BTN_A          = 0x1000,
	PAD_BTN_B          = 0x2000,
	PAD_BTN_X          = 0x4000,
	PAD_BTN_Y          = 0x8000
};

// Human label, e.g. "Cima" or "B (acao 1)".
const char* InputBindLabel(int bind);

// The libretro RETRO_DEVICE_ID_JOYPAD_* this binding drives. Meaningless for
// the analog bindings, which report -1.
int InputBindRetroId(int bind);

// Analog bindings drive an axis instead of a button.
// Stick: 0 left, 1 right, -1 when the binding is a plain button.
// Axis: 0 for X, 1 for Y. Sign: +1 towards right/up, -1 towards left/down.
bool InputBindIsAnalog(int bind);
int  InputBindAnalogStick(int bind);
int  InputBindAnalogAxis(int bind);
int  InputBindAnalogSign(int bind);

// Keyboard bindings: Virtual-Key code and printable name ("Z", "Seta Cima", "Enter").
int InputBindGetKey(int bind);
const char* InputBindKeyName(int bind);
bool InputBindSetKey(int bind, int vk);
void InputBindLoadKey(int bind, int vk);
const char* InputBindConfigKey(int bind);
int InputBindFromConfigKey(const char* key);

// Gamepad bindings: PadButtonCode and printable name ("Pad A", "LB (L1)", "D-Pad Cima").
int InputBindGetPad(int bind);
const char* InputBindPadName(int bind);
bool InputBindSetPad(int bind, int pad_code);
void InputBindLoadPad(int bind, int pad_code);
const char* InputBindPadConfigKey(int bind);
int InputBindFromPadConfigKey(const char* key);

void InputBindResetDefaults();

// Clears the "pressed since last call" bit for every key, so a press made
// before capture opened cannot be picked up as the binding.
void InputCaptureFlush();

// Checks if all keyboard keys and gamepad buttons/triggers are released.
bool InputCaptureIsAllReleased();

// Scans for a key pressed since the last flush, or held right now. Returns 0
// when nothing was pressed. Ignores modifiers on their own.
int InputCaptureScanKey();

// Scans for any gamepad button pressed across all connected controllers.
int InputCaptureScanPad();

// Controller Presets / Layout Profiles
enum InputPreset
{
	PRESET_MISTER_NINTENDO = 0,
	PRESET_XBOX_NATIVE,
	PRESET_PLAYSTATION,
	PRESET_8BITDO_M30,
	PRESET_ARCADE_6BTN,
	PRESET_COUNT
};

const char* InputPresetName(int preset);
void InputBindApplyPreset(int preset);
int InputBindGetPreset();

// Per-System Remap Profiles (Config/remaps/<system_name>.cfg)
//
// Loading a profile swaps it in over the global bindings, which are kept aside
// until InputBindRestoreGlobal() puts them back - a profile is for the system
// it was saved for, not for whatever runs after it. While one is active,
// InputBindGetGlobalKey/Pad still answer with the global set, which is what
// karamelo.cfg stores.
bool InputBindSaveSystemProfile(const char* system_name);
bool InputBindLoadSystemProfile(const char* system_name);
bool InputBindHasSystemProfile(const char* system_name);
bool InputBindDeleteSystemProfile(const char* system_name);
void InputBindRestoreGlobal();
// Name of the profile currently swapped in, or NULL for the global bindings.
const char* InputBindActiveProfile();

// Only the "preset" label, for a preset read back from karamelo.cfg: the
// bindings it set are already saved on their own and must not be reapplied.
void InputBindSetPresetTag(int preset);

// --- 6-button pads (bottom row A B C, top row X Y Z, shoulders L R) ---------
// Where each of the pad's own buttons arrives, as PadButtonCode. PAD_BTN_NONE
// on a shoulder the pad does not have (or that calibration skipped).
struct SixPadMap
{
	int a = PAD_BTN_NONE, b = PAD_BTN_NONE, c = PAD_BTN_NONE;
	int x = PAD_BTN_NONE, y = PAD_BTN_NONE, z = PAD_BTN_NONE;
	int l = PAD_BTN_NONE, r = PAD_BTN_NONE;
};
enum SixPadKind
{
	SIXPAD_SEGA_STANDARD = 0, // Retro-Bit, Saturn USB, DInput: C=RB Z=LB L=LT R=RT
	SIXPAD_M30_XINPUT,        // 8BitDo M30 over XInput:        C=RT Z=RB L=LB R=LT
};
SixPadMap InputSixPadBuiltin(int kind);

// True for a controller name that is a 6-button / fighting pad ("8BitDo M30",
// "Retro-Bit Saturn", "Fighting Commander", "... Arcade Stick"). Names only:
// a whole vendor is not a pad shape.
bool InputNameLooksSixButton(const char* name);

// Per-controller calibration, Config/pads/<device_key>.cfg, device_key from
// GamepadGetDeviceKey(). Load fails unless all six face buttons are in it.
bool InputSixPadSave(const char* device_key, const SixPadMap& map);
bool InputSixPadLoad(const char* device_key, SixPadMap* out);
bool InputSixPadHas(const char* device_key);
bool InputSixPadDelete(const char* device_key);

// Built-in layout per system, swapped in like a system profile, for Genesis,
// Mega CD, Sega 32X, Saturn, Dreamcast, GameCube (shoulders only), 3DO and
// arcade fighting games.
// `labels` are the core's own names for the RetroPad buttons (arcade punches
// and kicks are placed by name); `pad` where the pad's buttons are, NULL for
// the Sega standard table. Returns false, changing nothing, for any other system.
bool InputBindApplySixButtonLayout(const char* system_name, const char* const labels[16], const SixPadMap* pad = nullptr);
int InputBindGetGlobalKey(int bind);
// What a key types on the player's keyboard layout, without Shift; 0 = not known.
char InputHostKeyChar(int vk);
#ifndef _WIN32
// Main thread, at startup and when the layout changes: SDL only answers there.
void InputRefreshHostKeyChars();
#endif
int InputBindGetGlobalPad(int bind);

// Mouse buttons (bit 0 = left, bit 1 = right) the pad and the keyboard stand in
// for: A or right trigger = left click, B or left trigger = right click, Space
// or Enter = left click, touchpad tap = left click. Always 0 with "Controle como Mouse" off -
// the same press would otherwise reach the game twice, as the button and as a click
// (on FM Towns the mouse sits on player 2's port). tests/test_input_mouse.cpp.
int InputEmulatedMouseButtons(bool pad_as_mouse, unsigned pad_buttons, bool key_space, bool key_enter, bool touchpad_tap = false);

#endif
