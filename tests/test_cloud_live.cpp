#include "test_framework.h"
#include "cloud_sync.h"
#include "web_admin.h"
#include "voice_chat.h"
#include "tray_manager.h"
#include "desktop_chat.h"

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#else
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#endif

#include <cstring>
#include <cmath>
#include <string>
#include <vector>
#include <algorithm>
#include <atomic>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <map>
#include <mutex>
#include <sstream>
#include <thread>
#include <time.h>
#include "json_mini.h"
#include "system_registry.h"

// -----------------------------------------------------------------------------
// Pilar A: Karamelo Cloud (BYOS Google Drive appDataFolder) Tests
// -----------------------------------------------------------------------------

TEST_CASE(CloudSync_Sha256AndPkceVectors)
{
    // FIPS 180-4 empty string and "abc" vectors
    const uint8_t empty_bytes[1] = { 0 };
    std::string h_empty = CloudSyncComputeSha256Bytes(empty_bytes, 0);
    ASSERT_STR_EQ(h_empty, "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");

    const uint8_t abc[3] = { 'a', 'b', 'c' };
    std::string h_abc = CloudSyncComputeSha256Bytes(abc, 3);
    ASSERT_STR_EQ(h_abc, "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");

    // RFC 7636 Appendix B PKCE S256 vector
    std::string verifier = "dBjftJeZ4CVP-mB92K27uhbUJU1p1r_wW1gFWFOEjXk";
    std::string challenge = CloudSyncBuildPkceChallenge(verifier);
    ASSERT_STR_EQ(challenge, "E9Melhoa2OwvFrEMTJguCHaoeK1t8URWbuGJSstw-cM");
}

TEST_CASE(CloudSync_ManifestRoundtripAndConflictResolution)
{
    CloudProfileManifest m;
    m.schema_version = 1;
    m.app_version = "2.5.0";
    m.device_name = "TEST-PC";
    m.updated_utc = 1730000000LL;

    CloudSaveEntry e1;
    e1.rel_path = "saves/SNES/SuperMarioWorld.srm";
    e1.system_dir = "SNES";
    e1.game_stem = "SuperMarioWorld";
    e1.sha256 = "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad";
    e1.size_bytes = 8192;
    e1.modified_utc = 1730000000LL;
    e1.playtime_sec = 3600;
    m.entries.push_back(e1);

    CloudSaveEntry e2;
    e2.rel_path = "Config/favorites.txt";
    e2.system_dir = "Config";
    e2.game_stem = "favorites";
    e2.sha256 = "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855";
    e2.size_bytes = 512;
    e2.modified_utc = 1729999000LL;
    e2.playtime_sec = 0;
    m.entries.push_back(e2);

    std::string json_text = CloudSyncSerializeManifest(m);
    ASSERT_TRUE(json_text.find("SuperMarioWorld.srm") != std::string::npos);

    CloudProfileManifest parsed;
    ASSERT_TRUE(CloudSyncParseManifest(json_text, parsed));
    ASSERT_EQ(parsed.schema_version, 1);
    ASSERT_STR_EQ(parsed.device_name, "TEST-PC");
    ASSERT_EQ(parsed.entries.size(), (size_t)2);
    ASSERT_STR_EQ(parsed.entries[0].rel_path, "saves/SNES/SuperMarioWorld.srm");
    ASSERT_EQ(parsed.entries[0].size_bytes, (uint64_t)8192);
    ASSERT_EQ(parsed.entries[0].playtime_sec, (uint64_t)3600);

    // Conflict resolution rules
    CloudSaveEntry local_e = parsed.entries[0];
    CloudSaveEntry remote_same = parsed.entries[0];
    ASSERT_EQ(CloudSyncEvaluateConflict(local_e, remote_same, 0), CLOUD_CONFLICT_NONE);

    CloudSaveEntry remote_newer = local_e;
    remote_newer.sha256 = "0000000000000000000000000000000000000000000000000000000000000001";
    remote_newer.modified_utc = local_e.modified_utc + 120;
    ASSERT_EQ(CloudSyncEvaluateConflict(local_e, remote_newer, local_e.modified_utc), CLOUD_CONFLICT_DOWNLOAD_REMOTE);

    CloudSaveEntry local_newer = local_e;
    local_newer.sha256 = "0000000000000000000000000000000000000000000000000000000000000002";
    local_newer.modified_utc = remote_newer.modified_utc + 300;
    ASSERT_EQ(CloudSyncEvaluateConflict(local_newer, remote_newer, remote_newer.modified_utc), CLOUD_CONFLICT_UPLOAD_LOCAL);

    // Diverged when both modified after last_synced_utc
    ASSERT_EQ(CloudSyncEvaluateConflict(local_newer, remote_newer, local_e.modified_utc - 10), CLOUD_CONFLICT_DIVERGED);
}

TEST_CASE(CloudSync_AllowedSyncPathsFilter)
{
    ASSERT_TRUE(CloudSyncIsAllowedSyncPath("saves/SNES/ChronoTrigger.srm"));
    ASSERT_TRUE(CloudSyncIsAllowedSyncPath("saves/GBA/Mother3.sav"));
    ASSERT_TRUE(CloudSyncIsAllowedSyncPath("saves/PlayStation/Castlevania.mcr"));
    ASSERT_TRUE(CloudSyncIsAllowedSyncPath("Config/favorites.txt"));
    ASSERT_TRUE(CloudSyncIsAllowedSyncPath("Config/recent.txt"));

    // Must never sync heavy ROMs/ISOs, savestates, tokens, or path traversals
    ASSERT_FALSE(CloudSyncIsAllowedSyncPath("saves/PlayStation/Castlevania.state0"));
    ASSERT_FALSE(CloudSyncIsAllowedSyncPath("roms/PlayStation/Castlevania.chd"));
    ASSERT_FALSE(CloudSyncIsAllowedSyncPath("saves/../roms/game.iso"));
    ASSERT_FALSE(CloudSyncIsAllowedSyncPath("Config/cloud_token.dat"));
    ASSERT_FALSE(CloudSyncIsAllowedSyncPath("Config/retroachievements.cfg"));
}

// -----------------------------------------------------------------------------
// Pilar B: Local Web Admin Security & BIOS Auditor Tests
// -----------------------------------------------------------------------------

TEST_CASE(WebAdmin_PathTraversalAndMagicValidation)
{
    ASSERT_STR_EQ(WebAdminSanitizeFilename("../../etc/passwd"), "");
    ASSERT_STR_EQ(WebAdminSanitizeFilename("..\\..\\Windows\\win.ini"), "");
    ASSERT_STR_EQ(WebAdminSanitizeFilename(".hidden_file"), "");
    ASSERT_STR_EQ(WebAdminSanitizeFilename("scph5501.bin"), "scph5501.bin");
    ASSERT_STR_EQ(WebAdminSanitizeFilename("Super Mario World (USA).sfc"), "Super Mario World (USA).sfc");

    ASSERT_TRUE(WebAdminIsAllowedUploadExtension("scph5501.bin"));
    ASSERT_TRUE(WebAdminIsAllowedUploadExtension("metal_slug.zip"));
    ASSERT_TRUE(WebAdminIsAllowedUploadExtension("castlevania.chd"));
    ASSERT_FALSE(WebAdminIsAllowedUploadExtension("malware.exe"));
    ASSERT_FALSE(WebAdminIsAllowedUploadExtension("script.bat"));
    ASSERT_FALSE(WebAdminIsAllowedUploadExtension("shell.sh"));
    ASSERT_FALSE(WebAdminIsAllowedUploadExtension("payload.dll"));

    const uint8_t zip_hdr[8] = { 'P', 'K', 0x03, 0x04, 0x00, 0x00, 0x00, 0x00 };
    const uint8_t bad_zip[8] = { 'M', 'Z', 0x90, 0x00, 0x03, 0x00, 0x00, 0x00 };
    ASSERT_TRUE(WebAdminValidateMagicAndContent("game.zip", zip_hdr, sizeof(zip_hdr)));
    ASSERT_FALSE(WebAdminValidateMagicAndContent("game.zip", bad_zip, sizeof(bad_zip)));

    const uint8_t chd_hdr[8] = { 'M', 'C', 'o', 'm', 'p', 'r', 'H', 'D' };
    ASSERT_TRUE(WebAdminValidateMagicAndContent("disc.chd", chd_hdr, sizeof(chd_hdr)));
    ASSERT_FALSE(WebAdminValidateMagicAndContent("disc.chd", zip_hdr, sizeof(zip_hdr)));
}

