// Karamelo voice DSP - see include/voice_dsp.h for the API and docs/VOICE_DSP.md
// for how it is used by the netplay chat and by the audio plugin.
//
// Internally every stage works on 16-bit-scale samples (-32768..32767) and
// rounds to 16 bits between stages, exactly as the chat's original hand-written
// chain did; at 16 kHz the output is the same chain, with gain changes ramped.
// The constants were tuned at 16 kHz and 20 ms frames: per-frame constants stay
// as they are (frames are always 20 ms), per-sample ones are scaled by the rate.

#include "voice_dsp.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstring>
#include <new>

namespace {

constexpr int   kRefRate        = 16000; // rate the constants were tuned at
constexpr int   kAecTapsAt16k   = 64;    // 4 ms of echo path
constexpr int   kHangoverFrames = 12;    // 240 ms of gate hold after speech
constexpr float kMaxS16         = 32767.0f;
constexpr float kMinS16         = -32768.0f;
constexpr float kPi             = 3.14159265358979323846f;
constexpr float kSqrt2          = 1.41421356237309504880f;

// Clamp to 16 bits and drop the fraction, as the int16 chain did.
inline float Q16(float x)
{
	if (!std::isfinite(x)) return 0.0f;
	if (x > kMaxS16) x = kMaxS16;
	if (x < kMinS16) x = kMinS16;
	return (float)(int16_t)x;
}

inline float FlushDenormal(float x)
{
	return (std::fabs(x) < 1e-20f) ? 0.0f : x;
}

// Smooth C1-continuous tanh soft-knee limiter (-6 dBFS knee -> -1 dBFS ceiling = 29204)
inline float SoftLimitTanh16(float v)
{
	constexpr float kKnee     = 16422.0f; // -6.0 dBFS
	constexpr float kCeiling  = 29204.0f; // -1.0 dBFS
	constexpr float kHeadroom = kCeiling - kKnee;
	const float av = std::fabs(v);
	if (av <= kKnee) return v;
	const float shaped = kKnee + kHeadroom * std::tanh((av - kKnee) / kHeadroom);
	return (v >= 0.0f) ? shaped : -shaped;
}

} // namespace

struct VoiceDsp
{
	int    rate        = kRefRate;
	int    frame       = 320;
	int    taps        = kAecTapsAt16k;
	float  hp_b0       = 1.0f; // 2nd-order Butterworth ~100 Hz HPF (12 dB/oct)
	float  hp_b1       = 0.0f;
	float  hp_b2       = 0.0f;
	float  hp_a1       = 0.0f;
	float  hp_a2       = 0.0f;
	float  lp_alpha    = 0.78f; // rate-scaled 1-pole IIR hiss smoother
	float  zcr_scale   = 1.0f;  // zero-crossing rate back to its 16 kHz meaning
	int    fade_in     = 32;    // 2 ms
	int    fade_out    = 64;    // 4 ms

	// Echo canceller: weights and the reference history, kept twice in a row
	// (hist[p..p+taps)) so the newest-first window never wraps.
	float* aec_w       = nullptr;
	float* aec_hist    = nullptr;
	int    aec_pos     = 0;

	float  noise_floor = 120.0f;
	float  hp_z1       = 0.0f;
	float  hp_z2       = 0.0f;
	float  lp_prev     = 0.0f;
	float  strong_gain = 1.0f; // gains of the last frame, ramped from on the next
	float  light_gain  = 1.0f;
	float  agc_gain    = 1.0f;

	int    hangover    = 0;
	bool   prev_open   = false;
	bool   faded_out   = false;

	std::atomic<float> last_prob{ 0.0f };
	std::atomic<bool>  last_voice{ false };
	std::atomic<float> m_in_rms{ 0.0f };
	std::atomic<float> m_in_peak{ 0.0f };
	std::atomic<float> m_out_rms{ 0.0f };
	std::atomic<float> m_out_peak{ 0.0f };
	std::atomic<float> m_vad_prob{ 0.0f };
	std::atomic<int>   m_gate_open{ 0 };
	std::atomic<float> m_noise_floor{ 0.0f };
	std::atomic<float> m_agc_gain{ 1.0f };

	// Work buffers, one frame each
	float* work        = nullptr;
	float* work_ref    = nullptr;
	// voice_dsp_process framing
	float* in_fifo     = nullptr;
	float* ref_fifo    = nullptr;
	float* out_fifo    = nullptr;
	int    fifo_pos    = 0;
	bool   fifo_has_ref = false;
};

