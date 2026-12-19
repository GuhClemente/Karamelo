// The voice DSP as a library (include/voice_dsp.h): what the audio plugin relies
// on beyond the chat's own tests in test_cloud_live.cpp - other sample rates,
// any block size, independent instances, and gain changes without clicks.
#include "test_framework.h"
#include "voice_dsp.h"

#include <cmath>
#include <cstring>
#include <vector>

namespace {

const double kPi = 3.14159265358979;

VoiceDspConfig Cfg(int denoise, bool vad, bool agc)
{
    VoiceDspConfig c;
    voice_dsp_default_config(&c);
    c.denoise = denoise;
    c.vad_enabled = vad ? 1 : 0;
    c.aec_enabled = 0;
    c.agc_enabled = agc ? 1 : 0;
    return c;
}

// A tone whose volume rises and falls smoothly, as speech does: (sample, rate)
float Speechish(int n, int rate, double freq)
{
    const double s = (double)n / (double)rate;
    double env = 300.0;
    if (s > 0.2) {
        const double w = std::sin(kPi * (s - 0.2) / 0.12);
        env += 2700.0 * w * w;
    }
    return (float)(env / 32768.0 * std::sin(2.0 * kPi * freq * s + 0.7));
}

// Largest curvature across frame boundaries vs inside frames: a click is a spike
// on the boundary.
void Curvature(const std::vector<float>& out, int frame, double& inner, double& boundary)
{
    inner = boundary = 0.0;
    for (size_t i = 1; i + 1 < out.size(); i++) {
        const double d2 = std::fabs((double)out[i + 1] - 2.0 * out[i] + out[i - 1]);
        const size_t pos = i % (size_t)frame;
        if (pos == 0 || pos == (size_t)frame - 1) { if (d2 > boundary) boundary = d2; }
        else if (d2 > inner) inner = d2;
    }
}

} // namespace

TEST_CASE(VoiceDsp_RatesFramesAndLatency)
{
    ASSERT_TRUE(voice_dsp_create(4000) == nullptr);
    ASSERT_TRUE(voice_dsp_create(400000) == nullptr);
    const int rates[] = { 16000, 44100, 48000, 96000 };
    for (int rate : rates) {
        VoiceDsp* d = voice_dsp_create(rate);
        ASSERT_TRUE(d != nullptr);
        ASSERT_EQ(voice_dsp_sample_rate(d), rate);
        ASSERT_EQ(voice_dsp_frame_size(d), rate / 50);
        ASSERT_EQ(voice_dsp_latency(d), rate / 50);
        voice_dsp_destroy(d);
    }
    voice_dsp_destroy(nullptr);
}

// The plugin path (any block size, framed inside) gives exactly the frame path,
// delayed by one frame.
TEST_CASE(VoiceDsp_StreamingMatchesFramesDelayedByOneFrame)
{
    const int rate = 48000;
    VoiceDsp* framed = voice_dsp_create(rate);
    VoiceDsp* streamed = voice_dsp_create(rate);
    const int frame = voice_dsp_frame_size(framed);
    const VoiceDspConfig cfg = Cfg(VOICE_DSP_DENOISE_STRONG, true, true);

    const int total = frame * 12;
    std::vector<float> in(total), expect(total), got(total);
    for (int n = 0; n < total; n++) in[n] = Speechish(n, rate, 220.0);

    for (int f = 0; f < total / frame; f++) {
        std::memcpy(&expect[f * frame], &in[f * frame], sizeof(float) * frame);
        voice_dsp_process_frame(framed, &expect[f * frame], nullptr, &cfg, nullptr);
    }
    // Host-like ragged blocks, processed in place
    std::vector<float> buf = in;
    const int blocks[] = { 64, 1, 511, 128, 960, 37, 256 };
    int pos = 0, b = 0;
    while (pos < total) {
        int len = blocks[b++ % 7];
        if (pos + len > total) len = total - pos;
        voice_dsp_process(streamed, &buf[pos], &buf[pos], nullptr, len, &cfg);
        pos += len;
    }
    for (int n = 0; n < frame; n++) ASSERT_EQ(buf[n], 0.0f);
    for (int n = frame; n < total; n++) ASSERT_EQ(buf[n], expect[n - frame]);

    voice_dsp_destroy(framed);
    voice_dsp_destroy(streamed);
}

// Two plugin instances on one track or two tracks must not share any state.
TEST_CASE(VoiceDsp_InstancesAreIndependent)
{
    const int rate = 44100;
    const VoiceDspConfig cfg = Cfg(VOICE_DSP_DENOISE_STRONG, true, true);
    VoiceDsp* alone = voice_dsp_create(rate);
    VoiceDsp* a = voice_dsp_create(rate);
    VoiceDsp* b = voice_dsp_create(rate);
    const int frame = voice_dsp_frame_size(a);
    std::vector<float> x(frame), y(frame), z(frame), noise(frame);
    for (int f = 0; f < 10; f++) {
        for (int i = 0; i < frame; i++) {
            x[i] = y[i] = Speechish(f * frame + i, rate, 300.0);
            z[i] = (float)(0.5 * std::sin(2.0 * kPi * 3000.0 * (f * frame + i) / rate));
        }
        voice_dsp_process_frame(alone, x.data(), nullptr, &cfg, nullptr);
        voice_dsp_process_frame(a, y.data(), nullptr, &cfg, nullptr);
        voice_dsp_process_frame(b, z.data(), nullptr, &cfg, nullptr);
        for (int i = 0; i < frame; i++) ASSERT_EQ(x[i], y[i]);
    }
    voice_dsp_destroy(alone);
    voice_dsp_destroy(a);
    voice_dsp_destroy(b);
}