TEST_CASE(WebAdmin_BiosAuditorAndLoopbackHttpSecurity)
{
    WebAdminInit();
    std::string audit_json = WebAdminBuildBiosAuditJson();
    ASSERT_TRUE(audit_json.find("\"items\":[") != std::string::npos);
    ASSERT_TRUE(audit_json.find("PlayStation 2") != std::string::npos);
    ASSERT_TRUE(audit_json.find("Sega Saturn") != std::string::npos);

    // Start WebAdmin bound strictly to 127.0.0.1 for unit test verification
    ASSERT_TRUE(WebAdminStart(18089, true));
    ASSERT_TRUE(WebAdminIsRunning());

    auto http_req = [](const std::string& req) -> std::string {
        int s = (int)socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
        if (s < 0) return "";
        sockaddr_in addr{};
        addr.sin_family = AF_INET;
        addr.sin_port = htons(18089);
        addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        if (connect(s, (sockaddr*)&addr, sizeof(addr)) != 0) {
#ifdef _WIN32
            closesocket(s);
#else
            close(s);
#endif
            return "";
        }
        send(s, req.data(), (int)req.size(), 0);
        std::string resp;
        char buf[2048];
        for (;;) {
            int n = recv(s, buf, sizeof(buf), 0);
            if (n <= 0) break;
            resp.append(buf, (size_t)n);
        }
#ifdef _WIN32
        closesocket(s);
#else
        close(s);
#endif
        return resp;
    };

    // 1. Check CSP and security headers on GET /
    std::string get_root = http_req("GET / HTTP/1.1\r\nHost: 127.0.0.1:18089\r\nConnection: close\r\n\r\n");
    ASSERT_TRUE(get_root.find("HTTP/1.1 200 OK") != std::string::npos);
    ASSERT_TRUE(get_root.find("Content-Security-Policy: default-src 'self'") != std::string::npos);
    ASSERT_TRUE(get_root.find("X-Frame-Options: DENY") != std::string::npos);

    // 2. Unauthenticated GET /api/bios-audit must return 401
    std::string unauth = http_req("GET /api/bios-audit HTTP/1.1\r\nHost: 127.0.0.1:18089\r\nConnection: close\r\n\r\n");
    ASSERT_TRUE(unauth.find("HTTP/1.1 401") != std::string::npos);

    // 3. Authenticate with generated 4-digit PIN
    std::string pin = WebAdminGetPin();
    ASSERT_EQ(pin.size(), (size_t)4);
    std::string login_body = "{\"pin\":\"" + pin + "\"}";
    std::string login_req =
        "POST /api/login HTTP/1.1\r\n"
        "Host: 127.0.0.1:18089\r\n"
        "Content-Type: application/json\r\n"
        "Content-Length: " + std::to_string(login_body.size()) + "\r\n"
        "Connection: close\r\n\r\n" + login_body;
    std::string login_resp = http_req(login_req);
    ASSERT_TRUE(login_resp.find("HTTP/1.1 200 OK") != std::string::npos);
    ASSERT_TRUE(login_resp.find("HttpOnly; SameSite=Strict") != std::string::npos);
    ASSERT_TRUE(login_resp.find("\"csrf_token\":\"") != std::string::npos);

    // Extract session cookie
    size_t ck_pos = login_resp.find("karamelo_sid=");
    ASSERT_TRUE(ck_pos != std::string::npos);
    size_t ck_end = login_resp.find(';', ck_pos);
    std::string sid_cookie = login_resp.substr(ck_pos, ck_end - ck_pos);

    // 4. POST /api/upload without X-CSRF-Token must be rejected with 403 Forbidden
    std::string no_csrf_req =
        "POST /api/upload?target=bios&filename=scph5501.bin HTTP/1.1\r\n"
        "Host: 127.0.0.1:18089\r\n"
        "Cookie: " + sid_cookie + "\r\n"
        "Content-Length: 4\r\n"
        "Connection: close\r\n\r\nTEST";
    std::string no_csrf_resp = http_req(no_csrf_req);
    ASSERT_TRUE(no_csrf_resp.find("HTTP/1.1 403") != std::string::npos);

    // 5. Test RetroAchievements & Emulation APIs via Web Studio
    std::string ra_req =
        "GET /api/ra/status HTTP/1.1\r\n"
        "Host: 127.0.0.1:18089\r\n"
        "Cookie: " + sid_cookie + "\r\n"
        "Connection: close\r\n\r\n";
    std::string ra_resp = http_req(ra_req);
    ASSERT_TRUE(ra_resp.find("HTTP/1.1 200 OK") != std::string::npos);
    ASSERT_TRUE(ra_resp.find("\"username\":") != std::string::npos);
    // The saved password or token never goes over the network, only the fact
    // that one exists.
    ASSERT_TRUE(ra_resp.find("\"has_token\":") != std::string::npos);
    ASSERT_TRUE(ra_resp.find("\"token\":") == std::string::npos);

    std::string ach_req =
        "GET /api/ra/achievements HTTP/1.1\r\n"
        "Host: 127.0.0.1:18089\r\n"
        "Cookie: " + sid_cookie + "\r\n"
        "Connection: close\r\n\r\n";
    std::string ach_resp = http_req(ach_req);
    ASSERT_TRUE(ach_resp.find("HTTP/1.1 200 OK") != std::string::npos);
    ASSERT_TRUE(ach_resp.find("\"achievements\":") != std::string::npos);

    std::string emu_req =
        "GET /api/emulation/config HTTP/1.1\r\n"
        "Host: 127.0.0.1:18089\r\n"
        "Cookie: " + sid_cookie + "\r\n"
        "Connection: close\r\n\r\n";
    std::string emu_resp = http_req(emu_req);
    ASSERT_TRUE(emu_resp.find("HTTP/1.1 200 OK") != std::string::npos);
    ASSERT_TRUE(emu_resp.find("\"aspect\":") != std::string::npos);

    // 6. Test Systems Visibility APIs
    std::string sys_vis_req =
        "GET /api/systems/visibility HTTP/1.1\r\n"
        "Host: 127.0.0.1:18089\r\n"
        "Cookie: " + sid_cookie + "\r\n"
        "Connection: close\r\n\r\n";
    std::string sys_vis_resp = http_req(sys_vis_req);
    ASSERT_TRUE(sys_vis_resp.find("HTTP/1.1 200 OK") != std::string::npos);
    ASSERT_TRUE(sys_vis_resp.find("\"total\":39") != std::string::npos);
    ASSERT_TRUE(sys_vis_resp.find("\"visible_count\":") != std::string::npos);
    ASSERT_TRUE(sys_vis_resp.find("Super Nintendo") != std::string::npos);
    ASSERT_TRUE(sys_vis_resp.find("Zeebo") != std::string::npos);

    size_t csrf_pos = login_resp.find("\"csrf_token\":\"");
    ASSERT_TRUE(csrf_pos != std::string::npos);
    size_t csrf_start = csrf_pos + 14;
    size_t csrf_end = login_resp.find('"', csrf_start);
    std::string csrf_tok = login_resp.substr(csrf_start, csrf_end - csrf_start);

    std::string post_vis_req =
        "POST /api/systems/visibility HTTP/1.1\r\n"
        "Host: 127.0.0.1:18089\r\n"
        "Cookie: " + sid_cookie + "\r\n"
        "X-CSRF-Token: " + csrf_tok + "\r\n"
        "Content-Type: application/json\r\n"
        "Content-Length: 21\r\n"
        "Connection: close\r\n\r\n"
        "{\"action\":\"show_all\"}";
    std::string post_vis_resp = http_req(post_vis_req);
    ASSERT_TRUE(post_vis_resp.find("HTTP/1.1 200 OK") != std::string::npos);

    WebAdminStop();
    ASSERT_FALSE(WebAdminIsRunning());
}

// -----------------------------------------------------------------------------
// Pilar C, D & E: Voice Chat DSP, Tray & Ephemeral Live Chat Tests
// -----------------------------------------------------------------------------

TEST_CASE(VoiceChat_ModularDspAndPacketFraming)
{
    VoiceChatInit();
    VoiceChatSetEnabled(true);
    VoiceChatSetAecEnabled(true);
    VoiceChatSetAgcEnabled(true);
    VoiceChatSetVadEnabled(true);
    VoiceChatSetVadSensitivity(VOICE_VAD_MEDIUM);

    const size_t kFrameSamples = 320; // 20ms @ 16kHz
    int16_t silence_mic[kFrameSamples] = { 0 };
    int16_t ref_echo[kFrameSamples] = { 0 };

    // Silence must be gated by the voice detector (returns false = do not transmit packet)
    VoiceChatSetDenoiseEngine(VOICE_DENOISE_STRONG);
    VoiceChatConfig cfg = VoiceChatGetConfig();
    float vad_prob = 0.0f;
    bool vad_silence = VoiceChatProcessFrame(silence_mic, kFrameSamples, ref_echo, cfg, &vad_prob);
    ASSERT_FALSE(vad_silence);

    // Simulated speech signal (400 Hz + 800 Hz harmonic above VAD threshold)
    int16_t speech_mic[kFrameSamples];
    for (size_t i = 0; i < kFrameSamples; i++) {
        double t = (double)i / 16000.0;
        speech_mic[i] = (int16_t)(4500.0 * std::sin(2.0 * 3.14159265 * 400.0 * t) +
                                  2500.0 * std::sin(2.0 * 3.14159265 * 800.0 * t));
    }

    // Test all 3 selectable denoise engines (strong, light, off)
    for (int eng = 0; eng <= 2; eng++) {
        VoiceChatSetDenoiseEngine((VoiceDenoiseEngine)eng);
        cfg = VoiceChatGetConfig();
        int16_t frame_buf[kFrameSamples];
        std::memcpy(frame_buf, speech_mic, sizeof(speech_mic));
        bool active = VoiceChatProcessFrame(frame_buf, kFrameSamples, ref_echo, cfg, &vad_prob);
        ASSERT_TRUE(active);
    }

    // Test KVC1 UDP packet framing
    std::vector<uint8_t> pkt;
    ASSERT_TRUE(VoiceChatBuildPacket(42, true, speech_mic, kFrameSamples, pkt));
    ASSERT_TRUE(pkt.size() > 10);

    uint32_t parsed_seq = 0;
    bool parsed_vad = false;
    std::vector<int16_t> decoded_pcm;
    ASSERT_TRUE(VoiceChatParsePacket(pkt.data(), pkt.size(), &parsed_seq, &parsed_vad, decoded_pcm));
    ASSERT_EQ(parsed_seq, (uint32_t)42);
    ASSERT_TRUE(parsed_vad);
    ASSERT_EQ(decoded_pcm.size(), kFrameSamples);
    ASSERT_TRUE(std::abs((int)decoded_pcm[10] - (int)speech_mic[10]) <= std::abs((int)speech_mic[10]) / 16 + 64);

    VoiceChatShutdown();
}