static void ResetState(VoiceDsp* d)
{
	std::memset(d->aec_w, 0, sizeof(float) * (size_t)d->taps);
	std::memset(d->aec_hist, 0, sizeof(float) * (size_t)d->taps * 2);
	d->aec_pos = 0;
	d->noise_floor = 120.0f;
	d->hp_z1 = d->hp_z2 = d->lp_prev = 0.0f;
	d->strong_gain = d->light_gain = d->agc_gain = 1.0f;
	d->hangover = 0;
	d->prev_open = d->faded_out = false;
	d->last_prob.store(0.0f, std::memory_order_relaxed);
	d->last_voice.store(false, std::memory_order_relaxed);
	d->m_in_rms.store(0.0f, std::memory_order_relaxed);
	d->m_in_peak.store(0.0f, std::memory_order_relaxed);
	d->m_out_rms.store(0.0f, std::memory_order_relaxed);
	d->m_out_peak.store(0.0f, std::memory_order_relaxed);
	d->m_vad_prob.store(0.0f, std::memory_order_relaxed);
	d->m_gate_open.store(0, std::memory_order_relaxed);
	d->m_noise_floor.store(0.0f, std::memory_order_relaxed);
	d->m_agc_gain.store(1.0f, std::memory_order_release);
	std::memset(d->in_fifo, 0, sizeof(float) * (size_t)d->frame);
	std::memset(d->ref_fifo, 0, sizeof(float) * (size_t)d->frame);
	std::memset(d->out_fifo, 0, sizeof(float) * (size_t)d->frame);
	d->fifo_pos = 0;
	d->fifo_has_ref = false;
}

static void Level(const float* pcm, int n, float& rms, float& peak)
{
	double sq = 0.0;
	float pk = 0.0f;
	for (int i = 0; i < n; ++i)
	{
		sq += (double)pcm[i] * (double)pcm[i];
		pk = std::max(pk, std::fabs(pcm[i]));
	}
	rms = (float)std::sqrt(sq / (double)n) / 32768.0f;
	peak = pk / 32768.0f;
}

