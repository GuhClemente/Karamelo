#include "karamelo_math.h"

#include <math.h>
#include <stddef.h>

int ClampInt(int v, int lo, int hi)
{
	return v < lo ? lo : (v > hi ? hi : v);
}

double SnapToStandardRate(double rate)
{
	// The NTSC-derived rates are the exact 1000/1001 ratios, not the rounded
	// integers, because that is what the hardware actually runs at.
	static const double kKnownRates[] = {
		50.0, 59.94005994, 60.0, 72.0, 74.925, 75.0, 85.0, 90.0,
		100.0, 119.8801198, 120.0, 143.8561439, 144.0,
		164.8351648, 165.0, 175.0, 180.0, 200.0,
		239.7602398, 240.0, 360.0
	};

	double best_diff = 1e9;
	double best_rate = rate;

	for (size_t k = 0; k < sizeof(kKnownRates) / sizeof(kKnownRates[0]); k++)
	{
		double diff = fabs(rate - kKnownRates[k]);

		// 2% rather than 1%: a virtual display adapter in the chain once made
		// DWM report 59.000Hz, which is 1.57% away from 59.94 and so slipped
		// through unsnapped - and a core aimed at an impossible rate is worse
		// than one left alone.
		if (diff < best_diff && (diff / kKnownRates[k] < 0.02))
		{
			best_diff = diff;
			best_rate = kKnownRates[k];
		}
	}

	return best_rate;
}

void ComputeViewport(int aspect_mode, int dest_w, int dest_h,
                     int* out_x, int* out_y, int* out_w, int* out_h)
{
	int target_w = dest_w;
	int target_h = dest_h;
	int offset_x = 0;
	int offset_y = 0;

	if (aspect_mode == 0 || aspect_mode == 1) // 4:3, pillarboxed
	{
		target_w = (dest_h * 4) / 3;
		target_h = dest_h;
		offset_x = (dest_w - target_w) / 2;
		offset_y = 0;

		// The window can be narrower than 4:3; letterbox instead of overflowing.
		if (target_w > dest_w)
		{
			target_w = dest_w;
			target_h = (dest_w * 3) / 4;
			offset_x = 0;
			offset_y = (dest_h - target_h) / 2;
		}
	}

	if (out_x) *out_x = offset_x;
	if (out_y) *out_y = offset_y;
	if (out_w) *out_w = target_w;
	if (out_h) *out_h = target_h;
}

int FramePeriodsForAudio(double samples, double samples_per_frame, double* carry)
{
	if (!carry) return 1;
	if (samples_per_frame <= 0.0 || samples < 0.0)
	{
		*carry = 0.0;
		return 1;
	}

	double total = *carry + samples / samples_per_frame;
	int periods = (int)(total + 0.5);
	if (periods < 1) periods = 1;
	if (periods > 4) periods = 4;

	double rest = (total - (double)periods) * 0.9;
	if (rest > 1.0) rest = 1.0;
	if (rest < -1.0) rest = -1.0;
	*carry = rest;
	return periods;
}

int FindPhoneArea(const unsigned* fb, unsigned w, unsigned h,
                  unsigned* out_w, unsigned* out_h)
{
	if (!fb || w != 640 || h != 480) return 0;
	// Phone screens of the period, largest first: the biggest one whose
	// outside is flat wins, so a 480x320 game is not cut to 400x240.
	static const unsigned kSizes[][2] = {
		{ 480, 320 }, { 320, 480 }, { 320, 400 }, { 400, 240 }, { 240, 400 },
		{ 320, 240 }, { 240, 320 }, { 176, 220 }, { 176, 208 }, { 128, 160 }
	};
	const unsigned kRgb = 0x00FFFFFFu;
	const unsigned bg = fb[(size_t)w * h - 1] & kRgb;
	for (const auto& size : kSizes)
	{
		const unsigned cw = size[0], ch = size[1];
		bool outside_flat = true;
		for (unsigned y = 0; y < h && outside_flat; y++)
		{
			const unsigned* row = fb + (size_t)y * w;
			for (unsigned x = (y < ch ? cw : 0); x < w; x++)
				if ((row[x] & kRgb) != bg) { outside_flat = false; break; }
		}
		if (!outside_flat) continue;
		// The game itself must have drawn something there; a frame that is
		// one colour throughout is a fade or a blank, not a phone game.
		for (unsigned y = 0; y < ch; y++)
		{
			const unsigned* row = fb + (size_t)y * w;
			for (unsigned x = 0; x < cw; x++)
				if ((row[x] & kRgb) != bg)
				{
					if (out_w) *out_w = cw;
					if (out_h) *out_h = ch;
					return 1;
				}
		}
		return -1;
	}
	return 0;
}

bool ZeeboKnownPhoneSize(unsigned module_id, unsigned* out_w, unsigned* out_h)
{
	static const unsigned kGames[][3] = {
		{ 278282, 480, 320 }, // Rally Master Pro
		{ 277380, 480, 320 }, // Galaxy on Fire
		{ 280394, 480, 320 }, // Reckless Racing
	};
	for (const auto& g : kGames)
		if (g[0] == module_id)
		{
			if (out_w) *out_w = g[1];
			if (out_h) *out_h = g[2];
			return true;
		}
	return false;
}

bool ZeeboNeedsSoftwareRaster(unsigned module_id)
{
	return module_id == 276731  // Tekken 2
	    || module_id == 274802; // Quake
}

int RingBufferOccupancy(int wp, int rp, int capacity)
{
	if (capacity <= 0) return 0;
	return (wp >= rp) ? (wp - rp) : (capacity - rp + wp);
}

int RingBufferTrimReadPos(int wp, int rp, int capacity, int keep_frames)
{
	if (capacity <= 0) return rp;
	if (keep_frames < 0) keep_frames = 0;
	int occ = RingBufferOccupancy(wp, rp, capacity);
	if (occ <= keep_frames) return rp;
	return (rp + (occ - keep_frames)) % capacity;
}
