# Auditoria e Correções Técnicas — Karamelo v0.990 (19/12/2026)

Registro das inconsistências, vulnerabilidades, bugs de thread-safety e gargalos de performance identificados na revisão completa do código-fonte do Karamelo Emulador e das correções aplicadas e validadas por testes automatizados.

---

## 1. Bloqueador de Release & Auto-Updater (`include/app_info.h`, `src/updater.cpp`)
- **Versão `0.989` → `0.990` e parser semver/decimal:** `ParseVersionComponents` usava `atoi()` puro por segmento, fazendo `"0.989"` (`989`) vencer `"0.99"` (`99`) e bloqueando o auto-update de clientes em `0.981..0.989`. Corrigido para `APP_VERSION "0.990"` (compatível com clientes já implantados) e normalização de fração decimal em versões `0.XX` (`"0.989" < "0.99" == "0.990" < "1.0"`).
- **Caminhos UTF-8 e truncamento no Windows:** `GetExecutableDirectory`, `GetCurrentExecutablePath` e `Sha256File` agora usam `GetModuleFileNameW` + `_wfopen` (suporta pastas com acentos). `WinHttpQueryDataAvailable` verifica retorno `FALSE` para não aprovar downloads truncados.
- **Endurecimento POSIX:** `GITHUB_TOKEN` passa via arquivo `-K` `0600` (não vaza em `/proc/<pid>/cmdline`), `--` antes de URLs e cancelamento limpo via `SIGTERM` no shutdown.

## 2. Segurança — Web Admin, Chat, Cloud, RA, Archives & Netplay
- **Web Admin (`src/web_admin.cpp`):** checagem de entropia no PIN e rejeição de sessão/CSRF vazios (`500` em falha de RNG; `sid.empty()` bloqueado antes de `g_sessions.find`); âncora `\r\n` em `ExtractHeaderValue` e delimitador `&` em `GetQueryParam`; limite de 16 KB para headers e exigência de sessão antes de ler corpos >16 KB (bloqueia DoS de 64 MB sem login); `/api/upload` alinhado com `ResolveSystemRomDir`; `/api/roms/delete` exige arquivo regular + fronteira canônica + extensão permitida; getters `thread_local`.
- **Chat (`src/desktop_chat.cpp`):** correção do bypass `http://127.0.0.1.evil.com`; `g_net_sock_mutex`, `g_chat_mutex` em `DesktopChatSaveFriends`, `s_nick` `thread_local`, resolução de porta efêmera `getsockname()` em `DesktopChatStartNetwork(0)`.
- **Archives (`src/archive_helper.cpp`):** `ArchiveHasUnsafeEntry` agora rejeita entradas de symlink/hardlink (`tar -tvf`, `7z l -slt`) + verificação pós-extração `ArchiveVerifyExtractedTree` (defesa contra *Symlink Zip Slip*); loop POSIX com `poll()` + deadline monotônico + retry em `EINTR`.
- **Cloud / RA / Telemetry / Crash (`src/cloud_sync.cpp`, `src/retroachievements.cpp`, `src/telemetry.cpp`, `src/crash_reporter.cpp`):** bloqueio de downgrade `HTTPS → HTTP` (`WINHTTP_OPTION_REDIRECT_POLICY_DISALLOW_HTTPS_TO_HTTP` / `--proto =https --proto-redir =https --`); parsing estrito da URI de callback OAuth + `steady_clock` + mutex no ciclo de vida dos workers; `g_memory_regions` protegido sob `g_client_lock` + buffers `thread_local`; arquivos temporários POSIX exclusivos `0600` (`mkstemp` + `fchmod`).
- **Netplay (`src/netplay_protocol.cpp`, `src/netplay.cpp`):** limite de memória em `NetStream::Feed` + limites por tipo de blob; limite de drenagem por tick em `PumpNetwork`; deadline em `SendAll`; correção do travamento de `pending_tick` após bursts; `inet_ntop` + validação de porta + `poll()` no POSIX.

