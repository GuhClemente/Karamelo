#ifndef VOICE_DSP_H_INCLUDED
#define VOICE_DSP_H_INCLUDED

/*
 * Karamelo voice DSP: echo cancel -> noise suppression -> voice gate -> gain.
 *
 * A self-contained library: plain C API, no SDL, no globals, no allocation
 * after voice_dsp_create. The netplay voice chat (src/voice_chat.cpp) runs one
 * instance at 16 kHz; an audio plugin (VST3/LV2/CLAP, see docs/VOICE_DSP.md)
 * runs one per plugin instance at the host's rate.
 *
 * Samples are float, nominal range -1..1. Everything works on 20 ms frames
 * (voice_dsp_frame_size): the time constants are per frame, so they mean the
 * same at any sample rate. Two ways in:
 *   - voice_dsp_process_frame: exactly one frame, processed in place, no delay.
 *   - voice_dsp_process: any block size, framed internally; output is delayed
 *     by voice_dsp_latency samples (report it to the host).
 *
 * The echo canceller needs the far-end signal - what the speakers play - as
 * the reference: in a plugin, a sidechain input. Without one, pass NULL and
 * echo cancel is skipped.
 *
 * GPL-3.0, part of Karamelo Emulador.
 */

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct VoiceDsp VoiceDsp;

enum
{
	VOICE_DSP_DENOISE_STRONG = 0, /* noise-floor Wiener gain, 100 Hz high-pass, hiss smoothing */
	VOICE_DSP_DENOISE_LIGHT  = 1, /* envelope suppression, cheaper */
	VOICE_DSP_DENOISE_OFF    = 2
};

enum
{
	VOICE_DSP_VAD_LOW    = 0, /* opens only on clear speech */
	VOICE_DSP_VAD_MEDIUM = 1,
	VOICE_DSP_VAD_HIGH   = 2  /* opens on quiet speech too */
};

typedef struct VoiceDspConfig
{
	int denoise;          /* VOICE_DSP_DENOISE_* */
	int vad_enabled;      /* 1: silence between words is gated to zero */
	int vad_sensitivity;  /* VOICE_DSP_VAD_* */
	int aec_enabled;      /* 1: cancel the reference (needs one) */
	int agc_enabled;      /* 1: bring speech to about -18 dBFS, soft limiter */
} VoiceDspConfig;

/* Strong denoise, voice gate on at medium, echo cancel and gain on. */
void      voice_dsp_default_config(VoiceDspConfig* cfg);

/* sample_rate: 8000..192000. NULL if out of range or out of memory. */
VoiceDsp* voice_dsp_create(int sample_rate);
void      voice_dsp_destroy(VoiceDsp* dsp);
/* Back to the freshly created state (filters, estimates, gate, FIFOs). */
void      voice_dsp_reset(VoiceDsp* dsp);
/* Closes the voice gate as if after a long silence: call it when the
   microphone is muted, so unmuting starts with the fade-in. */
void      voice_dsp_reset_gate(VoiceDsp* dsp);

int       voice_dsp_sample_rate(const VoiceDsp* dsp);
int       voice_dsp_frame_size(const VoiceDsp* dsp);   /* samples in 20 ms */
int       voice_dsp_latency(const VoiceDsp* dsp);      /* of voice_dsp_process */

/* One frame of voice_dsp_frame_size samples, in place. ref: the same number
   of reference samples, or NULL. Returns 1 when the frame carries voice (gate
   open, or gate off), 0 when it was gated to silence. out_vad_prob (may be
   NULL) gets the speech likelihood 0..1. */
int voice_dsp_process_frame(VoiceDsp* dsp, float* frame, const float* ref,
                            const VoiceDspConfig* cfg, float* out_vad_prob);

/* The same on 16-bit samples (what the netplay chat sends). */
int voice_dsp_process_frame_s16(VoiceDsp* dsp, int16_t* frame, const int16_t* ref,
                                const VoiceDspConfig* cfg, float* out_vad_prob);

/* Any number of samples. in and out may be the same buffer; ref may be NULL.
   Returns 1 if the last frame finished in this call carried voice. */
int voice_dsp_process(VoiceDsp* dsp, const float* in, float* out, const float* ref,
                      int count, const VoiceDspConfig* cfg);

/* Speech likelihood and gate state of the last processed frame (meters). */
float voice_dsp_last_vad_prob(const VoiceDsp* dsp);
int   voice_dsp_last_voice(const VoiceDsp* dsp);

/* Everything a plugin UI shows, from the last processed frame. Levels are
   linear 0..1 (1 = full scale); read them from the UI thread at will - a torn
   read only shows one stale meter for one repaint. */
typedef struct VoiceDspMeters
{
	float in_rms, in_peak;    /* before the chain */
	float out_rms, out_peak;  /* after it */
	float vad_prob;           /* speech likelihood 0..1 */
	int   gate_open;          /* 1 while voice passes */
	float noise_floor;        /* estimated background level, linear */
	float agc_gain;           /* current automatic gain, x */
} VoiceDspMeters;

void voice_dsp_get_meters(const VoiceDsp* dsp, VoiceDspMeters* out);

#ifdef __cplusplus
}
#endif

#endif