TEST_CASE(VoiceChat_DenoiseStrongHighPassAndFrameContinuity)
{
    VoiceChatInit();
    VoiceChatConfig cfg;
    cfg.enabled = true;
    cfg.mic_muted = false;
    cfg.aec_enabled = false;
    cfg.agc_enabled = false;
    cfg.vad_enabled = false;
    cfg.denoise_engine = VOICE_DENOISE_STRONG;

    const size_t kN = 320;
    int16_t ref[kN] = { 0 };

    // 1. Continuous 400 Hz tone across two frames: boundary step must stay smooth
    int16_t f1[kN], f2[kN];
    for (size_t i = 0; i < kN; i++) {
        f1[i] = (int16_t)(4000.0 * std::sin(2.0 * 3.14159265358979 * 400.0 * (double)i / 16000.0));
        f2[i] = (int16_t)(4000.0 * std::sin(2.0 * 3.14159265358979 * 400.0 * (double)(kN + i) / 16000.0));
    }
    VoiceChatProcessFrame(f1, kN, ref, cfg, nullptr);
    VoiceChatProcessFrame(f2, kN, ref, cfg, nullptr);
    int boundary_jump = std::abs((int)f2[0] - (int)f1[kN - 1]);
    int max_inner_step = 0;
    for (size_t i = 1; i < kN; i++) {
        int d = std::abs((int)f2[i] - (int)f2[i - 1]);
        if (d > max_inner_step) max_inner_step = d;
    }
    ASSERT_TRUE(boundary_jump <= max_inner_step + 64);

    // 2. DC / low-frequency rumble (2000 constant) must be heavily attenuated by the HPF
    VoiceChatInit();
    int16_t dc_buf[kN];
    for (int iter = 0; iter < 10; iter++) {
        for (size_t i = 0; i < kN; i++) dc_buf[i] = 2000;
        VoiceChatProcessFrame(dc_buf, kN, ref, cfg, nullptr);
    }
    ASSERT_TRUE(std::abs((int)dc_buf[kN - 1]) < 200);
}

// The Strong gain changes from frame to frame; applied as a step it clicks on the
// boundary. A click shows as a spike in the second difference (curvature) of the
// output, so the curvature across each frame boundary must not exceed the largest
// curvature inside the frames. Speech-like input: a 150 Hz tone whose volume rises
// and falls smoothly, as a voice does (a constant tone keeps the gain constant and
// would not catch this).
TEST_CASE(VoiceChat_DenoiseStrongGainChangesWithoutClicks)
{
    VoiceChatInit();
    VoiceChatConfig cfg;
    cfg.enabled = true;
    cfg.mic_muted = false;
    cfg.aec_enabled = false;
    cfg.agc_enabled = false;
    cfg.vad_enabled = false;
    cfg.denoise_engine = VOICE_DENOISE_STRONG;

    const size_t kN = 320;
    const int kFrames = 20;
    int16_t ref[kN] = { 0 };
    std::vector<double> out;
    for (int f = 0; f < kFrames; f++) {
        int16_t frame[kN];
        for (size_t i = 0; i < kN; i++) {
            const double n = (double)(f * (int)kN + (int)i);
            const double s = n / 16000.0;
            double env = 300.0;
            if (s > 0.2) {
                const double w = std::sin(3.14159265358979 * (s - 0.2) / 0.12);
                env += 2700.0 * w * w;
            }
            frame[i] = (int16_t)(env * std::sin(2.0 * 3.14159265358979 * 150.0 * n / 16000.0 + 0.7));
        }
        VoiceChatProcessFrame(frame, kN, ref, cfg, nullptr);
        for (size_t i = 0; i < kN; i++) out.push_back((double)frame[i]);
    }

    double inner = 0.0, boundary = 0.0;
    for (size_t i = 1; i + 1 < out.size(); i++) {
        const double d2 = std::fabs(out[i + 1] - 2.0 * out[i] + out[i - 1]);
        const size_t pos = i % kN;
        if (pos == 0 || pos == kN - 1) { if (d2 > boundary) boundary = d2; }
        else if (d2 > inner) inner = d2;
    }
    ASSERT_TRUE(boundary <= inner + 4.0);
}

// Speech that comes back right after the hangover's fade-out frame must start with
// the fade-in: that frame ended at zero, so starting at full level would click.
TEST_CASE(VoiceChat_VadSpeechResumingAfterFadeOutFadesIn)
{
    VoiceChatInit();
    VoiceChatConfig cfg;
    cfg.enabled = true;
    cfg.mic_muted = false;
    cfg.aec_enabled = false;
    cfg.agc_enabled = false;
    cfg.vad_enabled = true;
    cfg.vad_sensitivity = VOICE_VAD_MEDIUM;
    cfg.denoise_engine = VOICE_DENOISE_OFF;

    const size_t kN = 320;
    int16_t ref[kN] = { 0 };
    auto speech = [&](int16_t* buf) {
        // Cosine: full level on the first sample, where a missing fade-in shows
        for (size_t i = 0; i < kN; i++)
            buf[i] = (int16_t)(5000.0 * std::cos(2.0 * 3.14159265358979 * 400.0 * (double)i / 16000.0));
    };
    int16_t buf[kN];
    speech(buf);
    ASSERT_TRUE(VoiceChatProcessFrame(buf, kN, ref, cfg, nullptr));

    // 12 silent frames: the 12th is the last hangover frame and ends on the fade-out
    for (int f = 0; f < 12; f++) {
        std::memset(buf, 0, sizeof(buf));
        ASSERT_TRUE(VoiceChatProcessFrame(buf, kN, ref, cfg, nullptr));
    }

    speech(buf);
    ASSERT_TRUE(VoiceChatProcessFrame(buf, kN, ref, cfg, nullptr));
    ASSERT_TRUE(std::abs((int)buf[0]) < 200);
}

TEST_CASE(VoiceChat_VadHangoverKeepsTrailingSpeechAlive)
{
    VoiceChatInit();
    VoiceChatConfig cfg;
    cfg.enabled = true;
    cfg.mic_muted = false;
    cfg.aec_enabled = false;
    cfg.agc_enabled = false;
    cfg.vad_enabled = true;
    cfg.vad_sensitivity = VOICE_VAD_MEDIUM;
    cfg.denoise_engine = VOICE_DENOISE_OFF;

    const size_t kN = 320;
    int16_t ref[kN] = { 0 };
    int16_t speech[kN];
    for (size_t i = 0; i < kN; i++)
        speech[i] = (int16_t)(5000.0 * std::sin(2.0 * 3.14159265358979 * 400.0 * (double)i / 16000.0));

    // Open gate with speech
    ASSERT_TRUE(VoiceChatProcessFrame(speech, kN, ref, cfg, nullptr));

    // First silent frame right after speech must stay open (hangover)
    int16_t sil[kN] = { 0 };
    ASSERT_TRUE(VoiceChatProcessFrame(sil, kN, ref, cfg, nullptr));

    // After 15 silent frames (> 240 ms hangover), gate must close
    bool last = true;
    for (int f = 0; f < 15; f++) {
        std::memset(sil, 0, sizeof(sil));
        last = VoiceChatProcessFrame(sil, kN, ref, cfg, nullptr);
    }
    ASSERT_FALSE(last);
}

TEST_CASE(VoiceChat_AecReducesCorrelatedEcho)
{
    VoiceChatInit();
    VoiceChatConfig cfg;
    cfg.enabled = true;
    cfg.mic_muted = false;
    cfg.aec_enabled = true;
    cfg.agc_enabled = false;
    cfg.vad_enabled = false;
    cfg.denoise_engine = VOICE_DENOISE_OFF;

    const size_t kN = 320;
    int16_t ref[kN], mic[kN];
    double in_sq = 0.0, out_sq = 0.0;
    for (int iter = 0; iter < 12; iter++) {
        for (size_t i = 0; i < kN; i++) {
            double t = (double)(iter * kN + i) / 16000.0;
            int16_t r = (int16_t)(6000.0 * std::sin(2.0 * 3.14159265358979 * 350.0 * t) +
                                  4000.0 * std::sin(2.0 * 3.14159265358979 * 910.0 * t));
            ref[i] = r;
            // Pure scaled echo (0.5x)
            mic[i] = (int16_t)(r / 2);
            if (iter == 11) in_sq += (double)mic[i] * (double)mic[i];
        }
        VoiceChatProcessFrame(mic, kN, ref, cfg, nullptr);
        if (iter == 11) {
            for (size_t i = 0; i < kN; i++) out_sq += (double)mic[i] * (double)mic[i];
        }
    }
    // Residual echo RMS must be strictly lower than original echo RMS
    ASSERT_TRUE(out_sq < in_sq * 0.25);
}

