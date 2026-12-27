#ifndef CORE_RUNNER_H_INCLUDED
#define CORE_RUNNER_H_INCLUDED

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include <string>

// Lifecycle Management
//
// The core lives entirely on its own thread: archive extraction, retro_load_game
// and retro_run all happen there. Loading a disc image takes seconds, and doing
// that on the UI thread stalled the message pump long enough for Windows to
// declare the window unresponsive.
bool CoreRequestLoad(const char* rom_path, const char* core_dll_hint);
bool CoreIsLoading();
// True once a core thread had to be stopped by force (CoreShutdown timed out).
// Its library is still mapped with a thread frozen inside it, so the process
// must not run that library's static destructors on the way out - see
// main_linux.cpp, which then leaves with _exit().
bool CoreWasForceKilled();
// Linux/macOS: the window reports the physical mouse - motion since the last
// call and the buttons held (bit 0 left, 1 right, 2 middle). Windows reads the
// mouse itself.
void CoreSetHostMouse(int dx, int dy, int buttons);
// Reports whether the main emulator window currently owns foreground/keyboard
// focus. Used to block keyboard/desktop-mouse leaks while still allowing
// physical gamepads in the background.
void CoreSetHostFocus(bool focused);
// With a game running: presses every pad button and the bound keys on player 1,
// one at a time, with the real pads and keyboard cut off, and reports every
// press that also reached the core as something else (another port, a mouse
// click, a light gun). Returns PROBE_OK, PROBE_LEAK, or PROBE_UNTESTED when the
// core read no input while the presses were made (busy loading) - that is not
// a pass. Used by --core-selftest --input-probe.
enum { PROBE_OK = 0, PROBE_LEAK = 1, PROBE_UNTESTED = 2 };
int CoreRunInputProbe(std::string& report);
// Types text into the running game with the real keyboard cut off; returns how many
// characters were pressed. Used by --core-selftest --type-text ("\\n" = Enter).
int CoreTypeForSelfTest(const std::string& text);
std::string CoreResolveBinaryPath(const char* dll_or_so_path);
bool CoreBinaryExists(const char* dll_or_so_path);
// Video frames the current game has delivered since it loaded (reset on every
// load). The self-test uses it to tell a game that runs from one that only
// got past retro_load_game.
long CoreGetVideoFrameCount();
long CoreGetAudioUnderruns();
void CoreNetSetVideoHash(bool on);
uint32_t CoreNetVideoHash();
void CoreShutdown(bool will_reload = false);

// Recreates any of the frontend's internal locks (toast/name/options) that
// the given thread ID currently owns. For use right before force-terminating
// a core-spawned thread that crashed mid-callback: TerminateThread never runs
// that thread's LeaveCriticalSection, so without this any lock it held stays
// wedged forever.
void CoreRecoverLocksHeldByThread(unsigned long thread_id);
void CoreReset();
bool CoreIsRunning();
// UI thread, once per frame. A Zeebo game that Zeebx draws wrong on the GPU, opened
// from the Z-Wheel: opens it by itself in software, and the Z-Wheel again when it ends.
void CoreServiceZeeboWheel();
// Self-tests open the player's own games: their saves go to app/cache/selftest_saves.
void CoreUseSelfTestSaves();
// The file the running game came from, as the player opened it.
std::string CoreGetActiveRomPath();
// Opens the running game again (so a core option marked "(Restart)" takes
// effect) and puts it back exactly where it was: its state is taken in memory
// first and restored once the game is up again. False, leaving the game as it
// is, when the core cannot save a state.
bool CoreReopenKeepingState(const char* rom_path, const char* core_dll_hint);
// Netplay, from the core thread and between frames only.
size_t CoreNetStateSize();
bool CoreNetStateSave(void* data, size_t size);
bool CoreNetStateLoad(const void* data, size_t size);
// False once the game is being closed: nothing may keep waiting for the network.
bool CoreNetKeepWaiting();
bool CoreGameUsesKeyboard(); // A computer game (DOS, FM Towns...) is running: F10 is the game's
double CoreGetTargetFps();

// Slave the core's frame rate to the display's, so a 59.19fps core stops
// beating against a 59.94Hz panel. Audio is rescaled to match.
void   CoreSetDisplaySync(bool enable, double display_fps);
double CoreGetDisplayFps();
bool   CoreDisplaySyncActive();

// Emulated console memory, for RetroAchievements. id is RETRO_MEMORY_SYSTEM_RAM
// and friends. Returns NULL/0 when the core does not expose that region.
void*  CoreGetMemoryData(unsigned id);
size_t CoreGetMemorySize(unsigned id);