// The chain on one frame of 16-bit-scale samples. ref: same scale, or null.
static bool RunChain(VoiceDsp* d, float* pcm, const float* ref, const VoiceDspConfig& cfg, float* out_prob)
{
	const int n = d->frame;

	// Stage 1: NLMS echo cancellation against the reference
	if (cfg.aec_enabled && ref)
	{
		const float kMu = 0.08f;
		const float kEps = 1e-4f;
		const int taps = d->taps;
		for (int i = 0; i < n; ++i)
		{
			d->aec_pos = (d->aec_pos == 0) ? taps - 1 : d->aec_pos - 1;
			const float r = ref[i] / 32768.0f;
			d->aec_hist[d->aec_pos] = r;
			d->aec_hist[d->aec_pos + taps] = r;
			const float* h = d->aec_hist + d->aec_pos; // h[k]: k samples ago

			float echo_est = 0.0f;
			float ref_power = kEps;
			for (int k = 0; k < taps; ++k)
			{
				echo_est += d->aec_w[k] * h[k];
				ref_power += h[k] * h[k];
			}
			const float err = pcm[i] / 32768.0f - echo_est;
			const float step = (kMu * err) / ref_power;
			for (int k = 0; k < taps; ++k)
				d->aec_w[k] += step * h[k];
			pcm[i] = Q16(err * 32768.0f);
		}
	}

	// Stage 2: noise suppression
	if (cfg.denoise != VOICE_DSP_DENOISE_OFF)
	{
		double sum_sq = 0.0;
		for (int i = 0; i < n; ++i) sum_sq += (double)pcm[i] * (double)pcm[i];
		const float frame_rms = (float)std::sqrt(sum_sq / (double)n);

		// Stationary noise floor: falls fast, rises slowly (speech barely moves it)
		if (frame_rms < d->noise_floor) d->noise_floor = 0.90f * d->noise_floor + 0.10f * frame_rms;
		else                            d->noise_floor = 0.995f * d->noise_floor + 0.005f * frame_rms;
		d->noise_floor = std::clamp(d->noise_floor, 20.0f, 2500.0f);

		if (cfg.denoise == VOICE_DSP_DENOISE_STRONG)
		{
			// Wiener-like gain from the SNR, ramped from the last frame's gain
			// (a step clicks), after a 2nd-order Butterworth ~100 Hz HPF and
			// true 1-pole IIR hiss smoother. All filter state carries across frames.
			const float snr = frame_rms / (d->noise_floor + 1.0f);
			const float gain = (snr > 1.2f) ? ((snr * snr) / (snr * snr + 1.5f)) : 0.08f;
			const float g0 = d->strong_gain;
			const float dg = (gain - g0) / (float)n;
			d->strong_gain = gain;
			const float lp_a = d->lp_alpha;
			for (int i = 0; i < n; ++i)
			{
				const float x = pcm[i];
				const float hp = d->hp_b0 * x + d->hp_z1;
				d->hp_z1 = FlushDenormal(d->hp_b1 * x - d->hp_a1 * hp + d->hp_z2);
				d->hp_z2 = FlushDenormal(d->hp_b2 * x - d->hp_a2 * hp);
				const float lp = lp_a * hp + (1.0f - lp_a) * d->lp_prev;
				d->lp_prev = FlushDenormal(lp);
				pcm[i] = Q16(lp * (g0 + dg * (float)(i + 1)));
			}
		}
		else
		{
			// Light: frame gain from how far above the floor it is, ramped
			const float ratio = frame_rms / (d->noise_floor + 1.0f);
			const float gain = (ratio > 1.5f) ? 1.0f : (ratio * 0.25f);
			const float g0 = d->light_gain;
			const float dg = (gain - g0) / (float)n;
			d->light_gain = gain;
			for (int i = 0; i < n; ++i)
				pcm[i] = Q16(pcm[i] * (g0 + dg * (float)(i + 1)));
		}
	}

	// Stage 3: voice detection (energy + voiced zero-crossing range) and gate
	double post_sq = 0.0;
	int zero_crossings = 0;
	for (int i = 0; i < n; ++i)
	{
		post_sq += (double)pcm[i] * (double)pcm[i];
		if (i > 0 && ((pcm[i - 1] >= 0.0f) != (pcm[i] >= 0.0f))) zero_crossings++;
	}
	const float post_rms = (float)std::sqrt(post_sq / (double)n);
	const float zcr = (float)zero_crossings / (float)n * d->zcr_scale;
	const float energy_score = std::clamp((post_rms - 180.0f) / 1400.0f, 0.0f, 1.0f);
	const float zcr_weight = (zcr >= 0.01f && zcr <= 0.45f) ? 1.0f : 0.4f;
	const float vad_prob = std::clamp(energy_score * zcr_weight, 0.0f, 1.0f);

	float threshold = 0.35f;
	if (cfg.vad_sensitivity == VOICE_DSP_VAD_LOW)  threshold = 0.55f;
	if (cfg.vad_sensitivity == VOICE_DSP_VAD_HIGH) threshold = 0.18f;

	const bool raw_voice = (vad_prob >= threshold);
	bool is_voice = true;
	bool fading_out_last = false;
	if (!cfg.vad_enabled)
		d->hangover = 0;
	else if (raw_voice)
		d->hangover = kHangoverFrames;
	else if (d->hangover > 0)
	{
		fading_out_last = (d->hangover == 1);
		d->hangover--;
	}
	else
		is_voice = false;

	// Speech right after the fade-out frame starts from zero as well
	const bool opening = is_voice && (!d->prev_open || d->faded_out);
	d->prev_open = is_voice;
	d->faded_out = cfg.vad_enabled && fading_out_last;

	d->last_prob.store(vad_prob, std::memory_order_relaxed);
	d->last_voice.store(is_voice, std::memory_order_relaxed);
	if (out_prob) *out_prob = vad_prob;

	if (cfg.vad_enabled && !is_voice)
	{
		std::memset(pcm, 0, sizeof(float) * (size_t)n);
		return false;
	}

	// Stage 4: non-pumping automatic gain (to ~-18 dBFS) with smooth tanh limiter.
	// Holds gain steady during hangover instead of pumping background noise.
	if (cfg.agc_enabled)
	{
		const float kTargetRms = 4200.0f;
		const float g0 = d->agc_gain;
		const bool speech_for_agc = cfg.vad_enabled
		                                ? (raw_voice && post_rms > 90.0f)
		                                : (post_rms > d->noise_floor * 2.0f && post_rms > 90.0f);
		if (speech_for_agc)
		{
			const float desired = std::clamp(kTargetRms / post_rms, 0.5f, 5.0f);
			const float alpha = (desired < d->agc_gain) ? 0.30f : 0.12f;
			d->agc_gain += alpha * (desired - d->agc_gain);
		}
		const float dg = (d->agc_gain - g0) / (float)n;
		for (int i = 0; i < n; ++i)
		{
			const float v = SoftLimitTanh16(pcm[i] * (g0 + dg * (float)(i + 1)));
			pcm[i] = Q16(v);
		}
	}
	else
		d->agc_gain = 1.0f;

	// Gate edges: fade in when opening, fade out on the last hangover frame
	if (cfg.vad_enabled)
	{
		if (opening)
		{
			const int m = std::min(d->fade_in, n);
			for (int i = 0; i < m; ++i)
				pcm[i] = Q16(pcm[i] * ((float)i / (float)m));
		}
		if (fading_out_last)
		{
			const int m = std::min(d->fade_out, n);
			const int start = n - m;
			for (int i = 0; i < m; ++i)
				pcm[start + i] = Q16(pcm[start + i] * (1.0f - (float)(i + 1) / (float)m));
		}
	}
	return true;
}