TEST_CASE(DesktopChat_WireFormatEphemeralRamAndChallenge)
{
    DesktopChatSetNetworkAllowed(false);
    DesktopChatInit();
    DesktopChatSetNickname("GuhPlayer");
    DesktopChatSetRoom(LIVE_ROOM_ARCADE_FIGHT);

    LiveChatMessage msg;
    msg.sender = "GuhPlayer";
    msg.text = "Quem vem KOF 98?";
    msg.game_challenge = "The King of Fighters '98";
    msg.host_ip = "192.168.1.50";
    msg.host_port = 55435;
    msg.timestamp_utc = 1730000123LL;

    std::string wire = DesktopChatFormatWireMessage(LIVE_ROOM_ARCADE_FIGHT, msg);
    ASSERT_TRUE(wire.find("\"sender\":\"GuhPlayer\"") != std::string::npos);

    LiveChatRoom parsed_room = LIVE_ROOM_LOUNGE;
    LiveChatMessage parsed;
    ASSERT_TRUE(DesktopChatParseWireMessage(wire, &parsed_room, parsed));
    ASSERT_EQ(parsed_room, LIVE_ROOM_ARCADE_FIGHT);
    ASSERT_STR_EQ(parsed.sender, "GuhPlayer");
    ASSERT_STR_EQ(parsed.text, "Quem vem KOF 98?");
    ASSERT_STR_EQ(parsed.game_challenge, "The King of Fighters '98");
    ASSERT_STR_EQ(parsed.host_ip, "192.168.1.50");
    ASSERT_EQ(parsed.host_port, 55435);

    ASSERT_TRUE(DesktopChatPostMessage("Salve galera do Arcade!"));
    ASSERT_TRUE(DesktopChatSendChallenge("Street Fighter III: 3rd Strike"));
    ASSERT_TRUE(DesktopChatGetRoomMessages().size() >= 2);
    // An invite of ours is not one to accept: that would connect this PC to itself.
    ASSERT_FALSE(DesktopChatAcceptLastChallenge());
    // One from the network is, and it arrives only once even if it came twice.
    const std::string incoming = "KRMC1 0badf00d m " + wire;
    const size_t before_invite = DesktopChatGetRoomMessages().size();
    ASSERT_TRUE(DesktopChatHandleDatagram(incoming, "192.168.1.50"));
    ASSERT_FALSE(DesktopChatHandleDatagram(incoming, "192.168.1.50"));
    ASSERT_EQ(DesktopChatGetRoomMessages().size(), before_invite + 1);
    ASSERT_TRUE(DesktopChatAcceptLastChallenge());

    // Typing a name changes it, and it survives the next start.
    std::error_code nick_ec;
    std::filesystem::remove("Config/chat_nick.txt", nick_ec);
    ASSERT_TRUE(DesktopChatSubmitInput("/nome Guh Teste"));
    ASSERT_STR_EQ(DesktopChatGetNickname(), "Guh Teste");
    DesktopChatShutdown();
    DesktopChatInit();
    ASSERT_STR_EQ(DesktopChatGetNickname(), "Guh Teste");
    std::filesystem::remove("Config/chat_nick.txt", nick_ec);

    // Verify In-Game Overlay renders cleanly onto a 640x360 canvas
    std::vector<uint32_t> canvas(640 * 360, 0);
    DesktopChatSetOverlayVisible(true);
    DesktopChatRenderOverlay(canvas.data(), 640, 360);
    bool any_pixel_drawn = false;
    for (uint32_t px : canvas) {
        if (px != 0) { any_pixel_drawn = true; break; }
    }
    ASSERT_TRUE(any_pixel_drawn);

    // Ephemeral RAM wipe on shutdown
    DesktopChatShutdown();
    ASSERT_EQ(DesktopChatGetRoomMessages().size(), (size_t)0);
}

TEST_CASE(DesktopChat_FriendsListAndKarameloTagPresence)
{
    DesktopChatSetNetworkAllowed(false);
    DesktopChatInit();

    // 1. KarameloTag BattleTag format
    std::string tag = DesktopChatGetKarameloTag();
    ASSERT_TRUE(tag.find('#') != std::string::npos);
    DesktopChatSetKarameloTag("GuhPlayer#7777");
    ASSERT_STR_EQ(DesktopChatGetKarameloTag(), "GuhPlayer#7777");

    // 2. Room codes (KRM-XXXX)
    std::string room_code = DesktopChatGenerateRoomCode("192.168.1.100", 55435);
    ASSERT_TRUE(room_code.rfind("KRM-", 0) == 0);
    ASSERT_EQ(room_code.length(), (size_t)15);

    std::string resolved_ip;
    int resolved_port = 0;
    ASSERT_TRUE(DesktopChatResolveRoomCode(room_code, resolved_ip, resolved_port));
    ASSERT_STR_EQ(resolved_ip, "192.168.1.100");
    ASSERT_EQ(resolved_port, 55435);

    // 3. Persistent Friends list & favorites
    ASSERT_TRUE(DesktopChatAddFriend("RetroChamp#1234", "RetroChamp"));
    ASSERT_TRUE(DesktopChatIsFriend("RetroChamp#1234"));
    ASSERT_TRUE(DesktopChatToggleFriendFavorite("RetroChamp#1234"));

    auto friends = DesktopChatGetFriends();
    ASSERT_TRUE(friends.size() >= 1);
    bool found_friend = false;
    for (const auto& fr : friends) {
        if (fr.tag == "RetroChamp#1234") {
            found_friend = true;
            ASSERT_TRUE(fr.favorite);
            break;
        }
    }
    ASSERT_TRUE(found_friend);

    // 4. Peer discovery and presence syncing to friend status
    LobbyPresencePeer peer;
    peer.tag = "RetroChamp#1234";
    peer.host_ip = "192.168.1.120";
    peer.host_port = 55435;
    peer.current_game = "Street Fighter Alpha 3";
    peer.status = 2;
    peer.last_seen_utc = (int64_t)time(NULL);
    DesktopChatRegisterPeerPresence(peer);

    auto peers = DesktopChatGetActivePeers();
    ASSERT_TRUE(peers.size() >= 1);

    // Presence automatically updates friend online and active game info
    friends = DesktopChatGetFriends();
    for (const auto& fr : friends) {
        if (fr.tag == "RetroChamp#1234") {
            ASSERT_TRUE(fr.online);
            ASSERT_STR_EQ(fr.current_game, "Street Fighter Alpha 3");
            break;
        }
    }

    // 5. Clean friend removal
    ASSERT_TRUE(DesktopChatRemoveFriend("RetroChamp#1234"));
    ASSERT_FALSE(DesktopChatIsFriend("RetroChamp#1234"));

    DesktopChatShutdown();
}

// -----------------------------------------------------------------------------
// Voice on the wire
// -----------------------------------------------------------------------------

TEST_CASE(VoiceChat_MuLawKeepsQuietSpeech)
{
    // Keeping only the high byte turned everything under 256 into silence.
    const size_t kCount = 320;
    std::vector<int16_t> pcm(kCount);
    double signal_energy = 0.0;
    for (size_t i = 0; i < kCount; i++) {
        pcm[i] = (int16_t)(200.0 * std::sin(2.0 * 3.14159265 * 300.0 * (double)i / 16000.0));
        signal_energy += (double)pcm[i] * (double)pcm[i];
    }

    std::vector<uint8_t> packet;
    ASSERT_TRUE(VoiceChatBuildPacket(77, true, pcm.data(), kCount, packet));
    ASSERT_EQ(packet.size(), (size_t)(11 + kCount));

    uint32_t seq = 0;
    bool vad = false;
    std::vector<int16_t> out;
    ASSERT_TRUE(VoiceChatParsePacket(packet.data(), packet.size(), &seq, &vad, out));
    ASSERT_EQ(seq, (uint32_t)77);
    ASSERT_TRUE(vad);
    ASSERT_EQ(out.size(), kCount);

    double noise_energy = 0.0;
    for (size_t i = 0; i < kCount; i++) {
        double d = (double)pcm[i] - (double)out[i];
        noise_energy += d * d;
    }
    // At least 20 dB of signal over quantization noise.
    ASSERT_TRUE(signal_energy > noise_energy * 100.0);

    packet[0] = 'X';
    ASSERT_FALSE(VoiceChatParsePacket(packet.data(), packet.size(), &seq, &vad, out));
}

TEST_CASE(VoiceChat_OffByDefaultAndFollowsTheMatch)
{
    VoiceChatConfig fresh;
    ASSERT_FALSE(fresh.enabled); // opening the microphone is the player's decision

    VoiceChatSetEnabled(false);
    VoiceChatSyncWithNetplay(true, "127.0.0.1");
    ASSERT_FALSE(VoiceChatIsActive());
    VoiceChatSyncWithNetplay(false, "");
    ASSERT_FALSE(VoiceChatIsActive());
}

// -----------------------------------------------------------------------------
// Chat over the network
// -----------------------------------------------------------------------------

TEST_CASE(DesktopChat_RoomCodeWorksOnAnotherMachine)
{
    DesktopChatSetNetworkAllowed(false);
    // The code alone must carry the address: nothing is registered anywhere.
    std::string code = DesktopChatGenerateRoomCode("203.0.113.77", 55435);
    ASSERT_EQ(code.size(), (size_t)15);
    ASSERT_TRUE(code.rfind("KRM-", 0) == 0);

    std::string ip;
    int port = 0;
    ASSERT_TRUE(DesktopChatResolveRoomCode(code, ip, port));
    ASSERT_STR_EQ(ip, "203.0.113.77");
    ASSERT_EQ(port, 55435);

    // Typed by hand: lower case, without dashes.
    std::string typed;
    for (char c : code)
        if (c != '-') typed += (char)tolower((unsigned char)c);
    ip.clear();
    ASSERT_TRUE(DesktopChatResolveRoomCode(typed, ip, port));
    ASSERT_STR_EQ(ip, "203.0.113.77");

    // One wrong letter must not connect somewhere else.
    std::string wrong = code;
    wrong[wrong.size() - 1] = (wrong[wrong.size() - 1] == '2') ? '3' : '2';
    ASSERT_FALSE(DesktopChatResolveRoomCode(wrong, ip, port));
    ASSERT_FALSE(DesktopChatResolveRoomCode("KRM-1234", ip, port));
    ASSERT_STR_EQ(DesktopChatGenerateRoomCode("not-an-ip", 55435), "");
}