// The core's retro_memory_map, when it published one. NULL otherwise.
// RetroAchievements needs it to map a console's whole achievement address
// space; without it only the first region resolves.
const void* CoreGetMemoryMap();

// Presentation (UI thread; reads the shared framebuffer)
void CoreRender(uint32_t* dest_buffer, int dest_w, int dest_h, int aspect_mode, int filter_mode);

// High-Performance Input Dispatch
void CoreSetButtonState(int player, int button_id, bool pressed);
void CoreSetAnalogState(int player, int stick_id, int axis_id, int16_t value);

// Dynamic Savestates (0-9)
bool CoreSaveState(int slot = 0);
bool CoreLoadState(int slot = 0);
int  CoreGetSelectedSlot();
void CoreSetSelectedSlot(int slot);
bool CoreGetStateSlotInfo(int slot, bool* out_exists, char* out_time_str, size_t max_time_len, int64_t* out_bytes);
bool CoreTakeScreenshot();
const uint32_t* CoreAcquireRawFrame(int* out_w, int* out_h);

// Volume & Audio Controls
typedef void (*CoreAudioCallback)(const int16_t* data, size_t frames);
void CoreSetAudioCallback(CoreAudioCallback cb);
int  CoreGetAudioSampleRate();
void CoreStartAudioRecording(const char* raw_audio_path);
void CoreStopAudioRecording();

void CoreSetVolume(int volume_percent);
int  CoreGetVolume();
void CoreSetMute(bool mute);
bool CoreGetMute();
void CoreSetPlaybackMute(bool mute);

// HUD Toast Notification Engine
// frames_duration e convertido para tempo de relogio (quadros a 60 fps) e a
// mensagem expira sozinha nesse prazo - com ou sem core rodando. Nao depende
// mais de CoreUpdateToast() ser chamado a cada quadro.
// CoreSetToast substitui imediatamente (ideal para acoes diretas do usuario);
// CoreQueueToast enfileira quando ja ha toast ativo (ideal para notificacoes
// assincronas como versao inicial, RetroAchievements, Nuvem e controles).
void CoreSetToast(const char* message, int frames_duration = 120);
void CoreQueueToast(const char* message, int frames_duration = 180);
const char* CoreGetToast();
bool CoreIsToastActive();
void CoreUpdateToast();

// Core & Game Metadata & Options
const char* CoreGetGameName();
const char* CoreGetCoreName();
void CoreSetOption(const char* key, const char* value);
void CoreSetN64Upscale(int mode);
void CoreSetSaturn3DPad(int enabled);
int  CoreGetSaturn3DPad();
// Zeebo controller type: 0 = Standard (RetroPad), 1 = Z-Pad, 2 = Boomerang (Motion/DSU)
void CoreSetZeeboPad(int mode);
int  CoreGetZeeboPad();

// Mouse as a stylus. Takes the cursor position as a fraction of the client
// area (0..1) and maps it through the current viewport onto the core's
// framebuffer, so the touch lands under the cursor whatever the aspect ratio
// or window size. A position outside the picture is reported as not touching.
void CoreSetPointer(double client_fx, double client_fy, bool pressed);

// Absolute stylus pointer in normalized retro viewport space (0..1).
// Used for touchpad surfaces (e.g. DualShock 4 / DualSense) directly mapping
// across the retro display without window letterbox margins.
void CoreSetPointerDirect(double u, double v, bool pressed);

// True when the loaded game came from a disc image rather than a cartridge.
bool CoreIsDiscGame();

// Folder the loaded ROM came from, so the menu can reopen that list.
const char* CoreGetRomDir();
const char* CoreGetOption(const char* key);

// The currently loaded core's own options, as declared via
// RETRO_ENVIRONMENT_SET_VARIABLES - for the generic Core Options menu page.
// index ranges 0..CoreOptionCount()-1, in the order the core declared them.
// Choices set through CoreOptionSetChoiceIndex only last for the current run
// (same lifetime as every other CoreSetOption call), not saved to disk.
int  CoreOptionCount();
const char* CoreOptionKey(int index);
const char* CoreOptionLabel(int index);
int  CoreOptionChoiceCount(int index);
const char* CoreOptionChoiceAt(int index, int choice_index);
int  CoreOptionCurrentChoiceIndex(int index);
void CoreOptionSetChoiceIndex(int index, int choice_index);

// What the running core calls a control, or NULL when it never said. Lets the
// Controller page show "Cross" on PSP where it would otherwise say "Botao B".
const char* CoreGetButtonLabel(int retro_id);
const char* CoreGetAxisLabel(int stick, int axis);

#endif