// At 48 kHz the per-sample constants are rescaled: the high-pass still removes a
// DC offset, and a voiced tone still opens the gate (zero-crossing rate scaled).
TEST_CASE(VoiceDsp_48kHighPassAndVoiceGate)
{
    const int rate = 48000;
    VoiceDsp* d = voice_dsp_create(rate);
    const int frame = voice_dsp_frame_size(d);
    VoiceDspConfig cfg = Cfg(VOICE_DSP_DENOISE_STRONG, false, false);
    std::vector<float> buf(frame);
    for (int f = 0; f < 10; f++) {
        for (int i = 0; i < frame; i++) buf[i] = 2000.0f / 32768.0f;
        voice_dsp_process_frame(d, buf.data(), nullptr, &cfg, nullptr);
    }
    ASSERT_TRUE(std::fabs(buf[frame - 1]) < 200.0f / 32768.0f);

    voice_dsp_reset(d);
    cfg = Cfg(VOICE_DSP_DENOISE_OFF, true, false);
    for (int i = 0; i < frame; i++)
        buf[i] = (float)(5000.0 / 32768.0 * std::sin(2.0 * kPi * 400.0 * i / rate));
    float prob = 0.0f;
    ASSERT_EQ(voice_dsp_process_frame(d, buf.data(), nullptr, &cfg, &prob), 1);
    ASSERT_TRUE(prob > 0.35f);
    VoiceDspMeters m;
    voice_dsp_get_meters(d, &m);
    ASSERT_EQ(m.gate_open, 1);
    ASSERT_NEAR(m.in_rms, 5000.0f / 32768.0f / std::sqrt(2.0f), 0.01f);
    ASSERT_NEAR(m.in_peak, 5000.0f / 32768.0f, 0.01f);
    ASSERT_TRUE(m.out_rms > 0.05f);
    ASSERT_NEAR(m.vad_prob, prob, 1e-6f);
    voice_dsp_destroy(d);
}

// AGC and Light denoise change their gain every frame too: ramped, no clicks.
TEST_CASE(VoiceDsp_AgcAndLightGainChangesWithoutClicks)
{
    const int rate = 16000;
    const int configs[2][2] = { { VOICE_DSP_DENOISE_OFF, 1 }, { VOICE_DSP_DENOISE_LIGHT, 0 } };
    for (const auto& c : configs) {
        VoiceDsp* d = voice_dsp_create(rate);
        const int frame = voice_dsp_frame_size(d);
        const VoiceDspConfig cfg = Cfg(c[0], false, c[1] != 0);
        std::vector<float> out;
        std::vector<float> buf(frame);
        for (int f = 0; f < 20; f++) {
            for (int i = 0; i < frame; i++) buf[i] = Speechish(f * frame + i, rate, 150.0);
            voice_dsp_process_frame(d, buf.data(), nullptr, &cfg, nullptr);
            out.insert(out.end(), buf.begin(), buf.end());
        }
        double inner = 0.0, boundary = 0.0;
        Curvature(out, frame, inner, boundary);
        ASSERT_TRUE(boundary <= inner + 4.0 / 32768.0);
        voice_dsp_destroy(d);
    }
}

// Muting resets the gate: the first frame after unmuting fades in.
TEST_CASE(VoiceDsp_ResetGateFadesInAgain)
{
    VoiceDsp* d = voice_dsp_create(16000);
    const int frame = voice_dsp_frame_size(d);
    const VoiceDspConfig cfg = Cfg(VOICE_DSP_DENOISE_OFF, true, false);
    std::vector<float> buf(frame);
    auto speech = [&]() {
        for (int i = 0; i < frame; i++)
            buf[i] = (float)(5000.0 / 32768.0 * std::cos(2.0 * kPi * 400.0 * i / 16000.0));
    };
    speech();
    ASSERT_EQ(voice_dsp_process_frame(d, buf.data(), nullptr, &cfg, nullptr), 1);
    ASSERT_TRUE(buf[0] == 0.0f);          // opened from silence: faded in
    speech();
    voice_dsp_process_frame(d, buf.data(), nullptr, &cfg, nullptr);
    ASSERT_TRUE(buf[0] > 0.1f);           // already open: full level
    voice_dsp_reset_gate(d);
    speech();
    voice_dsp_process_frame(d, buf.data(), nullptr, &cfg, nullptr);
    ASSERT_TRUE(buf[0] == 0.0f);          // after the reset: faded in again
    voice_dsp_destroy(d);
}