TEST_CASE(DesktopChat_ReceivesMessagesAndPresenceFromTheNetwork)
{
    DesktopChatSetNetworkAllowed(false);
    DesktopChatInit();
    DesktopChatSetRoom(LIVE_ROOM_LOUNGE);
    DesktopChatClearRoomMessages();
    size_t before = DesktopChatGetRoomMessages().size();

    LiveChatMessage msg;
    msg.sender = "Amigo";
    msg.text = "bora jogar";
    msg.game_challenge = "Tatsujin";
    msg.host_ip = "10.9.9.9"; // what the packet claims
    msg.host_port = 55435;
    std::string wire = "KRMC1 deadbeef m " + DesktopChatFormatWireMessage(LIVE_ROOM_LOUNGE, msg);
    ASSERT_TRUE(DesktopChatHandleDatagram(wire, "192.168.0.20"));

    auto msgs = DesktopChatGetRoomMessages();
    ASSERT_EQ(msgs.size(), before + 1);
    ASSERT_STR_EQ(msgs.back().sender, "Amigo");
    // An invite connects to whoever sent it, whatever the text says.
    ASSERT_STR_EQ(msgs.back().host_ip, "192.168.0.20");
    std::string ip;
    int port = 0;
    ASSERT_TRUE(DesktopChatResolveRoomCode(msgs.back().room_code, ip, port));
    ASSERT_STR_EQ(ip, "192.168.0.20");

    std::string presence = "KRMC1 deadbeef p {\"tag\":\"Amigo#4242\",\"game\":\"Tatsujin\",\"port\":55435,\"status\":2,\"challenge\":false}";
    ASSERT_TRUE(DesktopChatHandleDatagram(presence, "192.168.0.21"));
    bool seen = false;
    for (const auto& p : DesktopChatGetActivePeers()) {
        if (p.tag == "Amigo#4242") {
            seen = true;
            ASSERT_STR_EQ(p.host_ip, "192.168.0.21");
            ASSERT_STR_EQ(p.current_game, "Tatsujin");
        }
    }
    ASSERT_TRUE(seen);

    // Garbage and floods from the network.
    ASSERT_FALSE(DesktopChatHandleDatagram("oi", "192.168.0.22"));
    ASSERT_FALSE(DesktopChatHandleDatagram("KRMC1 deadbeef m {nao e json", "192.168.0.22"));
    int accepted = 0;
    for (int i = 0; i < 60; i++)
        if (DesktopChatHandleDatagram(wire, "192.168.0.30")) accepted++;
    ASSERT_TRUE(accepted <= 20);

    DesktopChatShutdown();
}

// -----------------------------------------------------------------------------
// Cloud sync against a local stand-in for the Google Drive API
// -----------------------------------------------------------------------------

namespace {

struct MockDriveFile {
    std::string id, name, sha256, mtime, content;
};

struct MockDrive {
    std::atomic<bool> running{false};
    std::thread thread;
    int port = 0;
    int listen_sock = -1;
    std::mutex mtx;
    std::map<std::string, MockDriveFile> files; // by id
    int next_id = 1;

    static void CloseSock(int s) {
#ifdef _WIN32
        closesocket(s);
#else
        close(s);
#endif
    }

    static std::string Header(const std::string& headers, const std::string& name) {
        std::string lower = headers, key = name + ":";
        std::transform(lower.begin(), lower.end(), lower.begin(), [](unsigned char c) { return (char)tolower(c); });
        std::transform(key.begin(), key.end(), key.begin(), [](unsigned char c) { return (char)tolower(c); });
        size_t p = lower.find(key);
        if (p == std::string::npos) return "";
        p += key.size();
        size_t e = headers.find("\r\n", p);
        std::string v = headers.substr(p, e - p);
        while (!v.empty() && v[0] == ' ') v.erase(0, 1);
        return v;
    }

    void ApplyUpload(const std::string& headers, const std::string& body, MockDriveFile& f) {
        std::string ctype = Header(headers, "Content-Type");
        std::string boundary = ctype.substr(ctype.find("boundary=") + 9);
        std::string sep = "--" + boundary;
        size_t p1 = body.find(sep);
        size_t meta_at = body.find("\r\n\r\n", p1) + 4;
        size_t p2 = body.find(sep, meta_at);
        std::string meta = body.substr(meta_at, p2 - meta_at - 2);
        size_t data_at = body.find("\r\n\r\n", p2) + 4;
        size_t p3 = body.find("\r\n" + sep + "--", data_at);
        f.content = body.substr(data_at, p3 - data_at);

        JsonValue root;
        std::string err;
        if (JsonParse(meta, root, err) && root.type == JsonValue::Object) {
            if (const JsonValue* n = root.Find("name")) f.name = n->str;
            if (const JsonValue* props = root.Find("appProperties")) {
                if (const JsonValue* v = props->Find("sha256")) f.sha256 = v->str;
                if (const JsonValue* v = props->Find("mtime")) f.mtime = v->str;
            }
        }
    }

    void Serve(int cli) {
        std::string req;
        char buf[8192];
        size_t head_end = std::string::npos, need = 0;
        for (;;) {
            int n = recv(cli, buf, sizeof(buf), 0);
            if (n <= 0) break;
            req.append(buf, (size_t)n);
            if (head_end == std::string::npos) {
                head_end = req.find("\r\n\r\n");
                if (head_end != std::string::npos)
                    need = (size_t)atoll(Header(req.substr(0, head_end + 2), "Content-Length").c_str());
            }
            if (head_end != std::string::npos && req.size() >= head_end + 4 + need) break;
        }
        if (head_end == std::string::npos) return;
        std::string headers = req.substr(0, head_end + 2);
        std::string body = req.substr(head_end + 4);
        std::istringstream line(headers);
        std::string method, target;
        line >> method >> target;

        int status = 200;
        std::string out = "{}";
        std::lock_guard<std::mutex> lk(mtx);
        if (target == "/token") {
            if (body.find("refresh_token=good") != std::string::npos) out = "{\"access_token\":\"AT\"}";
            else { status = 400; out = "{\"error\":\"invalid_grant\"}"; }
        } else if (Header(headers, "Authorization") != "Bearer AT") {
            status = 401;
        } else if (method == "GET" && target.rfind("/drive/v3/files?", 0) == 0) {
            std::ostringstream ss;
            ss << "{\"files\":[";
            bool first = true;
            for (const auto& kv : files) {
                if (!first) ss << ",";
                first = false;
                ss << "{\"id\":" << JsonQuote(kv.second.id) << ",\"name\":" << JsonQuote(kv.second.name)
                   << ",\"appProperties\":{\"sha256\":" << JsonQuote(kv.second.sha256)
                   << ",\"mtime\":" << JsonQuote(kv.second.mtime) << "}}";
            }
            ss << "]}";
            out = ss.str();
        } else if (method == "GET" && target.find("?alt=media") != std::string::npos) {
            std::string id = target.substr(16, target.find('?') - 16);
            auto it = files.find(id);
            if (it == files.end()) status = 404;
            else out = it->second.content;
        } else if (method == "POST" && target.rfind("/upload/drive/v3/files?", 0) == 0) {
            MockDriveFile f;
            f.id = "f" + std::to_string(next_id++);
            ApplyUpload(headers, body, f);
            files[f.id] = f;
        } else if (method == "PATCH" && target.rfind("/upload/drive/v3/files/", 0) == 0) {
            std::string id = target.substr(23, target.find('?') - 23);
            auto it = files.find(id);
            if (it == files.end()) status = 404;
            else ApplyUpload(headers, body, it->second);
        } else {
            status = 404;
        }

        std::string resp = "HTTP/1.1 " + std::to_string(status) + " X\r\nContent-Length: " +
                           std::to_string(out.size()) + "\r\nConnection: close\r\n\r\n" + out;
        send(cli, resp.data(), (int)resp.size(), 0);
    }

    bool Start() {
#ifdef _WIN32
        WSADATA wsa;
        WSAStartup(MAKEWORD(2, 2), &wsa);
#endif
        listen_sock = (int)socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
        sockaddr_in addr{};
        addr.sin_family = AF_INET;
        addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        addr.sin_port = 0;
        if (bind(listen_sock, (sockaddr*)&addr, sizeof(addr)) != 0 || listen(listen_sock, 16) != 0) return false;
        socklen_t len = sizeof(addr);
        getsockname(listen_sock, (sockaddr*)&addr, &len);
        port = ntohs(addr.sin_port);
        running.store(true);
        thread = std::thread([this]() {
            while (running.load()) {
                fd_set fds;
                FD_ZERO(&fds);
                FD_SET(listen_sock, &fds);
                timeval tv{0, 100000};
                if (select(listen_sock + 1, &fds, NULL, NULL, &tv) <= 0) continue;
                int cli = (int)accept(listen_sock, NULL, NULL);
                if (cli < 0) continue;
                Serve(cli);
                CloseSock(cli);
            }
        });
        return true;
    }

    void Stop() {
        running.store(false);
        if (thread.joinable()) thread.join();
        CloseSock(listen_sock);
    }