// The chain plus lock-free atomic meters around it
static bool RunFrame(VoiceDsp* d, float* pcm, const float* ref, const VoiceDspConfig& cfg, float* out_prob)
{
	float in_rms = 0.0f, in_peak = 0.0f, out_rms = 0.0f, out_peak = 0.0f;
	Level(pcm, d->frame, in_rms, in_peak);
	const bool voice = RunChain(d, pcm, ref, cfg, out_prob);
	Level(pcm, d->frame, out_rms, out_peak);
	d->m_in_rms.store(in_rms, std::memory_order_relaxed);
	d->m_in_peak.store(in_peak, std::memory_order_relaxed);
	d->m_out_rms.store(out_rms, std::memory_order_relaxed);
	d->m_out_peak.store(out_peak, std::memory_order_relaxed);
	d->m_vad_prob.store(d->last_prob.load(std::memory_order_relaxed), std::memory_order_relaxed);
	d->m_gate_open.store(voice ? 1 : 0, std::memory_order_relaxed);
	d->m_noise_floor.store(d->noise_floor / 32768.0f, std::memory_order_relaxed);
	d->m_agc_gain.store(d->agc_gain, std::memory_order_release);
	return voice;
}

extern "C" {

void voice_dsp_default_config(VoiceDspConfig* cfg)
{
	if (!cfg) return;
	cfg->denoise = VOICE_DSP_DENOISE_STRONG;
	cfg->vad_enabled = 1;
	cfg->vad_sensitivity = VOICE_DSP_VAD_MEDIUM;
	cfg->aec_enabled = 1;
	cfg->agc_enabled = 1;
}

VoiceDsp* voice_dsp_create(int sample_rate)
{
	if (sample_rate < 8000 || sample_rate > 192000) return nullptr;
	VoiceDsp* d = new (std::nothrow) VoiceDsp();
	if (!d) return nullptr;
	const float scale = (float)sample_rate / (float)kRefRate;
	d->rate = sample_rate;
	d->frame = sample_rate / 50;
	d->taps = std::max(1, (int)std::lround(kAecTapsAt16k * scale));
	// 2nd-order Butterworth ~100 Hz HPF coefficients
	{
		const double omega = 2.0 * (double)kPi * 100.0 / (double)sample_rate;
		const double K     = std::tan(omega * 0.5);
		const double K2    = K * K;
		const double norm  = 1.0 / (1.0 + (double)kSqrt2 * K + K2);
		d->hp_b0 = (float)(1.0 * norm);
		d->hp_b1 = (float)(-2.0 * norm);
		d->hp_b2 = (float)(1.0 * norm);
		d->hp_a1 = (float)(2.0 * (K2 - 1.0) * norm);
		d->hp_a2 = (float)((1.0 - (double)kSqrt2 * K + K2) * norm);
	}
	d->lp_alpha = 1.0f - std::exp(-2.0f * kPi * std::min(6500.0f, (float)sample_rate * 0.42f) / (float)sample_rate);
	d->zcr_scale = scale;
	d->fade_in = std::max(1, (int)std::lround(32 * scale));
	d->fade_out = std::max(1, (int)std::lround(64 * scale));

	const size_t f = (size_t)d->frame;
	d->aec_w    = new (std::nothrow) float[(size_t)d->taps];
	d->aec_hist = new (std::nothrow) float[(size_t)d->taps * 2];
	d->work     = new (std::nothrow) float[f];
	d->work_ref = new (std::nothrow) float[f];
	d->in_fifo  = new (std::nothrow) float[f];
	d->ref_fifo = new (std::nothrow) float[f];
	d->out_fifo = new (std::nothrow) float[f];
	if (!d->aec_w || !d->aec_hist || !d->work || !d->work_ref || !d->in_fifo || !d->ref_fifo || !d->out_fifo)
	{
		voice_dsp_destroy(d);
		return nullptr;
	}
	ResetState(d);
	return d;
}

void voice_dsp_destroy(VoiceDsp* d)
{
	if (!d) return;
	delete[] d->aec_w;
	delete[] d->aec_hist;
	delete[] d->work;
	delete[] d->work_ref;
	delete[] d->in_fifo;
	delete[] d->ref_fifo;
	delete[] d->out_fifo;
	delete d;
}

void voice_dsp_reset(VoiceDsp* d)
{
	if (d) ResetState(d);
}

void voice_dsp_reset_gate(VoiceDsp* d)
{
	if (!d) return;
	d->hangover = 0;
	d->prev_open = false;
	d->faded_out = false;
	d->last_voice.store(false, std::memory_order_relaxed);
	d->last_prob.store(0.0f, std::memory_order_relaxed);
}

int voice_dsp_sample_rate(const VoiceDsp* d) { return d ? d->rate : 0; }
int voice_dsp_frame_size(const VoiceDsp* d)  { return d ? d->frame : 0; }
int voice_dsp_latency(const VoiceDsp* d)     { return d ? d->frame : 0; }

int voice_dsp_process_frame(VoiceDsp* d, float* frame, const float* ref,
                            const VoiceDspConfig* cfg, float* out_vad_prob)
{
	if (!d || !frame || !cfg) return 0;
	for (int i = 0; i < d->frame; ++i) d->work[i] = Q16(frame[i] * 32768.0f);
	if (ref)
		for (int i = 0; i < d->frame; ++i) d->work_ref[i] = Q16(ref[i] * 32768.0f);
	const bool voice = RunFrame(d, d->work, ref ? d->work_ref : nullptr, *cfg, out_vad_prob);
	for (int i = 0; i < d->frame; ++i) frame[i] = d->work[i] / 32768.0f;
	return voice ? 1 : 0;
}

int voice_dsp_process_frame_s16(VoiceDsp* d, int16_t* frame, const int16_t* ref,
                                const VoiceDspConfig* cfg, float* out_vad_prob)
{
	if (!d || !frame || !cfg) return 0;
	for (int i = 0; i < d->frame; ++i) d->work[i] = (float)frame[i];
	if (ref)
		for (int i = 0; i < d->frame; ++i) d->work_ref[i] = (float)ref[i];
	const bool voice = RunFrame(d, d->work, ref ? d->work_ref : nullptr, *cfg, out_vad_prob);
	for (int i = 0; i < d->frame; ++i) frame[i] = (int16_t)d->work[i];
	return voice ? 1 : 0;
}

int voice_dsp_process(VoiceDsp* d, const float* in, float* out, const float* ref,
                      int count, const VoiceDspConfig* cfg)
{
	if (!d || !in || !out || !cfg || count <= 0) return d ? (d->last_voice ? 1 : 0) : 0;
	for (int i = 0; i < count; ++i)
	{
		const float x = in[i];          // read before out[i], they may alias
		const float r = ref ? ref[i] : 0.0f;
		out[i] = d->out_fifo[d->fifo_pos];
		d->in_fifo[d->fifo_pos] = x;
		d->ref_fifo[d->fifo_pos] = r;
		if (ref) d->fifo_has_ref = true;
		if (++d->fifo_pos == d->frame)
		{
			std::memcpy(d->out_fifo, d->in_fifo, sizeof(float) * (size_t)d->frame);
			voice_dsp_process_frame(d, d->out_fifo, d->fifo_has_ref ? d->ref_fifo : nullptr, cfg, nullptr);
			d->fifo_pos = 0;
			d->fifo_has_ref = false;
		}
	}
	return d->last_voice.load(std::memory_order_relaxed) ? 1 : 0;
}

float voice_dsp_last_vad_prob(const VoiceDsp* d) { return d ? d->last_prob.load(std::memory_order_relaxed) : 0.0f; }
int   voice_dsp_last_voice(const VoiceDsp* d)    { return d ? (d->last_voice.load(std::memory_order_relaxed) ? 1 : 0) : 0; }

void voice_dsp_get_meters(const VoiceDsp* d, VoiceDspMeters* out)
{
	if (!out) return;
	if (!d) { *out = VoiceDspMeters{}; return; }
	out->agc_gain    = d->m_agc_gain.load(std::memory_order_acquire);
	out->in_rms      = d->m_in_rms.load(std::memory_order_relaxed);
	out->in_peak     = d->m_in_peak.load(std::memory_order_relaxed);
	out->out_rms     = d->m_out_rms.load(std::memory_order_relaxed);
	out->out_peak    = d->m_out_peak.load(std::memory_order_relaxed);
	out->vad_prob    = d->m_vad_prob.load(std::memory_order_relaxed);
	out->gate_open   = d->m_gate_open.load(std::memory_order_relaxed);
	out->noise_floor = d->m_noise_floor.load(std::memory_order_relaxed);
}

} // extern "C"
