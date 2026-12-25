#ifndef KARAMELO_MATH_H_INCLUDED
#define KARAMELO_MATH_H_INCLUDED

// Pure helpers, deliberately free of Windows and of any global state.
//
// These lived as `static` copies inside main_win32.cpp, menu.cpp and
// core_runner.cpp, which made them impossible to link into a test. The test
// suite worked around that by keeping its own copies, and the copies had
// already drifted out of sync with the originals. Extracting them here gives
// both the app and the tests one definition to share.

// Clamp v into [lo, hi].
int ClampInt(int v, int lo, int hi);

// Snap a measured or reported refresh rate onto the nearest standard rate.
// Returns the input unchanged when nothing is close enough, so an implausible
// reading stays visibly implausible instead of being rounded into a lie.
double SnapToStandardRate(double rate);

// Where the emulated picture goes inside a destination surface.
//   aspect_mode 0 or 1 -> 4:3, pillarboxed (or letterboxed on a narrow window)
//   aspect_mode 2      -> fill the surface
void ComputeViewport(int aspect_mode, int dest_w, int dest_h,
                     int* out_x, int* out_y, int* out_w, int* out_h);

// How many frame periods one retro_run() call covered, judged by the sound it
// produced. Most cores emulate exactly one video frame per call. Flycast does
// not: it returns when the game presents a picture, so a game drawing at 30 or
// 20 fps hands back two or three frames of emulated time, and of sound, in one
// call. A frontend that paces by calls alone then runs that game at double
// speed, an octave too high.
//   samples           audio frames delivered during the call
//   samples_per_frame the core's own sample rate divided by its own frame rate
//   carry             remainder kept between calls (start it at 0)
// Returns 1 to 4. The remainder absorbs uneven delivery, so two calls carrying
// 1.4 and 0.6 frames still add up to two periods, and it decays, so a core whose
// real rate sits a fraction of a percent off the declared one never gets an
// extra period out of the drift.
int FramePeriodsForAudio(double samples, double samples_per_frame, double* carry);

// Lock-free SPSC audio ring helpers: compute current occupancy and advance a
// consumer read index monotonically when trimming excess latency, never letting
// the producer pull write_pos backwards behind read_pos.
int RingBufferOccupancy(int wp, int rp, int capacity);
int RingBufferTrimReadPos(int wp, int rp, int capacity, int keep_frames);

// A phone game on the Zeebo (Rally Master Pro, Galaxy on Fire, Reckless
// Racing: 480x320) draws only the top-left corner of the console's 640x480
// frame and leaves the rest one flat colour - white, near-white or black -
// because the Zeebx core only knows the phone size of the games on its own
// list. This finds that corner: the largest known phone size anchored at
// (0,0) whose outside is entirely the colour of the bottom-right pixel while
// the inside is not. `fb` holds w*h pixels as 0x??RRGGBB (top byte ignored).
// Returns 1 and the size when found, 0 when the frame uses the whole screen,
// and -1 when the frame is a single colour (a fade: says nothing either way).
int FindPhoneArea(const unsigned* fb, unsigned w, unsigned h,
                  unsigned* out_w, unsigned* out_h);

// Zeebo phone games the Zeebx core does not know yet, by the BREW module id
// every package carries (mif/<id>.mif, mod/<id>/ - the same in any copy, and
// whatever the .zip is renamed to). The phone screen they draw in the corner
// of the 640x480 frame, measured on each game here. A known game is cut from
// its first frame, title screens included; for one not listed, FindPhoneArea
// only reports it in the log (it is never cut on a guess). Only landscape
// 480x320 games: a portrait one (Quake, 320x480) would be stretched to 4:3.
// Remove an entry once Zeebx lists the game itself.
bool ZeeboKnownPhoneSize(unsigned module_id, unsigned* out_w, unsigned* out_h);

// Zeebo games the Zeebx core draws wrong on the GPU and right in software, by
// the same module id. Tekken 2: the player's fighter disappears and comes back
// during the fight, leaving only the shadow (Zeebx 0.8.0, seen at 1x and 3x internal
// resolution; same frame in software is complete). Quake: the picture is squeezed
// into the left half of the screen, with black around it (Zeebx 0.8.0). Remove an
// entry once Zeebx fixes the game.
bool ZeeboNeedsSoftwareRaster(unsigned module_id);

#endif