    MockDriveFile* ByName(const std::string& name) {
        for (auto& kv : files)
            if (kv.second.name == name) return &kv.second;
        return nullptr;
    }
};

std::string ReadAll(const std::filesystem::path& p) {
    std::ifstream f(p, std::ios::binary);
    return std::string((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
}

void WriteAll(const std::filesystem::path& p, const std::string& s) {
    std::error_code ec;
    std::filesystem::create_directories(p.parent_path(), ec);
    std::ofstream f(p, std::ios::binary | std::ios::trunc);
    f << s;
}

std::string Sha(const std::string& s) {
    return CloudSyncComputeSha256Bytes((const uint8_t*)s.data(), s.size());
}

} // namespace

TEST_CASE(CloudSync_RealSyncAgainstDriveApi)
{
    namespace fs = std::filesystem;
    MockDrive drive;
    ASSERT_TRUE(drive.Start());
    const std::string base = "http://127.0.0.1:" + std::to_string(drive.port);
    const std::string token_url = base + "/token";

    std::error_code ec;
    fs::path root = fs::temp_directory_path(ec) / "karamelo_cloud_test";
    fs::remove_all(root, ec);
    fs::path save = root / "saves" / "SNES" / "Chrono.srm";
    WriteAll(save, "save-v1");

    CloudSyncReport rep;
    std::string err;

    // Not logged in, or login no longer valid: never reported as synced.
    CloudSyncSetEndpointsForTest(token_url, base, "", 0);
    ASSERT_FALSE(CloudSyncRunNow(root.string(), &rep, &err));
    ASSERT_STR_EQ(err, "sem login");
    CloudSyncSetEndpointsForTest(token_url, base, "revogado", 0);
    ASSERT_FALSE(CloudSyncRunNow(root.string(), &rep, &err));
    ASSERT_STR_EQ(err, "login expirado");
    ASSERT_TRUE(drive.files.empty());

    // First sync: the save really goes up, with its hash.
    CloudSyncSetEndpointsForTest(token_url, base, "good", 0);
    ASSERT_TRUE(CloudSyncRunNow(root.string(), &rep, &err));
    ASSERT_EQ(rep.uploaded, 1);
    MockDriveFile* up = drive.ByName("saves/SNES/Chrono.srm");
    ASSERT_TRUE(up != nullptr);
    ASSERT_STR_EQ(up->content, "save-v1");
    ASSERT_STR_EQ(up->sha256, Sha("save-v1"));

    // Nothing changed: nothing moves.
    ASSERT_TRUE(CloudSyncRunNow(root.string(), &rep, &err));
    ASSERT_EQ(rep.uploaded, 0);
    ASSERT_EQ(rep.downloaded, 0);

    // Newer on the other machine: comes down, old one kept as .bak.
    const int64_t now = (int64_t)time(NULL);
    up->content = "save-v2";
    up->sha256 = Sha("save-v2");
    up->mtime = std::to_string(now + 1000);
    ASSERT_TRUE(CloudSyncRunNow(root.string(), &rep, &err));
    ASSERT_EQ(rep.downloaded, 1);
    ASSERT_STR_EQ(ReadAll(save), "save-v2");
    ASSERT_STR_EQ(ReadAll(fs::path(save.string() + ".bak")), "save-v1");

    // A new machine gets saves it did not have.
    MockDriveFile other;
    other.id = "other";
    other.name = "saves/GBA/Mother3.sav";
    other.content = "gba-save";
    other.sha256 = Sha("gba-save");
    other.mtime = std::to_string(now);
    drive.files[other.id] = other;

    // A name from the network must not choose where a file lands.
    MockDriveFile evil = other;
    evil.id = "evil";
    evil.name = "../../fora.txt";
    drive.files[evil.id] = evil;
    MockDriveFile evil2 = other;
    evil2.id = "evil2";
    evil2.name = "Config/karamelo.cfg";
    drive.files[evil2.id] = evil2;

    // A corrupted download must not replace the save.
    up->content = "corrompido";
    up->sha256 = Sha("o que deveria vir");
    up->mtime = std::to_string(now + 2000);
    ASSERT_FALSE(CloudSyncRunNow(root.string(), &rep, &err));
    ASSERT_STR_EQ(ReadAll(save), "save-v2");

    up->content = "save-v3";
    up->sha256 = Sha("save-v3");
    ASSERT_TRUE(CloudSyncRunNow(root.string(), &rep, &err));
    ASSERT_EQ(rep.downloaded, 2);
    ASSERT_STR_EQ(ReadAll(root / "saves" / "GBA" / "Mother3.sav"), "gba-save");
    ASSERT_FALSE(fs::exists(root.parent_path() / "fora.txt", ec));
    ASSERT_FALSE(fs::exists(root / "Config" / "karamelo.cfg", ec));

    // Changed on both sides since the last sync: nobody's progress is lost.
    WriteAll(save, "local-diferente");
    up->content = "remoto-diferente";
    up->sha256 = Sha("remoto-diferente");
    up->mtime = std::to_string(now + 3000);
    CloudSyncSetEndpointsForTest(token_url, base, "good", now - 100);
    ASSERT_TRUE(CloudSyncRunNow(root.string(), &rep, &err));
    ASSERT_EQ(rep.conflicts, 1);
    ASSERT_STR_EQ(ReadAll(save), "local-diferente");
    ASSERT_STR_EQ(ReadAll(fs::path(save.string() + ".conflito")), "remoto-diferente");
    ASSERT_STR_EQ(up->content, "local-diferente");

    drive.Stop();
    fs::remove_all(root, ec);
    CloudSyncSetEndpointsForTest("https://oauth2.googleapis.com/token", "https://www.googleapis.com", "", 0);
}

TEST_CASE(DesktopChat_ZoomStepsStopAtTheLimitsAndSurviveARestart)
{
    std::error_code ec;
    std::filesystem::remove("Config/chat_zoom.txt", ec);
    ASSERT_EQ(DesktopChatZoomStep(0), 100);
    ASSERT_EQ(DesktopChatZoomStep(1), 110);
    ASSERT_EQ(DesktopChatZoomStep(-1), 100);
    for (int i = 0; i < 50; i++) DesktopChatZoomStep(1);
    ASSERT_EQ(DesktopChatGetZoomPercent(), 250);
    for (int i = 0; i < 50; i++) DesktopChatZoomStep(-1);
    ASSERT_EQ(DesktopChatGetZoomPercent(), 70);

    DesktopChatZoomStep(1);
    DesktopChatSetNetworkAllowed(false);
    DesktopChatShutdown();
    DesktopChatInit();
    ASSERT_EQ(DesktopChatGetZoomPercent(), 80);

    // A damaged file must not leave the window unusable.
    { std::ofstream("Config/chat_zoom.txt", std::ios::trunc) << "99999"; }
    DesktopChatShutdown();
    DesktopChatInit();
    ASSERT_EQ(DesktopChatGetZoomPercent(), 100);

    DesktopChatZoomStep(0);
    std::filesystem::remove("Config/chat_zoom.txt", ec);
}

// F10 opens the chat overlay, but on a computer the key belongs to the game.
TEST_CASE(DesktopChat_F10StaysWithComputerGames)
{
    ASSERT_TRUE(SystemIsKeyboardComputer("DOS"));
    ASSERT_TRUE(SystemIsKeyboardComputer("dos"));
    ASSERT_TRUE(SystemIsKeyboardComputer("FMTowns"));
    ASSERT_TRUE(SystemIsKeyboardComputer("PC98"));
    ASSERT_TRUE(SystemIsKeyboardComputer("Amiga"));
    ASSERT_TRUE(!SystemIsKeyboardComputer("SNES"));
    ASSERT_TRUE(!SystemIsKeyboardComputer("Arcade"));
    ASSERT_TRUE(!SystemIsKeyboardComputer(""));
}

static std::vector<uint32_t> DrawForTest(const char* text)
{
    std::vector<uint32_t> fb(64 * 16, 0);
    DesktopChatDrawText8x8(fb.data(), 64, 16, 0, 4, text, 1);
    return fb;
}

TEST_CASE(ChatFontHasTheAccentedLetters)
{
    const auto plain = DrawForTest("a");
    const auto tilde = DrawForTest("\xC3\xA3");  // a with tilde
    const auto acute = DrawForTest("\xC3\xA1");  // a with acute
    ASSERT_FALSE(plain == tilde);
    ASSERT_FALSE(tilde == acute);
    ASSERT_FALSE(DrawForTest("c") == DrawForTest("\xC3\xA7"));   // cedilla
    ASSERT_FALSE(DrawForTest("A") == DrawForTest("\xC3\x83"));   // capital with tilde
    ASSERT_FALSE(DrawForTest("\xC3\x89") == DrawForTest("\xC3\x88")); // capitals: acute, grave
    // Each letter takes one cell, however many bytes it has.
    const auto two = DrawForTest("\xC3\xA3" "a");
    for (int y = 4; y < 12; y++)
        for (int x = 0; x < 8; x++)
            ASSERT_EQ(two[(size_t)y * 64 + x + 8], plain[(size_t)y * 64 + x]);
    // Half a letter draws nothing rather than garbage, and the rest still shows.
    ASSERT_TRUE(DrawForTest("a\xC3") == plain);
    ASSERT_TRUE(DrawForTest("\xA7" "a") == plain);
    // What the font does not have is marked, not skipped.
    ASSERT_TRUE(DrawForTest("\xF0\x9F\x98\x80") == DrawForTest("?"));
}

TEST_CASE(ChatWrapCountsLettersAndNeverCutsOne)
{
    const std::string acao = std::string("a\xC3\xA7") + "\xC3\xA3" "o"; // 4 letters, 6 bytes
    ASSERT_EQ(DesktopChatWrapText(acao, 4).size(), (size_t)1);
    const auto cut = DesktopChatWrapText(acao, 2);
    ASSERT_EQ(cut.size(), (size_t)2);
    ASSERT_TRUE(cut[0] == std::string("a\xC3\xA7"));
    ASSERT_TRUE(cut[1] == std::string("\xC3\xA3" "o"));
    const auto words = DesktopChatWrapText("uma " + acao + " boa", 6);
    ASSERT_EQ(words.size(), (size_t)3);
    ASSERT_TRUE(words[0] == "uma");
    ASSERT_TRUE(words[1] == acao);
    ASSERT_TRUE(words[2] == "boa");
    ASSERT_EQ(DesktopChatWrapText("", 10).size(), (size_t)0);
}

TEST_CASE(ChatSanitizeDoesNotCutAnAccentedLetterInHalf)
{
    const std::string acao = std::string("a\xC3\xA7") + "\xC3\xA3" "o"; // 6 bytes
    ASSERT_TRUE(DesktopChatSanitizeText(acao, 6) == acao);
    ASSERT_TRUE(DesktopChatSanitizeText(acao, 4) == std::string("a\xC3\xA7"));
    ASSERT_TRUE(DesktopChatSanitizeText(acao, 2) == "a");
    const std::string emoji = "\xF0\x9F\x98\x80";
    ASSERT_TRUE(DesktopChatSanitizeText(emoji, 3) == "");
    ASSERT_TRUE(DesktopChatSanitizeText(emoji, 4) == emoji);
}

TEST_CASE(VoiceChat_ShutdownAndReinitClean)
{
    VoiceChatInit();
    VoiceChatConfig cfg = VoiceChatGetConfig();
    std::vector<int16_t> frame(320, 0);
    ASSERT_FALSE(VoiceChatProcessFrame(frame.data(), frame.size(), nullptr, cfg, nullptr));
    VoiceChatShutdown();
    // Re-init after shutdown must recreate DSP cleanly with zero crash
    VoiceChatInit();
    ASSERT_FALSE(VoiceChatProcessFrame(frame.data(), frame.size(), nullptr, cfg, nullptr));
    VoiceChatShutdown();
}

TEST_CASE(WebAdmin_RejectsEmptySessionAndHeaderSpoofing)
{
    WebAdminStop();
    WebAdminRegeneratePin();
    ASSERT_TRUE(WebAdminStart(18891, true));

    int status = 0;
    std::string body;
    // Unauthenticated request to protected endpoint must return 401
    ASSERT_TRUE(CloudSyncHttpRequest("GET", "http://127.0.0.1:18891/api/status", {}, "", 5, &status, &body));
    ASSERT_EQ(401, status);

    // Oversized unauthenticated Content-Length (>16 KB) must be rejected with 401 before buffering
    status = 0;
    body.clear();
    std::string fake_body(20000, 'A');
    ASSERT_TRUE(CloudSyncHttpRequest("POST", "http://127.0.0.1:18891/api/upload?system=SNES&filename=x.sfc",
                                     {"X-Cookie: karamelo_sid=spoof"}, fake_body, 5, &status, &body));
    ASSERT_EQ(401, status);

    WebAdminStop();
}

// -----------------------------------------------------------------------------
// Web panel: folders, uploads, deletions, trusted devices (0.992)
// -----------------------------------------------------------------------------
namespace {

int PanelConnect(int port) {
    int s = (int)socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons((uint16_t)port);
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    if (connect(s, (sockaddr*)&addr, sizeof(addr)) != 0) return -1;
    return s;
}

void PanelClose(int s) {
#ifdef _WIN32
    closesocket(s);
#else
    close(s);
#endif
}

struct PanelClient {
    int port = 0;
    std::string cookie, csrf;

    std::string Send(const std::string& method, const std::string& target, const std::string& body = "",
                     size_t claimed_length = std::string::npos) {
        int s = PanelConnect(port);
        if (s < 0) return "";
        std::string req = method + " " + target + " HTTP/1.1\r\nHost: 127.0.0.1\r\nUser-Agent: Android Mobile Chrome\r\n";
        if (!cookie.empty()) req += "Cookie: " + cookie + "\r\n";
        if (!csrf.empty()) req += "X-CSRF-Token: " + csrf + "\r\n";
        if (method == "POST")
            req += "Content-Length: " + std::to_string(claimed_length == std::string::npos ? body.size() : claimed_length) + "\r\n";
        req += "\r\n" + body;
        size_t off = 0;
        while (off < req.size()) {
            int n = (int)send(s, req.data() + off, (int)(req.size() - off), 0);
            if (n <= 0) break;
            off += (size_t)n;
        }
        if (claimed_length != std::string::npos) { PanelClose(s); return ""; } // hangs up mid-body
        std::string resp;
        char buf[4096];
        for (int n; (n = (int)recv(s, buf, sizeof(buf), 0)) > 0;) resp.append(buf, (size_t)n);
        PanelClose(s);
        return resp;
    }

    // Keeps the cookie the way a browser would (one is enough for these tests)
    std::string Login(const std::string& pin, int trust_days) {
        std::string r = Send("POST", "/api/login", "{\"pin\":\"" + pin + "\",\"trust_days\":" + std::to_string(trust_days) + "}");
        const std::string name = trust_days ? "karamelo_dev=" : "karamelo_sid=";
        size_t p = r.find("Set-Cookie: " + name);
        if (p != std::string::npos) cookie = r.substr(p + 12, r.find(';', p) - p - 12);
        TakeCsrf(r);
        return r;
    }
    void TakeCsrf(const std::string& r) {
        size_t p = r.find("\"csrf_token\":\"");
        if (p != std::string::npos) csrf = r.substr(p + 14, r.find('"', p + 14) - p - 14);
    }
};

bool Has(const std::string& text, const char* what) { return text.find(what) != std::string::npos; }

void PutFile(const std::filesystem::path& p, const std::string& text) {
    std::filesystem::create_directories(p.parent_path());
    std::ofstream(p, std::ios::binary) << text;
}

// A throwaway install folder: the panel works on paths relative to the app.
struct PanelSandbox {
    std::filesystem::path old = std::filesystem::current_path();
    // Its own name each time: two builds can run the suite at once.
    std::filesystem::path dir = std::filesystem::temp_directory_path() /
        ("karamelo_panel_test_" + std::to_string(std::chrono::system_clock::now().time_since_epoch().count()));
    PanelSandbox() {
        std::filesystem::remove_all(dir);
        std::filesystem::create_directories(dir / "roms/SNES");
        std::filesystem::create_directories(dir / "bios");
        std::filesystem::current_path(dir);
        WebAdminSetDeviceStorePath("Config/web_devices.json");
    }
    ~PanelSandbox() {
        WebAdminStop();
        std::filesystem::current_path(old);
        WebAdminSetDeviceStorePath((dir / "gone.json").string());
        std::error_code ec;
        std::filesystem::remove_all(dir, ec);
    }
};

}  // namespace

TEST_CASE(WebAdmin_FoldersAndLaunchPathsStayInside)
{
    PanelSandbox box;
    PutFile("roms/Saturn/Jogos HD (D)/RPG/Jogo.cue", "x");
    std::string dir;
    ASSERT_TRUE(WebAdminResolveFolder("Saturn", "Jogos HD (D)/RPG", dir));
    ASSERT_TRUE(std::filesystem::is_regular_file(std::filesystem::path(dir) / "Jogo.cue"));
    for (const char* bad : { "..", "a/../..", ".. ", "a\\..\\b", "/etc", "C:", "a//b", "a/" })
        ASSERT_FALSE(WebAdminResolveFolder("Saturn", bad, dir));
    ASSERT_FALSE(WebAdminResolveFolder("Windows", "", dir));

    ASSERT_FALSE(WebAdminResolveLaunchPath("roms/Saturn/Jogos HD (D)/RPG/Jogo.cue").empty());
    ASSERT_STR_EQ(WebAdminResolveLaunchPath("roms/Saturn/Jogos HD (D)"), "");       // a folder is not a game
    ASSERT_STR_EQ(WebAdminResolveLaunchPath("roms/Saturn/../../Config/x.cue"), "");
    ASSERT_STR_EQ(WebAdminResolveLaunchPath("Config/karamelo.cfg"), "");
    WebAdminHooks hooks{};
    hooks.get_installed_ports = [] { return std::vector<std::pair<std::string, std::string>>{{"OpenMotoRacer", "Moto Racer"}}; };
    WebAdminRegisterHooks(hooks);
    const std::string installed = WebAdminResolveLaunchPath("port:OpenMotoRacer");
    const std::string missing = WebAdminResolveLaunchPath("port:OutroPort");
    WebAdminRegisterHooks(WebAdminHooks{});
    ASSERT_STR_EQ(installed, "port:OpenMotoRacer");
    ASSERT_STR_EQ(missing, ""); // would start a download
    ASSERT_STR_EQ(WebAdminResolveLaunchPath("port:../x"), "");
}

TEST_CASE(WebAdmin_DiscCompanionsLeaveSharedTracksAlone)
{
    PanelSandbox box;
    PutFile("roms/PlayStation/A.cue", "FILE \"A (Track 1).bin\" BINARY\r\n  TRACK 01 MODE2/2352\r\nFILE \"comum.bin\" BINARY\r\nFILE \"..\\\\fora.bin\" BINARY\r\n");
    PutFile("roms/PlayStation/B.cue", "FILE comum.bin BINARY\n");
    PutFile("roms/PlayStation/A (Track 1).bin", "1");
    PutFile("roms/PlayStation/comum.bin", "2");
    PutFile("roms/fora.bin", "3");
    auto a = WebAdminDiscCompanions("roms/PlayStation", "A.cue");
    ASSERT_EQ(a.size(), (size_t)1);
    ASSERT_STR_EQ(a[0], "A (Track 1).bin");
    PutFile("roms/Dreamcast/D.gdi", "2\n1 0 4 2352 track01.bin 0\n2 600 0 2352 \"track 02.raw\" 0\n");
    PutFile("roms/Dreamcast/track01.bin", "1");
    PutFile("roms/Dreamcast/track 02.raw", "2");
    ASSERT_EQ(WebAdminDiscCompanions("roms/Dreamcast", "D.gdi").size(), (size_t)2);
    ASSERT_EQ(WebAdminDiscCompanions("roms/Dreamcast", "track01.bin").size(), (size_t)0);
}

TEST_CASE(WebAdmin_BiosAuditTellsWrongFilesApart)
{
    PanelSandbox box;
    PutFile("bios/scph5501.bin", std::string(600, 'x'));      // wrong content
    PutFile("bios/bios.rom", std::string(600, 'x'));          // loose: NP2kai only reads bios/np2kai/
    PutFile("bios/neogeo.zip", std::string(600, 'x'));        // no checksum published
    std::map<std::string, std::string> state;
    for (const auto& i : WebAdminRunBiosAudit("bios")) state[i.filename] = i.state;
    ASSERT_STR_EQ(state["scph5501.bin"], "different");
    ASSERT_STR_EQ(state["bios.rom"], "misplaced");
    ASSERT_STR_EQ(state["neogeo.zip"], "unchecked");
    ASSERT_STR_EQ(state["pcfx.rom"], "missing");
    ASSERT_STR_EQ(WebAdminBiosSubdirFor("BIOS.ROM"), "np2kai");
    ASSERT_STR_EQ(WebAdminBiosSubdirFor("neocd_f.rom"), "neocd");
    ASSERT_STR_EQ(WebAdminBiosSubdirFor("scph5501.bin"), "");
}

TEST_CASE(WebAdmin_UploadIsWholeOrNothing)
{
    PanelSandbox box;
    WebAdminRegeneratePin();
    ASSERT_TRUE(WebAdminStart(18920, true));
    PanelClient c;
    c.port = WebAdminGetPort();
    ASSERT_TRUE(Has(c.Login(WebAdminGetPin(), 0), "200 OK"));

    // Larger than the old 64 MB ceiling
    const std::string big(70u * 1024 * 1024, 'z');
    ASSERT_TRUE(Has(c.Send("POST", "/api/upload?system=SNES&filename=grande.bin", big), "200 OK"));
    ASSERT_EQ((size_t)std::filesystem::file_size("roms/SNES/grande.bin"), big.size());

    // Same name: refused until asked for
    ASSERT_TRUE(Has(c.Send("POST", "/api/upload?system=SNES&filename=grande.bin", "novo"), "\"exists\""));
    ASSERT_EQ((size_t)std::filesystem::file_size("roms/SNES/grande.bin"), big.size());
    ASSERT_TRUE(Has(c.Send("GET", "/api/upload/check?system=SNES&filename=grande.bin&size=4"), "\"exists\""));

    // Hangs up halfway while replacing: the old file survives, no leftovers
    c.Send("POST", "/api/upload?system=SNES&filename=grande.bin&overwrite=1", std::string(1000, 'q'), 5000);
    ASSERT_TRUE(Has(c.Send("POST", "/api/upload?system=SNES&filename=n.gdi", "1\n"), "200 OK"));
    WebAdminStop(); // waits for every connection to finish
    ASSERT_EQ((size_t)std::filesystem::file_size("roms/SNES/grande.bin"), big.size());
    size_t files = 0;
    for (const auto& e : std::filesystem::directory_iterator("roms/SNES")) { (void)e; files++; }
    ASSERT_EQ(files, (size_t)2);

    ASSERT_TRUE(WebAdminStart(18920, true));
    c.port = WebAdminGetPort();
    ASSERT_TRUE(Has(c.Send("POST", "/api/upload?system=SNES&filename=grande.bin&overwrite=1", "novo"), "200 OK"));
    ASSERT_EQ((size_t)std::filesystem::file_size("roms/SNES/grande.bin"), (size_t)4);
    ASSERT_TRUE(Has(c.Send("POST", "/api/upload?system=SNES&filename=v.exe", "MZ"), "unsupported_type"));
    ASSERT_TRUE(Has(c.Send("POST", "/api/upload?system=SNES&filename=f.zip", "nao e zip"), "invalid_content"));
    ASSERT_TRUE(Has(c.Send("POST", "/api/upload?system=bios&filename=itf.rom", "k"), "bios/np2kai"));
    ASSERT_TRUE(std::filesystem::exists("bios/np2kai/itf.rom"));
}

TEST_CASE(WebAdmin_IdleConnectionDoesNotBlockTheRest)
{
    PanelSandbox box;
    WebAdminRegeneratePin();
    ASSERT_TRUE(WebAdminStart(18930, true));
    PanelClient c;
    c.port = WebAdminGetPort();
    int idle = PanelConnect(c.port);
    ASSERT_TRUE(idle >= 0);
    auto t0 = std::chrono::steady_clock::now();
    // A short answer on purpose: on some PCs Windows itself holds large local
    // pages for 19 s, whatever program serves them.
    ASSERT_TRUE(Has(c.Send("GET", "/api/status"), "401"));
    ASSERT_TRUE(std::chrono::steady_clock::now() - t0 < std::chrono::seconds(3));
    t0 = std::chrono::steady_clock::now();
    WebAdminStop(); // with someone still connected
    ASSERT_TRUE(std::chrono::steady_clock::now() - t0 < std::chrono::seconds(3));
    PanelClose(idle);
}

TEST_CASE(WebAdmin_TrustedDeviceSkipsPinButNotForDeleting)
{
    PanelSandbox box;
    PutFile("roms/SNES/a.cue", "FILE \"a.bin\" BINARY\n");
    PutFile("roms/SNES/a.bin", "1");
    PutFile("roms/SNES/b.sfc", "1");
    WebAdminRegeneratePin();
    ASSERT_TRUE(WebAdminStart(18940, true));
    PanelClient c;
    c.port = WebAdminGetPort();
    ASSERT_TRUE(Has(c.Login(WebAdminGetPin(), 30), "\"trusted\":true"));
    ASSERT_EQ(WebAdminGetTrustedDevices().size(), (size_t)1);
    ASSERT_STR_EQ(WebAdminGetTrustedDevices()[0].name, "Celular Android (Chrome)");

    // The PIN was just typed: deleting works, tracks included
    ASSERT_TRUE(Has(c.Send("POST", "/api/roms/delete", "{\"system\":\"SNES\",\"filename\":\"a.cue\",\"companions\":true}"), "\"deleted\":2"));
    ASSERT_FALSE(std::filesystem::exists("roms/SNES/a.bin"));

    // The key itself is never written down
    std::ifstream in("Config/web_devices.json");
    std::string saved((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    in.close();
    const std::string key = c.cookie.substr(c.cookie.find('.') + 1);
    ASSERT_EQ(key.size(), (size_t)64);
    ASSERT_FALSE(Has(saved, key.c_str()));

    // Karamelo closed and opened: new PIN, list read back from disk
    WebAdminStop();
    WebAdminSetDeviceStorePath("Config/web_devices.json");
    WebAdminRegeneratePin();
    ASSERT_TRUE(WebAdminStart(18940, true));
    c.port = WebAdminGetPort();
    std::string st = c.Send("GET", "/api/status");
    ASSERT_TRUE(Has(st, "200 OK"));
    c.TakeCsrf(st);
    const std::string del = "{\"system\":\"SNES\",\"filename\":\"b.sfc\"}";
    ASSERT_TRUE(Has(c.Send("POST", "/api/roms/delete", del), "pin_required"));
    ASSERT_TRUE(std::filesystem::exists("roms/SNES/b.sfc"));
    // Replacing destroys the old file just the same; a new name does not
    ASSERT_TRUE(Has(c.Send("GET", "/api/upload/check?system=SNES&filename=b.sfc&size=4"), "\"pin_required\":true"));
    ASSERT_TRUE(Has(c.Send("POST", "/api/upload?system=SNES&filename=b.sfc&overwrite=1", "novo"), "pin_required"));
    ASSERT_EQ((size_t)std::filesystem::file_size("roms/SNES/b.sfc"), (size_t)1);
    ASSERT_TRUE(Has(c.Send("POST", "/api/upload?system=SNES&filename=c.sfc&overwrite=1", "novo"), "200 OK"));
    ASSERT_TRUE(Has(c.Send("POST", "/api/confirm-pin", "{\"pin\":\"0000\"}"), "invalid_pin"));
    ASSERT_TRUE(Has(c.Send("POST", "/api/confirm-pin", std::string("{\"pin\":\"") + WebAdminGetPin() + "\"}"), "200 OK"));
    ASSERT_TRUE(Has(c.Send("POST", "/api/upload?system=SNES&filename=b.sfc&overwrite=1", "novo"), "200 OK"));
    ASSERT_TRUE(Has(c.Send("POST", "/api/roms/delete", del), "\"deleted\":1"));

    // The device id alone, a wrong key, or the id passed off as a session: refused
    PanelClient thief;
    thief.port = c.port;
    const std::string id = WebAdminGetTrustedDevices()[0].id;
    for (const std::string& ck : { "karamelo_dev=" + id, "karamelo_dev=" + id + "." + std::string(64, '0'),
                                   "karamelo_sid=" + id, "xkaramelo_dev=" + c.cookie.substr(13) }) {
        thief.cookie = ck;
        ASSERT_TRUE(Has(thief.Send("GET", "/api/status"), "401"));
    }

    // Removed in the menu: out at once
    ASSERT_TRUE(WebAdminForgetDevice(id));
    ASSERT_TRUE(Has(c.Send("GET", "/api/status"), "401"));

    // "Sair" ends the trust too
    c.cookie.clear(); c.csrf.clear();
    ASSERT_TRUE(Has(c.Login(WebAdminGetPin(), 7), "\"trusted\":true"));
    ASSERT_TRUE(Has(c.Send("POST", "/api/logout", "{}"), "200 OK"));
    ASSERT_EQ(WebAdminGetTrustedDevices().size(), (size_t)0);

    // Trust period over
    PutFile("Config/web_devices.json", "{\"devices\":[{\"id\":\"0123456789abcdef\",\"key_sha256\":\"" + std::string(64, 'a') +
            "\",\"name\":\"x\",\"days\":1,\"last_used\":1000}]}");
    WebAdminSetDeviceStorePath("Config/web_devices.json");
    ASSERT_EQ(WebAdminGetTrustedDevices().size(), (size_t)0);
}

TEST_CASE(WebAdmin_LockoutSaysHowLong)
{
    PanelSandbox box;
    WebAdminRegeneratePin();
    ASSERT_TRUE(WebAdminStart(18950, true));
    PanelClient c;
    c.port = WebAdminGetPort();
    ASSERT_TRUE(Has(c.Login("0000", 0), "\"attempts_left\":4"));
    // A right PIN clears the count, so later tests are not locked out
    ASSERT_TRUE(Has(c.Login(WebAdminGetPin(), 0), "200 OK"));
    ASSERT_TRUE(Has(c.Login("0000", 0), "\"attempts_left\":4"));
    ASSERT_TRUE(Has(c.Login(WebAdminGetPin(), 0), "200 OK"));
}