## 3. Estabilidade, Thread-Safety e Bugs Funcionais
- **Core / Áudio / Vídeo (`src/core_runner.cpp`, `src/main_win32.cpp`, `src/main_linux.cpp`):**
  - `is_core_loaded`, `is_game_loaded`, `g_render_us_total_int` e `g_render_count` convertidos para `std::atomic`.
  - Corrigido bug do ring buffer em `SendAudioSamples` (não infla `capacity` antes de `AudioThreadProc` avançar `g_ring_read_pos`).
  - `CrashHandler` agora registra `g_main_thread_id` e **nunca** chama `TerminateThread` na thread principal da UI.
  - CRT Curvado (`filter_mode == 3`) agora usa cache de 2 slots e executa FidelityFX CAS e Color Correction (CVD + 3D LUT).
  - Deinterlacer PS2 Play! valida mudança de largura (`g_deinterlace_prev_w`); hash de vídeo Netplay usa `core_pixel_format`.
  - **DSU Gyro UDP (`src/dsu_client.cpp` + `src/core_runner.cpp` + `main_win32`/`main_linux`):** inicialização/shutdown pareados ao toggle do menu, `WSAStartup`/`WSACleanup` pareados, drain limitado a 64 pacotes/quadro, mutex no estado de movimento e integração com `RETRO_ENVIRONMENT_GET_SENSOR_INTERFACE`.
- **Renderizadores HW (`src/hw_render.cpp`, `src/hw_render_d3d11.cpp`, `src/hw_render_vulkan.cpp`):** validação de formato/bpp em D3D11 e Vulkan (suporte a BGRA32/RGBA32/BGR565 no D3D11; bloqueio de formatos não-4bpp no Vulkan contra GPU buffer overflow); não destrói `VkDevice` quando `context_destroy` foi pulado; `g_queue_lock` nos callbacks Vulkan; limpeza incondicional de FBOs OpenGL + resolução por contexto + proteção de `GL_SCISSOR_TEST` e `GL_PACK_SKIP_*`.
- **Menu, Ports, Input, Tray, X360, CHD, Compat (`src/menu.cpp`, `src/port_runner.cpp`, `src/input_map.cpp`, `src/gamepad_sdl.cpp`, `src/tray_manager.cpp`, `src/x360_dump.cpp`, `src/chd_reader.cpp`, `include/compat_win32.h`, `src/osd.cpp`):**
  - `g_persisted_core_options` protegido por mutex; `setting_language` atômico; hooks WebAdmin de visibilidade enfileirados em `MenuEnqueueTask`.
  - `ResetAllSettingsToDefault` restaura nitidez (`75`) e força CVD (`100`) corretamente; `BrowseGoUp` não quebra mais pastas como `roms/SNES/Sports`; `.smd` no `menu.cpp`, `SNES/*.bin` não cai em `nes.dll`, `NeoGeoPocket/*.zip` não cai em `neogeo.dll`.
  - `ProjectTandem` (`Setup-Tandem.cmd`) e launchers `.bat`/`.cmd` executam via `System32\cmd.exe` resolvido com validação de metacaracteres; `PortLaunch` verifica `direct_url` e envolve `std::thread` em `try/catch`; `FindBestExecutable` não seleciona `.bat` no POSIX.
  - `GamepadGetDeviceName` retorna cópia `thread_local` feita sob lock; `input_map.cpp` protegido por `std::shared_mutex`.
  - `tray_manager.cpp` garante terminação NUL segura em `NOTIFYICONDATAW`; `x360_dump.cpp` corrige `GranuleRuns` `< 32 KiB` e rejeita nomes reservados do Windows; `chd_reader.cpp` rastreia handles em `unordered_set` (sem UB de strict-aliasing) e invalida `hunk_loaded` antes de `chd_read`; `compat_win32.h` usa `std::call_once` + lock em `TerminateThread`; `osd.cpp` protege `RespawnStar` contra dimensões `<= 0`.

