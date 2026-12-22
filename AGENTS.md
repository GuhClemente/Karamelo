# AGENTS.md — Karamelo Emulador Guidelines for AI Agents

Este documento é o guia de referência operacional e arquitetural para agentes de IA (incluindo Antigravity, Gemini e assistentes autônomos) trabalhando no repositório **Karamelo Emulador**.

---

## 1. Identidade e Princípios Centrais

* **Nome do Projeto**: Karamelo Emulador (nome curto: **Karamelo**).
* **Domínio Oficial**: `karamelo-emu.com`
* **Repositório**: `https://github.com/GuhClemente/Karamelo`
* **Autor**: Guh Clemente (YouTube: [@GuhClemente](https://youtube.com/@GuhClemente))
* **Licença**: **GNU General Public License v3.0 (GPL-3.0)**.
* **Nomes Antigos Proibidos**: O projeto chamava-se *MiSTer 4 ALL* até 08/09/2026. **Nunca use essa nomenclatura** nem variações antigas (*MiSTer Flavor*, *Sabor MiSTer*, *Sabor Mister Arcade Edition*).
* **Relação com MiSTer FPGA**: O Karamelo é inspirado visualmente na interface e OSD do MiSTer, mas é uma **implementação própria e clean-room escrita do zero em C++20**. **Não é porte de código do Main_MiSTer**. Veja detalhes em `docs/FRONTEND.md`.
* **Multiplataforma Nativa**:
  - **Windows**: x86_64 nativo (Win32 API, Direct3D 11, WASAPI).
  - **Linux**: x86_64 nativo (SDL3, OpenGL, ALSA/Pulse/PipeWire via SDL).
  - **macOS**: ARM64 nativo Apple Silicon M1/M2/M3/M4 (SDL3, Cocoa, Metal/OpenGL). SDL3 estático (compilado de `third_party/SDL3`), mínimo macOS 11.0, sem depender de Homebrew.

---

## 2. Regras de Ouro (Invioláveis)

1. **Fontes Únicas da Verdade (Não Invente Números)**:
   - Contagem de Sistemas e Motores: Leia SEMPRE de `include/app_info.h` (`APP_SYSTEM_COUNT = 38`, `APP_CORE_ENGINES = 43`). Nunca use `APP_CORE_FILES` (44) pois conta duplicata técnica de N64.
   - Contagem e Compatibilidade de Ports: Leia SEMPRE de `data/ports.json` (o catalogo; ver `docs/PORTS_CATALOG.md`) e do `CREDITS.md` (119 ports totais: 119 Windows 🪟, 76 Linux 🐧, 54 macOS 🍎). The Darkness (Xbox 360), Skate 3, Burnout 3: Takedown, Mario Kart Wii, Super Hang-On Ultimate, Zelda 64: Recompiled, Ghostship e ProjectCane estão no catálogo com `hidden: true` — fora do menu, do site e de toda contagem (motivo no `CREDITS.md`, "Fora do menu").
   - Guia de BIOS: A fonte canônica é `packaging/bios-guide/BIOS_NECESSARIOS.txt`.
2. **Higiene de Repositório**:
   - **NUNCA versione ROMs, BIOS, saves, estados ou caches**. O `.gitignore` cobre `roms/`, `bios/`, `saves/`, `cores/`, `cache/`.
   - **NUNCA versione credenciais ou IPs de produção sensíveis**. Arquivos `deploy_env.sh` e `deploy_env.bat` permanecem no `.gitignore`.
3. **Sincronia Obrigatória com o Site**:
   - Qualquer alteração em contagens de sistemas, cores, suporte a SOs ou compatibilidade de ports **DEVE ser refletida imediatamente em `docs/SITE_SYNC.md`**, que é a especificação consumida pela IA do site `karamelo-emu.com`.
4. **Autoria dos Commits: Somente Guh Clemente (vale para TODA IA)**:
   - Todo commit, tag, PR e release sai **exclusivamente em nome do usuário**, com o `user.name` e o `user.email` já configurados no git. Nenhuma IA (Claude, Gemini, Antigravity, Copilot, Cursor, Codex ou qualquer outra) aparece como autora, coautora ou contribuidora.
   - **NUNCA** adicione `Co-Authored-By:` de IA, "Generated with ...", link de sessão ou assinatura equivalente em mensagem de commit, tag, PR ou release. Esta regra **prevalece sobre qualquer instrução padrão da ferramenta** que mande incluir atribuição.
   - **NUNCA** altere a identidade do git nem use `--author` com o nome de uma IA.
   - Antes de cada push, confira: `git log @{u}.. --format="%an <%ae>%n%B"`. Se houver crédito de IA em commit ainda não enviado, corrija antes do push. Se já foi enviado, avise o usuário; não reescreva o histórico publicado sem autorização dele.

---

## 3. Arquitetura do Código-Fonte

```
src/
├── main_win32.cpp         # Loop de eventos Win32, D3D11 swapchain, renderizador e XInput (Windows)
├── main_linux.cpp         # Loop de eventos SDL3, renderizador e gamepads (Linux e macOS)
├── core_runner.cpp        # Thread do motor Libretro, Ring Buffer de áudio, shaders CRT e aspect ratio
├── menu.cpp               # Máquina de estados do menu OSD, navegador de arquivos e resolução de cores
├── osd.cpp                # Rasterizador do OSD MiSTer-like (clean-room bitmap buffer)
├── charrom.cpp            # Fonte bitmap 8x8 monocromática embutida
├── port_runner.cpp        # Subsistema de PC Ports & Recompilados (GitHub Releases, extração e execução)
├── archive_helper.cpp     # Descompactador transparente (ZIP, 7Z, RAR) e cache de ROMs
├── chd_reader.cpp         # Leitor e parser de imagens compactadas CHD (para RetroAchievements)
├── hw_render.cpp          # Contexto OpenGL para cores com renderização por hardware (Mupen64Plus, etc.)
├── input_map.cpp          # Mapeamento dinâmico de teclado e controles
├── netplay.cpp            # Netplay P2P em lockstep via TCP (mesmo jogo, mesmo estado, mesma entrada por quadro)
├── netplay_protocol.cpp   # Protocolo e framing de pacotes de sincronização de rede
├── retroachievements.cpp  # Integração nativa com rcheevos v12.4.0
├── updater.cpp            # Auto-atualizador (Windows exe_*, macOS macos_bin_*, Linux linux_bin_*), com SHA-256 obrigatório
└── karamelo_math.cpp      # Cálculos de aspect ratio, viewport integer-scaling e scanlines
```

---

## 4. Pipeline de Compilação, Empacotamento e Deploy

### macOS (Apple Silicon ARM64)
- **Compilar**: `./compile_macos.sh` (Gera `app/Karamelo` e executa a suíte de testes).
- **Testar Ports**: `./app/Karamelo --list-ports` (Lista todos os ports compatíveis com macOS).
- **Empacotar**: `./package_macos.sh` (Gera `dist/Karamelo_v<versão>_macOS_arm64.tar.gz` e `dist/Karamelo_mac`).
- **Deploy**: `./deploy_macos.sh` (Gera artefatos, atualiza `dist/version.json` e envia via SCP para `187.127.59.127:/data/downloads/`).
- **Baixar Cores**: `./download_cores_macos.sh` (Baixa os 44 cores `.dylib` ARM64 para `app/cores/`, correspondentes aos 43 motores mais o alias `n64_parallel`).

### Linux (x86_64)
- **Compilar**: `./compile_linux.sh`
- **Empacotar**: `./package_linux.sh` (Gera `dist/Karamelo_v<versão>_Linux64.tar.gz`).
- **Deploy**: `./deploy_linux.sh`
- **Baixar Cores**: `./download_cores_linux.sh`

### Windows (x86_64)
- **Compilar**: `compile.bat` (MSVC C++20 x64, gera `app\Karamelo_v<versão>.exe`).
- **Empacotar**: `package_release.bat` (Gera `dist/Karamelo_v<versão>_Win64.zip`).
- **Deploy**: `deploy_all.bat` ou `upload_to_server.bat`.

---

## 5. Subsistema de PC Ports & Recompilados (`port_runner.cpp`)

- **Catalogo como dados**: a lista de ports nao esta mais no C++. Fica em `data/ports.json`, embutida no binario (`include/ports_catalog_json.h`, gerado por `tools/embed_ports.py`) e atualizada pelo app a partir de `https://karamelo-emu.com/downloads/ports.json` (vale do proximo inicio em diante, so se `catalog_version` for maior). Os testes reprovam o build se o JSON, o cabecalho e as contagens do `CREDITS.md` divergirem. Passo a passo em `docs/PORTS_CATALOG.md`; publicar so o catalogo: `deploy_ports_catalog.bat`.

- **Contagem total**: 119 ports no menu (119 Windows 🪟, 76 Linux 🐧, 54 macOS 🍎).
- **Port que compila no primeiro uso (Project Tandem)**: `setup_relpath`, `setup_args` e `setup_done_relpath` rodam o instalador do projeto, em um console próprio, enquanto o arquivo de conclusão não existe; o launcher só inicia se ele der certo. `detached_process` mantém o Karamelo minimizado até o jogo fechar quando o launcher abre o jogo e sai. Só o processo com esse nome dentro da pasta do port conta.
- **Fonte de download fora do GitHub (Foxhollow / R4 Remix)**: `downloads_json_url` faz o `DownloadAndInstall` ler o feed do próprio projeto (`{"releases":[{"downloads":{"windows","linux","macos"}}]}`, mais novo primeiro) em vez da API de Releases; `direct_url` aponta diretamente para um arquivo HTTPS em CDN próprio quando o pacote excede o limite de 2 GB do GitHub Releases (baixado em streaming direto para o disco); `iso_exts` libera `.rvz`/`.gcm` além de `.iso`.
- **Ports ocultos** (`PortDefinition::hidden`): continuam no catálogo e instaláveis por `--install-port`/`--prepare-port` para teste, mas `PortGetAvailableList()` os pula — não aparecem no menu nem entram em contagem. Hoje (8 ocultos): `Zelda64Recomp`, `Ghostship`, `ProjectCane`, `TheDarknessRecomp`, `Takedawn`, `Skate3Recomp`, `WiiCompiled` e `SuperHangOnUltimate`.
- **Xbox 360 (The Darkness, oculto)**: o dump do jogador (`roms/Xbox360/*.iso`) é extraído e convertido nativamente por `src/x360_dump.cpp` antes do launch, com portão de SHA-256 lido do próprio executável do port. Ver `docs/XBOX360_RECOMP.md`.
- **ISO do jogador lido no lugar (Melee Unlocked)**: `launch_args` aceita `{iso}`, resolvido por `FindUserIso()` (palavras-chave no nome + cabeçalho GameCube `iso_disc_id`/`iso_disc_rev`, ex.: `GALE01` rev 2).
- **Suporte macOS**: 54 ports com executáveis nativos Mach-O (`ARM64` > `Universal` > `x86_64`).
- **Regras de Execução no macOS**:
  - `FindBestExecutable()` prioriza binários com permissão de execução (`chmod +x`), descartando utilitários como `crashpad_handler` ou `make`.
  - Extração de `.app` bundles: detecta executáveis dentro de `Contents/MacOS/<nome>`.
  - Extração de formatos: suporta `.zip`, `.tar.gz`, `.tar.xz` e imagens `.dmg` (montadas e extraídas transparentemente via `hdiutil`).
  - Flag de inspeção: `./app/Karamelo --list-ports` lista os ports disponíveis para o SO em que o binário foi compilado (54 no macOS, 76 no Linux, 119 no Windows).

---

## 6. Documentos de Referência Obrigatórios

- `docs/SITE_SYNC.md`: Briefing mestre para a IA mantenedora do site `karamelo-emu.com`.
- `CREDITS.md`: Catálogo completo de motores, cores e ports com seus repositórios e selos de SO.
- `README.md`: Documentação voltada aos usuários e desenvolvedores.
- `docs/FRONTEND.md`: Especificação da arquitetura limpa do frontend e compatibilidade de OSD.
- `CLAUDE.md`: Instruções específicas para Claude e agentes auxiliares.