## 4. Performance (`src/fsr1.cpp`, `src/core_runner.cpp`, `src/color_correction.cpp`)
- **Pool persistente de threads (`KarameloRunParallelBands`)** compartilhado entre `CoreRender`, `Fsr1Easu`, `Fsr1Rcas` e `FidelityFxCas`, mais buffers `thread_local` reutilizáveis — eliminando até 28 spawns de threads/quadro e alocações de 33 MB/frame em 4K.
- **LUTs gama pré-computadas** (`s_pvm_gamma_lut`, `s_gbc_gamma_lut`) em `src/color_correction.cpp` substituindo `std::pow()` por pixel, e novo `LUT_MODE_CUSTOM` para que `LUT_MODE_OFF` nunca aplique um `.cube` por acidente.

---

## 5. Consistência de Catálogo, Build & Documentação
- **`include/system_registry.h`:** sincronizados nomes de motores (`Arcade`, `ColecoVision`, `SNES`), removido `.wav` falso-positivo e adicionadas extensões reais faltantes (`.pak`, `.bor`, `.sg`, `.sgx`, `.neo`, `.cia`, `.cdi`, `.wbfs`, `.hdf`, `.lha`, `.t64`, `.crt`, `.cas`, `.hdd`, `.nhd`, `.thd`, `.fdd`, `.88d`, `.2hd`, `.tfd`, `.hdm`, `.xdf`, `.dup`, `.cmd`, `.d98`, `.98d`, `.nfd`, `.d77`, `.h0`..`.h6`, `.pcfx`).
- **Build & Docs:** `compile.bat` gera `app\version.json` com `exe_sha256` real e `exe_version`; removido include obsoleto `third_party/libretro-common/include` em `compile_linux.sh` e `compile_macos.sh`; `README.md`, `CREDITS.md`, `AGENTS.md`, `docs/VOICE_DSP.md` e `docs/SITE_SYNC.md` (Seção 83) sincronizados para `v0.990`.

## 6. Verificação Comprovada (Build & Testes Automatizados)
- **Build completo Windows x64 (`compile.bat --fast`, MSVC `/W3 /WX`):** `0` erros, `0` warnings → `app\Karamelo_v0.990.exe` e `app\Karamelo.exe` atualizados + `app\version.json` gerado com SHA-256 verificado.
- **Suíte completa de testes (`run_tests.bat`):** **`124 PASSED, 0 FAILED`** (incluindo os novos testes de regressão adicionados nesta auditoria):
  - `tests/test_updater.cpp`: progressão `0.989 → 0.990`, `0.989 → 0.99`, `0.99 → 0.989` (falso), `0.990 → 1.0`, `1.2 → 1.10`.
  - `tests/test_archive.cpp`: roteamento `SNES/*.bin`, `NES/*.bin`, `PC98/*.dsk`, `FMTowns/*.bin`, `Genesis/*.smd`, `NeoGeoPocket/*.zip`.
  - `tests/test_netplay.cpp`: `NetStreamEnforcesPerKindBlobCaps` (caps por tipo e rejeição de tipos desconhecidos).
  - `tests/test_upscaling_accessibility.cpp`: `ColorCorrection_PrecomputedLutAccuracyAndCustomModeIsolation`, `WorkerPool_ParallelBandsExactRowCoverageAndFsr1Reuse`, `DSU_InitPollShutdownLifecycle`.
  - `tests/test_cloud_live.cpp`: `VoiceChat_ShutdownAndReinitClean`, `WebAdmin_RejectsEmptySessionAndHeaderSpoofing`.
  - `tests/test_x360_dump.cpp`: `X360XisoRejectsTraversalNames` ampliado para nomes reservados DOS (`CON`, `nul.xex`, `COM1.bin`, `badname.`).

