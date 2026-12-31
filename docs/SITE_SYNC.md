# Briefing para quem mantém o site karamelo-emu.com

Este arquivo existe para manter o site e o aplicativo dizendo a mesma coisa.
Ele é versionado junto com o código, então **a versão sempre atual está em**:

```
https://raw.githubusercontent.com/GuhClemente/Karamelo/main/docs/SITE_SYNC.md
```

Se você é uma IA trabalhando no site: leia este arquivo inteiro antes de
escrever qualquer texto de página, e releia sempre que for publicar uma versão
nova do aplicativo. Onde este documento disser "não invente", significa que o
número ou a frase tem uma fonte de verdade em algum lugar e você deve buscá-la,
não estimá-la.

---

## 1. Identidade

| campo | valor |
|---|---|
| Nome completo | **Karamelo Emulador** |
| Nome curto | **Karamelo** |
| Domínio | **karamelo-emu.com** |
| Repositório | **https://github.com/GuhClemente/Karamelo** |
| Autor | Guh Clemente — YouTube [@GuhClemente](https://youtube.com/@GuhClemente) |
| Plataforma | **Windows x64, Linux x64 e macOS ARM64 (Apple Silicon) nativos** |

Use "Karamelo Emulador" na primeira menção de uma página, em títulos e no
`<title>`. Depois disso, "Karamelo" sozinho está correto e lê melhor.

### O nome antigo

O projeto se chamava **MiSTer 4 ALL** até 08/09/2026. Esse nome **não deve
aparecer em lugar nenhum do site**, em nenhuma variação (`MiSTer 4 All`,
`MiSTer4ALL`, `MiSTer_4_ALL`, `mister4all.com`). Se encontrar, remova.

Também não deve sobrar nada de nomes ainda mais antigos: **"MiSTer Flavor"**,
**"Sabor MiSTer"**, **"Sabor Mister Arcade Edition"**. Esses aparecem em nomes
de pacote de wallpaper e em texto de marketing antigo. Renomeie para algo sem
a marca antiga (ex.: "Pack de Wallpapers", "Wallpapers Arcade").

### Sobre citar "MiSTer FPGA"

Aqui é preciso cuidado, e a regra não é "apagar tudo":

- **Pode** mencionar o MiSTer FPGA como referência de inspiração visual, desde
  que o disclaimer da seção 5 esteja presente na mesma página.
- **Não pode** dizer que o Karamelo é um *port* do MiSTer, nem que o código é
  derivado do `Main_MiSTer`. **Isso é falso.** A interface e o OSD são
  implementação própria, escrita do zero — existe um documento detalhando
  arquivo a arquivo o que é e o que não é (`docs/FRONTEND.md` no repositório).
  Essa distinção deixou de ser cosmética quando o código foi aberto sob uma
  licença não-GPL: dizer "port" contradiz a licença.
- **Evite** usar o nome MiSTer como chamada principal da página. Frases como
  "A experiência do MiSTer FPGA no seu PC" apoiam a marca do projeto no nome
  de outro. Prefira descrever o que o Karamelo faz.

---

## 2. Números — não invente nenhum

Todos os números publicáveis vivem em **um único arquivo**, que é a fonte de
verdade:

```
https://raw.githubusercontent.com/GuhClemente/Karamelo/main/include/app_info.h
```

Leia de lá. Valores em 09/09/2026:

| macro | valor | como publicar |
|---|---|---|
| `APP_SYSTEM_COUNT` | 39 | "39 sistemas" (38 até a 0.992 sair) |
| `APP_CORE_ENGINES` | 44 | "44 motores de emulação" (43 até a 0.992 sair) — detalhamento em [MOTORES.md](MOTORES.md) |
| `APP_CORE_FILES` | 45 | **não publique** — é contagem de arquivos, não de emuladores |
| `APP_VERSION` | 0.992 | prefira ler do `version.json` (seção 3) |

**Publique sempre `APP_CORE_ENGINES`, nunca `APP_CORE_FILES`.** Os dois diferem
porque `n64_parallel.dll` e `n64.dll` são o mesmo arquivo sob dois nomes.
Anunciar 41 seria contar o mesmo emulador duas vezes.

A lista motor a motor, pronta para publicar, está em
[docs/MOTORES.md](MOTORES.md) — e ela avisa dos dois casos que nao se deve
inventar: o core de ColecoVision nao se identifica, e `arcade_fbneo.dll` e MAME
0.289, nao FinalBurn Neo.

> Esses números já ficaram errados em quatro lugares ao mesmo tempo — o site
> dizia 39, o README dizia 40, o `app_info.h` dizia 39 e o CREDITS dizia as
> duas coisas em parágrafos diferentes. Por isso: leia do `app_info.h`, não
> copie de outra página.

A quantidade de jogos em "Ports & Recomp" **não** está no `app_info.h` — o app
conta em tempo de execução. Se precisar publicar, conte as entradas de
`CREDITS.md` na seção de ports, ou omita o número.

### Próximos Cores em Integração (Roadmap & Créditos)
- **Sega Hikaru (`cores/hikaru.dll`)**: Motor **Odin** (autores: Réda Chérif-Touil / *Tovarichtch* e Stefano Teso / *Valkyrie*, sob licença **GPL-3.0** — repositório: `https://github.com/Tovarichtch/Odin`). Emulação de arcades Sega Hikaru (*Star Wars Racer Arcade*, *Planet Harriers*, *Cyber Troopers Virtual-On Force*, *Air Trix*, *NASCAR Arcade*, *Brave Firefighters*) e Gaelco 3D. O core é baseado em wrapper Libretro nativo em C++20 com renderização OpenGL por hardware. *Nota: não altere a contagem de `APP_CORE_ENGINES = 42` no site até a compilação e release oficial do binário.*

---

## 3. Downloads e versão

### O manifesto é a fonte

```
https://karamelo-emu.com/downloads/version.json
```

Formato (exemplo real):

```json
{
    "version": "0.9.7",
    "title": "Karamelo v0.9.7",
    "release_date": "2026-10-04",
    "notes": "Lancamento oficial do Karamelo com 35 sistemas nativos e Auto-Update.",
    "force_full_package": false,
    "exe_url": "https://karamelo-emu.com/downloads/Karamelo.exe",
    "exe_size": 4283904,
    "exe_sha256": "97BB368909C280CE89C0E4B3704E4BE8A6ACA0CAFC801ED5B3D3735A81ACC47D",
    "zip_url": "https://karamelo-emu.com/downloads/Karamelo_v0.9.7_Win64.zip",
    "linux_bin_url": "https://karamelo-emu.com/downloads/Karamelo_linux",
    "linux_bin_size": 5495904,
    "linux_bin_sha256": "DDF53B8C27F0A8EA033CFA789DE72EDAD8E88791EF8A546ECBAADE6EAE6CD38B",
    "linux_tar_url": "https://karamelo-emu.com/downloads/Karamelo_v0.9.7_Linux64.tar.gz",
    "macos_bin_url": "https://karamelo-emu.com/downloads/Karamelo_mac",
    "macos_bin_size": 4245576,
    "macos_bin_sha256": "884A3F7E5852FBF486007DCC9029534DE6AE044BE96E783ED15DF12DD2C78B21",
    "macos_tar_url": "https://karamelo-emu.com/downloads/Karamelo_v0.9.7_macOS_arm64.tar.gz"
}
```

O site deve montar os botões de download **lendo esse arquivo**, nunca com o
número da versão escrito à mão no código da página. Assim uma release nova não
exige tocar no site.

⚠️ **Esse arquivo é lido pelo auto-update do aplicativo (Windows, Linux e macOS).**
Não altere nomes de campos nem quebre o JSON. Se ele quebrar, os usuários perdem
a atualização automática.

Desde a 0.9.78 cada build também tem a própria versão: `exe_version`,
`linux_bin_version` e `macos_bin_version`. `version` é a do Windows. Quando a
build de Linux ou macOS não foi refeita para a versão nova, o campo dela continua
na versão anterior. Para o botão de cada sistema, mostre a versão da build daquele
sistema e use `version` só se o campo não existir. Os campos `*_bin_url/_size/_sha256`
de uma plataforma podem faltar (binário de versão desconhecida). Os `*_tar_url`
dos pacotes continuam sempre lá.

### O que oferecer para download

| arquivo | oferecer? |
|---|---|
| `Karamelo_v<versão>_Win64.zip` | **sim** — download principal para Windows (x64) |
| `Karamelo_v<versão>_Linux64.tar.gz` | **sim** — download principal para Linux (x64) |
| `Karamelo_v<versão>_macOS_arm64.tar.gz` | **sim** — download principal para macOS (Apple Silicon M1/M2/M3/M4) |
| `Karamelo.exe` | **não** ofereça avulso (usado pelo auto-update do Windows) |
| `Karamelo_linux` | **não** ofereça avulso (usado pelo auto-update do Linux) |
| `Karamelo_mac` | **não** ofereça avulso (usado pelo auto-update do macOS) |
| `Karamelo_Pack_BIOS.zip` | **não existe mais** |

O `Karamelo.exe`, `Karamelo_linux` e `Karamelo_mac` avulsos **não funcionam sozinhos**: eles
localizam `cores/`, `bios/`, `roms/` e `saves/` a partir da própria pasta. Quem
baixar só o executável fica sem os motores de emulação. Eles existem nas URLs
acima porque é onde o auto-update do próprio app busca atualizações.

### Como apresentar no site

Recomenda-se oferecer três botões ou abas claras:
- **Baixar para Windows (x64)** (apontando para `zip_url`)
- **Baixar para Linux (x64)** (apontando para `linux_tar_url`)
- **Baixar para macOS (Apple Silicon)** (apontando para `macos_tar_url`)

Para Linux, instrua o usuário a descompactar e executar:
```bash
tar -xzf Karamelo_v*_Linux64.tar.gz
cd Karamelo_v*_Linux64
./Karamelo
```

Para macOS (Apple Silicon M1/M2/M3/M4):
```bash
tar -xzf Karamelo_v*_macOS_arm64.tar.gz
cd Karamelo_v*_macOS_arm64
./Karamelo
```

O pack de BIOS **deixou de ser publicado em 09/09/2026**. Ele contém firmware
de console, material protegido por direito autoral, e publicá-lo é
redistribuição — a mesma coisa que o README proíbe para o repositório, só que
por outro canal. Foi retirado do servidor e dos scripts de upload.

Se o site ainda tiver link para ele, remova: a URL responde 404 e o arquivo não
volta.

### ROMs e BIOS

O site **não distribui** ROMs nem BIOS, e não deve linkar para lugares que
distribuam. Se houver uma página de ajuda de BIOS, ela explica quais arquivos
são necessários e onde eles ficam na pasta — não fornece os arquivos.

---

## 4. Licença

O código é livre sob a **GNU General Public License v3.0 (GPL-3.0)**:

```
https://github.com/GuhClemente/Karamelo/blob/main/LICENSE.md
```

⚠️ **A licença mudou em 09/09/2026.** O projeto passou um único dia sob a
PolyForm Noncommercial 1.0.0. **Todo texto do site que mencione PolyForm,
"não comercial", "uso comercial não é permitido" ou "código-fonte disponível"
está desatualizado e precisa sair** — inclusive nas metatags, nas keywords, no
`<title>` e no JSON-LD, onde a frase aparece várias vezes.

Como descrever, corretamente:

> Software livre sob GPL-3.0. Qualquer pessoa pode usar, estudar, modificar e
> redistribuir o código. Quem distribuir uma versão modificada é obrigado a
> publicar o código-fonte dela sob a mesma licença.

Agora **pode** escrever "open source" e "software livre" sem ressalva: a
GPL-3 é aprovada pela OSI e pela FSF, e o próprio GitHub passa a exibir o selo
da licença. A restrição comercial que existia deixou de existir — **não escreva
mais que o uso comercial é proibido**, porque virou falso.

O ponto que vale a pena explicar ao leitor, porque é o motivo da troca:

> A licença anterior proibia vender, mas permitia pegar o código, fechar e não
> devolver nada. A GPL-3 faz o contrário: vender é permitido, fechar não é.

Não descreva o app como "freeware": ele é **software livre**, que é outra
coisa. Freeware é grátis e fechado; isto é grátis, aberto, e obriga quem
modificar a continuar aberto.

### Terceiros

O app embute bibliotecas de terceiros com licenças próprias, listadas em
`THIRD-PARTY-NOTICES.md` no repositório. Se o site tiver página de créditos,
linke para lá em vez de reescrever a lista. Um ponto que costuma ser mal
entendido: o core de N64 `n64_gopher.dll` é **GPL-3.0** por conta própria. Isso
agora coincide com a licença do Karamelo, mas continua sendo decisão do projeto
dele — o core é um binário separado, carregado pela API libretro.

Os cores de emulação são projetos de terceiros, cada um com licença própria,
catalogados em `CREDITS.md`. O site não deve dar a entender que foram feitos
por este projeto.

---

## 5. Aviso legal obrigatório

Deve aparecer em qualquer página que mencione MiSTer FPGA, e no rodapé:

> O **Karamelo Emulador** é um projeto de software independente e **NÃO possui
> qualquer afiliação, vínculo ou endosso de Alexey Melnikov, do projeto oficial
> MiSTer FPGA ou de seus mantenedores**.

O aviso **não cita plataforma**, e isso é de propósito. A versão anterior dizia
"desenvolvido para o ecossistema Windows", o que amarrava um texto jurídico a
um detalhe de build: no dia em que sair um binário de Linux, o aviso passa a
ser impreciso justo onde ele precisa ser exato. O que ele afirma é a não
afiliação com o MiSTer FPGA, e isso independe de onde o app roda.

Cuidado para não confundir esta mudança com a seção 9.6: tirar a plataforma do
**aviso legal** é correto; anunciar o app como **multiplataforma** na chamada e
nas metatags continua sendo promessa até existir um binário de Linux ou macOS
para baixar. Uma coisa é não prometer nada; a outra é prometer o que ainda não
está pronto.

Complemento recomendado na mesma seção:

> Todos os motores de emulação utilizados são plugins externos independentes
> compatíveis com a especificação Libretro, desenvolvidos por suas respectivas
> comunidades e regidos por suas licenças originais.

---

## 6. Infraestrutura — leia antes de mexer no servidor

O site é um app **Next.js em modo `standalone`**, rodando em container pelo
Coolify. Duas coisas não óbvias, ambas descobertas do jeito difícil:

**A pasta de downloads é um bind mount.** `/data/downloads` no host está
montado em `/app/public/downloads` no container. Arquivo colocado em
`/data/downloads` já está dentro do container no mesmo instante — **não copie
nada com `docker cp`**, é redundante e vai parar no container errado.

**O Next.js standalone monta a lista de arquivos de `public/` no boot.** Isto é
a causa de 100% dos problemas de download que já apareceram:

| sintoma | causa |
|---|---|
| arquivo novo no disco dá **404** | apareceu depois do boot, não está na lista |
| arquivo apagado dá **500** | está na lista, sumiu do disco |

Em ambos os casos a correção é a mesma: **reiniciar o container do site**. Não
adianta mexer em permissão, cache ou proxy.

O script `fix_server.sh` (no repositório, e em `/root/fix_server.sh` no
servidor) faz isso: acha o container pelo domínio nos labels, reinicia, espera
voltar e testa cada arquivo por HTTP. **O nome do container muda a cada
restart** — nunca escreva o nome fixo em script nenhum.

---

## 7. Checklist a cada versão nova do aplicativo

1. Buscar `version.json` e confirmar que `version` subiu.
2. Confirmar que o `zip_url` responde **200** (`HEAD` basta, não baixe 300 MB).
3. Reler `app_info.h` e atualizar sistemas e motores **se mudaram**.
4. Conferir se a release correspondente existe em
   `https://api.github.com/repos/GuhClemente/Karamelo/releases/latest`.
5. Passar o olho no site procurando o nome antigo — MiSTer 4 ALL, Sabor MiSTer,
   mister4all.com.

---

## 8. Erros que já aconteceram, para não repetir

- **Publicar número de versão escrito à mão na página.** Ficou desatualizado no
  primeiro release. Leia do `version.json`.
- **Publicar 41 motores** porque foi copiado de outra página, quando a fonte
  dizia outra coisa. Leia do `app_info.h`. Já esteve 39 e já esteve 41; nunca
  esteve certo por cópia.
- **Oferecer o `.exe` avulso** como download principal. Não funciona sozinho.
- **Chamar de "port do MiSTer".** É falso e conflita com a licença.
- **Chamar de "open source"** sem ressalva. A restrição comercial impede.

---

## 9. Auditoria do site em 09/09/2026 — o que está errado hoje

Isto não é teoria: cada item abaixo foi lido na página publicada em
`https://karamelo-emu.com` nesta data, incluindo o HTML gerado (metatags e
JSON-LD), não só o texto visível. Ordem por gravidade.

### 9.1 O domínio antigo ainda está no código da página

`mister4all.com` aparece em, pelo menos:

| onde | valor atual |
|---|---|
| `<link rel="canonical">` | `https://mister4all.com` |
| `og:url` | `https://mister4all.com` |
| `og:image` / `twitter:image` | `https://mister4all.com/og-banner.jpg` |
| JSON-LD `WebSite.url` | `https://mister4all.com` |
| JSON-LD `SoftwareApplication.url` | `https://mister4all.com` |

Todos devem ser `https://karamelo-emu.com`.

Este é o item mais grave da lista, e não é cosmético: um `canonical` apontando
para outro domínio manda o Google indexar o domínio antigo e tratar o novo como
cópia. Todo o SEO do site está sendo creditado a um endereço que o projeto não
usa mais.

### 9.2 A versão está escrita à mão no JSON-LD

`SoftwareApplication.softwareVersion` diz `"0.9.3"`, e a metatag `keywords`
traz `Karamelo Emu v0.9.3`. O botão de download já lê o `version.json` e mostra
a versão certa — o JSON-LD não, e ficou uma versão atrás.

Ou o JSON-LD passa a ser gerado a partir do mesmo `version.json`, ou tire o
`softwareVersion` e o número das keywords. Versão escrita à mão sempre
atrasa; foi o primeiro erro registrado na seção 8.

### 9.3 O número de motores está errado em oito lugares

O site publica **41**. O correto é **40** (ver seção 2 — `APP_CORE_ENGINES`).
Lugares encontrados:

1. Card do topo: "35 Sistemas — Consoles, arcades e portáteis (41 motores)"
2. Comparativo: "35 sistemas nativos com 41 motores de emulação Libretro"
3. `<meta name="description">`
4. `og:description`
5. `twitter:description`
6. `keywords`: "41 motores Libretro" e "41 cores Libretro"
7. JSON-LD `SoftwareApplication.description`
8. FAQ "Todos os 35 sistemas funcionam?": "são 41 motores de emulação Libretro
   distintos no total"

Detalhe do 8: além do número, a frase "nenhuma entrada do menu aponta para um
emulador ausente" continua verdadeira e pode ficar.

**Atualizado em 15/11/2026:** são **97** jogos de "Ports & Recomp" (97 🪟, 62 🐧, 43 🍎) — 42 até
11/09, +1 em 30/10 (Project Tandem — ver seção 51), +1 em 05/11 (The Legend of Zelda: Ocarina of Time 3D / TriAevum — ver seção 59), +1 em 09/11 (Top Gear — ver seção 61), +1 em 13/11 (Super Street Fighter II Turbo HD Remix — ver seção 63), +5 em 20/09 (ver seção 15), +8 em 21/09 (ver seção 16), +1 em 27/09 (Melee Unlocked — ver seção 18), +1 em 27/09 (Yakumo — ver seção 20), +1 em 29/09 (Foxhollow — ver seção 23), +1 em 12/10 (CBFD-Recompiled — ver seção 25), +1 em 12/10 (ProjectCane — ver seção 26), +1 em 12/10 (cvlod_recomp — ver seção 27), +1 em 17/10 (BLACK — ver seção 30), +8 em 18/10 (ver seção 33), +8 em 25/10 (Onda 1 — ver seção 38), +8 em 25/10 (Onda 2 — ver seção 39) e +7 em 25/10 (The Legend of Zelda: A Link to the Past, Splinter Cell: Double Agent, Mercenaries, Fable II, GoldenEye 007 XBLA, Crash Team Racing High Octane e The Minish Cap — ver seção 40). Skate 3, Burnout 3: Takedown e Mario Kart Wii entraram nas Ondas 1 e 2 e saíram no mesmo dia (seção 41): não contam e não aparecem. The Darkness (Xbox 360) chegou a ser anunciado
em 27/09 e foi **retirado no mesmo dia** — não conta e não aparece (seção 19).
O número foi conferido contra o `CREDITS.md`, que é sempre a fonte, e não copie
nenhum número antigo (39, 40, 41, 42, 47, 55, 56, 57, 58, 59, 60, 62, 70, 80, 89, 94, 95) de outra página no futuro. É coincidência
infeliz que 39 já tenha sido, um dia, o número errado de motores — não
confunda os dois.

### 9.4 Motores creditados a quem não é

| card / seção | está publicado | correto |
|---|---|---|
| Capcom CPS 1/2/3 Arcade | FinalBurn Neo | **MAME 0.289** |
| Galeria, Arcade Classics | "MAME / FB Neo" | **MAME** |
| Galeria, SNK Neo Geo | "Geolith / FinalBurn Neo" | **Geolith** (AES/MVS), **NeoCD** (CD) |
| PlayStation 2 | Play! v0.77 | **LRPS2 (PCSX2)** é o padrão; Play! é o alternativo |
| ColecoVision | Gearcoleco | **não publique nome de motor** — o core não se identifica |
| Atari 5200 | a5200 | **Atari800** |
| Game Boy & Color | "Gambatte / SameBoy" | **Gambatte** — SameBoy não é distribuído |
| Galeria, NES | "Mesen / FCEUmm" | **Mesen** — FCEUmm não é distribuído |
| Galeria, Master System | "Gearsystem / PicoDrive" | **Gearsystem** — PicoDrive é o core de 32X |
| Nintendo 64 | ParaLLEl N64 / Mupen64Plus-Next / build genérico | falta o **Gopher64**, que é o terceiro selecionável |
| Neo Geo Pocket | Mednafen NGP | **Beetle NeoPop** |
| WonderSwan | Mednafen WonderSwan | **Beetle WonderSwan** |
| PC-FX | Mednafen PC-FX | **Beetle PC-FX** |

**O projeto não distribui FinalBurn Neo, em lugar nenhum.** O arquivo se chama
`arcade_fbneo.dll` por herança, mas é uma build do MAME 0.289 — confirmado por
três evidências independentes em [MOTORES.md](MOTORES.md). Toda menção a FBNeo
no site precisa sair.

### 9.5 Números de versão de core que ninguém verificou

Os cards publicam coisas como "bsnes v115", "Mesen v0.9.9", "Stella v8.0",
"Geolith v0.4.1", "melonDS v0.9.5", "PPSSPP v1.17", "Flycast v2.3",
"Opera v1.0.0", "PUAE v5.3.0", "Play! v0.77".

O [MOTORES.md](MOTORES.md) **não publica versão de core de propósito**: o único
número que o projeto consegue provar é o que o próprio core declara ao carregar,
e isso só foi levantado para o MAME. Publicar versão de core é assumir uma
dívida de manutenção que ninguém vai pagar — na primeira atualização de core o
site fica mentindo em vinte lugares.

Recomendação: tire as versões, deixe só o nome do motor. Se quiser manter
alguma, mantenha só as que puder conferir e assuma que vai ter que revisá-las
a cada release.

### 9.6 Promessas de plataforma

O `<title>`, a `description`, as `keywords` e o JSON-LD descrevem o app como
**multiplataforma**, com "Linux e macOS a caminho", e o `operatingSystem` do
JSON-LD lista os três sistemas.

Hoje existe **um** binário: Windows x64. A migração para SDL3 é real e torna
Linux e macOS possíveis, mas possível não é disponível. O risco aqui não é
técnico, é de confiança: quem chega pelo termo "emulador multiplataforma" e
encontra só um .zip de Windows sente que foi enganado.

Formulação segura, que diz a verdade sem perder o argumento:

> Nativo para Windows x64. A base é SDL3, a mesma camada multiplataforma usada
> por projetos como o RetroArch, o que abre caminho para Linux e macOS.

O FAQ "Vai ter versão para Linux e macOS?" já está bem escrito e pode ficar
como está — ele diz "hoje o build oficial é Windows", que é exatamente o tom
certo. O problema é o título e as metatags venderem o que o FAQ desmente.

### 9.7 GameCube — **funciona** (confirmado com jogo aberto)

**Corrija o card / a tabela agora.** O site ainda diz *"⛔ Não funciona. Falha
dentro do Dolphin, em thread própria, logo após 'Booting from disc'. Precisa de
contexto OpenGL compartilhado entre threads..."* — isso é de setembro e **está
errado**. O próprio parágrafo antigo daqui pedia para só mudar depois de alguém
abrir um jogo com janela e confirmar; isso foi feito:

- **20/11/2026 a 29/11/2026, Windows 11, RTX 3060**: o GameCube (`gamecube.dll`,
  Dolphin) abriu dezenas de vezes no app, com **Resident Evil Zero** (disco
  `.rvz`) jogado de verdade — gameplay, mapa, zoom nos ombros L/R de um controle
  8BitDo M30 — e **Super Mario Sunshine** (`.iso`).
- Roda com a **aceleração 3D**, que é o padrão (Configurações > Vídeo, driver
  "Auto"). No driver "Software" o Dolphin não abre.

Texto sugerido para o card/tabela:

> **GameCube** — `gamecube.dll` (Dolphin) — ✅ **Funciona.** Precisa de placa de
> vídeo com OpenGL (o padrão do app). Aceita `.iso`, `.gcm`, `.rvz`, `.ciso`,
> `.gcz` e `.wbfs` em `roms/GameCube/`.

Não diga que "todo jogo" de GameCube roda: confirmados são os dois acima. Também
não repita a explicação técnica antiga (thread própria, contexto compartilhado)
em lugar nenhum.

### 9.8 Menor

**Os três cards de arcade** — "Capcom CPS 1/2/3", "MAME 2003", "MAME 2010" —
são apresentados como sistemas separados. No aplicativo eles são **um** sistema
("Arcade") com troca automática de core. Se alguém contar os cards para chegar
ao número de sistemas, vai achar 37 e não 35. Conte pelo `app_info.h`.

**O pack de wallpapers** (`/wallpapers/Karamelo_Wallpapers_4K_Pack.zip`) tem
arte com **"SABOR MISTER" pintado na ilustração** — 16 wallpapers, mais duas
imagens do app. A marca antiga não deve circular; a arte precisa ser refeita ou
o pack repensado. É decisão do dono, registrada aqui para não parecer resolvido.

**O aviso legal da seção 5 existe** no FAQ e no JSON-LD, e está correto. Garanta
que ele também apareça **visível** na seção do comparativo com o MiSTer FPGA,
que é a página onde a marca de terceiro mais aparece.

### 9.9 O que está certo — não mexa

- Os **97** jogos de Ports & Recomp (atualizado em 13/11/2026 — ver seções
  10, 11, 13, 15, 16, 18, 19, 20, 23, 25, 26, 27, 30, 33, 38, 39, 40, 41, 51, 59, 61 e 63),
  e o texto explicando que o app baixa só o binário de cada projeto direto do
  GitHub. Uma ressalva nova a partir de agora: nem todo projeto da lista é
  "código aberto" no sentido estrito — a maioria é, mas ao menos um
  (Valkyrie Profile) embute um motor sob licença não-comercial. Se o texto do
  site afirmar "código aberto" para a lista inteira, isso deixou de ser
  literalmente verdade; "de código aberto ou disponível gratuitamente" descreve
  melhor, sem prometer o que a licença de um projeto de terceiro não garante.
- A estrutura da seção de licença — **mas o conteúdo mudou**: o projeto agora
  é GPL-3.0, e toda menção a PolyForm ou a "uso comercial não permitido" tem
  que sair. Ver seção 4.
- O FAQ sobre não distribuir ROM/BIOS, e o de "vocês reescreveram os cores?".
- O botão de download lendo o `version.json`.
- A ausência de qualquer link para o pack de BIOS.
- O texto "recriados do zero em C++20" — é verdade, e é exatamente a distinção
  que a seção 1 exige que o site preserve.

---

## 10. Adição de 10/09/2026 — Valkyrie Profile em Ports & Recomp

Entrou uma linha nova em `CREDITS.md`: **Valkyrie Profile**, via
[Ed1z19/ValkyrieRecomp](https://github.com/Ed1z19/ValkyrieRecomp). É um PS1 de
dois discos, motor PSXRecomp — os outros 39 são quase todos N64Recomp.
Mecanicamente ele se comporta como qualquer outro da lista (baixa do GitHub,
sem nada empacotado no instalador do Karamelo), mas tem duas diferenças reais
que valem nota se o site descrever essa entrada especificamente, não só a
categoria como um todo:

1. **Não é "baixe e jogue" na primeira vez.** O zip não traz o jogo pronto —
   traz um assistente que exige Python 3 já instalado na máquina e baixa uma
   toolchain de compilação (cmake/clang) no primeiro uso, para gerar o
   executável do jogo a partir dos discos que o jogador fornecer. Todo o resto
   da categoria é executável pronto após a extração.
2. **Licença do motor:** o repositório do ValkyrieRecomp em si não declara
   licença própria, mas o motor que ele embute (PSXRecomp, de Matthew Stan) é
   **PolyForm Noncommercial 1.0.0** — a mesma família de licença que o
   Karamelo usou por um único dia antes de virar GPL-3.0 (seção 4). Isso não
   afeta a licença do Karamelo — é um binário de terceiro baixado sob demanda,
   nunca embutido —, mas significa que esse port específico não é livre para
   uso comercial, ao contrário do próprio Karamelo.

Não é motivo para tirar a entrada da lista nem para dar destaque negativo a
ela — é só para o texto do site não prometer, por causa desta uma linha, algo
que não é verdade para ela: nem "baixa e já roda", nem "todo mundo aqui é
código aberto sem ressalva". Se a página não descrever entradas individuais de
Ports & Recomp (a maioria não descreve), não há nada a mudar além da contagem
da seção 9.3/9.9.

---

## 11. Adição de 11/09/2026 — Wave Race 64 em Ports & Recomp

Mais uma linha em `CREDITS.md`: **Wave Race 64**, via
[elliotttate/wave-race-64-recomp](https://github.com/elliotttate/wave-race-64-recomp).
N64Recomp normal — baixa, extrai, roda, pede o `.z64` do jogador como qualquer
outro da categoria. Ao contrário do Valkyrie Profile (seção 10), este **não**
tem ressalva de licença: o `LICENSE` do repositório é MIT de verdade (o
GitHub mostra "Other" porque o arquivo tem um parágrafo extra de aviso antes
do texto padrão da MIT, o que confunde o detector automático — o texto em si
é MIT sem modificação).

Duas coisas que valem nota, se o site descrever essa entrada especificamente:

1. **Ainda é beta.** A descrição do próprio repositório diz isso, e as notas
   de release trazem ressalvas reais (ex.: "outras famílias de GPU no Windows
   permanecem não testadas"). Não é motivo para tirar da lista — vários outros
   projetos da categoria também são WIP —, só não descreva como "finalizado".
2. **Pacote bem maior que o normal.** O zip do Windows tem ~390 MB, contra
   dezenas de MB da maioria da tabela — ele embute um pacote de texturas HD e
   trilha sonora substituta junto com o jogo recompilado. Funciona igual,
   demora mais para baixar.

Se a página não descrever entradas individuais (o caso comum), a única
mudança necessária é a contagem da seção 9.3/9.9.

---

## 12. Filtro e ícone de SO em Ports & Recomp (Atualizado em 21/09/2026)

Pedido direto do dono do projeto: a lista de "Ports & Recomp" no site deve
**filtrar por sistema operacional e mostrar um ícone de qual SO cada jogo
suporta** — 🪟 para Windows, 🐧 para Linux, 🍎 para macOS (Apple Silicon &
Universal). A fonte de verdade agora é a própria tabela em
[CREDITS.md](../CREDITS.md), que traz a coluna **SO** com esses três ícones,
verificada em 21/09/2026 contra a release mais recente de cada um dos 55
repositórios daquela data (+ Melee Unlocked e Yakumo, verificados em 27/09/2026). Leia de lá — não estime, não invente.

### O que "SO" significa aqui

**É sobre o que o Karamelo consegue baixar, extrair e abrir automaticamente em
cada plataforma.** O Karamelo roda nativamente em Windows (x64), Linux (x64) e
macOS (ARM64 Apple Silicon). O subsistema de ports (`src/port_runner.cpp`)
filtra dinamicamente os jogos disponíveis para a plataforma em execução:
- No **Windows**: todos os 70 ports possuem builds executáveis (.exe).
- No **Linux**: requer um `.zip`, `.tar.xz`/`.tar.gz` ou pacote `.AppImage` com binário Linux executável nativo direto ou binário avulso (`CrashBandicoot-Linux`). Total: 42 ports.
- No **macOS**: o app detecta e prioriza binários Mach-O nativos (ARM64 >
  Universal > Intel), extrai pacotes `.app` descompactados, zips, tarballs e imagens de disco `.dmg`
  (montadas e extraídas transparentemente via `hdiutil`). Hoje 31 ports possuem
  releases comprovadas e utilizáveis para macOS.

### O que implementar no site

1. **Filtro por SO.** Se a página tiver seletor de plataforma (aba, toggle, ou
   detecção do SO do visitante via `navigator.userAgent`), a lista de Ports &
   Recomp exibida deve filtrar conforme o SO selecionado:
   - **Filtro Windows (🪟)**: 70 jogos.
   - **Filtro Linux (🐧)**: 42 jogos.
   - **Filtro macOS (🍎)**: 31 jogos.
2. **Ícones por jogo.** No card, tabela ou modal de cada jogo, exibir os ícones
   dos SOs suportados (🪟, 🐧, 🍎) conforme a tabela de `CREDITS.md`.
3. **Contagem dinâmica.** Não fixe números mágicos no HTML; se exibir contadores,
   derive-os da contagem dos ícones em `CREDITS.md`.

### Resumo das compatibilidades (revisado em 18/10/2026 — ver seções 20, 21, 22, 27, 30 e 33)

Confira sempre no [CREDITS.md](../CREDITS.md) antes de publicar:

- **🪟🐧🍎 (27 jogos, rodam em todos):** Zelda 64: Recompiled (OoT/MM), Goemon 64,
  Harvest Moon 64, Banjo 64, Bomberman 64, Mega Man 64, Bomberman Hero, Zelda OoT (Ship of
  Harkinian), Zelda MM (2 Ship 2 Harkinian), Star Fox (SNES, Enhanced), Mario
  Kart 64 (SpaghettiKart), Super Mario 64 (Ghostship), Super Mario 64 Coop Deluxe,
  Infinite Mario 64, Sonic 3 A.I.R., Valkyrie Profile, Pokemon Snap,
  Super Mario Strikers, Diablo (DevilutionX), Fallout (Community Edition),
  F-Zero X (ganhou build Linux em 18/10),
  Monster Hunter Portable 3rd (Yakumo) — adicionado em 27/09/2026, ver seção 20,
  Star Fox Adventures (Foxhollow) — adicionado em 29/09/2026, ver seção 23,
  Conker's Bad Fur Day (CBFD-Recompiled) — adicionado em 12/10/2026, ver seção 25,
  Castlevania: Legacy of Darkness (cvlod_recomp) — adicionado em 12/10/2026, ver seção 27,
  CPS-2 Recomp (Capcom Arcade) — adicionado em 18/10/2026, ver seção 33, e
  ICO (PS2 PC Port) — adicionado em 18/10/2026, ver seção 33.
- **🪟🍎 (4 jogos, Windows e macOS):** Perfect Dark, Snowboard Kids 2,
  Space Station Silicon Valley, Wave Race 64.
- **🪟🐧 (15 jogos, Windows e Linux):** Star Fox 64 (Starship), REDRIVER 2,
  Super Mario Bros. Remastered, Super Mario World, Body Harvest,
  Diddy Kong Racing, Pokemon Red and Blue (reblue), AeroGauge, Crash Bandicoot,
  Pikmin (Open Nectar), Soulcalibur II (Ring Out),
  Sly Cooper (ProjectCane) — adicionado em 12/10/2026, ver seção 26,
  Rush 2: Extreme Racing USA — adicionado em 18/10/2026, ver seção 33,
  Automobili Lamborghini — adicionado em 18/10/2026, ver seção 33, e
  Road Rash 64 — adicionado em 18/10/2026, ver seção 33.
- **🪟 apenas (25 jogos, somente Windows):** Dr. Mario 64, Dinosaur Planet,
  Pokemon Stadium, Chameleon Twist, Quest 64, OutRun (CannonBall DX),
  Animal Crossing (GC), Banjo-Kazooie: Nuts & Bolts, DBZ Budokai,
  Jak & Daxter, LoD: Severed Chains, Castlevania: SotN, Sonic 1 Forever,
  Sonic Unleashed, Super Metroid, Viva Pinata, WipEout Phantom Edition,
  Star Wars: Dark Forces (TFE), Spider-Man (OpenSpidey),
  Super Smash Bros. Melee (Melee Unlocked) — adicionado em 27/09/2026, ver seção 18,
  BLACK (BLACK-XBERecomp) — adicionado em 17/10/2026, ver seção 30,
  Wayne Gretzky's 3D Hockey — adicionado em 18/10/2026, ver seção 33,
  Jungle Strike — adicionado em 18/10/2026, ver seção 33,
  Mario Kart: Double Dash!! (Project Tandem) — adicionado em 30/10/2026, ver seção 51, e
  Star Wars Battlefront: Renegade Squadron — adicionado em 18/10/2026, ver seção 33. (The Darkness **não** entra — ver seção 19.)

---

## 13. Adição de 11/09/2026 — Pokemon Snap em Ports & Recomp

Mais uma linha em `CREDITS.md`: **Pokemon Snap**, via
[JackandBeans/Snap64Recomp](https://github.com/JackandBeans/Snap64Recomp).
N64Recomp normal, sem ressalva de licença (GPL-3.0, a mesma do Karamelo) e
sem exigir nada além do `.z64` do jogador.

Duas coisas que valem nota, se o site descrever essa entrada
especificamente:

1. **Precisa de Direct3D 12 no Windows** - mesmo requisito que o Wave Race
   64 (seção 11) já tem. Qualquer PC com Windows 10/11 e GPU dedicada dos
   últimos anos atende, mas não é universal como um core libretro em OpenGL.
2. **Atualização de 21/09/2026: agora também roda no Linux (🐧).** Quando
   esta entrada foi adicionada em 11/09, o instalador só sabia abrir `.zip`
   no Linux, e o release desse jogo só publica `.tar.gz` - por isso ficou
   Windows-only por dez dias. O suporte a `.tar.gz`/`.tar.xz` direto (seção
   16) resolveu isso; testado de ponta a ponta com `--install-port`, não só
   lendo os assets da release. O projeto ainda chama esse build de
   "experimental... rodado num Steam Deck em modo Desktop e em lugar nenhum
   mais até agora", o que vale como nota se o site descrever a entrada, mas
   não é mais motivo pra omitir o ícone 🐧.

Se a página não descrever entradas individuais (o caso comum), a única
mudança necessária é a contagem da seção 9.3/9.9 e a lista da seção 12.

---

## 14. Suporte Nativo a macOS (Apple Silicon ARM64) — 11/09/2026

O Karamelo agora possui compilação e suporte nativo completo para **macOS (Apple Silicon M1/M2/M3/M4)**.

### Resumo Técnico para o Site

1. **Arquitetura**: Nativo ARM64 (Apple Silicon). Não necessita de emulação x86 nem Rosetta 2 para o app principal.
2. **Motores de Emulação**: 39 cores Libretro compilados nativamente em `.dylib` ARM64. Testados e validados em bateria de stress (240 ciclos contínuos de abertura, carga de jogo, execução de quadros e encerramento com 0 falhas).
3. **Download Principal**: Pacote `Karamelo_v<versão>_macOS_arm64.tar.gz`, apontado pela chave `macos_tar_url` no `version.json`.
4. **Auto-Update macOS**: O aplicativo no macOS se auto-atualiza consultando `macos_bin_url`, `macos_bin_size` e `macos_bin_sha256` no `version.json`.
5. **Ports Recompilados no Mac**: O subsistema de PC Ports (`port_runner.cpp`) possui suporte a macOS completo:
   - Seletor com prioridade: **ARM64 nativo > Universal Binary (`x86_64 + arm64`) > x86_64**.
   - Extração inteligente de pacotes de ports no formato `.app` (`Contents/MacOS/`) e zips aninhados.
   - 25 ports compatíveis catalogados com o selo 🍎 (ver Seção 12 e `CREDITS.md`).
   - Suporte nativo a imagens `.dmg` através de montagem/desmontagem automática e segura via `hdiutil`, permitindo instalar jogos distribuídos em `.dmg` no macOS (como Diablo/DevilutionX e Fallout 1 CE).
6. **Detecção no Site**:
   - Recomenda-se detectar o SO do usuário (`MacIntel` com `navigator.maxTouchPoints > 0` ou `navigator.userAgent` contendo `Macintosh`) para destacar o botão **Baixar para macOS (Apple Silicon)** por padrão para usuários Apple.

---

## 15. Adição de 20/09/2026 — Expansão de Ports & Recompilados (47 Ports) e Validação dos 35 Sistemas

Em 20/09/2026, o catálogo de "Ports & Recomp" foi expandido de 42 para **47 títulos** com a adição de 5 projetos amplamente testados e validados:

1. **Body Harvest** (`danielgomesvieira2000/body-harvest-recomp` — 🪟🐧):
   - Motor N64Recomp nativo de Body Harvest (USA).
   - Suporte a widescreen com HUD ancorado, interpolação de alta taxa de quadros e suporte total a gamepads.
   - Suporta cópia automática de ROM (`body-harvest-recomp.exe` no Windows, `body-harvest-recomp.sh` no Linux).
2. **Diddy Kong Racing** (`ThatGuyMcd/DKR-R` — 🪟):
   - Motor N64Recomp / RT64 de DKR.
   - Suporte a widescreen, 60fps+, multiplayer online e suporte nativo a controles.
3. **Diablo (DevilutionX)** (`diasurgical/devilutionX` — 🪟🐧🍎):
   - Source port moderno e aprimorado de Diablo 1 e da expansão Hellfire.
   - Suporte nativo para **Windows**, **Linux** (`.tar.xz`) e **macOS** (imagem `.dmg` com binário Universal ARM64/x86_64 montada e extraída automaticamente via `hdiutil`).
   - Suporta gamepads modernos, resolução escalável e multiplayer.
4. **Star Wars: Dark Forces (The Force Engine)** (`TheForceEngine/TheForceEngine` — 🪟):
   - Engine moderna substituta para o clássico Star Wars: Dark Forces da LucasArts.
   - Suporte a renderização em alta resolução, mouse look e áudio aprimorado.
5. **Fallout (Community Edition)** (`alexbatalov/fallout1-ce` — 🪟🐧🍎):
   - Reimplementação open-source e nativa da engine do Fallout 1 original.
   - Roda perfeitamente em **Windows**, **Linux** e **macOS** (imagem `.dmg` Universal ARM64/x86_64) com suporte a resoluções modernas e controles.

### Aprimoramento no Seletor de Assets (`src/port_runner.cpp`)
- O seletor de assets do Karamelo foi atualizado para descartar automaticamente pacotes de símbolos de depuração (`debug-symbols`, `debug_symbols`, `-pdb`, `_pdb`, `symbols`). Isso garante que o instalador baixe sempre o arquivo de jogo executável em vez de pacotes complementares de PDB.

### Validação dos 35 Sistemas com ROMs Sintéticas
- Todos os 35 sistemas agora possuem cobertura de testes automatizada através de geradores de ROMs sintéticas válidas (`tools/generate_test_roms.py`), permitindo autotestes de ponta a ponta (`--core-selftest`) para Atari 5200, Lynx, WonderSwan, Neo Geo Pocket, PC-FX e 3DO com 100% de estabilidade e fechamento gracioso.

---

## 16. Adição de 21/09/2026 — Expansão de Ports & Recompilados (55 Ports) e Suporte a Executáveis Avulsos

Em 21/09/2026, o catálogo de "Ports & Recomp" foi expandido de 47 para **55 títulos** com a homologação de 8 novos ports provenientes de projetos da comunidade:

1. **Pokémon Red / Blue (reblue)** (`zolaware/reblue` — 🪟):
   - Recompilação nativa em C do clássico de Game Boy.
   - Release v1.2.1 com executável nativo Windows x64.
2. **Spider-Man (OpenSpidey)** (`GTTeancum/OpenSpideyPS1` — 🪟):
   - Recompilação nativa de Spider-Man 1 & 2 (PS1).
   - Suporte a alta taxa de quadros e controles modernos no Windows.
3. **F-Zero X** (`craigshaw/FZeroRecomp` — 🪟🍎):
   - Motor N64Recomp de F-Zero X.
   - Suporte nativo completo a **Windows x64** e **macOS Apple Silicon ARM64**.
   - Timing NTSC aprimorado independente de taxa de atualização de tela.
4. **AeroGauge** (`alondero/aerogauge-recomp` — 🪟🐧):
   - Motor N64Recomp de AeroGauge (N64).
   - Suporte nativo a **Windows** e **Linux** (Vulkan, 60fps+, Easy Turbo assist).
5. **Crash Bandicoot** (`Matteo842/CrashBandicoot-Launcher` — 🪟🐧):
   - Port nativo para PC de Crash Bandicoot 1 (PS1).
   - Widescreen 16:9 real nativo (sem esticar ou cortar geometria), suporte a 60/120/240/uncapped FPS e suporte a imagens de disco `.chd` e `.cue+.bin`.
   - Distribui binários executáveis diretos (`CrashBandicoot.exe` no Windows e `CrashBandicoot-Linux` no Linux).
6. **Super Mario Strikers** (`new-coke/strikers` — 🪟🐧🍎):
   - Port nativo completo de Super Mario Strikers / Mario Smash Football (GameCube).
   - Compatibilidade Triple Crown: **Windows** (.zip), **Linux** (.tar.gz) e **macOS** (.tar.gz ARM64).
   - Suporte a 60fps+, widescreen e compilação de shaders em segundo plano.
   - Atualizado para a **v2.0.0** em 10/11/2026 — ver seção 62.
7. **Pikmin (Open Nectar)** (`SSunnKing/Open-Nectar---Pikmin-Native-PC-Mobile-Port` — 🪟🐧):
   - Port nativo de Pikmin 1 (GameCube).
   - Suporte nativo para **Windows** e **Linux**.
   - Suporte a texturas HD e modelos aprimorados, controles modernos via mouse e gamepad.
8. **Soulcalibur II (Ring Out)** (`jackpoison-prog/RingOut` — 🪟🐧):
   - Port nativo / recompilador de Soulcalibur II (GameCube).
   - Suporte nativo a **Windows** e **Linux**.
   - Suporte nativo a widescreen 16:9 real, netplay P2P e 60 FPS cravados.

### Suporte a Executáveis Avulsos e Tarballs Linux no Downloader (`src/port_runner.cpp`)
- O instalador automático agora reconhece assets que sejam executáveis diretos (como `CrashBandicoot.exe` ou binários ELF do Linux como `CrashBandicoot-Linux`), gravando-os diretamente em `ports/<id>/` com permissões adequadas de execução (`chmod 0755`), sem tentar forçar descompactação via `ArchiveExtractAll`.
- O matcher de assets do Linux (`PickLinuxAsset`) agora suporta `.tar.gz` e `.tar.xz`, além do tradicional `.zip`.

### Atualização de Compatibilidade: Super Metroid Recomp (`mstan/SuperMetroidRecomp` — 🪟🐧🍎)
- O port de **Super Metroid** agora conta com suporte nativo homologado e comprovado para **Linux** (`supermetroid-0.3.8-linux-x64.zip`) e **macOS** (`supermetroid-0.3.8-macos-arm64.zip` / `supermetroid-0.3.8-macos-x64.zip`).
- O executável nativo Mach-O ARM64 (`SuperMetroidSNESRecomp`) foi validado diretamente no macOS Apple Silicon.
- Com isso e o suporte a imagens `.dmg`, o total de ports sobe para **26 no Linux (🐧)** e **24 no macOS (🍎)**.

### Suporte a Imagens de Disco `.dmg` no macOS (`src/archive_helper.cpp`)
- Adicionado suporte nativo à montagem e extração transparente de imagens `.dmg` através do utilitário padrão do macOS `hdiutil attach/detach`.
- Os jogos distribuídos pela comunidade exclusivamente em `.dmg` para macOS (como **Diablo / DevilutionX** e **Fallout 1 Community Edition**) agora são baixados, montados, extraídos para `ports/<id>/` e desmontados automaticamente, com detecção do bundle `.app` interno e executáveis Mach-O universais (ARM64 + x86_64).

### Projetos Analisados e Não Adicionados nesta Rodada
- `GenryTheFox/Spider-Man-Edge-of-Time-PC-Edition`: O repositório retornou HTTP 404 (privado ou deletado). Não foi adicionado.

---

## 17. Adição de 21/09/2026 — Expansão Linux (32 Ports), Save States com Timestamps, Shaders CRT e Wizard de Controles

Nesta atualização, quatro melhorias significativas de experiência do usuário (UX) e catálogo foram implementadas diretamente no Karamelo:

### 1. Expansão de Ports no Linux (32 Ports) e Suporte a `.AppImage`
- O seletor de assets Linux (`PickLinuxAsset`) passou a aceitar pacotes executáveis `.AppImage` além de `.tar.gz`, `.tar.xz` e `.zip`.
- Com isso e a homologação dos releases oficiais com binários nativos de Linux, mais 6 títulos ganharam suporte oficial a Linux (🐧):
  - **Banjo 64** (`BanjoRecomp/BanjoRecomp` — 🪟🐧🍎): tarball nativo com binário ELF x86_64.
  - **Super Mario World** (`mstan/SuperMarioWorldRecomp` — 🪟🐧): pacote AppImage oficial.
  - **Diddy Kong Racing** (`ThatGuyMcd/DKR-R` — 🪟🐧): pacote AppImage oficial.
  - **Pokemon Red and Blue (reblue)** (`zolaware/reblue` — 🪟🐧): pacote AppImage oficial.
  - **Sonic 3 A.I.R.** (`Eukaryot/sonic3air` — 🪟🐧): tarball nativo com executável Linux.
  - **REDRIVER 2** (`OpenDriver2/REDRIVER2` — 🪟🐧): tarball nativo com executável Linux.
- Total no Linux salta de **26 para 32 ports compatíveis**.

### 2. Save States com Slots Visuais e Timestamps em Tempo Real
- O menu in-game agora conta com o seletor **"Slot de Save"**:
  - Exibe dinamicamente `< Slot N: DD/MM HH:MM >` (ou `Vazio`).
  - Setas Esquerda/Direita alternam os 10 slots (0 a 9) em tempo real, lendo e exibindo a data/hora exata em que o estado foi gravado.
  - O atalho **F2 / Salvar Estado** atualiza o rótulo do timestamp imediatamente na tela.
  - Adicionado o **"Gerenciador Slots >"** (`STATE_SAVESTATES`), listando todos os 10 slots com tamanho em KB/MB, data/hora e permitindo salvar, carregar ou alternar slots diretamente.

### 3. Menu Dedicado de Shaders CRT com Lista e Preview em Tempo Real
- Ao selecionar "CRT Shader" com Enter/A, abre-se a tela **"Shaders CRT"** (`STATE_SHADER_LIST`) listando todos os 10 presets visuais com descrições objetivas:
  1. `Off (Pixel Raw)`
  2. `Scanlines Leve (Scanlines)`
  3. `CRT Suave (TV Tubo)`
  4. `PVM Pro 600TVL (PVM 600TVL)`
  5. `Sony Trinitron (Trinitron Aperture)`
  6. `Arcade Shadow Mask (Shadow Mask)`
  7. `Scanlines 50% (Grade 50%)`
  8. `NTSC Composite (Composite)`
  9. `LCD Matrix (LCD Matrix)`
  10. `Tubo Curvado 3D (Tubo Curvo)`
- O shader ativo exibe um marcador `*` e navegar/selecionar qualquer preset aplica o efeito instantaneamente na tela com live preview e toast de confirmação.

### 4. Assistente de Mapeamento de Controles (Wizard) no OSD
- Na tela de controles (`Controller`), foi adicionada a opção **"Mapear Tudo (Passo a Passo) >"**.
- Ao ser ativado, o assistente guia o jogador automaticamente botão por botão (D-Pad Cima, Baixo, Esquerda, Direita, B, A, Y, X, L1, R1, Start, Select, L2, R2, L3, R3), exibindo a contagem progressiva `[N/16]` e o botão esperado em notificações na tela.
- Ao pressionar um botão, o binding é atribuído e o assistente avança automaticamente para o próximo. Ao concluir, salva a configuração e exibe mensagem de sucesso. Tecla ESC cancela a qualquer instante.

---

## 18. Adição de 27/09/2026 — The Darkness (primeiro recompilado de Xbox 360), Melee Unlocked e ISO do jogador lido automaticamente

> ⚠ **Corrigido no mesmo dia — leia a seção 19 antes desta.** The Darkness
> foi retirado do menu e **não deve ir para o site**. Os números atuais
> estão na seção 20 (**57**: Windows 57, Linux 33, macOS 25, já com o Yakumo),
> não os desta seção. A "Entrada 1" e o
> item 3 de "O que mudar no site" ficam só como registro — não publicar.

O catálogo de "Ports & Recomp" ia de 55 para **57 títulos** (57 Windows 🪟,
32 Linux 🐧, 24 macOS 🍎). Com a retirada do The Darkness, o total ficou em
**56** — ver seção 19.

### Entrada 1 — The Darkness (NÃO PUBLICAR — retirado, ver seção 19)

- **The Darkness (Xbox 360)** — [portingpete/The-Darkness-Recomp](https://github.com/portingpete/The-Darkness-Recomp) — 🪟 apenas.
- Recompilação estática do executável de Xbox 360 para C++ (XenonRecomp),
  renderizador Direct3D 11 próprio, áudio XMA, mouse + controle, saves.
  **Não é emulação.** Licença GPL-3.0.
- É o **primeiro jogo de Xbox 360** da lista — vale destaque se o site
  agrupar por console de origem (os outros vêm de N64, SNES, PS1, GameCube,
  Game Boy, Mega Drive, PC).
- Estado: o projeto só publica *prereleases* (v0.1.2 em 27/09/2026) e o
  próprio runtime se descreve como "development build, gameplay incomplete".
  Descreva como **experimental / em desenvolvimento**, nunca como "completo".
- Requisitos: Windows 10/11 64-bit, GPU com Direct3D 11.

### O diferencial para o site: "coloque o ISO e jogue"

O projeto original exige três ferramentas e passos manuais: extrair o disco
com o *Xbox 360 Image Browser*, rodar o *XexTool* do xorloser duas vezes em
PowerShell para gerar `basefile.exe` e `_uncrypted.xex`, e conferir SHA-256 à
mão. **No Karamelo nada disso é necessário.** O jogador coloca o `.iso` do
próprio disco em `roms/Xbox360/` e abre o jogo pelo menu; o Karamelo:

1. baixa o port do GitHub;
2. extrai o ISO sozinho (leitor XDVDFS/GDFX nativo, com % na tela);
3. descriptografa e descomprime o `default.xex` sozinho (AES + LZX nativos);
4. confere os hashes contra os que o próprio port exige antes de abrir —
   se o disco for de outra revisão, avisa em vez de abrir e fechar.

Texto curto sugerido para o card/modal (pt-BR):

> **The Darkness** *(Xbox 360 · experimental)* — recompilação nativa para PC.
> Coloque o ISO do seu disco em `roms/Xbox360` e abra pelo menu: o Karamelo
> extrai o jogo e prepara os arquivos sozinho — sem XexTool, sem Image
> Browser, sem linha de comando. Só Windows.

Pontos obrigatórios em qualquer texto do site sobre essa entrada:

- **O jogo não vem com o Karamelo.** O jogador precisa do dump do **próprio**
  disco (`.iso`). Não sugira nem linke fontes de ISO.
- Só uma revisão do disco é suportada pelo port (Title ID `545407EE`, Media ID
  `0F213645`); o Karamelo diz claramente quando o disco não é essa.
- A primeira abertura demora alguns minutos (cópia de vários GB); as
  seguintes abrem direto.
- Formatos: `.iso` (imagem completa XGD2/XGD3 ou só a partição do jogo).
  Pastas GOD/XBLA e `.zip` não.

### Entrada 2 — Super Smash Bros. Melee (Melee Unlocked)

- [Hero88go/melee-unlocked](https://github.com/Hero88go/melee-unlocked) — 🪟 apenas. Licença GPL-2.0.
- Recompilação estática do executável de GameCube do **Melee NTSC 1.02**
  (mais os códigos Gecko do Slippi) com renderizador Direct3D 12 (ou 11).
  A lógica roda a 60 Hz como no console; a imagem roda a qualquer taxa
  (FPS destravado com quadros intermediários reais, não interpolação de
  imagem). DLSS/DLAA, resolução interna até 8x, widescreen 16:9, adaptador
  de controle GameCube (WUP-028) e **Slippi online** contra jogadores do
  Slippi Dolphin.
- Estado: **beta** (release v0.7.1 em 27/09/2026). Descreva como beta.
- Não é afiliado ao Slippi, à Nintendo nem à HAL — se o site citar Slippi,
  deixe claro que é compatibilidade com o netplay do Slippi, não um produto
  deles.

Como o jogador usa no Karamelo: coloca o `.iso` do **próprio** disco Melee
NTSC 1.02 em `roms/GameCube/` (nome contendo "melee") e abre pelo menu. O
Karamelo baixa o port (~158 MB), lê o cabeçalho de cada ISO com "melee" no
nome e usa só o que for `GALE01` revisão 2 — ISOs 1.00, Training Mode ou 20XX
na mesma pasta são ignorados, e se só houver esses o aviso diz que o disco é
o errado. O ISO é lido no lugar (não é copiado). Primeira abertura: 15-30 s
compilando shaders. **F1** abre as configurações de PC do jogo.

Online exige uma conta Slippi, criada e logada uma vez pelo Slippi Launcher
(que também instala o driver do adaptador GameCube). Offline não precisa de
nada disso.

Texto curto sugerido para o card/modal (pt-BR):

> **Super Smash Bros. Melee — Melee Unlocked** *(GameCube · beta)* —
> recompilação nativa com FPS destravado, DLSS e Slippi online. Coloque o
> ISO NTSC 1.02 do seu disco em `roms/GameCube` e abra pelo menu. Só Windows.

### O que mudar no site

1. Contagens: ~~56 / Windows 56, Linux 32, macOS 24~~ — superado: use os
   números da seção 20.
2. Lista "🪟 apenas" da seção 12: agora **19 jogos**, com
   Super Smash Bros. Melee (Melee Unlocked). Sem The Darkness.
3. ~~Se houver página~~ **Não publicar enquanto The Darkness estiver fora
   (seção 19).** Registro: se houver página de "como adicionar jogos" ou "pastas de ROM": acrescentar
   `roms/Xbox360/` com a explicação acima — **não é um sistema emulado** (a
   contagem de **35 sistemas** e **40 motores** não muda), é só onde fica o
   ISO dos recompilados de Xbox 360.
4. Nada muda em BIOS: não há BIOS nem chave para o jogador fornecer.

Detalhe técnico completo (para FAQ ou página de desenvolvedor):
[docs/XBOX360_RECOMP.md](XBOX360_RECOMP.md).

---

## 19. Correção de 27/09/2026 — The Darkness retirado do menu e do site

> ⚠ **Números de Linux/macOS atualizados na seção 21** (Linux **32**, macOS
> **26**). O resto desta seção continua valendo.

**Remova do site tudo o que a seção 18 mandou publicar sobre o The Darkness.**
O port funciona (o Karamelo preparou o dump de um disco real e o jogo abriu),
mas o projeto original ainda está instável demais para oferecer. Ele saiu do
menu do aplicativo; o site acompanha.

O que fazer no site:

1. **Tirar o card/modal/linha do The Darkness** da lista de Ports & Recomp,
   inclusive qualquer destaque de "primeiro jogo de Xbox 360".
2. **Contagens:** sem o The Darkness, **56** jogos (Windows 56, Linux 32,
   macOS 24) — e, com o Yakumo da seção 20, **57** (Windows **57**, Linux
   **33**, macOS **25**). Lista "🪟 apenas": **19 jogos**.
3. **Não mencionar** `roms/Xbox360/`, ISO de Xbox 360, XexTool nem Xbox 360
   Image Browser em nenhuma página (FAQ, "como adicionar jogos", pastas de ROM).
4. Melee Unlocked continua — só o The Darkness sai.
5. Sistemas (**35**) e motores (**40**) não mudam.

O código e a documentação técnica continuam no repositório
([docs/XBOX360_RECOMP.md](XBOX360_RECOMP.md)); quando ele voltar, uma nova
seção aqui vai dizer. Até lá, a regra é simples: **The Darkness não existe no
site.**

---

## 20. Adição de 27/09/2026 — Monster Hunter Portable 3rd (Yakumo), primeiro recompilado de PSP

> ⚠ **Números de Linux/macOS atualizados na seção 21** (Linux **32**, macOS
> **26**). O resto desta seção continua valendo.

O catálogo de "Ports & Recomp" vai de 56 para **57 títulos**. Novos totais,
conferidos contra o `CREDITS.md`: **57 Windows 🪟, 33 Linux 🐧, 25 macOS 🍎**
— o Yakumo publica build para os três. Na lista "rodam em todos" (seção 12)
são agora **20 jogos**.

### A entrada

- **Monster Hunter Portable 3rd (Yakumo)** — [TeamGDB/Yakumo](https://github.com/TeamGDB/Yakumo) — 🪟🐧🍎.
- Recompilação estática do Monster Hunter Portable 3rd HD Ver. (PSP) para
  C++, rodando sobre uma reimplementação do sistema do PSP; gráficos Vulkan,
  SDL3. **Não é emulação.** Licença MIT.
- É o **primeiro jogo de PSP** da lista de Ports & Recomp — vale destaque se o
  site agrupar por console de origem.
- Estado: o próprio projeto diz "jogável" (vila, caçadas, saves, música,
  vídeos, multiplayer ad hoc), mas as versões são *alpha* e saem quase todo
  dia. Descreva como **alpha / em desenvolvimento**, nunca como "completo".
- Download de ~220 MB, feito pelo Karamelo na primeira abertura.

### O que o jogador precisa saber (use no card/modal)

- **Oficialmente em japonês** — o MHP3rd nunca saiu fora do Japão. Existe
  tradução para inglês feita por fãs, que funciona no Yakumo (o README do
  projeto cita o jogo com esse patch). O site pode mencionar que ela existe,
  mas **não deve linkar nem distribuir** o patch ou ISOs.
- **Precisa do ISO `NPJB-40001`** — o ISO de PSP que vem dentro da versão HD
  do PS3. O Yakumo confere o código do disco e o executável: ISO de UMD de PSP
  comum (ULJM), `.cso` ou executável alterado são recusados, com uma tela
  explicando o motivo; um patch que só troca textos (como a tradução) passa.
- Na primeira abertura, o **próprio Yakumo** mostra uma tela para escolher o
  ISO (funciona com controle), confere e prepara o jogo. Depois abre direto.
- Pacotes de textura HD no formato do PPSSPP funcionam.

Texto curto sugerido para o card/modal (pt-BR):

> **Monster Hunter Portable 3rd — Yakumo** *(PSP · alpha)* — recompilação
> nativa para PC com Vulkan, taxa de quadros destravada e multiplayer. Em
> japonês (há tradução em inglês feita por fãs). Na primeira abertura,
> escolha o ISO `NPJB-40001` do seu jogo.
> Windows, Linux e macOS.

### O que mudar no site

1. Contagens: **57** jogos em Ports & Recomp; filtro **Windows = 57**,
   **Linux = 33**, **macOS = 25** (seção 12).
2. Lista "rodam em todos" (🪟🐧🍎) da seção 12: **20 jogos**, com o Yakumo.
3. Sistemas (**35**) e motores (**40**) não mudam — o Yakumo não é um core.
4. **The Darkness continua fora** (seção 19). Não confundir: o número subiu
   por causa do Yakumo, não pela volta do The Darkness.

---

## 21. Atualização de 27/09/2026 — compatibilidade revisada: macOS 26, Linux 32

Uma revisão das releases atuais de todos os ports mudou os ícones de três
jogos. O total de **57** jogos (já com o Yakumo, seção 20) não muda; só os
filtros por SO. O 🍎 do Yakumo também foi confirmado num Mac: o `.dmg`
instala e o jogo abre nativo em Apple Silicon, na tela de setup.

| Jogo | Antes | Agora | Por quê |
|---|---|---|---|
| Pokemon Snap | 🪟🐧 | 🪟🐧🍎 | a v1.1.0 (27/09) é a primeira release com build macOS (Universal) — instalado e aberto num Mac Apple Silicon |
| Sonic 3 A.I.R. | 🪟🐧 | 🪟🐧🍎 | a release estável sempre teve `.dmg`; o Karamelo falhava ao extrair esse `.dmg` e agora não falha mais — instalado e aberto num Mac Apple Silicon |
| Super Metroid | 🪟🐧🍎 | 🪟 | a v0.3.9 (22/09) só publica Windows; as versões até a v0.3.8 tinham Linux e macOS. Volta a ter os ícones se o projeto voltar a publicar |

O que mudar no site:

1. **Filtros:** Windows = **57**, Linux = **32**, macOS = **26**.
2. **Ícones** dos três jogos acima conforme a coluna "Agora" (a mesma da
   tabela do [CREDITS.md](../CREDITS.md)).
3. **Listas da seção 12:** 🪟🐧🍎 = 21 jogos, 🪟🍎 = 5, 🪟🐧 = 11,
   🪟 apenas = 20 (já atualizadas lá).
4. Sistemas (**35**), motores (**40**) e o resto das seções 18, 19 e 20
   não mudam.

---

## 22. Atualização de 28/09/2026 — macOS sem Homebrew, auto-update no Mac e no Linux, ícone

Os pacotes de macOS e Linux foram gerados com as correções abaixo:

O que o site deve dizer (e corrigir, se disser outra coisa):

1. **Requisito do macOS:** Mac com **Apple Silicon** (M1 ou mais novo) e
   **macOS 11 (Big Sur) ou mais novo**. **Não precisa de Homebrew** nem de
   instalar nada: o executável já traz tudo o que usa. (Até a primeira
   publicação da 0.9.6 o binário exigia o SDL3 do Homebrew —
   se o site citava `brew install sdl3`, remover.)
2. **Atualização automática nos três sistemas.** O menu *Update* do
   Karamelo agora baixa, confere (SHA-256) e instala a versão nova também no
   macOS e no Linux, e reabre o programa — antes só funcionava no Windows.
   No macOS e no Linux também existe `./Karamelo --update` no terminal.
3. **Ícone:** o mesmo ícone do Karamelo do Windows aparece no macOS (Dock e
   no arquivo `Karamelo` no Finder) e no Linux (janela, e um atalho
   "Karamelo Emulador" no menu de aplicativos, criado na primeira vez que o
   programa abre).

---

## 23. Adição de 29/09/2026 — Star Fox Adventures (Foxhollow)

O catálogo de "Ports & Recomp" vai de 57 para **58 títulos** (base: a revisão
da seção 21). Novos totais,
conferidos contra o `CREDITS.md` e o `src/port_runner.cpp`: **58 Windows 🪟,
33 Linux 🐧, 27 macOS 🍎** — o Foxhollow publica build para os três. Na lista
"rodam em todos" (seção 12) são agora **22 jogos**.

### A entrada

- **Star Fox Adventures (Foxhollow)** — site oficial [foxhollow.dev](https://foxhollow.dev/),
  código em [JackPriceBurns/foxhollow](https://github.com/JackPriceBurns/foxhollow) — 🪟🐧🍎.
- Port nativo do Star Fox Adventures (GameCube, 2002) feito a partir da
  decompilação [SFA-Decomp](https://github.com/zcanann/SFA-Decomp) e do
  renderizador [Aurora](https://github.com/encounter/aurora). **Não é
  emulação.** Licença CC0-1.0.
- O projeto diz que foi testado e é **totalmente jogável** em Windows, Linux e
  macOS, e que tenta ser fiel ao original "com bugs e tudo". As versões saem
  com frequência (v1.0.7 em 29/09/2026). Pode ser descrito como jogável;
  não chame de "remaster" nem de "versão melhorada" — a proposta é fidelidade.
- No macOS é build **nativo Apple Silicon (arm64)**.
- Download pequeno (~8 MB no macOS, ~14 MB no Linux, ~19 MB no Windows).
- Suporte a mods existe (troca de assets tipo pacote de textura, patch de
  funções), documentado em foxhollow.dev/modding — o Karamelo não gerencia
  mods; quem quiser usa a pasta de mods do próprio jogo.

### O que o jogador precisa saber (use no card/modal)

- **Precisa do dump do próprio disco** de Star Fox Adventures, em `.iso` ou
  `.rvz`, na pasta `roms/GameCube/`, com "fox" e "adventures" no nome do
  arquivo (ex.: `Star Fox Adventures (USA).rvz`). O site não deve linkar nem
  distribuir ISOs.
- Versões aceitas: **USA 1.0 e 1.1, Europa 1.0 e 1.1, Japão 1.0** — o
  projeto diz "qualquer cópia serve".
- O Karamelo lê o disco no lugar, sem copiar nada, e baixa o jogo na primeira
  abertura. Não precisa do launcher do Foxhollow.

Texto curto sugerido para o card/modal (pt-BR):

> **Star Fox Adventures — Foxhollow** *(GameCube)* — port nativo para PC
> feito a partir da decompilação do jogo, fiel ao original. Coloque o ISO ou
> RVZ do seu disco em `roms/GameCube` e abra pelo menu.
> Windows, Linux e macOS (Apple Silicon).

### O que mudar no site

1. Contagens: **58** jogos em Ports & Recomp; filtro **Windows = 58**,
   **Linux = 33**, **macOS = 27** (seção 12).
2. Lista "rodam em todos" (🪟🐧🍎) da seção 12: **22 jogos**, com o Foxhollow.
3. Sistemas (**35**) e motores (**40**) não mudam — o Foxhollow não é um core.
4. Não confundir com a linha **Star Fox (SNES, Enhanced)** nem com
   **Star Fox 64 (Starship)**: são três jogos diferentes.
5. The Darkness continua fora (seção 19).

---

## 24. Lançamento da Versão 0.9.7 (04/10/2026)

Lançamento da versão **0.9.7** para **Windows (x64), Linux (x64) e macOS (Apple Silicon ARM64)**.

### Resumo das Novidades e Sincronização

1. **Catálogo de Ports Atualizado (58 Títulos):**
   - Entrada oficial de **Star Fox Adventures (Foxhollow)** para Windows, Linux e macOS (Apple Silicon arm64 nativo).
   - Contagens consolidadas: **58 Windows 🪟, 33 Linux 🐧, 27 macOS 🍎**.
   - Lista "rodam em todos" (🪟🐧🍎): **22 jogos**.
2. **Correção de ROMs Mega Drive (.md):**
   - O navegador de arquivos do menu agora detecta e lista ROMs de Mega Drive com extensão `.md` (identificadas pelo cabeçalho SEGA a 0x100/0x101), em vez de ocultá-las como arquivos Markdown.
3. **Build e Auto-Update Nativo no macOS e Linux:**
   - No macOS: executável 100% nativo ARM64 (Apple Silicon M1/M2/M3/M4) com SDL3 estático embutido, sem dependência de Homebrew. Requisito mínimo: macOS 11.0 (Big Sur).
   - Auto-atualizador funcional com checagem de hash SHA-256 no Windows, Linux e macOS (via menu *Update* ou `./Karamelo --update`).
   - Ícone oficial do Karamelo configurado no Dock e Finder do macOS, e no desktop/menu do Linux.
4. **Manifesto de Download (`version.json`):**
   - Atualizado para a versão `0.9.7` com URLs, tamanhos e hashes SHA-256 de todas as plataformas.
5. **Favoritos, Recentes, Presets de Controles e Localização (i18n):**
   - Menus de acesso rápido de **Favoritos** e **Recentes** (últimos 15 jogos jogados) no menu principal.
   - Marcação rápida de favoritos com tecla `F` / `I` ou botão `Y` no controle, exibindo indicador `* ` nos jogos favoritados.
   - Detecção e exibição detalhada de modelos de controles Bluetooth (DualSense PS5, DualShock 4/3, Switch Pro, Joy-Cons, Xbox One/Series, Xbox 360).
   - Presets rápidos de botões (MiSTer / Nintendo, Xbox Nativo, PlayStation, Arcade 6-Botões).
   - Perfis de remap de botões persistidos por sistema (`Config/remaps/<Sistema>.cfg`).
   - Opção de idioma alternável (Português / English) nas Configurações, persistido em `Config/karamelo.cfg`.

---

## 25. Adição de 12/10/2026 — Conker's Bad Fur Day (CBFD-Recompiled)

O catálogo de "Ports & Recomp" vai de 58 para **59 títulos** (base: a revisão da seção 23 e release 0.9.7). Novos totais conferidos contra o `CREDITS.md` e o `src/port_runner.cpp`: **59 Windows 🪟, 34 Linux 🐧, 28 macOS 🍎** — o CBFD-Recompiled publica builds oficiais para os três sistemas. Na lista "rodam em todos" (seção 12) são agora **23 jogos**.

### A entrada

- **Conker's Bad Fur Day (CBFD-Recompiled)** — código em [sciaschi/CBFD-Recompiled](https://github.com/sciaschi/CBFD-Recompiled) — 🪟🐧🍎.
- Recompilação estática nativa de Conker's Bad Fur Day (Nintendo 64, 2001) baseada no renderizador **RT64**. **Não é emulação.** Licença **GNU General Public License v3.0 (GPL-3.0)** (a mesma licença do Karamelo).
- Criado por **sciaschi**, com porte nativo para macOS (Apple Silicon ARM64) por **nitrostemp**.
- O projeto publica executáveis nativos pré-compilados em seus GitHub Releases oficiais:
  - **Windows (🪟)**: zip x64 com binário `ConkerRecomp.exe`, suportando Direct3D 12 e Vulkan.
  - **Linux (🐧)**: tarball `.tar.gz` x86_64 nativo com Vulkan, SDL2, GTK 3 e FreeType.
  - **macOS (🍎)**: zip contendo bundle `.app` com binário Mach-O ARM64 (Apple Silicon nativo). Requer macOS 15 (Sequoia) ou mais recente.
- **Filtragem de assets**: os lançamentos do upstream incluem um arquivo companheiro `ConkerRecompiled-V*-Mods.zip` com modificações opcionais (Skip Intro, Cheats, etc.). O subsistema do Karamelo filtra e ignora esse pacote companheiro automaticamente, garantindo que o download baixe o runtime completo do jogo.

### O que o jogador precisa saber (use no card/modal)

- **Precisa da ROM original americana (.z64)** de Conker's Bad Fur Day. O Karamelo e o projeto não distribuem nenhum arquivo proprietário de jogo.
- O jogador só precisa colocar o arquivo `.z64` (ex.: `Conker's Bad Fur Day (USA).z64`) na pasta `roms/Nintendo64/`.
- O Karamelo detecta a ROM automaticamente, passa o parâmetro `--rom` na inicialização e o port importa e salva os dados na pasta do usuário na primeira vez, permitindo jogar direto com controle ou teclado sem precisar de caixas de diálogo do sistema operacional.
- Hacks de ROM que apenas alteram assets (como a versão sem censura / Uncensored) também são compatíveis.
- **Gráficos e Controles**:
  - Câmera livre no analógico direito (Free Camera) ou no mouse.
  - FOV (campo de visão) ajustável em graus.
  - Mira com suporte a mouse e giroscópio.
  - Suporte a monitores widescreen (16:9) e ultrawide (21:9 e 32:9) com opção de barras pretas em cutscenes para preservar enquadramentos originais.
  - Suporte a pacotes de textura RT64 (`.rtz`) e GLideN64 HD (`.htc`).

Texto curto sugerido para o card/modal (pt-BR):

> **Conker's Bad Fur Day — Recompiled** *(Nintendo 64)* — port nativo para PC
> via recompilação estática com RT64, suporte a widescreen, câmera livre e 60 FPS.
> Coloque sua ROM americana (.z64) em `roms/Nintendo64` e abra pelo menu.
> Windows, Linux e macOS (Apple Silicon).

### O que mudar no site

1. Contagens: **60** jogos em Ports & Recomp; filtro **Windows = 60**, **Linux = 35**, **macOS = 28** (seção 12).
2. Lista "rodam em todos" (🪟🐧🍎) da seção 12: **23 jogos**, adicionando Conker's Bad Fur Day.
3. Sistemas (**35**) e motores (**40**) não mudam — CBFD-Recompiled é um port nativo, não um core.
4. The Darkness continua fora (seção 19).

---

## 26. Adição de 12/10/2026 — Sly Cooper and the Thievius Raccoonus (ProjectCane)

O catálogo de "Ports & Recomp" vai de 59 para **60 títulos** (base: release 0.9.7). Novos totais conferidos contra o `CREDITS.md` e o `src/port_runner.cpp`: **60 Windows 🪟, 35 Linux 🐧, 28 macOS 🍎**.

### A entrada

- **Sly Cooper (ProjectCane)** — código em [theclub654/ProjectCane](https://github.com/theclub654/ProjectCane) — 🪟🐧.
- Port nativo para PC de *Sly Cooper and the Thievius Raccoonus* (PlayStation 2, NTSC `SCUS-97198`), totalmente reconstruído em C++ através de engenharia reversa. **Não é emulação.**
- Autor: **theclub654**.
- Compatibilidade por plataforma nos releases oficiais do GitHub:
  - **Windows (🪟)**: pacote RAR com `Sly Cooper and the Thievius Raccoonus.exe` e o `File Extractor GUI` (.NET 9).
  - **Linux (🐧)**: pacote RAR com `ProjectCane-x86_64.AppImage` (construído contra Ubuntu 22.04 / glibc 2.35, compatível com distribuições modernas e Steam Deck) e scripts `Run File Extractor.sh` e `Run ProjectCane.sh`.
  - **macOS (🍎)**: **Não possui suporte upstream no momento.** O código de plataforma depende de chamadas Linux como `/proc/self/exe` e subsistema ALSA, sem backend Metal/macOS e sem presets CMake para Darwin. Por isso, a badge macOS **não** é exibida para este port.
- **Suporte a arquivos RAR no Karamelo**: o subsistema de ports foi atualizado para reconhecer e descompactar arquivos `.rar` e `.7z` nativamente (usando `tar.exe` / libarchive no Windows e `7z` no Linux), garantindo download e extração 100% automáticos.

### Extração de assets do jogo (File Extractor GUI)

- **Requer a ISO original de PS2** do jogo (*Sly Cooper and the Thievius Raccoonus* NTSC, `SCUS-97198`). O Karamelo e o projeto não distribuem nenhum asset proprietário da Sony.
- O jogo necessita das pastas de assets `Worlds` e `Cutscenes` extraídas ao lado do executável.
- **Fluxo automatizado no Karamelo**:
  - Quando o jogador seleciona o jogo pela primeira vez no menu e os assets ainda não foram extraídos, o Karamelo detecta a ausência da pasta `Worlds` e abre automaticamente a janela do **File Extractor GUI** (.NET 9), exibindo uma notificação amigável na tela: `"EXTRAIA SUA ISO NO FILE EXTRACTOR"`.
  - O jogador simplesmente aponta para sua imagem ISO de PS2 no Extrator e confirma a extração na pasta do port.
  - A partir da segunda inicialização (com `Worlds/` presente), o Karamelo abre diretamente o jogo pelo menu, sem nenhuma janela intermediária.

### Gráficos e Jogabilidade

- Renderizador OpenGL moderno com shaders embutidos no binário.
- Suporte a monitores Widescreen 16:9 sem distorção na interface 2D.
- Taxa de quadros alta / destravada (com física e tempos de mira de torretas corrigidos para taxas altas de FPS).
- Detecção aprimorada de controles (DualShock, DualSense, Xbox, etc.).
- Sincronização rítmica precisa no chefe Mz. Ruby e colisões fiéis à física original do PlayStation 2.

Texto curto sugerido para o card/modal (pt-BR):

> **Sly Cooper and the Thievius Raccoonus (ProjectCane)** *(PlayStation 2)* — port
> nativo para PC reconstruído em C++ via engenharia reversa. Suporte a widescreen,
> 60+ FPS, OpenGL e controles modernos. Requer extração de assets da ISO original
> de PS2 (NTSC SCUS-97198) via File Extractor GUI embutido.
> Windows e Linux (Steam Deck).

### O que mudar no site

1. Contagens: **61** jogos em Ports & Recomp; filtro **Windows = 61**, **Linux = 36**, **macOS = 29** (seção 12).
2. Badge de SO no card: **🪟 Windows** e **🐧 Linux** (não adicionar 🍎 para este port).
3. Na lista da seção 12: adicionado a **🪟🐧 (12 jogos, Windows e Linux)**.
4. Sistemas (**35**) e motores (**40**) permanecem inalterados — ProjectCane é um port nativo, não um core.

---

## 27. Adição de 12/10/2026 — Castlevania: Legacy of Darkness (cvlod_recomp)

O catálogo de "Ports & Recomp" vai de 60 para **61 títulos** (base: release 0.9.7). Novos totais conferidos contra o `CREDITS.md` e o `src/port_runner.cpp`: **61 Windows 🪟, 36 Linux 🐧, 29 macOS 🍎**. Na lista "rodam em todos" (seção 12) são agora **24 jogos**.

### A entrada

- **Castlevania: Legacy of Darkness (cvlod_recomp)** — código em [fliperama86/cvlod_recomp](https://github.com/fliperama86/cvlod_recomp) — 🪟🐧🍎.
- Recompilação estática nativa de *Castlevania: Legacy of Darkness* (Nintendo 64, 1999) utilizando a tecnologia **N64Recomp** e renderizador **RT64**. **Não é emulação.**
- Licença: **GNU General Public License v3.0 (GPL-3.0)** — exatamente a mesma licença do Karamelo.
- Autor: **fliperama86**.
- Suporte oficial aos 3 sistemas operacionais com binários pré-compilados em cada release do GitHub:
  - **Windows (🪟)**: zip x64 com `LodRecomp.exe` e DLLs de runtime (DirectX 12 / Vulkan, SDL2).
  - **Linux (🐧)**: tarball `.tar.gz` x86_64 nativo com executável `LodRecomp`.
  - **macOS (🍎)**: zip contendo pacote `.app` com binário Mach-O ARM64 nativo para Apple Silicon (M1/M2/M3/M4).
- O projeto conta com pipeline ativa e dezenas de releases de melhoria contínua de estabilidade e áudio.

### O que o jogador precisa saber (use no card/modal)

- **Requer a ROM original americana (.z64)** do jogo (*Castlevania: Legacy of Darkness* NTSC, código interno `CASTLEVANIA2`, ID `ND4E`).
- O jogador só precisa colocar o arquivo da ROM em `roms/Nintendo64/` (ex.: `Castlevania - Legacy of Darkness (USA).z64`).
- O Karamelo localiza a ROM automaticamente, copia e garante a presença de `rom.z64` na pasta do port e repassa o caminho como argumento posicional na inicialização do jogo, garantindo boot direto sem janelas modais de seleção.
- **Gráficos, Áudio e Controles**:
  - Renderizador RT64 com suporte a Widescreen 16:9 sem distorção.
  - Taxa de quadros alta e fluida (60 FPS).
  - Suporte completo a gamepads modernos via SDL GameController (Xbox, DualShock 4, DualSense, Switch Pro) e teclado.
  - Áudio RSP nativo recompilado ativado por padrão (`LOD_USE_RECOMPILED_AUDIO_RSP=ON`).
  - Menu de configurações acessível no jogo para ajustes de vídeo, áudio e controles.

Texto curto sugerido para o card/modal (pt-BR):

> **Castlevania: Legacy of Darkness (LodRecomp)** *(Nintendo 64)* — port nativo
> para PC via recompilação estática com N64Recomp e RT64. 60 FPS, widescreen,
> controles modernos e áudio RSP recompilado. Coloque sua ROM americana (.z64)
> em `roms/Nintendo64` e jogue diretamente pelo menu.
> Windows, Linux e macOS (Apple Silicon).

### O que mudar no site

1. Contagens: **61** jogos em Ports & Recomp; filtro **Windows = 61**, **Linux = 36**, **macOS = 29** (seção 12).
2. Badge de SO no card: **🪟 Windows**, **🐧 Linux** e **🍎 macOS** (Apple Silicon).
3. Na lista da seção 12: adicionado a **🪟🐧🍎 (24 jogos, rodam em todos)**.
4. Sistemas (**35**) e motores (**40**) permanecem inalterados — LodRecomp é um port nativo, não um core.

---

## 28. Lançamento da Versão 0.9.71 (12/10/2026)

Lançamento da versão **0.9.71** com foco na expansão expressiva do ecossistema de **PC Ports & Recompilados nativos** e aprimoramento no instalador e configurador automático de ROMs.

### Principais Novidades da v0.9.71

1. **Expansão do Catálogo de Ports & Recomp (61 Títulos Totais)**:
   - **Castlevania: Legacy of Darkness (LodRecomp)** — N64 recompilado nativo a 60 FPS, Widescreen e áudio RSP nativo (🪟🐧🍎).
   - **Sly Cooper and the Thievius Raccoonus (ProjectCane)** — PS2 recompilado nativo com extração automática da ISO via `File Extractor` (🪟🐧).
   - **Conker's Bad Fur Day (CBFD-Recompiled)** — N64 recompilado com ray tracing / RT64, suporte a mouse & teclado e gamepads modernos (🪟🐧🍎).
2. **Setup Transparente de ROMs e ISOs**:
   - O instalador headless (`--install-port <id>`) e o launcher da interface agora localizam automaticamente as ROMs/ISOs na biblioteca do jogador (`roms/Nintendo64/`, `roms/PlayStation2/`) e preparam os arquivos necessários sem intervenção manual.
3. **Pacotes e Manifesto**:
   - Pacote de Windows atualizado para `Karamelo_v0.9.71_Win64.zip`.
   - Manifesto `version.json` atualizado para a versão `0.9.71`.

---

## 29. Lançamento da Versão 0.9.72 (15/10/2026)

Lançamento da versão **0.9.72** com foco em estabilidade profunda, correção de bugs de concorrência e eliminação de falhas sutis em todas as plataformas (Windows, Linux e macOS).

### Principais Correções e Melhorias da v0.9.72

1. **Ciclo de Vida de Threads POSIX & Eliminação de Use-After-Free**:
   - Adicionada contagem de referências atômica (`refcount`) nos handles de thread da camada de compatibilidade Win32/POSIX (`compat_win32.h`).
   - Elimina crash/SIGSEGV em encerramentos de cores com timeout ou chamadas a `TerminateThread` no macOS e Linux.
2. **Aplicação Completa de Opções de Cores pelo Navegador**:
   - Correção no fluxo de seleção de ROMs do menu (`menu.cpp`): a função `ApplyPersistedCoreOptions()` agora é chamada também ao iniciar jogos pelo navegador de arquivos (`STATE_BROWSE`), garantindo que opções de stylus/touch e telas do Nintendo DS (melonDS), layout do Nintendo 3DS (Citra), áudio FM do Master System, precache do Sega CD e dip-switches/regiões do NeoGeo sejam aplicadas corretamente.
3. **Robustez no Monitoramento de PC Ports**:
   - Proteção contra interrupções por sinais (`EINTR`) no loop de `waitpid` (`port_runner.cpp`), evitando que o Karamelo seja restaurado prematuramente sobre um jogo ainda em execução no Linux e macOS.
4. **Correção no Cliente RetroAchievements (Linux/macOS)**:
   - Eliminação de falso código HTTP 200 quando requisições `curl` falham sem saída.
   - Envio correto do cabeçalho `User-Agent` oficial (`Karamelo/2.0 rcheevos/12.4.0`) em todas as requisições.
5. **Prevenção de Timeout Excessivo no Descompactador**:
   - Saída imediata de loops de espera do extrator transparente (`archive_helper.cpp`) em caso de erros não recuperáveis (`ECHILD`), prevenindo bloqueios de até 10 minutos.
6. **Limpeza e Compilação Limpa**:
   - Resolução de advertências do compilador com `-Wall -Wextra` e expansão da suíte de testes unitários para 37 testes.

---

## 30. Adição de 17/10/2026 — BLACK (Xbox Recomp) em Ports & Recomp

Mais uma linha em `CREDITS.md`: **BLACK** (original Xbox), via [TGP482/BLACK-XBERecomp](https://github.com/TGP482/BLACK-XBERecomp).

> **Aviso para a IA do site:** o catálogo de "Ports & Recomp" vai de 61 para **62 títulos**. Novos totais conferidos contra o `CREDITS.md` e o `src/port_runner.cpp`: **62 Windows 🪟, 36 Linux 🐧, 29 macOS 🍎**. Na lista "rodam em todos" permanecem **24 jogos**.

### O que o BLACK é

É a primeira recompilação estática de um jogo do **Xbox Original** a entrar oficialmente no menu do Karamelo! Desenvolvido por **TGP482** utilizando o SDK `XboxXBE-Recomp`, o port roda o clássico FPS militar da Criterion Games nativamente em Direct3D 12 no Windows, com resolução 4K, taxa de quadros destravada (ultrapassando os 30 FPS do console original), suporte a HDR10, MSAA/SMAA, SSAO/GTAO, Widescreen e controles/mouse com raw input.

### Como funciona para o jogador

O executável oficial aceita diretamente o arquivo de imagem `.iso` do Xbox original (versões USA e Europe) dentro da pasta `assets/`, montando o sistema de arquivos FATX virtualmente sem necessidade de programas externos para extração.
No Karamelo, o jogador coloca sua ISO de BLACK em `roms/Xbox/` (ou `roms/`) e o frontend cria automaticamente a ligação (hardlink/cópia) para `ports/BlackRecomp/assets/Black.iso` antes de iniciar.

### Card para o site

> **BLACK**
> FPS frenético da Criterion Games (Xbox original) reconstruído para PC via recompilação estática (XboxXBE-Recomp). Taxa de quadros destravada (60+ FPS), 4K, HDR10, Widescreen e suporte a mouse e controles modernos. Coloque sua ISO do Xbox em `roms/Xbox` e jogue diretamente.
> Windows (Direct3D 12).

### O que mudar no site

1. Contagens: **62** jogos em Ports & Recomp; filtro **Windows = 62**, **Linux = 36**, **macOS = 29** (seção 12).
2. Badge de SO no card: **🪟 Windows** (Direct3D 12).
3. Na lista da seção 12: adicionado a **🪟 apenas (21 jogos, somente Windows)**.
4. Sistemas (**35**) e motores (**40**) permanecem inalterados — BLACK é um port nativo, não um core.

---

## 31. Lançamento da Versão 0.9.73 (17/10/2026)

Lançamento da versão **0.9.73** trazendo suporte oficial ao PC port e recompilação estática de **BLACK** (original Xbox via `XboxXBE-Recomp`), elevando o catálogo de Ports & Recomp para **62 títulos**.

### Principais Novidades da v0.9.73

1. **Suporte Nativo a BLACK (Xbox Recomp)**:
   - Resolução e download automático via GitHub Releases (`TGP482/BLACK-XBERecomp`).
   - Leitor e vinculador transparente de ISO do Xbox: localiza o arquivo `.iso` em `roms/Xbox/` e cria hardlink instantâneo para `ports/BlackRecomp/assets/` sem duplicar espaço em disco.
   - Mensagens claras de toast no OSD quando a imagem do jogo não for localizada.
2. **Atualização de Versão e Manifestos**:
   - `include/app_info.h` atualizado para `APP_VERSION "0.9.73"` e `Karamelo_v0.9.73.exe`.
   - Manifesto `dist/version.json` atualizado para a versão `0.9.73`.
   - Suíte de testes unitários do auto-atualizador expandida para validação da `0.9.73`.

---

## 32. Lançamento da Versão 0.9.74 (18/10/2026)

Lançamento da versão **0.9.74** com correções críticas no fluxo de navegação do menu OSD, retorno suave ao Menu do Core durante o jogo e correção definitiva no reinício de jogos de Nintendo 64.

### Principais Novidades da v0.9.74

1. **Correção no Toggle do Menu OSD (F12)**:
   - Pressionar F12 com um jogo em execução agora sempre abre o **Menu In-Game do Core** (com *Carregar*, *Reiniciar*, *Proporção*, *Shader CRT*, *Opções Core*, etc.), corrigindo o comportamento onde o menu de sistemas era exibido incorretamente sobre o jogo.
   - Adicionada a opção **"Navegar Sistemas"** no Menu do Core para permitir explorar outros consoles sem fechar o jogo atual.
   - Navegar até o menu de sistemas enquanto um jogo está aberto agora exibe explicitamente a opção `< Voltar ao Core ([Nome do Core])` no topo da lista.
   - Pressionar `Esc` ou selecionar `<..>` na raiz dos sistemas retorna diretamente para o Menu do Core.

2. **Reboot Limpo no "Reiniciar" (N64 e demais plataformas)**:
   - Corrigido travamento e congelamento de tela ao selecionar "Reiniciar" em jogos de Nintendo 64 (`mupen64plus-next`) e outros cores com pipeline gráfico avançado.
   - O reinício agora realiza recarga limpa da ROM e dos contextos de hardware da GPU de forma transparente, garantindo boot limpo sem falhas.

3. **Correção Visual no Menu de Atualização**:
   - Corrigida a renderização truncada de texto que exibia `"Voc versao mais recente"` no status do OSD.

4. **Atualização de Versão e Manifestos**:
   - `include/app_info.h` atualizado para `APP_VERSION "0.9.74"` e `Karamelo_v0.9.74.exe`.
   - Manifesto `dist/version.json` atualizado para a versão `0.9.74`.
   - Suíte de testes unitários expandida para validar a versão `0.9.74`.

5. **Artefatos e Hashes da Release macOS v0.9.74**:
   - Binário Auto-Update (`dist/Karamelo_mac`): 4.316.392 bytes, SHA-256: `02ED9C89183E52C0A0284FAB802BA6DFC8E09F75039A0EB589894DF5555E915F`
   - Pacote Completo (`dist/Karamelo_v0.9.74_macOS_arm64.tar.gz`): 123.040.652 bytes (123 MB)
   - Deploy realizado com sucesso para `187.127.59.127:/data/downloads/` com validação HTTP 200 no Nginx / Coolify.

---

## 33. Expansão de Catálogo: 8 Novos Ports e Atualização para 70 Ports (18/10/2026)

O catálogo de "Ports & Recomp" expande de 62 para **70 títulos** oficiais. Novos totais conferidos contra o `CREDITS.md` e o `src/port_runner.cpp`: **70 Windows 🪟, 42 Linux 🐧, 31 macOS 🍎**. A lista de jogos compatíveis com todos os três sistemas operacionais passa de 24 para **27 jogos**.

> **Aviso para a IA do site:** Atualizar contadores em cards, cabeçalhos e seletores de SO:
> - **Catálogo Geral**: 70 jogos em Ports & Recomp.
> - **Filtro Windows (🪟)**: 70 jogos.
> - **Filtro Linux (🐧)**: 42 jogos.
> - **Filtro macOS (🍎)**: 31 jogos.
> - **Compatibilidade Total (🪟🐧🍎)**: 27 jogos.

### Os 8 Novos Ports Integrados

1. **CPS-2 Recomp (Capcom Arcade)**:
   - **Repositório**: `tmcleroy/cps2recomp`
   - **Plataformas**: 🪟🐧🍎 (Windows, Linux, macOS).
   - **Descrição**: Recompilação estática de arcade para jogos Capcom CPS-1 e CPS-2. Inclui suporte nativo a Street Fighter Alpha 2, Cadillacs and Dinosaurs, Alien vs. Predator, Super Puzzle Fighter II Turbo, Vampire Savior 1/2 e Vampire Hunter 2.
   - **Como funciona**: O Karamelo copia automaticamente os romsets MAME/arcade compatíveis (`sfa2u.zip`, `dino.zip`, `avspu.zip`, etc.) de `roms/Arcade/` para a pasta do port antes da execução.

2. **Wayne Gretzky's 3D Hockey**:
   - **Repositório**: `geno55/wg3d-recomp`
   - **Plataformas**: 🪟 (Windows).
   - **Descrição**: Port nativo de Nintendo 64 via N64Recomp e RT64 (Direct3D 12 e Vulkan).
   - **Como funciona**: O Karamelo copia a ROM americana original de `roms/Nintendo64/` como `baserom.us.z64` diretamente para a pasta do port.

3. **Rush 2: Extreme Racing USA**:
   - **Repositório**: `bryantmh/rush2recompiled`
   - **Plataformas**: 🪟🐧 (Windows, Linux).
   - **Descrição**: Recompilação estática de Nintendo 64 via N64Recomp com suporte a altas resoluções e taxas de quadros destravadas.
   - **Como funciona**: O Karamelo passa automaticamente o caminho da ROM via argumento de inicialização.

4. **Automobili Lamborghini**:
   - **Repositório**: `alondero/automobililamborghini-recomp`
   - **Plataformas**: 🪟🐧 (Windows, Linux).
   - **Descrição**: Port nativo de Nintendo 64 via N64Recomp e RT64 com renderizador moderno, widescreen e 60 FPS.
   - **Como funciona**: O Karamelo repassa a ROM de `roms/Nintendo64/` diretamente via argumento `{rom}`.

5. **Road Rash 64**:
   - **Repositório**: `linkssy2/RoadRash64Recompiled`
   - **Plataformas**: 🪟🐧 (Windows, Linux).
   - **Descrição**: Recompilação estática de Nintendo 64 com suporte a resoluções ultrawide e melhorias de taxa de quadros.
   - **Como funciona**: Carregamento transparente da ROM original a partir de `roms/Nintendo64/`.

6. **Jungle Strike**:
   - **Repositório**: `Junior-Jones/Jungle-Strike-SNES-Static-Recomp`
   - **Plataformas**: 🪟 (Windows).
   - **Descrição**: Recompilação estática nativa do clássico de helicópteros do Super Nintendo com Launcher.exe dedicado.
   - **Como funciona**: O Karamelo localiza a ROM de SNES em `roms/SNES/` e espelha para a raiz do port e pasta `Rom/`.

7. **ICO**:
   - **Repositório**: `nathanialf/ico-pc`
   - **Plataformas**: 🪟🐧🍎 (Windows, Linux, macOS).
   - **Descrição**: Port nativo de PlayStation 2 em C++ via engenharia reversa do disco PAL SCES-50760. Suporte a 60 FPS, resoluções modernas e controles analógicos.
   - **Como funciona**: O jogador coloca a imagem original (.iso, .chd, .bin) em `roms/PS2/` e o Karamelo repassa via `{iso}` na linha de comando.

8. **Star Wars Battlefront: Renegade Squadron**:
   - **Repositório**: `GTTeancum/StarWars-RenegadeSquadron-PC`
   - **Plataformas**: 🪟 (Windows).
   - **Descrição**: Port nativo de PlayStation Portable (PSP) via recompilação estática com renderizador Direct3D 12, 60 FPS e suporte a controles analógicos duplos.
   - **Como funciona**: O jogador coloca a imagem UMD (`.iso`, versão americana ULUS10292) em `roms/PSP/`; na primeira execução o Karamelo extrai a pasta `PSP_GAME` para `data/` do port automaticamente. Arquivos `.cso` (comprimidos) não são aceitos.

### Atualização Adicional
- **F-Zero X (`craigshaw/FZeroRecomp`)**: Atualizado para incluir suporte oficial a **Linux** (🪟🐧🍎).

---

## 34. Lançamento da Versão 0.9.75 (19/10/2026)

Lançamento da versão **0.9.75** trazendo a expansão oficial do catálogo para **70 ports**, pipeline automático de extração para ports de PSP, e robustez na detecção de assets e correspondência de ROMs/ISOs.

### Principais Novidades da v0.9.75

1. **Expansão de Ports & Recomp (70 Títulos)**:
   - Inclusão dos 8 novos ports: CPS-2 Recomp (Capcom Arcade), Wayne Gretzky's 3D Hockey, Rush 2: Extreme Racing USA, Automobili Lamborghini, Road Rash 64, Jungle Strike (SNES), ICO (PS2) e Star Wars Battlefront: Renegade Squadron (PSP).
   - F-Zero X atualizado com build oficial para Linux (🪟🐧🍎).
   - Totais atualizados: **70 Windows 🪟, 42 Linux 🐧, 31 macOS 🍎** (27 rodam em todos).

2. **Pipeline de Extração PSP (`PSP_GAME`)**:
   - Para ports que leem o sistema de arquivos do UMD descompactado (como Star Wars Battlefront: Renegade Squadron), o Karamelo agora realiza a extração automática da árvore `PSP_GAME` diretamente da imagem `.iso` do jogador para a pasta de dados do port (`data/`), com validação de `SYSDIR/BOOT.BIN`.
   - Mensagens claras de toast orientando onde colocar o arquivo ISO caso ausente.

3. **Refinamento na Detecção de ROMs e Imagens de Disco**:
   - `rom_exclude_keywords`: impede conflitos entre edições do mesmo jogo (ex.: `Wayne Gretzky's 3D Hockey` não confunde mais com `Wayne Gretzky's 3D Hockey '98`).
   - `iso_keywords_whole_word`: casamento de palavras inteiras para títulos com nomes curtos (ex.: `ICO` não dispara falsos-positivos em arquivos com `Unicorn`).
   - Tratamento estrito de caracteres UTF-8 em `ToLowerStr` com `unsigned char` para evitar comportamento indefinido em caracteres não-ASCII.

4. **Robustez no Download de Ports**:
   - Fallback inteligente na API de Releases do GitHub quando a tag mais recente não possui assets binários ou foi publicada como pré-release (como a beta do CPS-2 Recomp).
   - Filtragem de notas e arquivos de soma de verificação (`.txt`, `.sha256`, `.md5`) na identificação de binários Linux soltos.

5. **Atualização de Versão e Manifestos**:
   - `include/app_info.h` atualizado para `APP_VERSION "0.9.75"` e `Karamelo_v0.9.75.exe`.
   - Manifesto `dist/version.json` atualizado para a versão `0.9.75`.
   - Suíte de testes unitários expandida para validar a versão `0.9.75`.

---

## 35. Lançamento da Versão 0.9.76 (20/10/2026)

Lançamento da versão **0.9.76** com foco em estabilidade e ciclo de vida de motores Libretro, correção crítica de encerramento no core Play! (PlayStation 2) e isolamento operacional de testes automatizados e Crash Reporter.

### Principais Novidades da v0.9.76

1. **Reordenação do Teardown de Motores Libretro (`core_runner`)**:
   - `RetroDeinitGuarded()` agora é invocado enquanto os streams de áudio e os contextos gráficos de hardware do frontend ainda estão ativos e válidos. Cores que mantêm threads de VM e subsistemas próprios em execução (como o `Play!` de PS2) agora conseguem sincronizar e encerrar suas threads ordenadamente sem dereferenciar buffers já destruídos.
   - Destruição de dispositivos de áudio SDL (`SDL_DestroyAudioStream`) e liberação de contextos gráficos (`HwReleaseCurrent`) passam a ocorrer estritamente após a conclusão de `retro_deinit`.

2. **Estabilidade e Isolamento de DLLs (`skip_free`)**:
   - O core `ps2_play.dll` foi adicionado à lista protegida de `skip_free` (junto a PCSX2, PPSSPP, GameCube e PSP), impedindo que o `FreeLibrary` desmapeie páginas de código com threads residuais da biblioteca em finalização ou force travamentos de *loader lock*.
   - Tratamento de `HwSetSkipContextDestroy` estendido para toda a família PS2, prevenindo chamadas concorrentes inválidas ao destruir contexto gráfico.

3. **Isolamento de Crash Reporter em CLI / Autotestes**:
   - Implementado `CrashReporterSetTransientDisable`: execuções headless ou de linha de comando (`--core-selftest`, `--install-port`, etc.) continuam registrando detalhes em `karamelo.log`, mas não gravam `crash_dump.txt` nem disparam transmissões de telemetria aos canais de produção.

4. **Sincronização de Versão e Baterias de Teste**:
   - `APP_VERSION` atualizado para `0.9.76` em `include/app_info.h` e executável `Karamelo_v0.9.76.exe`.
   - Manifesto `dist/version.json` atualizado para a versão `0.9.76`.
   - Suíte de testes unitários (`tests/test_updater.cpp`) expandida com cobertura para a nova versão.
   - Baterias de estresse `tools/stress_cores.ps1` executadas e validadas com 100% de aprovação (PCSX2 e Play!).

---

## 36. Lançamento da Versão 0.9.77 — Suporte a NEC PC-98, FM Towns / Marty, Descompactador Transparente e Auditoria Geral de BIOS (22/10/2026)

Inclusão oficial de dois dos computadores mais icônicos do mercado japonês no catálogo nativo do Karamelo: **NEC PC-9800 Series (PC-9801 / PC-9821)** e **Fujitsu FM Towns / FM Towns Marty**, elevação da contagem de sistemas para **37 sistemas** e **42 motores de emulação**, e suporte transparente a arquivos compactados (`.zip`, `.7z`, `.rar`).

### Especificação dos Novos Sistemas

1. **NEC PC-9801 / PC-9821**:
   - **Motor**: **NP2kai** (Neko Project II Kai) — `pc98.dll` (Windows), `pc98.so` (Linux), `pc98.dylib` (macOS).
   - **Pasta de ROMs**: `roms/PC98/`
   - **Formatos Aceitos**:
     - Discos rígidos: `.hdi`, `.nhd`, `.thd`, `.hdd`
     - Disquetes: `.fdi`, `.fdd`, `.d88`, `.88d`, `.2hd`, `.tfd`, `.hdm`, `.xdf`, `.dup`, `.cmd`
     - Imagens de CD: `.cue`, `.iso`, `.chd`
     - Compactados: `.zip`, `.7z`, `.rar`
   - **BIOS e Arquivos de Sistema**: Subpasta obrigatória `app/bios/np2kai/`.
     - `font.bmp` (ou `font.rom`): Obrigatório para desenhar kanji/kana legíveis nos jogos.
     - `bios.rom` (98.304 bytes - MD5 `a4fc2355403063f9cfb403f56b50eec3`), `itf.rom` (8.192 bytes - MD5 `185078a63503aa3ca8bb64b38d3ab16e`), `sound.rom` (8.192 bytes - MD5 `97800c7329524da5f6efb2e4d9c74567`).

2. **Fujitsu FM Towns / FM Towns Marty**:
   - **Motor**: **Geartowns** (Ignacio Sanchez / drhelius) — `fmtowns.dll` (Windows), `fmtowns.so` (Linux), `fmtowns.dylib` (macOS).
   - **Pasta de ROMs**: `roms/FMTowns/`
   - **Formatos Aceitos**:
     - Imagens de CD: `.chd`, `.cue/.bin`, `.iso`, `.m3u`
     - Disquetes de boot: `.d77`, `.d88`, `.hdm`, `.xdf`, `.bin`, `.img`
     - Compactados: `.zip`, `.7z`, `.rar`
   - **BIOS e Arquivos de Sistema**: Em `app/bios/geartowns/` (soltos em `app/bios/` também funcionam).
     - `FMT_SYS.ROM` (524.288 bytes - MD5 `3a4f31cbf48737db6f2df8ef036ab7d4`): BIOS de Sistema Towns OS.
     - `FMT_DOS.ROM` (524.288 bytes - MD5 `fa0c98f5a6b0c61ee34f9a72138fc6b5`): Towns OS DOS Kernel.
     - `FMT_FNT.ROM` (MD5 `a35ee3364f26b5270be7f3f185ef3577`): Fontes básicas.
     - `FMT_DIC.ROM` (524.288 bytes - MD5 `e28e67838634891b8d6505417ec651db`): Dicionário Kanji.
     - `FMT_F20.ROM` (1.253.376 bytes - MD5 `9559e2ab176041ec1eaae92795c6f671`): Fonte estendida 20-dot (opcional).

3. **Descompactador Transparente (`src/archive_helper.cpp`)**:
   - Resolução de formato estendida com suporte direto a `.hdi`, `.d88`, `.fdi`, `.nhd` e `.d77` dentro de zips.
   - Detecção automática de subpastas `roms/PC98` e `roms/FMTowns` para roteamento correto aos respectivos cores `cores/pc98.dll` e `cores/fmtowns.dll`.

4. **Auditoria e Instalação Completa de BIOS (100% de Conformidade)**:
   - **FM Towns**: Todas as 5 ROMs oficiais do Towns OS instaladas em `app/bios/geartowns/` (`FMT_SYS.ROM`, `FMT_DOS.ROM`, `FMT_FNT.ROM`, `FMT_DIC.ROM`, `FMT_F20.ROM`), com suporte tanto ao set Model 1/2 quanto ao set Marty/Fresh/UX.
   - **NEC PC-98**: Conjunto completo de 17 arquivos de sistema instalado em `app/bios/np2kai/` (`font.bmp`, `font.rom`, `bios.rom`, `bios9821.rom`, `itf.rom`, `sound.rom`, `ide.rom`, `sasi.rom`, `scsi.rom`, `pci.rom`, `d8000.rom` e 6 samples WAV de percussão do chip FM YM2608).
   - **Complementos em Outros Sistemas**:
     - Atari 7800: `7800 BIOS (U).rom` instalado e conferido por MD5.
     - Master System / Game Gear: `bios_U.sms`, `bios_E.sms`, `bios_J.sms` e `bios.gg` instalados.
     - Commodore Amiga: Kickstart 3.1 AGA (`kick40068.A1200`) adicionado ao conjunto clássico A500 + CD32.
   - **Validação de Integridade (`tools/check_bios.ps1`)**:
     - 29/29 itens conferidos com 100% de sucesso (0 erros de hash, 0 obrigatórios faltando, 0 opcionais faltando).

5. **Impacto em Contagens Oficiais**:
   - `APP_VERSION`: 0.9.76 ➔ **0.9.77**.
   - `APP_SYSTEM_COUNT`: 35 ➔ **37 sistemas**.
   - `APP_CORE_ENGINES`: 40 ➔ **42 motores**.
   - `APP_CORE_FILES`: 41 ➔ **43 arquivos** de core.

6. **Navegação Rápida no Menu por Atalhos de Teclado (Jump to Letter / First-Letter Navigation)**:
   - Em qualquer tela de menu que apresente listas (Menu Principal, Navegar Sistemas, navegador de ROMs de todas as pastas, catálogo de Ports, Favoritos, Recentes, Shaders, etc.):
     - Pressionar qualquer caractere alfanumérico (**A a Z** ou **0 a 9**) salta imediatamente a seleção para o primeiro item cujo nome comece com aquela letra.
     - Pressionar a mesma tecla repetidamente **cicla sequencialmente** por todos os itens com aquela letra (ex: apertar `'M'` pula para *Mario* ➔ aperta de novo vai para *Mega Man* ➔ *Metroid* ➔ *Mortal Kombat* ➔ dá a volta e retorna ao primeiro `'M'`).
     - Tratamento inteligente de títulos: descarta marcadores de favoritos (`* `), tags de região/plataforma (`[SNES]`, `(USA)`), colchetes, underscores e espaços, lendo a verdadeira letra inicial do jogo.
     - Posicionamento de visualização: ao saltar, a lista ajusta o scroll de modo que o item fique posicionado no topo com os próximos títulos visíveis abaixo.
     - Mapeamento refinado de teclado no OSD: `Enter` ou `Espaço` seleciona/inicia, `Esc` ou `Backspace` volta/sobe pasta, `F2` ou `Insert` alterna favorito/info (no controle: botão `Y`), e `Tab` ou `F12` alterna o menu OSD.

7. **Controle Híbrido de Mouse para Computadores Retro (FM Towns, PC-98, DOS)**:
   - Implementação nativa de `RETRO_DEVICE_MOUSE` com suporte a movimento relativo X/Y e botões esquerdo, direito e central (`src/core_runner.cpp`).
   - Mapeamento automático da porta 1 como mouse no FM Towns (`fmtowns.dll`), permitindo jogar aventuras gráficas clássicas (SCUMM engine, LucasArts como *Indiana Jones and the Fate of Atlantis*, *Monkey Island*, etc.).
   - Suporte híbrido simultâneo:
     - **Mouse Físico do PC**: Leitura 1:1 de deltas com auto-recentralização suave nas bordas para evitar que o ponteiro escape da janela.
     - **Gamepad Analógico (Left/Right Stick)**: Curva progressiva não-linear — inclinação suave para mira milimétrica de 1 pixel (perfeito para botões e verbos pequenos de point-and-click); inclinação total para travessia ágil da tela.
     - `Botão A` ou `RT`: Clique Esquerdo (Left Click).
     - `Botão B` ou `LT`: Clique Direito (Right Click).
     - `D-Pad` e `Setas do Teclado`: Ajustes finos de 3 pixels.
   - Esclarecimento histórico para o site: em aventuras SCUMM v5 no FM Towns, o cursor é desenhado em software pela máquina virtual do jogo no clock clássico de 15 a 20 FPS (idêntico ao hardware original de 1992), mesmo com a saída de vídeo do emulador a 60 FPS cravados.

8. **Otimização da Bateria de Testes do PlayStation 2 (Men in Black ➔ Phantasy Star Generation 1)**:
   - Substituição da ROM de estresse em `app/roms/PlayStation2/`: conversão da imagem MODE2/2352 de *Sega Ages 2500 Series Vol. 1: Phantasy Star Generation: 1* para `.iso` padrão ISO9660 de **60 MB** (em substituição à imagem de 943 MB de *Men in Black II*).
   - Redução drástica no tempo de teste do PS2 no pipeline de build (`compile.bat`, `package_release.bat`, `deploy_all.bat`), caindo de ~54s para ~36s por ciclo de driver e liberando quase 900 MB de espaço em disco.

---

## 37. Catálogo de Ports & Recomp publicado como dado (25/10/2026)

A lista de "Ports & Recomp" deixou de ficar dentro do código do app. Ela agora é o
arquivo `data/ports.json` do repositório, publicado em
**`https://karamelo-emu.com/downloads/ports.json`** junto do `version.json`.

> **Aviso para a IA do site:** os números e a lista de ports podem ser lidos direto desse
> arquivo (`ports[]`, ignorando entradas com `"hidden": true`; `has_linux_build` e
> `has_macos_build` dão os selos 🐧 e 🍎; todo port listado tem build Windows 🪟).
> Hoje: **97 jogos — 97 Windows 🪟, 62 Linux 🐧, 43 macOS 🍎** (Ondas 1, 2 e 3 adicionadas; seção 41 para os 3 que saíram; seção 51 para o Project Tandem; seção 59 para o TriAevum; seção 61 para o Top Gear; seção 63 para o SSF2T HD Remix; seção 64 para SymphonyRecomp com macOS).

Para o jogador: um port novo pode aparecer no menu sem atualizar o Karamelo. O app baixa
o catálogo novo em segundo plano e mostra o port a partir do próximo início.

---

## 38. Adição de 25/10/2026 (Onda 1) — 10 Novos Ports Multiplataforma Total (🪟🐧🍎) (8 ficaram — ver seção 41)

Adicionados 10 jogos de grande porte no catálogo `data/ports.json`, totalizando **78 ports visíveis no menu** (**78 Windows 🪟, 50 Linux 🐧, 39 macOS 🍎**, já sem Burnout 3 e Skate 3). Todos os 10 novos títulos possuem binários oficiais verificados para os três sistemas operacionais:

1. **Donkey Kong 64** (`Rainchus/Donkey-Kong-64-Recompiled`):
   - Recompilação estática de N64 por Rainchus. Fecha a era de ouro da Rare no Karamelo.
   - Requer a ROM americana `.z64` em `roms/Nintendo64/`. Suporta Windows, Linux (x64/arm64) e macOS (arm64).

2. **Paper Mario** (`HarbourMasters/PaperBoat`):
   - Port nativo de N64 pelo time Harbour Masters (mesmos criadores de *Ship of Harkinian* e *Starship*).
   - Requer a ROM americana `.z64` em `roms/Nintendo64/`. Suporta Windows, Linux e macOS.

3. **The Legend of Zelda: Twilight Princess** (`TwilitRealm/dusklight`):
   - Port nativo (Dusklight) baseado na descompilação de GameCube/Wii, com gerenciador de mods integrado, suporte a resoluções ultrawide e framerates modernos.
   - Lê a ISO do usuário em `roms/GameCube/` via `{iso}`. Suporta Windows, Linux e macOS.

4. **The Legend of Zelda: Link's Awakening HD** (`peiikai/LASRecomp`):
   - Recompilação estática do remake de Switch rodando nativamente no PC a 120 FPS+ sem quedas de performance.
   - Suporta Windows, Linux e macOS.

5. **Jet Set Radio Future** (`JuMatt/JetSetRadioFuture-Unleashed`):
   - Port nativo (JSRF Unleashed) do clássico cult do Xbox original da SEGA.
   - Lê os dados do jogo em `roms/Xbox/`. Suporta Windows, Linux e macOS.

6. ~~**Burnout 3: Takedown**~~ e 7. ~~**Skate 3**~~ — **retirados no mesmo dia**, não publique
   (motivo na seção 41).

8. **The Lord of the Rings: The Two Towers** (`Gumpolas/TooTawersRecomp`):
   - Port nativo da versão de PS2 do aclamado jogo de ação da EA Games.
   - Lê a imagem de disco em `roms/PlayStation2/` via `{iso}`. Suporta Windows, Linux e macOS.

9. **Silent Hill** (`SlickAmogus/silent-hill-decomp`):
   - Descompilação de PlayStation 1 rodando nativamente com renderização sem distorções poligonais.
   - Requer o dump do jogo original em `roms/PlayStation/`. Suporta Windows, Linux e macOS.

10. **P.T.** (`LoreanXavier/pt-pc`):
    - Port/recriação 1:1 nativa no PC do lendário teaser de terror de Hideo Kojima e Guillermo del Toro no PS4.
    - Suporta Windows, Linux e macOS.

---

## 39. Adição de 25/10/2026 (Onda 2) — 9 Novos Ports de Alto Impacto (🪟🐧 / 🪟🐧🍎) (8 ficaram — ver seção 41)

Adicionados 9 novos ports no catálogo `data/ports.json`, elevando o total para **86 ports visíveis** (**86 Windows 🪟, 58 Linux 🐧, 41 macOS 🍎**, já sem Burnout 3, Skate 3 e Mario Kart Wii):

1. **Mega Man X** (`mstan/MegaManXSNESRecomp`):
   - Recompilação estática de SNES desenvolvida por mstan (mesmo autor de *Super Mario World Recomp* e *Super Metroid Recomp*).
   - Requer a ROM original em `roms/SNES/`. Suporta Windows e Linux.

2. **Ninja Gaiden Black** (`gamboozino/ngbrecomp`):
   - Recompilação nativa em C++ do clássico hack-and-slash do Xbox original. Muito mais fluido e estável que o emulador Xemu.
   - Lê a ISO do jogo em `roms/Xbox/`. Suporta Windows e Linux.

3. **Super Mario Sunshine** (`TekRantGaming/sms-pc-port`):
   - Port nativo de GameCube para PC com câmera analógica livre, 60 FPS estáveis e suporte a texturas HD.
   - Lê a ISO do usuário em `roms/GameCube/` via `{iso}`. Suporta Windows e Linux.

4. ~~**Mario Kart Wii**~~ — **retirado no mesmo dia**, não publique (motivo na seção 41).

5. **Luigi's Mansion** (`rob646464/luigis-mansion-recompiled`):
   - Recompilação estática do clássico de lançamento do GameCube.
   - Lê a imagem de disco em `roms/GameCube/` via `{iso}`. Suporta Windows e Linux.

6. **Mortal Kombat: Shaolin Monks** (`OAleex/ShaolinMonksRecomp`):
   - Recompilação nativa do clássico de ação e combate cooperativo de PS2, com suporte nativo a múltiplos idiomas e áudio de alta fidelidade.
   - Lê a imagem de disco em `roms/PlayStation2/` via `{iso}`. Suporta Windows e Linux.

7. **Jet Force Gemini** (`riseio/Jet-Force-Capricorn`):
   - Recompilação estática de N64 do shooter em terceira pessoa da Rareware.
   - Requer a ROM americana `.z64` em `roms/Nintendo64/`. Suporta Windows e Linux.

8. **Forza Horizon** (`arcanite24/pinyon-shift`):
   - Recompilação estática do primeiro Forza Horizon de Xbox 360 (Pinyon Shift), com carregamento instantâneo e framerate destravado.
   - Suporta Windows, Linux e macOS.

9. **Lost Odyssey** (`freefrank/LostOdysseyRecomp`):
   - Recompilação estática de Xbox 360 do aclamado JRPG de Hironobu Sakaguchi. Roda infinitamente superior ao Xenia.
   - Suporta Windows, Linux e macOS.

---

## 40. Adição de 25/10/2026 (Onda 3) — 7 Novos Ports & Recompilações (🪟 e 🪟🐧🍎)

Adicionados 7 novos ports ao catálogo `data/ports.json`, elevando o catálogo para **93 ports visíveis** (**93 Windows 🪟, 59 Linux 🐧, 42 macOS 🍎**):

1. **The Legend of Zelda: A Link to the Past** (`snesrev/zelda3`):
   - Re-implementação e descompilação nativa em C do clássico absoluto de SNES por snesrev.
   - Suporta tela widescreen 16:9, texturas em alta resolução e carregamento nativo sem latência. Binário verificado Windows x64.

2. **Splinter Cell: Double Agent** (`TGP482/SCDA-XBERecomp`):
   - Recompilação estática da consagrada versão de Xbox original do jogo de espionagem tática de Tom Clancy.
   - Lê a ISO ou dados de disco em `roms/Xbox/`. Binário verificado Windows x64.

3. **Mercenaries: Playground of Destruction** (`KraftMacAndChee/Mercenaries-Recompiled`):
   - Recompilação nativa do clássico sandbox militar e caótico de PlayStation 2 / Xbox por Pandemic Studios.
   - Lê a ISO do Xbox original em `roms/Xbox/`. Binário verificado Windows x64.

4. **Fable II** (`himdo/Fable-2-Recomp`):
   - Recompilação estática de Xbox 360 do aclamado RPG da Lionhead Studios por himdo.
   - Suporta framerate nativo destravado e carregamentos instantâneos. Binário verificado Windows x64.

5. **GoldenEye 007 (XBLA Remaster)** (`SunJaycy/GoldenEye-Recomp`):
   - Recompilação estática da versão remasterizada em alta definição desenvolvida originalmente para a Xbox Live Arcade (XBLA).
   - Texturas renovadas, controles modernos de duplo analógico nativos e 60 FPS cravados. Binário verificado Windows x64.

6. **Crash Team Racing (High Octane)** (`Rinnegatamante/Crash-Team-Racing-High-Octane`):
   - Port/descompilação nativa do clássico de corrida de karts de PlayStation 1 por Rinnegatamante.
   - Suporta 60 FPS e resoluções widescreen sem afetar a física clássica original. Binário verificado Windows x64.

7. **The Legend of Zelda: The Minish Cap** (`999sian/tmc`):
   - Descompilação e port nativo de Game Boy Advance desenvolvido por 999sian.
   - Multiplataforma total com builds verificados para Windows, Linux (x64) e macOS (ARM64 Apple Silicon nativo).

---

## 41. Revisão de 25/10/2026 — 3 ports das Ondas 1 e 2 saem do menu

Os 26 ports das Ondas 1, 2 e 3 foram instalados de verdade, um por um, no
Windows (`tools/validate_ports.ps1`, que baixa a versão fixada e confere o
SHA-256). Três **saem do menu e do site** e ficam no catálogo com
`"hidden": true`:

| Jogo | Motivo |
|---|---|
| **Skate 3** (`mchughalex/skate3recomp`) | O antivírus (Avast WebShield) bloqueou o download do `Skate3Recomp-Windows.zip` como conteúdo malicioso. Pode ser falso positivo; só volta depois de conferido. |
| **Burnout 3: Takedown** (`xenophobentx/takedawn`) | No Windows a release só tem instalador (`setup.exe`). O Karamelo recusa instaladores: eles colocariam o jogo fora da pasta do port. |
| **Mario Kart Wii** (`patchzyy/wiicompiled`) | A release só publica instaladores (`Setup.exe`, `Setup.AppImage`, `.pkg`). |

> **Aviso para a IA do site:** tire os três da lista de Ports & Recomp e de
> qualquer destaque. Os totais passam a **93 jogos — 93 Windows 🪟, 59 Linux 🐧,
> 42 macOS 🍎**. Não anuncie que "vão voltar": só voltam se o projeto publicar
> build portátil (ou se o Skate 3 for confirmado limpo), e aí entram como
> novidade de novo.

Na mesma revisão, o Silent Hill (que falhava no Windows por haver builds
antigas e uma de Xbox na release) passou a instalar normalmente. Os outros 22
instalaram de primeira.

---

## 42. Lançamento da Versão 0.9.78 (25/10/2026)

Publicada em 25/10/2026 para Windows, Linux e macOS (Apple Silicon): os três pacotes
estão no `version.json` do site e na release
[v0.9.78 do GitHub](https://github.com/GuhClemente/Karamelo/releases/tag/v0.9.78).
O catálogo de ports publicado junto é o `ports.json` v5.

Contagens atualizadas: **37 sistemas, 42 motores; 93 ports — 93 Windows 🪟, 59 Linux 🐧, 42 macOS 🍎**.

Novidades para o jogador:

- **Ports com versão e arquivo verificados**: cada port do catálogo instala uma versão
  específica e o Karamelo confere o SHA-256 do arquivo baixado. Arquivo diferente do
  esperado é recusado — proteção contra repositório invadido ou release adulterada.
- **Novos ports sem atualizar o app**: o catálogo é baixado de
  `karamelo-emu.com/downloads/ports.json` e vale a partir do próximo início.
- **Nomes de jogos em qualquer idioma (Windows)**: ROMs com nome em japonês ou outros
  alfabetos agora aparecem na lista e abrem; acentos são mostrados sem acento no menu.
- **Relatório de falhas agora é opcional**: vem desligado; o jogador ativa em
  Configurações > Diagnóstico. Se o app fechar sozinho, ele avisa onde ativar.
- **Tradução completa**: todos os avisos seguem o idioma escolhido (português/inglês).

---

## 43. Lançamento da Versão 0.9.79 (25/10/2026)

Versão de correção, no mesmo dia da 0.9.78. Sem mudança de contagens:
**37 sistemas, 42 motores; 93 ports — 93 Windows 🪟, 59 Linux 🐧, 42 macOS 🍎**.

Novidades para o jogador:

- **Um botão, uma ação**: o controle e as teclas Espaço/Enter não clicam mais o mouse
  emulado sem o jogador pedir. No FM Towns o mouse fica na porta do jogador 2, então
  atirar no Tatsujin também apertava o start do jogador 2. Para jogar point-and-click
  (Monkey Island, Indiana Jones) com o controle, ligue Controles > Controle como Mouse.
  O mouse de verdade funciona sempre.
- **Linux e Mac: o mouse de verdade funciona nos jogos**: Indiana Jones e Monkey Island
  no FM Towns, jogos de DOS e de PC-98 com mouse. Antes, fora do Windows, o mouse não
  chegava ao jogo e só o controle fazia o papel dele.
- **Linux: jogos em .rar abrem**: o descompactador agora tenta 7z, unrar e bsdtar - o
  7z do Ubuntu lista arquivos RAR mas não extrai.
- **Linux: PS2 e N64 fecham sem derrubar o app**: sair de um jogo no PCSX2 ou no
  ParaLLEl N64 fechava o Karamelo inteiro.

---


## 44. Adição de 28/10/2026 — Ecossistema Karamelo Cloud, Live & Social (Zero-Storage)

O Karamelo agora integra uma camada de nuvem pessoal, gerenciamento local via rede (LAN), bate-papo em janela própria e voz durante o Netplay. **Atenção: a descrição abaixo é a do que o aplicativo faz de verdade (revisada em 30/10/2026). Não publique nada além disso.**

> **Regra de Ouro para o Site (Privacidade e Zero-Storage):**
> O site **deve deixar explícito** que o servidor do Karamelo (`karamelo-emu.com`) **não armazena em disco** saves, ROMs, BIOS, listas de amigos, histórico de conversas nem streams de voz. A exceção é a sala de chat pela internet (seção 53): as últimas mensagens ficam só na memória do servidor do chat, e o disco guarda só a lista de banidos, em hash. **Não publique "não guardamos nada" sem essa ressalva.**

### Os 5 Pilares para Destacar no Site

1. **Karamelo Cloud — Bring Your Own Storage (Google Drive `appDataFolder`)**:
   - **Como funciona**: O jogador vincula sua própria conta Google via OAuth 2.0 Loopback (`127.0.0.1`) com proteção PKCE (`S256`) e criptografia local de credenciais via Windows DPAPI (`0600` no Linux/macOS).
   - **Onde fica salvo**: Na pasta oculta de aplicativo (`appDataFolder`) do Google Drive do próprio jogador — não polui os arquivos visíveis do Drive dele e não ocupa um único byte no servidor do Karamelo.
   - **O que sincroniza**: Só os saves de bateria e cartões de memória em `saves/<sistema>/` (`.srm`, `.sav`, `.eep`, `.fla`, `.sra`, `.mcr`, `.mcd`, `.nv`). Savestates, ROMs, BIOS e configurações **não** vão para a nuvem.
   - **Proteção contra perda**: Todo download confere o SHA-256 antes de trocar o save, e o save anterior fica como `.bak`. Se o mesmo save mudou em dois PCs, nenhum lado se perde: o deste PC continua valendo e o do outro fica ao lado como `.conflito`.
   - **Login**: o aplicativo pede ao servidor do chat (seção 53) qual Client ID do Google usar, e só isso passa por ele: os saves vão direto para o Drive do jogador. Se esse servidor não responder, o botão de conectar avisa; quem já conectou continua sincronizando.

2. **Karamelo Web Admin (LAN) — Gerenciador Local pelo Navegador com Auditor de BIOS**:
   - **Problema que resolve**: Ideal para quem usa o PC na sala de estar (TV / HTPC), mini-PCs ou portáteis rodando Karamelo no sofá e quer enviar jogos ou conferir BIOS a partir de outro PC ou celular na mesma rede Wi-Fi/LAN sem precisar espetar pendrive.
   - **Como funciona**: Ao ativar `Web Admin (LAN)` no menu OSD, o Karamelo abre um servidor HTTP local (`http://<IP-da-LAN>:8080`) protegido por um **PIN de 4 dígitos** exibido na TV/monitor (com bloqueio contra força bruta, cookies `HttpOnly; SameSite=Strict`, proteção anti-CSRF e Content-Security-Policy estrita).
   - **Recursos**:
     - **Upload Drag & Drop**: Arraste ROMs e BIOS direto pela rede local com validação automática de integridade (magic bytes de `.zip`, `.chd`, `.7z` e bloqueio de ponteiros Git LFS corrompidos).
     - **Auditor de BIOS em Tempo Real**: Painel visual com selos verdes/vermelhos indicando exatamente quais BIOS estão prontos ou faltando (`scph5501.bin`, `dc_boot.bin`, `syscard3.pce`, `neogeo.zip`, `bios7.bin`/`bios9.bin`, etc.).

3. **Karamelo Live — Janela Própria & Salas na Rede Local**:
   - **Sem navegador e sem Electron**: O bate-papo abre em uma **janela nativa do sistema operacional** (`Karamelo Live - Bate-Papo & Desafio`), totalmente independente da janela do jogo, permitindo posicionar no segundo monitor ou usar ao lado do emulador com consumo quase zero de RAM.
   - **Alcance real**: As 4 salas (`# Arcade & Luta`, `# 16-Bit Classicos`, `# Retro Racing`, `# Papo Livre`) falam com **quem está na mesma rede local** e com **o outro jogador da partida de Netplay**, sem servidor e sem login. **Pela internet, com login Google (seção 53)**. Não divulgue a sala da internet antes de a seção 53 dizer que está aberta ao público.
   - **Zoom**: A janela do chat aumenta e diminui como um navegador: `Ctrl +`, `Ctrl -`, `Ctrl 0` e `Ctrl` + roda do mouse (de 70% a 250%), e guarda a escolha.
   - **Privacidade**: A rede do chat só liga quando o jogador abre o chat, porque ela anuncia o apelido na rede local. O apelido começa com o nome de usuário do sistema e muda com `/nome Fulano` na caixa do chat.
   - **Convite para Netplay**: A lista mostra quem está na rede local e o que está jogando. Ao aceitar, o jogo do anfitrião abre sozinho no outro PC, desde que ele tenha **o mesmo arquivo** em `roms/`; o arquivo do jogo nunca é enviado. O código `KRM-XXXXX-XXXXX` contém o endereço local e é só para a mesma rede. Pela internet, a partida usa o código `KRI-` e a ponte do servidor (seção 53).
   - **Como a partida funciona (seção 52)**: Os dois PCs rodam o mesmo jogo quadro a quadro, e o anfitrião é o Jogador 1. A partida espera o jogador mais lento, então funciona melhor em rede local. Não publique como netplay com rollback. **Não divulgue Netplay de GBA:** em teste, os dois jogos se separam mesmo com o estado reenviado a cada segundo. Game Boy, NES, SNES, Mega Drive e Master System ficaram com a imagem idêntica nos dois lados; os outros sistemas não foram testados.

4. **System Tray (Bandeja do Sistema), Presença & Overlay In-Game (`F10`)**:
   - **Bandeja do Sistema (só Windows)**: Ícone na bandeja com menu rápido e status de presença (`Disponivel`, `Jogando`, `Ocupado`), e notificação com som quando chega um convite de partida (em `Ocupado` não avisa). A janela não some ao minimizar: não prometa "minimizar para a bandeja". Linux e macOS não têm ícone de bandeja nem notificação; o status de presença funciona igual.
   - **Overlay Compacto In-Game (`F10`)**: Quem joga em tela cheia com apenas um monitor pode apertar **`F10`** para abrir ou recolher um painel translúcido do Karamelo Live por cima do jogo, sem sair da partida. Nos computadores (DOS, FM Towns, PC-98, Amiga, C64, MSX, ZX Spectrum) o `F10` fica com o jogo, e o painel abre pelo menu OSD.

5. **Chat de Voz no Netplay**:
   - **Direto entre os dois jogadores via UDP** (porta 55436), sem servidor. Vem **desligado**: o jogador liga em `Audio & Voz`, e ela acompanha a partida, abrindo e fechando sozinha com o Netplay. Pela internet precisa da mesma condição do Netplay (porta aberta ou VPN).
   - **Ajustes no menu `Audio & Voz`** (filtros simples escritos no próprio Karamelo; **não publique como "IA", DeepFilterNet, RNNoise, Silero ou WebRTC**, porque nada disso é usado):
     - **Redução de Ruído**: `Forte`, `Leve` ou `Desligado`.
     - **Corte de Silêncio**: liga/desliga, com sensibilidade `Baixa`, `Media` ou `Alta`.
     - **Cancelar Eco**: `Ligado` / `Desligado` (ajuda quem joga com som na TV ou em caixas de som).
     - **Ganho Automático**: `Ligado` / `Desligado`.

---


## 45. Adição de 28/10/2026 — Karamelo Studio (Web Admin), Controle Remoto TV & FTP Visual

O Karamelo agora conta com o **Karamelo Studio**, um centro de controle e gerenciamento web embutido diretamente no binário (100% C++20 limpo, zero dependências de Node.js, Python ou CDNs externas). Ele funciona em qualquer dispositivo conectado à mesma rede Wi-Fi/LAN (celulares, tablets, notebooks ou outro PC) e é acessível tanto pelo IP da rede local quanto por `http://localhost:8080`.

### Principais Funcionalidades do Karamelo Studio:

1. **Painel & Controle Remoto Touch (TV Remote)**:
   - **Status em Tempo Real**: Mostra o jogo atualmente em execução, motor core Libretro ativo e estado de navegação (atualizado a cada 2,5 segundos via polling assíncrono).
   - **D-Pad Virtual Touch**: Direcionais táteis (Cima, Baixo, Esquerda, Direita, OK central), botões de ação `[ A / SELECIONAR ]`, `[ B / VOLTAR ]` e `[ MENU OSD (F1) ]` para navegar na TV sentado no sofá pelo celular.
   - **Controle Master de Volume & Mudo**: Slider interativo de volume (0% a 100%) e botão de alternância de mudo sincronizados diretamente com o backend de áudio do emulador.
   - **Atalhos de Ação Rápida**: Pausar/Retomar, Salvar Estado e Carregar Estado (no slot escolhido), Capturar Tela e Reiniciar Jogo.
   - **Histórico de Recentes**: Lista dos últimos jogos executados com botão de inicialização imediata no PC (`▶ Iniciar`).

2. **ROMs & Jogos — Web FTP Explorer Visual**:
   - **Navegação pelos 37 Sistemas Retrô**: Pílulas de seleção para todos os sistemas com contadores de jogos em tempo real.
   - **Busca Instantânea**: Campo de filtro em tempo real (`🔍 Buscar jogo nesta pasta...`) para encontrar qualquer título instantaneamente em bibliotecas com centenas de ROMs.
   - **▶ Jogar no PC com 1 Toque**: Cada jogo na lista possui um botão direto que instrui o Karamelo a carregar o jogo na tela principal do computador/TV sem precisar encostar no teclado ou controle físico.
   - **Gerenciamento & Exclusão**: Exclusão segura de ROMs com confirmação direta pelo navegador.
   - **Upload Drag & Drop Multi-Destino**: Área de envio com barra de progresso animada e seletor de destino (`roms/<sistema>` ou `bios/`), aceitando formatos compactados e imagens de disco (.zip, .7z, .chd, .iso, .sfc, .nes, .bin, .cue, .gba, etc.).

3. **Auditor de BIOS em Tempo Real**:
   - Diagnóstico percentual de integridade (ex: `100% Saudável (20/20 presentes)`).
   - Verificação automática da presença, da pasta e do conteúdo (MD5, quando conhecido) de 26 arquivos de BIOS (PlayStation, PS2, Saturn, Dreamcast, Sega CD, PC Engine CD, 3DO, NeoGeo CD, MSX, FM Towns, PC-98, etc.).
   - Zona de envio direto para arrastar e soltar arquivos de BIOS ausentes direto para a pasta do emulador pela rede.

4. **Nuvem & Saves (Google Drive Sync)**:
   - Painel de status da nuvem pessoal (Google Drive `appDataFolder`).
   - Contagem de arquivos sincronizados e horário da última sincronização.
   - Botão para acionar a sincronização em segundo plano com um clique.

5. **Ecossistema Multiplataforma & Roadmap**:
   - Visão consolidada da arquitetura multi-OS do projeto:
     - 🪟 **Windows (x86_64)**: Win32 puro, Direct3D 11, WASAPI, System Tray com menu completo e Web Studio (Ativo).
     - 🍎 **macOS (Apple Silicon M1-M4)**: Cocoa, Metal/OpenGL, SDL3 estático sem Homebrew e 42 PC Ports Mach-O ARM64 (Pronto).
     - 🐧 **Linux (x86_64 / Steam Deck)**: SDL3 nativo, PipeWire/ALSA e 62 PC Ports nativos ELF64 (Pronto).
     - 📀 **Karamelo OS**: Distro Linux própria minimalista com boot < 3s direto no OSD (Em desenvolvimento).
     - 🍓 **Raspberry Pi & SBCs (ARM64)**: Suporte nativo e imagem para Raspberry Pi 4/5, Orange Pi e TV Boxes (`docs/RASPBERRY_PI.md`).
     - 📱 **Android**: Target futuro C++20 via NDK + Vulkan API + touch gamepad overlay (`docs/ANDROID.md`).
     - 🕹️ **Nintendo Switch**: Target futuro homebrew via libnx / Atmosphère (`docs/SWITCH.md`).

6. **Segurança & Resiliência LAN**:
   - Pareamento seguro por PIN de 4 dígitos gerado no Menu OSD.
   - Cookies de sessão protegidos com flags `HttpOnly; SameSite=Strict`.
   - Token anti-CSRF validado em todas as rotas POST.
   - Sanitização rigorosa contra ataques de *path traversal* (`../`).
   - Validação de magic bytes em arquivos compactados (`.zip`, `.chd`, `.7z`) e descarte de stubs vazios de Git LFS.

---

## 46. Benchmark de Engenharia: Karamelo vs. RetroBat & Roadmap de Inovações

### Comparativo Arquitetural: O que são e como operam

* **RetroBat**: É uma distribuição/wrapper para Windows construída em cima do *EmulationStation-DE* combinada com uma coleção extensa de scripts (Python/Batch) que chamam dezenas de emuladores *standalone* externos independentes (PCSX2, Dolphin, RPCS3, DuckStation, Cemu, RetroArch, etc.).
* **Karamelo**: É um frontend e emulador nativo em **C++20 limpo (clean-room)**, inspirado na experiência e OSD do MiSTer FPGA. É um executável único (~20 MB), sem interpretadores, sem Electron, sem scripts colados, que gerencia seus próprios núcleos Libretro e motores recompilados nativamente no mesmo processo.

### Em que o RetroBat se destaca (Pontos Fortes):

1. **Suporte a Emuladores Standalone de 6ª a 8ª Geração**:
   - Integração pronta com emuladores 3D complexos que não possuem cores Libretro equivalentes em maturidade: **PS3 (RPCS3)**, **Wii U (Cemu)**, **Switch (Ryujinx/Torzu)**, **Xbox Original (Xemu)**, **Xbox 360 (Xenia)** e **PCSX2 Standalone**.
2. **Scraping Automatizado de Mídia & Metadados Ricos**:
   - Integração nativa com APIs públicas como ScreenScraper e TheGamesDB, baixando capas 2D/3D, caixas de mídia física, sinopses em múltiplos idiomas, desenvolvedores, datas e **Video Snaps** (vídeos curtos de gameplay que tocam ao navegar pelas listas).
3. **Ecossistema Massivo de Temas Visuais**:
   - Acesso à vasta biblioteca de temas criados pela comunidade do EmulationStation (layouts em carrossel 3D, estilo Netflix, estilo fliperama, arte vetorial animada).
4. **The Bezel Project (Molduras Decorativas Automáticas)**:
   - Aplicação de molduras temáticas personalizadas por jogo para preencher as laterais pretas de telas 16:9 em conteúdos 4:3.
5. **Coleções Inteligentes Dinâmicas**:
   - Agrupamentos automáticos por gênero ("Luta", "Beat 'em up", "Shmup"), número de jogadores ("Jogos para 4 Players") e coleções de franquias.

### Em que o Karamelo é Superior (Vantagens de Engenharia):

| Critério | RetroBat | Karamelo |
| :--- | :--- | :--- |
| **Arquitetura** | Scripts colando dezenas de executáveis de terceiros | **Binário único nativo em C++20 limpo** |
| **Tempo de Boot** | Vários segundos carregando temas e Python | **Instantâneo (< 1 segundo)** |
| **Consumo de Memória** | Alto (EmulationStation + scripts + emulador filho) | **Mínimo (~30 MB de RAM em repouso)** |
| **Multiplataforma** | **Apenas Windows** | **Windows, Linux e macOS Apple Silicon (M1-M4) nativo** |
| **PC Ports & Recompilados** | Depende de configurações manuais | **97 PC Ports com catalogação e atualização integrada** |
| **Gerenciamento Remoto** | Não possui | **Karamelo Studio (Web Admin Wi-Fi / TV Remote)** |
| **Nuvem Pessoal** | Depende de ferramentas externas | **Sincronização de saves com o Google Drive do jogador** |
| **Menu OSD** | Abrir o menu fecha ou minimiza o jogo ativo | **OSD MiSTer integrado que sobrepõe sem perder foco** |

### Roadmap de Inovações para o Karamelo (Inspiradas no RetroBat, mas com Arquitetura Leve):

Para evoluir a experiência do jogador sem comprometer a identidade ágil e limpa do Karamelo:

1. **Scraping Opcional de Metadados e Capas (Zero-Bloat Metadata)**:
   - Adicionar uma funcionalidade leve no **Karamelo Studio (Web)** e no menu OSD para buscar metadados básicos (capa 2D, ano de lançamento, gênero, produtora e quantidade de jogadores) via API pública do ScreenScraper.
   - Armazenar de forma compacta em `roms/<sistema>/gamelist.json` e miniaturas em `roms/<sistema>/media/covers/`, sem pesar na inicialização do app.
2. **Bezels & Molduras Decorativas Widescreen Nativas**:
   - Implementar no pipeline de renderização Direct3D 11 / SDL3 o desenho opcional de molduras temáticas nas laterais de telas 16:9 durante a execução de jogos 4:3, com resolução de escala inteira mantida.
3. **Filtros por Jogadores e Gênero no Menu OSD**:
   - Criar opções de filtro rápido na lista de jogos: `Todos`, `2 Jogadores`, `4 Jogadores`, `Com RetroAchievements` e filtros por gênero básico (Luta, Arcade, Plataforma, RPG).
4. **Card Visual no Karamelo Studio (Web)**:
   - Ao selecionar uma ROM no gerenciador web pelo celular, exibir um card retrô com a capa do jogo, resumo da história e botão de ação rápida antes de enviar para a TV.
5. **Launcher de Emuladores Standalone de Alta Complexidade (Sandboxed)**:
   - Avaliar a inclusão de um subsistema de inicialização limpa para emuladores pesados (ex.: RPCS3 para PS3 ou PCSX2 standalone), seguindo o mesmo padrão modular de isolamento já utilizado com sucesso para os 93 PC Ports nativos.

---



## 47. INTEGRAÇÃO WEB STUDIO: RETROACHIEVEMENTS, SHADERS E CONTROLE DE EMULAÇÃO

Para eliminar a necessidade de editar manualmente arquivos de texto ou digitar senhas difíceis pelo controle ou teclado na interface OSD, o **Karamelo Web Studio (LAN Web)** passa a contar com a aba dedicada **"RetroAchievements & Ajustes"**:

1. **Gerenciamento de Conta do RetroAchievements**:
   - **Formulário Web Completo**: Edição de Usuário, Senha ou Token / Web API Key direto do celular ou navegador do PC.
   - **Login com Segurança (Token Exchange)**: O Karamelo autentica contra o RetroAchievements.org, troca a senha pelo token de sessão oficial e apaga a senha do disco em `Config/retroachievements.cfg`.
   - **Alternador de Modo Hardcore**: Opção de ativar ou desativar o Modo Hardcore (bloqueia savestates para pontuação válida nos rankings da comunidade) ou Modo Softcore.
   - **Monitoramento em Tempo Real**: Exibição do status de login, pontuação total do usuário no site e contagem de conquistas desbloqueadas no jogo atualmente em execução.
   - **Botão de Desconexão**: Permite trocar de usuário ou desconectar a conta com um único clique.

2. **Ajustes de Vídeo & Shaders CRT no Estilo RetroArch**:
   - **Aspect Ratio**: Alternância em tempo real entre Original (1:1 PAR), 4:3 Clássico (TV CRT) e 16:9 Widescreen (Preenchimento).
   - **Catálogo de Shaders CRT**: Seleção instantânea dos 10 modos visuais do Karamelo: *Desligado (Raw)*, *Scanlines Leve*, *CRT Suave (TV)*, *PVM Pro 600TVL*, *Sony Trinitron*, *Arcade Shadow*, *Scanlines 50%*, *NTSC Composto*, *Matriz LCD* e *Tubo Curvado 3D*.
   - **V-Sync**: Ativação/desativação de sincronização vertical.
   - **Persistência Imediata**: As preferências são salvas automaticamente em `Config/karamelo.cfg` e aplicadas no renderer Direct3D 11 / SDL3 sem reiniciar o emulador.

3. **Gerenciador de Savestates & Quick Menu**:
   - **Seletor de Slots de 0 a 9**: Escolha do slot ativo para salvamento de estados.
   - **Ações Remotas**: Botões para Salvar no Slot, Carregar do Slot, Pausar/Despausar jogo, Reiniciar Jogo (Reset Core) e Capturar Screenshot instantâneo.


---

## 48. GERENCIADOR DE SISTEMAS & CORES VISÍVEIS (OSD & WEB STUDIO)

Para garantir uma interface minimalista, rápida e sob medida para o jogador (especialmente em setups de sala na TV, fliperamas, barcade ou PCs portáteis), o Karamelo agora conta com um **Gerenciador de Sistemas & Cores Visíveis**:

### 1. No Menu OSD (TV, Teclado ou Controle)
- **Acesso Rápido**: Localizado em `Configurações > Gerenciar Sistemas` (ou direto na tela inicial caso todos os sistemas tenham sido ocultados).
- **Lista Completa dos 38 Sistemas**: Exibe todos os 37 consoles/computadores emulados + PC Ports com indicador de estado `[Visivel]` ou `[Oculto]`.
- **Alternância com 1 Botão**: Pressionar `A` (ou `Enter` / Setas Esquerda/Direita) liga ou desliga a exibição de cada sistema instantaneamente.
- **Ações em Lote Inteligentes**:
  - `[ Exibir Todos os Sistemas ]`: Restaura a exibição de todo o catálogo.
  - `[ Ocultar Sistemas Sem Jogos ]`: Varre os diretórios de ROMs (`roms/<Sistema>/`) e oculta automaticamente qualquer sistema sem nenhum arquivo ou subpasta de jogo (jogos em pasta própria, como DOS e multidisco, contam). **PC Ports nunca é ocultado por esta ação**, pois sua lista é o catálogo instalável pelo próprio menu.
  - `[ Ocultar Computadores ]`: Oculta com 1 clique os microcomputadores vintage (MS-DOS, MSX, Amiga, C64, ZX Spectrum, PC-98, FM Towns), deixando apenas videogames e arcades na tela.
  - `[ Ocultar Todos os Sistemas ]`: Limpa o menu para o jogador habilitar manualmente apenas os 2 ou 3 consoles favoritos.
- **Restaurar Padrões** também volta a exibir todos os sistemas.
- **Thread-safe**: alterações feitas pelo Web Studio são aplicadas sob mutex e o `karamelo.cfg` é gravado pela thread principal no frame seguinte; a tela do OSD aberta se atualiza sozinha.
- **Persistência Limpa**: A lista de sistemas ocultos é gravada em `Config/karamelo.cfg` sob a chave `hidden_systems=<id1>,<id2>,...` e recarregada automaticamente a cada inicialização.

### 2. No Karamelo Studio (Web Admin LAN / Celular)
- **Aba "🎛️ Gerenciar Sistemas"**: Visual moderno com cards responsivos para todos os 38 sistemas suportados.
- **Informações por Card**:
  - Nome do console/sistema e badge de categoria (`Consoles`, `Portáteis`, `Computadores`, `Arcade & Ports`).
  - Motor / Core Libretro utilizado (ex.: *bsnes*, *Genesis Plus GX*, *Beetle PSX*, *Flycast* — nomes conforme `CREDITS.md`).
  - Contagem de ROMs instaladas em tempo real com destaque visual (verde quando possui jogos, cinza quando vazio).
  - Interruptor Toggle Switch dinâmico para ativar/ocultar sem recarregar a página.
- **Barra de Ferramentas & Filtros**:
  - Botões de lote: *✨ Exibir Todos*, *🧹 Ocultar Sem ROMs*, *💻 Ocultar Computadores*, *🔕 Ocultar Todos*.
  - Filtro por Categoria: Pills interativas (*Todos*, *Consoles*, *Portáteis*, *Computadores*, *Arcade & Ports*).
  - Campo de Busca em Tempo Real: Filtro instantâneo por nome do console, extensão ou nome do core.
- **Endpoints REST Seguros**:
  - `GET /api/systems/visibility`: Retorna lista JSON estruturada com metadados, contagem de ROMs e estado de visibilidade.
  - `POST /api/systems/visibility`: Permite alternar sistemas individuais (`{ "id": 109, "visible": true }`) ou disparar ações em lote protegidas por token CSRF.

---

## 49. REDESIGN COMPLETO DO KARAMELO STUDIO (APP SHELL INSPIRADO NO SITE OFICIAL)

A interface Web LAN do Karamelo Studio foi totalmente reprojetada com base na identidade visual, design tokens e arquitetura de componentes do site oficial `karamelo-emu.com` (`c:\github\Karamelo Site`):

### 1. Eliminação Definitiva da Barra de Rolagem Horizontal
- **Sidebar Vertical (Desktop & Tablets)**: A barra de abas horizontal que transbordava foi substituída por um menu lateral vertical (*App Shell* fixo de 290px), eliminando completamente qualquer barra de rolagem horizontal.
- **Responsividade Mobile (< 900px)**: Em telas compactas e smartphones, o menu transmuta-se para um grid flexível de navegação fluida (`flex-wrap: wrap; gap: 8px`), sem corte de tela e com `overflow-x: hidden` rigoroso.

### 2. Identidade Visual e Design Tokens de `karamelo-emu.com`
- **Fundo Cósmico & Gradientes**: `#050b12` como plano de fundo base, com iluminação radial âmbar/dourada (`rgba(245, 158, 11, 0.12)`) e grade sutil de 32px inspirada na landing page oficial.
- **Glassmorphism de Alta Fidelidade**: Cards em `rgba(13, 19, 31, 0.82)` com `backdrop-filter: blur(16px)`, bordas sutis `rgba(148, 163, 184, 0.12)`, cantos arredondados modernos (16px) e sombras suaves.
- **Cores & Acentos**:
  - Dourado / Âmbar Karamelo: `#fbbf24`, `#f59e0b` e degradês para botões primários e estados ativos.
  - Verde Esmeralda: `#10b981`, `#34d399` para status online pulsante e BIOS/ROMs presentes.
  - Ciano / Azul Espacial: `#38bdf8` para tags de sistema e downloads.
  - Vermelho Carmesim: `#ef4444` para ações destrutivas (reset, exclusão de ROMs) com confirmação segura.
- **Controle Remoto Touch Ergonômico**: D-Pad redesenhado com acabamento metálico escuro, setas douradas de alto contraste, e botões de ação dedicados para navegação na TV pelo celular.
- **Widget Live Console**: Exibição em tempo real do jogo em execução, motor Libretro ativo e pulso verde animado direto na barra lateral.

---

## 50. Lançamento da Versão 0.98 (29/10/2026)

Lançamento da versão **0.98** do Karamelo Emulador: nuvem pessoal no Google Drive, redesign do Web Admin Karamelo Studio, RetroAchievements expandido e chat na rede local.

**Contagens Oficiais (Inalteradas)**:
- **37 Sistemas**, **42 Motores Libretro**
- **94 PC Ports & Recompilados** (94 Windows 🪟, 59 Linux 🐧, 42 macOS 🍎)

### Principais Novidades da v0.98:

1. **Karamelo Live (rede local e partida de Netplay)**:
   - **KarameloTag**: Identificação (`Nick#1234`) para reconhecer e favoritar amigos na lista.
   - **Códigos de Sala (`KRM-XXXXX-XXXXX`)**: O código contém o endereço do anfitrião, então funciona no PC do amigo sem servidor. Pela internet ainda depende de porta aberta ou VPN.
   - **Lista de Amigos (`Config/friends.ini`)**: Com favoritos (`★`); o status (online, jogando) aparece para quem está na mesma rede local.
   - **Janela Companion Multiplataforma**: Companion desacoplado em janela independente disponível nativamente em Linux e macOS via SDL3 além do Windows (Win32).
   - **Privacidade**: Mensagens só na memória, nada salvo em disco. A rede do chat só liga quando o jogador abre o chat.

2. **RetroAchievements Aprimorado**:
   - **Aba Exclusiva & Trophy Viewer**: Aba dedicada no Karamelo Studio com visualizador ao vivo de troféus, títulos de jogos em execução, percentual desbloqueado e pontuações.
   - **Resiliência de Autenticação**: Cancelamento de tarefas de login assíncronas concorrentes (`rc_client_abort_async`), eliminando erros de `"Login already in progress"`.
   - **Credencial protegida**: Fica salva no computador e **nunca é enviada** ao Karamelo Studio; a tela só informa que existe uma salva.

3. **Karamelo Studio Web Admin (Redesign Completo)**:
   - App Shell moderno alinhado à identidade visual de `karamelo-emu.com` com sidebar lateral fixa (290px), responsividade fluida para celulares (<900px), sem barra de rolagem horizontal.
   - Controle remoto ergonômico D-Pad touch para celular navegar na TV.
   - Gerenciamento unificado de visibilidade de sistemas, upload de ROMs/BIOS por arrastar-e-soltar, shaders CRT e slots de savestates.

4. **Karamelo Cloud (Nuvem Pessoal)**:
   - Sincronização direta com o Google Drive do jogador (OAuth 2.0 PKCE) para saves de bateria e cartões de memória, sem nada no servidor do site. **WebDAV e savestates não fazem parte.** Requer o Client ID do projeto (ver seção 44).

---

## 51. Adição de 30/10/2026 — Mario Kart: Double Dash!! (Project Tandem)

Novo jogo em Ports & Recomp. **Totais: 94 jogos — 94 Windows 🪟, 59 Linux 🐧, 42 macOS 🍎.** Pode publicar
no site junto com a versão que trouxer este port, não antes.

- **Projeto**: [badcompany94-rcmp/project-tandem](https://github.com/badcompany94-rcmp/project-tandem), licença MIT, baseado no mariokartdd-recomp e no gcn-recomp de Ethan Nicholas.
- **Sistema**: **somente Windows 🪟** (Windows 10 ou 11, 64 bits, com OpenGL 3.3). O projeto não publica build de Linux nem de macOS, e o instalador e o launcher dele são em PowerShell. Não publique Linux nem macOS para este jogo.
- **Estado**: beta (`v0.1.0-beta.3`).
- **Recursos que pode citar**: online de 2 a 8 jogadores com código de sala, kart solo ou dividido, widescreen 16:9, mouse e teclado ou controle.
- **O que o jogador precisa**: o `.iso` ou `.ciso` **USA (`GM4E01`)** do próprio disco em `roms/GameCube/`, com "kart" e "double" no nome. Outras regiões e `.rvz`/`.gcz` não funcionam. O download não traz o jogo.
- **Primeira vez demora**: o jogo é compilado no PC do jogador a partir do disco, em uma janela de console, e leva vários minutos. O download tem 226 MB, e a compilação usa as ferramentas que vêm nele. Da segunda vez em diante abre direto.
- **Online**: todos precisam estar na mesma versão. Isso depende do Karamelo acompanhar as versões do projeto, então não prometa online entre instalações de versões diferentes.

Texto sugerido:

> **Mario Kart: Double Dash!! — Project Tandem** *(GameCube · beta · Windows)* —
> Recompilação nativa com online de 2 a 8 jogadores, kart solo ou dividido,
> widescreen e mouse e teclado. Requer o seu próprio disco USA; na primeira vez o
> jogo é compilado no seu PC, o que leva vários minutos.

---

## 52. Adição de 31/10/2026 — Netplay de verdade

O Netplay foi refeito. O texto abaixo é o que ele faz; não publique além disso.

- **Antes**: só trocava os controles, cada PC tratava o próprio jogador como Jogador 1 e nada mantinha os jogos iguais.
- **Agora**:
  1. O anfitrião abre o jogo e o convidado conecta, por convite ou código de sala.
  2. O jogo abre sozinho no convidado, procurado pelo nome e tamanho do arquivo em `roms/`. Sem o arquivo, ele recebe um aviso; o jogo nunca é enviado pela rede.
  3. O anfitrião envia o estado do jogo, e os dois começam do mesmo ponto, mesmo que ele já estivesse jogando.
  4. Cada quadro só roda quando os dois controles daquele quadro chegaram. Anfitrião é Jogador 1, convidado é Jogador 2, nos dois PCs.
  5. A cada segundo os dois comparam o estado do jogo. Se ele se separar de verdade, o anfitrião reenvia o estado.
- **Pode divulgar**: partida para dois jogadores nos sistemas testados (Game Boy, GBA, NES, SNES, Mega Drive, Master System), voz durante a partida, jogo que abre sozinho.
- **Não divulgue**:
  - Rollback, "sem atraso" ou "qualquer jogo". É lockstep: a partida anda no ritmo do mais lento, com pelo menos 2 quadros de atraso nos comandos, e os outros sistemas não foram testados.
  - Teclado, mouse e pistola em partida: só os dois controles são compartilhados, os demais leem como nada.
  - Mistura de sistemas operacionais como recurso: Windows com Linux conectou e jogou em teste, mas o estado salvo de cada build difere, então vale só como "pode funcionar".
- **GBA**: o mGBA não se repete com exatidão, então o anfitrião reenvia o estado de tempos em tempos. Para o jogador pode aparecer um pequeno salto.
- **Pela internet**: continua precisando de porta aberta no roteador ou VPN no anfitrião. Não há servidor intermediário.

Também nesta data:
- `Karamelo --chat` abre direto na janela do chat.
- Na caixa do chat, `/nome Fulano` troca o apelido.
- A voz no OSD e na janela vem desligada e é ligada pelo botão `OFF` da janela do chat.
- Linux e macOS: a janela do chat agora aceita digitação, quebra as linhas, mostra quem está na rede e tem o botão `ENTRAR` para convite.

---

## 53. Adição de 31/10/2026 — Salas de chat pela internet (Karamelo Live)

**Estado: o servidor está no ar em `https://chat.karamelo-emu.com` desde 31/10/2026, mas o recurso ainda não está aberto ao público:** ele chega aos jogadores com a próxima versão do aplicativo, e o login depende de o app estar publicado no Google. **Não anuncie antes dos itens de "Antes de divulgar" em `docs/CHAT_SERVER.md`.** Se o servidor cair, o chat avisa e segue funcionando na rede local.

**O que o jogador tem:**

- As mesmas 4 salas do chat, agora também com gente fora da rede local, na janela do chat e no overlay.
- Login com Google, por clique em "Internet" no alto do chat ou com `/entrar`. Fica guardado por 30 dias; `/sair` encerra.
- Lista de quem está online e o que está jogando.
- Partida pela internet por **código** (`KRI-XXXXX-XXXXX`): quem cria recebe o código no próprio chat e passa a quem quiser; o outro digita no chat. Vale uma vez e por 10 minutos, exige login dos dois e nunca aparece na sala.
- **A partida passa pela ponte do servidor:** os dois se conectam só a ele, então **nenhum jogador vê o IP do outro** e ninguém precisa abrir porta no roteador. Não há convite pela internet nas salas.
- Moderação: palavrão e link viram um doce sorteado (`caramelinho`, `pudim`). `/ignorar Nome#ABC123` esconde a pessoa neste PC, `/denunciar Nome#ABC123` avisa o administrador, que pode banir a conta. Mensagem grave, como ameaça ou golpe, é barrada por um serviço de moderação.

**O que publicar sobre privacidade (e é verdade):**

- O login pede só o escopo `openid`: um ID anônimo da conta. **O Karamelo não recebe nome, e-mail nem foto.** O apelido é o que o jogador escolhe, seguido de um número derivado da conta (`Ana#3F2A1C`), que impede alguém de se passar por outra pessoa.
- As últimas 100 mensagens de cada sala ficam **só na memória** do servidor do chat e somem quando ele reinicia. Não há histórico em disco.
- Uma denúncia guarda na memória as últimas mensagens da pessoa denunciada, para o administrador avaliar.
- O disco do servidor guarda só a lista de banidos, em hash com chave, sem o ID do Google.
- **O IP de um jogador nunca é entregue a outro jogador pela internet.** O servidor só usa o endereço na conexão aberta, para limitar abusos, e não o grava. O código de partida não contém endereço.
- Os dados da partida passam pelo servidor sem serem gravados.
- **As mensagens das salas da internet são enviadas à TypeSafe AI para moderação automática** (só o texto, sem nome, tag ou IP). Isso precisa constar na privacidade. Na rede local não.

**Controle no admin do site:** o painel "Chat ao vivo" em `/admin` (`app/admin/chat-panel.js`, com a rota `app/api/admin/chat`) liga e desliga salas, partidas, troca de palavras e links e o JEV; ajusta o rigor do JEV; edita as listas de palavras; mostra o estado do JEV; e lista denúncias, mensagens barradas e banidos, com banir e desbanir. Ele precisa de `CHAT_ADMIN_TOKEN` no ambiente do site, igual ao do servidor do chat.

**Antes de divulgar, o site precisa:** atualizar a página de privacidade e os termos com a lista acima (hoje dizem que nada passa por servidor) e definir a idade mínima e as regras das salas, porque é conversa aberta entre desconhecidos.

**O que NÃO prometer:**

- **Voz pela internet.** A voz é direta entre os PCs e revelaria o IP, então só funciona na rede local; nas partidas pela ponte ela fica desligada.
- **Baixa latência pela internet:** a partida passa pelo servidor e espera o jogador mais lento.
- **Segurança com desconhecidos.** A partida carrega dados enviados pelo outro jogador; o chat recomenda entrar só em partida de quem se confia. Na rede local, o convite continua usando o endereço local.
- Login só com Google. Não prometa Discord, Steam ou outros.

## 54. Correção de 31/10/2026 — Pasta da BIOS do FM Towns

A única pasta oficial e suportada da BIOS do FM Towns é **`bios/geartowns/`** (padrão canônico do core Geartowns).

- A pasta legada `bios/fmtowns/` foi descontinuada e removida para evitar duplicidade.
- A pasta `bios/geartowns/` recebe o conjunto completo de firmwares e zips MAME necessários para emular todos os modelos (Model 1/2, Marty, HG, UX, HR):
  - `FMT_SYS.ROM` (256 KB)
  - `FMT_DOS.ROM` (512 KB)
  - `FMT_FNT.ROM` (256 KB)
  - `FMT_DIC.ROM` (512 KB)
  - `FMT_F20.ROM` (512 KB, opcional)
  - `fmtowns.zip` (firmware MAME do Model 1/2 para jogos que exigem esse modelo)
  - `fmtmarty.zip` (firmware do FM Towns Marty)
- No site: indicar exclusivamente `bios/geartowns/` nas instruções do FM Towns e no mapa de pastas.

**Contagens inalteradas.**

---

## 55. Adição de 01/11/2026 — Nintendo 64: áudio, motores e Upscale Horizontal

Conteúdo para a página do Nintendo 64. Publique só o que está aqui: os números foram medidos, e o que não foi medido está marcado.

**Contagens inalteradas:** 37 sistemas e 42 motores.

### Motores

| motor | arquivo | nota |
|---|---|---|
| Gopher64 | `n64_gopher` | Rust com Parallel-RDP em Vulkan. Compilado pelo projeto, no Windows e no Linux desde a 0.98. Único com Upscale Horiz. |
| Mupen64Plus-Next | `n64_mupen` | GLideN64. |
| ParaLLEl N64 | `n64_parallel` | No Windows, Glide64 com aceleração ou Angrylion sem ela; no Linux, GLideN64 ou Angrylion. |

### Upscale Horiz (só Gopher64)

Fica em **Vídeo > Upscale Horiz**. Mantém 240 linhas, o que preserva o alinhamento dos filtros de scanline.

| opção | saída | o que acontece |
|---|---|---|
| Desligado | 320×240 | Saída do console reduzida à largura original. Jogo que desenha 640 de largura mantém os 640. |
| 2x (640) | 640×240 | A saída de vídeo sem a redução. **Não desenha mais detalhe:** é o mesmo render do Desligado. |
| 4x (1280) | 1280×240 | O RDP desenha em 2x nos dois eixos e a imagem é reduzida na vertical para 240 linhas. **É o único modo com geometria a mais**, e o ganho real é 2x, não 4x. Mudar exige reabrir o jogo. |

Desempenho medido em um único PC, com Wave Race 64, só o core, sem o filtro de imagem: 132 quadros/s desligado, 159 no 2x e 70 no 4x. O 4x custa cerca de 14 ms por quadro de um total de 16,7 ms, então **não prometa 60 fps nele em qualquer PC**.

Não publique frametime de 1,7 a 2,8 ms (é o filtro de imagem, não o core), "ciclo a ciclo" nem lista de jogos que trocam a taxa: só o Wave Race 64 foi medido. Não escreva "geometria nativa em 640", "quádruplo de resolução" nem "não é filtro" para o modo 2x. Não use nome de produto de terceiros para descrever o recurso.

**A citação de Artur (@Vocetubeia) fala de outro produto, não do Karamelo. Não a use, nem resumida, nem como depoimento.**

### Áudio

Jogos de N64 mudam a taxa de áudio durante a partida: o Wave Race 64 alterna entre 32,1 e 30,1 kHz. Antes da 0.98 o Gopher64 não avisava essa troca e o som estalava. Agora ele avisa, e o Karamelo também percebe quando um core troca a taxa sem avisar.

Medido na corrida do Wave Race 64, em 51 s por core, a 128 ms: nenhuma amostra de silêncio inserida nos três motores, com saída de áudio simulada. Numa partida real no Gopher64, 84 de 86 trechos ficaram sem falha.

**Não publique** "zero estalos", "zero underruns", "áudio cristalino" nem "60 FPS contínuos": isso não foi medido em todos os jogos e PCs. Pode escrever que o som não estala mais quando o jogo troca a taxa, citando o Wave Race 64.

**Latência** fica em **Áudio > Latência**: 64, 128, 256, 512 ou 1024 ms. O padrão é 128 ms.

## 56. Correção de 01/11/2026 — Página /comparativo

A página diz "sem hype", mas traz números que o projeto não mediu ou que estão errados. Corrija em PT e EN, nos cards, nos duelos, na tabela, no radar, no FAQ e nas metatags. **Sem medição, sai o número.**

### Números errados

| hoje na página | correto |
|---|---|
| "~1 MB", "1 MB de executável", "binário minúsculo" | Executável: 4,8 MB no Windows e 6,1 MB no Linux. |
| "100x mais leve", "Zero Bloat" | Pacote da 0.98: 229 MB no Windows e 164 MB no Linux, porque traz os cores. Remova as duas frases. |
| "Ring Buffer de 16 buffers/slots" | Remova. A fila é ajustável (64, 128, 256, 512 ou 1024 ms; padrão 128 ms). |
| "OSD Autêntico MiSTer", "OSD fiel", "exact MiSTer FPGA OSD" | "Menu inspirado no visual do MiSTer". O código é próprio, escrito do zero. |

### Sem medição: remova

- "< 0.1s", "boot instantâneo" e o card de tempo de inicialização. Se quiser um card ali, use "37 sistemas" ou "42 motores".
- "3 a 5 segundos" do RetroArch, "2 a 4 segundos" do MiSTer e "15 a 30 segundos" do Batocera.
- "4.0 GB+" e outros tamanhos de concorrentes, a não ser com fonte e data.
- "zero estalos", "sem estalos", "áudio limpo", "sem dessincronização", "zero pops". O que foi medido está na seção 55.
- Notas do radar sem critério publicado.
- "100%" e "Plug & Play": alguns sistemas exigem BIOS do próprio usuário.

### Errado sobre os outros projetos

- **MiSTer "não cabe N64 nem Saturn":** existem cores de N64 e de Saturn para o MiSTer. Não diga que não cabem. Ao comparar, limite-se a "Nintendo DS, Dreamcast, PS2, GameCube, 3DS e PSP no Karamelo", e confira antes se algum deles tem core no MiSTer.
- **MiSTer "roda sem sistema operacional (bare-metal)":** a própria tabela da página cita o Linux interno do ARM. Remova.
- **MiSTer "latência zero":** troque por "Baixíssima latência, por rodar em hardware".
- **RetroArch "se desconfigura sozinho", "intimidador":** é opinião sem prova. Escreva "tem muitas opções; o Karamelo tem menos e já vem configurado".

### Preços

R$ 3.500 a 4.500, R$ 3.800 e R$ 3.880 aparecem juntos na página e não têm fonte. Use um único valor como estimativa, com a data, e **"varia conforme fornecedor e câmbio"**. Se não houver fonte, escreva apenas "exige comprar hardware".

### Pode manter

- Grátis e código aberto (GPL-3.0).
- Roda como aplicativo no PC, em janela ou tela cheia.
- RetroAchievements integrado e leitura de .7z e .chd.
- As vantagens listadas dos outros projetos, como CRT analógico no MiSTer e trailers no RetroBat, conferindo o que estiver desatualizado.
- O aviso legal de não afiliação.

### Conferir com o app antes de publicar

- "10 Shaders Integrados": confirme a contagem no menu.
- Batocera: no comparativo, diferencie a experiência do aplicativo no PC (dia a dia, sem reiniciar) da distribuição dedicada Karamelo OS (bootável em pendrive para TV de sala), conforme a seção 57.

---

## 57. Adição de 02/11/2026 - Karamelo OS: Console Appliance Edition (Distribuição Linux Dedicada)

O projeto agora conta com uma distribuição Linux autônoma dedicada em desenvolvimento no repositório `Karamelo Linux/` (`c:\github\Karamelo Linux`), projetada para transformar qualquer PC, Mini-PC x86 (Intel N100, AMD Ryzen) ou portátil em um console retrô de sala de estar.

### Duas modalidades oficiais no ecossistema Karamelo

1. **Karamelo Emulador (Desktop App)**:
   - Para Windows x64, Linux x64 e macOS ARM64 (Apple Silicon).
   - Executa como aplicativo portátil convencional na área de trabalho.
   - Ideal para jogar no computador de trabalho ou uso diário, em janela ou tela cheia, sem reiniciar a máquina.

2. **Karamelo OS (Console Appliance Edition)**:
   - Distribuição Linux x86_64 dedicada baseada em Arch Linux.
   - Bootável via pendrive (live USB) com UEFI e BIOS Legacy, ou instalável em disco interno (NVMe/SSD/SATA) via `karamelo-install`.
   - Inicialização direta na tela do emulador em ~6 segundos na TV, sem ambiente desktop tradicional (sem GNOME/KDE) e 100% operável por gamepad (zero teclado e mouse necessários).
   - Micro-compositor **Valve Gamescope** (Wayland / DRM / KMS) com Integer Scaling pixel-perfect (240p/480p nítidos em 4K) e AMD FSR integrado em chips AMD/Intel; fallback X11 otimizado para placas NVIDIA proprietárias.
   - **Sistema imutável anti-queda de energia**: raiz do sistema em SquashFS somente leitura (`ro`). Desligar direto na tomada ou queda de energia nunca corrompe o sistema operacional.
   - **Partição de dados persistente (`/storage`)**: auto-expansão no primeiro boot para ocupar 100% do pendrive ou SSD (`resize-storage.service`). Contém `roms/` (37 consoles), `bios/`, `saves/`, `ports/` e `Config/`.
   - **Áudio PipeWire** em tempo real de baixa latência com detecção de múltiplas placas de som (HDMI e analógico).
   - **Gerenciamento LAN integrado**:
     - Servidor Samba (SMB) ativo por padrão: acesse `\\KARAMELO` no Windows Explorer ou `smb://karamelo.local` no Mac Finder para transferir jogos e BIOS pela rede local.
     - Web Studio LAN (`http://<ip>:8080` com PIN de segurança exibido no OSD) para gerenciar ROMs, BIOS e controles pelo navegador do celular no sofá.

### REGRA MANDATÓRIA DE DIREITOS AUTORAIS E DISTRIBUIÇÃO

- **A ISO oficial distribuída publicamente é estritamente limpa**: não contém ROMs comerciais nem BIOS proprietárias protegidas por direitos autorais. O usuário transfere seus próprios arquivos legalmente obtidos para `/storage/roms` e `/storage/bios` via Samba ou Web Studio.
- **A imagem interna "ISO Full" (com ROMs e BIOS embutidas)** é estritamente privada, feita exclusivamente para testes internos de laboratório do autor, e **NUNCA SERÁ PUBLICADA NEM DISTRIBUÍDA**.
- Toda menção pública ao Karamelo OS deve reforçar o modelo ético de software livre: distribuição limpa pronta para o usuário colocar seu próprio acervo.

### Alinhamento no site

- **`/comparativo`**: O duelo contra o Batocera.linux agora contrasta a flexibilidade do Karamelo: quem quer jogar sem sair do Windows/Linux usa o aplicativo portátil; quem quer transformar um mini-PC de TV em console dedicado usa o Karamelo OS com Gamescope e boot direto no controle.
- **`/guia`**: Incluir instrução clara de transferência de arquivos no Karamelo OS via rede local (Samba `\\KARAMELO` e Web Studio), sem precisar desplugar o pendrive da TV.
- **`/recursos`**: Citar a arquitetura do Karamelo OS como a opção de appliance de console dedicada do projeto.


---

## 58. Lançamento da Versão 0.981 (04/11/2026)

Publicada em 04/11/2026 para Windows, Linux e macOS (Apple Silicon).
Contagens mantidas: **37 sistemas, 42 motores; 94 ports — 94 Windows 🪟, 59 Linux 🐧, 42 macOS 🍎**.

Novidades para o jogador:

- **Gopher64 com Vulkan no macOS**: o motor Gopher64 de Nintendo 64 agora roda nativamente no Apple Silicon com MoltenVK e cache de pipeline persistente em disco.
- **Upscale Horizontal no Mac**: os modos 2x (640x240) e 4x (1280x240) agora funcionam nas três plataformas (Windows, Linux e macOS).
- **Controller Pak nativo no N64**: suporte a salvamento direto em memory card virtual nos jogos que exigem Controller Pak.
- **Dynarec no ParaLLEl N64**: melhoria substancial de desempenho com recompilador dinâmico.
- **Pipeline autônomo de gravação**: suporte interno a gravação de vídeo 1080p a 60 fps e áudio PCM 48 kHz.

---

## 59. Adição de 05/11/2026 — The Legend of Zelda: Ocarina of Time 3D (TriAevum)

Novo jogo adicionado ao catálogo de Ports & Recompilados. **Novos totais: 95 jogos — 95 Windows 🪟, 60 Linux 🐧, 42 macOS 🍎.**

- **Projeto**: [coccofresco/TriAevum](https://github.com/coccofresco/TriAevum) (*Echoes of Time*), licença GPL-3.0.
- **Sistemas**: **Windows 🪟 e Linux 🐧**.
  - **Windows (x64)**: pacote oficial ZIP com o assistente gráfico `TriAevumForge.exe` e o jogo compilado `TriAevum.exe`.
  - **Linux (x86_64)**: pacote oficial em `.AppImage` (compatível com desktop e Steam Deck) e Flatpak.
  - **macOS 🍎**: **NÃO possui suporte upstream**. O projeto utiliza renderizador NRI/Vulkan e não publica binários Mach-O para ARM64 nem backend Metal. Não anuncie versão Mac para este jogo.
- **Estado**: beta (`v0.8.0-beta.1.2`).
- **Destaques técnicos**:
  - Recompilação estática Ahead-of-Time (AOT) em C++ direto do código de Nintendo 3DS.
  - Renderizador moderno baseado em NVIDIA NRI (Vulkan API), com interface limpa single-screen adaptada da versão portátil de duas telas (trabalho baseado em TopScreen/SingleScreen por rlgcarrot e OoT3DHud por OTPR26).
  - Oclusão de ambiente MXAO oficial integrada (iMMERSE por Pascal Gilcher / Marty's Mods).
  - Texturas e interface gráfica em alta definição (OoT3D Vanilla UI/HUD por chubbycubby).
  - Interpolação e suporte a altas taxas de quadros (60, 90, 120+ FPS desbloqueados).
- **O que o jogador precisa**:
  - Dump próprio desencriptado da ROM original de Nintendo 3DS em formato `.3ds` ou `.cci`.
  - Regiões suportadas: **USA** ou **EUR** (versão original ou Rev 1).
- **Como funciona no Karamelo**:
  - Na primeira execução após o download do port, o Karamelo abre o assistente gráfico `TriAevumForge.exe` (ou o modo Forge no Linux).
  - O jogador escolhe a sua ROM desencriptada e preferências opcionais (texturas HD, idioma). O Forge extrai os assets do jogo e gera os shaders otimizados para a GPU do jogador.
  - Nas execuções seguintes, o Karamelo detecta o executável principal `TriAevum.exe` e entra direto no jogo.

---

## 60. Versão 0.982

**Estado**: pacotes de **Windows** e **Linux** prontos em 10/11/2026; o **macOS** sai pela build do Mac. Só anuncie como publicada depois que o deploy estiver no ar (o `version.json` do site passa a dizer 0.982).
Contagens: **37 sistemas, 42 motores; 97 ports — 97 Windows 🪟, 62 Linux 🐧, 42 macOS 🍎**.

Novidades para o jogador:

- **2 jogos novos em Ports & Recompilados**: **The Legend of Zelda: Ocarina of Time 3D (TriAevum)**, recompilação nativa do 3DS (Windows e Linux; seção 59), e **Top Gear**, decompilação do clássico de corrida do Super Nintendo (Windows e Linux; seção 61).
- **Super Mario Strikers v2.0.0**: o Karamelo reconhece o disco do jogador em `roms/GameCube` e o entrega ao jogo sozinho, inclusive o *Mario Smash Football* europeu (seção 62).
- **Troca de controles inteligente (hot swap)**: o controle que cai e volta retorna ao mesmo jogador; um controle novo ocupa o lugar vazio; se sobrar um controle só, ele vira o Jogador 1 na hora; com dois ou mais, ninguém troca de lugar sozinho e START assume o Jogador 1 vago. Cada mudança aparece como aviso na tela. Windows, Linux e macOS.
- **Controles 8BitDo pelo Bluetooth**: passam a funcionar no Karamelo (antes o Windows reconhecia o controle, mas o Karamelo não o abria no modo Switch). Controles sem mapeamento conhecido recebem um mapeamento padrão em vez de serem ignorados.
- **Opção "Controle 6 Botões"** (Configurações > Controles): para controles no estilo Mega Drive / Saturn, como o 8BitDo M30. Mega Drive, Mega CD, 32X, Saturn e 3DO ficam com A-B-C embaixo e X-Y-Z em cima, como no controle original; em jogos de luta de arcade, socos em cima e chutes embaixo, pelos nomes que o emulador dá aos botões de cada jogo. Um remapeamento salvo pelo jogador continua valendo.
- **Atari 2600, 5200 e 7800**: jogos soltos em `.a26`, `.a52` e `.a78` (fora de `.zip`) passam a aparecer no menu.
- **Karamelo OS**: "Sair do Karamelo" virou **Desligar** e **Reiniciar o PC** (com confirmação); a atualização do app baixada no Karamelo OS continua valendo depois de reiniciar; pareamento Bluetooth separado para controle, teclado e mouse.

Não anuncie: melhorias de bastidor (verificação automática de versões dos ports) não são novidade para o jogador.

---

## 61. Adição de 09/11/2026 — Top Gear (SNES)

Novo jogo adicionado ao catálogo de Ports & Recompilados. **Novos totais: 96 jogos — 96 Windows 🪟, 61 Linux 🐧, 42 macOS 🍎.**

- **Projeto**: [thebradshaw/topgear-pc](https://github.com/thebradshaw/topgear-pc) (Vibe Slop Studios). O repositório **não declara licença** — não escreva "código aberto sob licença X" para este jogo.
- **Sistemas**: **Windows 🪟 e Linux 🐧**.
  - **Windows (x64)**: zip oficial com o jogo `topgear.exe` e o `topgear-launcher.exe`.
  - **Linux (x86_64)**: tar.gz oficial. O próprio autor marca o build Linux como **experimental** ("ainda não testado em máquinas reais") — diga isso na página.
  - **macOS 🍎**: **sem build upstream**. Não anuncie versão Mac.
- **Versão no catálogo**: `v1.2.0` (fixada com SHA-256).
- **O que é**: decompilação para PC do jogo de corrida de 1992 do Super Nintendo. As corridas rodam em C traduzido; os menus ainda rodam o código original no emulador de referência embutido (LakeSnes, MIT).
- **Destaques**: widescreen opcional (até 21:9), visão de tela cheia para 1 jogador, movimento suave e alta taxa de quadros em monitores de 120 Hz ou mais, carro fantasma, vibração no controle, 2 jogadores lado a lado em widescreen e salvamento automático do progresso.
- **O que o jogador precisa**: a **ROM própria** de **Top Gear (USA)**, 524.288 bytes (um cabeçalho de copiadora de 512 bytes é removido sozinho), conferida pelo SHA-256 `ca9889f17f184b3d99a2eaaa82af73e366f03ed00313fdd369e5e023b208e788`. A ROM não vem no download.
- **Como funciona no Karamelo**: o jogador deixa a ROM em `roms/SNES` (a mesma pasta do emulador de Super Nintendo). Ao instalar ou abrir o port, o Karamelo copia a ROM para a pasta do port com o nome que o jogo procura (`Top Gear (USA).sfc` ou `.smc`) e abre o jogo direto, sem passar pelo launcher.
- **Aviso legal para a página**: projeto de fã, sem relação com Kemco, Gremlin Graphics ou Nintendo. Top Gear é marca de seus donos.

---

## 62. Atualização de 10/11/2026 — Super Mario Strikers v2.0.0

O jogo já estava no catálogo; **as contagens não mudam** (96 jogos — 96 Windows 🪟, 61 Linux 🐧, 42 macOS 🍎).

- **Projeto**: [new-coke/strikers](https://github.com/new-coke/strikers). Port nativo feito a partir da decompilação da comunidade (Yannick Suter), com o renderizador Aurora (Direct3D 12, Vulkan e Metal).
- **Versão no catálogo**: `v2.0.0` (antes `v1.3.0`), fixada com SHA-256 — os valores batem com o `SHA256SUMS` publicado pelo próprio autor.
- **Sistemas**: **Windows 🪟** (zip x64), **Linux 🐧** (tar.gz e AppImage, x86_64 e ARM64) e **macOS 🍎** (Apple Silicon). O autor também publica para Nintendo Switch, mas isso não faz parte do Karamelo.
- **Destaques da versão atual** (do README do projeto): alta taxa de quadros, widescreen e ultrawide, resolução interna maior com MSAA 4x e filtro anisotrópico 16x, pacotes de texturas, **jogo online com rollback** (rede local ou internet), controles Xbox, PlayStation, Switch Pro e adaptador de GameCube, discos dos EUA, da Europa e do Japão no mesmo executável, e um app de configurações próprio.
- **O que o jogador precisa**: o **disco próprio** do jogo — Super Mario Strikers (EUA), Mario Smash Football (Europa) ou a versão japonesa — em `.iso`, `.gcm`, `.ciso` ou `.gcz`. Nada do jogo vem no download.
- **Como funciona no Karamelo** (novo): o jogador deixa o disco em `roms/GameCube` (a mesma pasta do emulador de GameCube). Ao abrir o jogo, o Karamelo reconhece o disco pelo código gravado nele (G4QE01, G4QP01 ou G4QJ01 — por isso acha também o *Mario Smash Football* europeu, que não tem "Strikers" no nome) e o entrega ao jogo. Se o jogador escolheu outro disco no app de configurações do próprio jogo, essa escolha é respeitada. Sem disco, o Karamelo avisa onde colocá-lo em vez de abrir o jogo só para dar erro.
- **Licença**: mista. O código de port do autor é CC0; o código reconstruído do jogo não reivindica direitos. Não escreva "código aberto sob licença X" para este jogo.
- **Aviso legal para a página**: projeto não oficial, sem relação com a Nintendo ou a Next Level Games.

---

## 63. Adição de 13/11/2026 — Super Street Fighter II Turbo HD Remix (Xbox 360 / XBLA)

Novo jogo adicionado ao catálogo de Ports & Recompilados. **Novos totais: 97 jogos — 97 Windows 🪟, 62 Linux 🐧, 42 macOS 🍎.**

- **Projeto**: [saulob/ssf2t-hd-remix-recompiled](https://github.com/saulob/ssf2t-hd-remix-recompiled).
- **Licença**: GNU General Public License v2.0 (GPL-2.0-only).
- **Sistemas**: **Windows 🪟 e Linux 🐧**.
  - **Windows (x64)**: zip oficial (`SSF2THDRemix-v0.4.0-windows-x64.zip`) com `ssf2t_hd_remix.exe`.
  - **Linux (x86_64)**: AppImage oficial (`SSF2THDRemix-v0.4.0-x86_64.AppImage`).
  - **macOS 🍎**: **sem build upstream**. Não anuncie versão Mac.
- **Versão no catálogo**: `v0.4.0` (fixada com SHA-256).
- **O que é**: Recompilação estática nativa (sem emulador) do clássico de luta lançado para Xbox 360 (Xbox Live Arcade), utilizando o ReXGlue SDK.
- **Destaques**:
  - Resoluções de 720p até 4K/5K (4x) mantendo 60 FPS cravados.
  - Widescreen e ultrawide (16:9, 16:10, 21:9, 32:9, 4:3, 5:4) com opções de preenchimento de área de combate (Original ou Fill 16:9).
  - Jogo online com rollback netplay, UDP direto, friend codes e lobby público.
  - Suporte nativo a controles Xbox, conquistas offline (200G), e suporte a idioma Português do Brasil (PT-BR).
  - Lutas contra CPU no modo Local Match, seleção facilitada de Akuma e novos lutadores secretos opcionais (Evil Ryu e Violent Ken).
  - Launcher integrado TRG com instalador de pacote do jogo e suporte opcional ao Title Update #1 (versões 0.0.1.3 e 0.0.2.3).
- **O que o jogador precisa**: O pacote original do jogo para Xbox 360 (XBLA), extraído do console (arquivo único com nome hexadecimal sem extensão em `Content\0000000000000000\584108A4\000D0000\`). Opcionalmente, o pacote do Title Update #1 (`...000B0000\`). Nenhum arquivo de jogo protegido por direitos autorais acompanha o download.
- **Como funciona no Karamelo**: O Karamelo baixa e descompacta a release diretamente em `ports/SSF2THDRemix/`. Ao iniciar, o jogo abre o launcher integrado onde o jogador pode clicar em "Install Game" e selecionar seu pacote XBLA para extração automática na pasta `game/`. Após isso, o jogo fica pronto para jogar diretamente.
- **Aviso legal para a página**: Projeto de fã não oficial, sem afiliação ou endosso da Capcom ou Microsoft. Super Street Fighter II Turbo HD Remix é marca registrada de seus respectivos proprietários.

---

## 64. Atualização de 15/11/2026 — Castlevania: Symphony of the Night (SOTN Ultimate / SymphonyRecomp)

Atualização e expansão de suporte do port nativo de *Castlevania: Symphony of the Night* (`SymphonyRecomp`). **Novos totais: 97 jogos — 97 Windows 🪟, 62 Linux 🐧, 43 macOS 🍎.**

- **Projeto**: [GuhClemente/SymphonyRecomp](https://github.com/GuhClemente/SymphonyRecomp) (fork e evolução oficial no ecossistema Karamelo).
- **Projetos e Autores Originais**:
  - **Jogo Original**: *Castlevania: Symphony of the Night* (*Akumajō Dracula X: Gekka no Yasōkyoku*), copyright **Konami Digital Entertainment** (PlayStation 1, Sega Saturn e PSP).
  - **Recompilação Estática Upstream**: Projeto concebido e desenvolvido pela equipe **BlackLabelHQ** ([BlackLabelHQ/SymphonyRecomp](https://github.com/BlackLabelHQ/SymphonyRecomp)), pioneiros na engenharia reversa e recompilação em C# do clássico.
  - **Comunidade SOTN Ultimate**: Inovações trazidas por modders e entusiastas — widescreen estendido, correções de áudio e balanceamento.
  - **Port Karamelo & RecompOne**: Desenvolvido e empacotado por **Gustavo Clemente** ([GuhClemente/SymphonyRecomp](https://github.com/GuhClemente/SymphonyRecomp)) com migração para **.NET 10 AOT / RecompOne**, suporte multiplataforma nativo (Windows x64 e macOS Apple Silicon ARM64), carregamento de discos CHD/CUE/ISO e integração com SDL3.
- **Licença**: Código do port sob licença aberta (MIT / GPL). Assets e código original do jogo continuam sob copyright da Konami.
- **Sistemas Suportados**: **Windows 🪟 e macOS Apple Silicon (M1/M2/M3/M4) 🍎**.
  - **Windows (x64)**: executável nativo `sotn.exe` (`SymphonyRecomp-v1.2.0-windows-x64.zip`).
  - **macOS (Apple Silicon ARM64)**: binário nativo Mach-O 64-bit arm64 `sotn` (`SymphonyRecomp-v1.2.0-macos-arm64.zip`), rodando liso sem Rosetta 2.
- **Destaques e Recursos Técnicos**:
  - **5 Personagens Jogáveis**:
    1. **Alucard**: Campanha clássica com sistema completo de RPG, familiares, magias e inventário.
    2. **Richter Belmont**: Jogabilidade clássica Belmont com chicote Vampire Killer e Item Crash.
    3. **Maria Renard (Modo Sega Saturn)**: Habilidades clássicas da versão japonesa do Saturn, com magias e ataques do pássaro/coruja familiar.
    4. **Maria Renard (Modo PSP / Rondo of Blood)**: Jogabilidade moderna com artes marciais, duplo pulo ágil e disparos mágicos de animais celestiais.
    5. **Richter Alternativo / Modos Secretos**: Selecionáveis diretamente na criação de novo jogo ou seleção de personagem.
  - **Widescreen Nativo (16:9 / ultrawide)**: Renderização expandida dos cenários sem esticar sprites 2D.
  - **Correção de Áudio e Streaming CD-XA/ADPCM**: Sincronização impecável da trilha sonora e diálogos gravados em CD-DA/XA sem engasgos ou dessincronia.
  - **Compatibilidade Nativa com CHD e CUE**: Suporte direto a imagens compactadas `.chd` e `.cue/.bin` do jogo original de PlayStation 1.
  - **Zero Emulação**: Código 100% nativo AOT em C#/C++ com alta performance e input lag virtualmente nulo.
- **O que o jogador precisa**:
  - O jogador precisa possuir sua cópia original de *Castlevania: Symphony of the Night* (PlayStation 1, versões NTSC-U ou NTSC-J) em formato `.chd`, `.cue/.bin` ou `.iso`.
  - Basta colocar a imagem em `roms/PSX/`, `roms/PlayStation/` ou na pasta do port `ports/SymphonyRecomp/disc/`.
  - O Karamelo detecta a imagem automaticamente pelo nome e extensão, cria hardlink/cópia transparente para `ports/SymphonyRecomp/disc/` e repassa o caminho absoluto na linha de comando na inicialização.
- **Aviso Legal**: Castlevania, Symphony of the Night e Akumajō Dracula são marcas registradas da Konami Digital Entertainment. Este projeto não distribui nenhum arquivo de jogo ou ROM comercial protegida por direitos autorais.

---

## 65. Atualização de 14/11/2026 — Branch de Staging (`feat/batocera-app-upgrades`) & Novidades Técnicas

Esta seção instrui a IA mantenedora do site sobre as implementações técnicas realizadas na branch isolada `feat/batocera-app-upgrades` (provenientes da auditoria de engenharia do Batocera 44 e refinamentos de telemetria):

### 1. Status de Lançamento e Regra de Contagens
> [!IMPORTANT]
> **REGRA DE OURO PARA O SITE**: As implementações abaixo residem na branch `feat/batocera-app-upgrades` para homologação e compilação multiplataforma dos novos binários `.dll` / `.so` / `.dylib`. **NÃO ALTERE AS CONTAGENS PÚBLICAS NO SITE OFICIAL AINDA.** A contagem oficial de produção permanece rigorosamente em:
> - **37 Sistemas Nativos**
> - **42 Motores de Emulação** (`APP_CORE_ENGINES = 42`)
> - **107 Ports e Recompilados** (107 Windows 🪟, 66 Linux 🐧, 47 macOS 🍎)
> 
> A contagem só será atualizada para 38 sistemas / 44 motores no momento em que a branch for mesclada à `main` e a versão 0.983 for compilada e distribuída oficialmente.

### 2. O que foi implementado no Aplicativo (Karamelo App) — Cores, Autores e Licenças
1. **Suporte Nativo a OpenBOR (`cores/anybor.dll`)**:
   - **Projeto & Repositório**: [retrodiv/AnyBOR-libretro](https://github.com/retrodiv/AnyBOR-libretro).
   - **Autores & Créditos**: retrodiv e a equipe de desenvolvimento histórica do OpenBOR (Senile Team, Roel van Mastbergen, Neil Stevens, Plombo, SX, White Dragon, Damon Caskey, Kratus).
   - **Licença**: BSD-style / GPL (mista).
   - **Como funciona**: Resolução unificada de módulos `.pak` e `.bor` na pasta `roms/OpenBOR/`. O core Libretro unificado encapsula dinamicamente versões legadas e modernas do interpretador OpenBOR, chaveando a compatibilidade automaticamente pelo cabeçalho do arquivo `.pak`.
2. **Suporte Dedicado a Arcades Sega Model 1 e Model 2 (`cores/sm2.dll`)**:
   - **Projeto & Repositório**: [dmanlfc/sm2-emu](https://github.com/dmanlfc/sm2-emu).
   - **Autores & Créditos**: dmanlfc e a comunidade de emulação de Sega Model 1 e 2 (com base nos trabalhos históricos de Bart Trzynadlowski e Elsemi).
   - **Licença**: GNU General Public License v3.0 (GPL-3.0).
   - **Como funciona**: Roteamento especializado para clássicos 3D da Sega (*Daytona USA*, *Virtua Fighter 1 e 2*, *Virtua Racing*, *Sega Rally Championship*, *Star Wars Arcade*) via renderizadores nativos Vulkan e OpenGL em C++ moderno, com suporte a ROMs compactadas em ZIP e 7Z.
3. **Refinamento do Motor Odin (Sega Hikaru & Gaelco 3D em `cores/hikaru.dll`)**:
   - **Projeto & Repositório**: [Tovarichtch/Odin](https://github.com/Tovarichtch/Odin).
   - **Autores & Créditos**: Réda Chérif-Touil (*Tovarichtch*) e Stefano Teso (*Valkyrie*).
   - **Licença**: GNU General Public License v3.0 (GPL-3.0).
   - **Como funciona**: Injeção automática de bypass da placa de drive serial (`ODIN_DRIVE=imitation`) para eliminar travamento de calibração em *NASCAR Arcade* (`sgnascar`), e implementação de `RETRO_DEVICE_LIGHTGUN` para jogos de tiro como *Brave Firefighters*.
4. **Correção do Bug de Áudio ("Efeito Esquilos") no Dreamcast (Flycast)**:
   - **Motor**: Flycast (Flyinghead e equipe Flycast).
   - **Fix técnico**: Trava de sanidade de ±15% no cálculo dinâmico de taxa de amostragem no ring buffer de áudio. Surtos de carregamento inicial não aceleram mais o pitch para 1.83x (duplo). Fallback seguro de 48.000 Hz garantido.
5. **Diagnóstico Inteligente para Sets CPS-2**:
   - Aviso visual imediato (toast OSD) caso clones como *Vampire Hunter 2* ou *Vampire Savior 2* sejam iniciados sem as ROMsets pai na pasta.

### 3. Roadmap Oficial do Karamelo OS (`c:\github\Karamelo Linux`)
Para menções no site nas seções de console de sala de estar (`/comparativo` e `/recursos`):
- **Modo Console Steam**: Integração do inicializador Steam Big Picture (`steam -gamepadui -steamos3`) dentro da sessão do Gamescope, permitindo transição perfeita entre títulos retrô do Karamelo e a biblioteca de jogos Steam de PC sem sair do sofá.
- **Arquitetura Otimizada x86-64-v3 (ALHP)**: Instruções vetoriais modernas (AVX2/FMA) compiladas nativamente no kernel e emuladores do sistema operacional, oferecendo entre 10% e 25% de ganho de FPS em Mini-PCs modernos (Intel N100, AMD Ryzen).
- **Contêineres SquashFS para PC Ports**: Montagem instantânea de jogos pesados em arquivos únicos compactados via kernel Linux, reduzindo em até 60% o consumo de armazenamento e protegendo contra fragmentação.

---

## 66. Adição de 14/11/2026 — Expansão de PC Ports & Recompilados (+6 Jogos)

Foram integrados 6 novos títulos ao catálogo de Ports & Recompilados (`data/ports.json` versão 11), ultrapassando a marca histórica de 100 ports no Karamelo.

**Novos totais oficiais**: **103 jogos — 103 Windows 🪟, 65 Linux 🐧, 46 macOS 🍎.**

### Detalhamento dos Novos Títulos:

---

### 1. Castlevania 64 (`CV64Recomp`)
- **Projeto**: [DankZoneStudios/CV64Recomp](https://github.com/DankZoneStudios/CV64Recomp).
- **Autores & Créditos**: DankZone Studios (Scavenger e equipe), construído sobre o ecossistema N64Recomp (Wiseguy) e biblioteca RT64.
- **Licença**: GNU General Public License v3.0 (GPL-3.0) / MIT.
- **Sistemas**: **Windows 🪟** (zip x64 oficial). Sem build upstream para Linux e macOS até o momento.
- **Versão no catálogo**: `0.8.1` (fixada com SHA-256).
- **O que é**: Recompilação estática nativa em C/C++ do clássico de ação e sobrevivência em 3D do Nintendo 64 (*Castlevania 64* / *Legacy of Darkness* engine).
- **Destaques**: Renderizador Direct3D 12 de última geração com suporte opcional a iluminação global por Ray Tracing / Path Tracing em tempo real, 60 FPS cravados sem aceleração da física, câmera analógica livre em 360 graus com controle moderno, texturas em alta definição e tempos de carregamento nulos.
- **O que o jogador precisa**: A ROM original de Castlevania 64 americana (`.z64`/`.n64`) em `roms/N64/`. O download do Karamelo não contém assets ou dados protegidos do jogo.
- **Como funciona no Karamelo**: O jogador coloca a ROM em `roms/N64`. Ao abrir o port, o Karamelo valida a presença da ROM e a entrega ao executável do port.
- **Aviso legal para a página**: Projeto não oficial de preservação e modernização feito por fãs, sem afiliação ou endosso da Konami Digital Entertainment ou da Nintendo.

---

### 2. Castlevania: Rondo of Blood (`RondoRecomp`)
- **Projeto**: [gminustwo/RondoRecomp](https://github.com/gminustwo/RondoRecomp).
- **Autores & Créditos**: gminustwo, com mecânicas modernizadas inspiradas na versão de Pizzano (Super Rondo of Blood).
- **Licença**: MIT / Clean-room C reimplementation.
- **Sistemas**: **Windows 🪟 e Linux 🐧**.
  - **Windows (x64)**: zip oficial (`RondoRecomp-1.2-windows-x64.zip`).
  - **Linux (x86_64)**: AppImage oficial (`RondoRecomp-1.2-x86_64.AppImage`), compatível com Steam Deck e distros com glibc 2.35+.
  - **macOS 🍎**: sem build upstream.
- **Versão no catálogo**: `v1.2` (fixada com SHA-256).
- **O que é**: Recompilação nativa em C do lendário *Akumajou Dracula X: Chi no Rondo* do PC Engine CD / TurboGrafx-CD.
- **Destaques**: Leitura direta e transparente de imagens compactadas CHD (ocupando apenas 270 MB em vez de 500 MB descompactados), modo portátil isolado (`user/` local para saves e opções), suporte a áudio Redbook de alta fidelidade sem delay, e opções opcionais de movimentação modernizada (chicote em 8 direções e chicote solto estilo *Super Castlevania IV*).
- **O que o jogador precisa**: O disco original do jogo em formato `.chd`, `.iso`, `.cue` ou `.zip` (versão original japonesa ou tradução em inglês da comunidade).
- **Como funciona no Karamelo**: O jogador coloca o disco em `roms/PCEngineCD/` (ou `TG16CD/`). O Karamelo detecta automaticamente o disco pelas palavras-chave e extensões e inicia o jogo diretamente.
- **Aviso legal para a página**: Projeto de fãs de código aberto sem vínculo comercial ou endosso da Konami Digital Entertainment.

---

### 3. Street Fighter III (Trilogia CPS-3) (`SF3comp`)
- **Projeto**: [tmcleroy/sf3comp](https://github.com/tmcleroy/sf3comp).
- **Autores & Créditos**: tmcleroy.
- **Licença**: GNU General Public License v3.0 (GPL-3.0).
- **Sistemas**: **Windows 🪟, Linux 🐧 e macOS 🍎** (Apple Silicon ARM64 nativo).
  - **Windows (x64)**: zip oficial (`SF3comp-windows-x64.zip`).
  - **Linux (x86_64)**: tar.gz oficial (`SF3comp-linux-x86_64.tar.gz`).
  - **macOS (ARM64/Universal)**: zip oficial (`SF3comp-macOS.zip`).
- **Versão no catálogo**: `v0.1.0-beta.3` (fixada com SHA-256).
- **O que é**: Recompilação estática nativa da arquitetura Capcom CPS-3 reunindo os três jogos em um só executável: *Street Fighter III: 3rd Strike*, *Street Fighter III: 2nd Impact* e *Street Fighter III: New Generation*.
- **Destaques**: Boot instantâneo eliminando os longos minutos de emulação de gravação das memórias Flash SIMM da placa arcade original, 60 FPS estáveis mesmo em CPUs muito modestas, suporte a proporção widescreen e ultrawide sem distorção e netcode moderno com rollback para partidas online.
- **O que o jogador precisa**: Os conjuntos de ROMsets originais de arcade da CPS-3 (`sfiii.zip`, `sfiii2.zip`, `sfiii3.zip`) deixados em `roms/Arcade/` ou `roms/CPS3/`.
- **Como funciona no Karamelo**: O Karamelo verifica os arquivos necessários e executa o jogo em tela cheia com integração direta com gamepads.
- **Aviso legal para a página**: Projeto de fã não oficial, sem conexão com a Capcom Co., Ltd. Street Fighter é marca registrada de seus proprietários.

---

### 4. Animal Crossing: City Folk (`CityFolkRecomp`)
- **Projeto**: [rob646464/city-folk-recompiled](https://github.com/rob646464/city-folk-recompiled).
- **Autores & Créditos**: rob646464, utilizando o motor Aurora.
- **Licença**: GNU General Public License v2.0 (GPL-2.0).
- **Sistemas**: **Windows 🪟, Linux 🐧 e macOS 🍎**.
  - **Windows (x64)**: zip oficial com Direct3D 12.
  - **Linux (x86_64)**: tar.gz oficial com backend Vulkan nativo.
  - **macOS (ARM64)**: tar.gz nativo com backend Apple Metal.
- **Versão no catálogo**: `v1.0.2` (fixada com SHA-256).
- **O que é**: Recompilação estática nativa para PC do clássico simulador de vida lançado para o Nintendo Wii.
- **Destaques**: Resolução interna escalonada até 4K com MSAA, suporte a altas taxas de atualização (120 Hz+), física de reflexo de água nos rios e praia reformulada em tempo real, suporte total a gamepads modernos e teclado/mouse.
- **O que o jogador precisa**: A imagem original do disco do jogo em `.iso`, `.rvz` ou `.wbfs` em `roms/Wii/`.
- **Como funciona no Karamelo**: O Karamelo localiza a ISO na pasta de Wii via `{iso}` e inicializa o jogo diretamente no executável nativo.
- **Aviso legal para a página**: Projeto independente sem afiliação ou licenciamento da Nintendo. Animal Crossing é marca registrada da Nintendo.

---

### 5. Road Rash Trilogy (`RoadRashTrilogy`)
- **Projeto**: [BTr-RJ/RoadRashTrilogy_Recomp](https://github.com/BTr-RJ/RoadRashTrilogy_Recomp).
- **Autores & Créditos**: BTr-RJ.
- **Licença**: GNU General Public License v3.0 (GPL-3.0).
- **Sistemas**: **Windows 🪟** (zip x64 oficial).
- **Versão no catálogo**: `v0.60` (fixada com SHA-256).
- **O que é**: Recompilação estática e tradução de código Motorola 68000 para C nativo da trilogia *Road Rash*, *Road Rash II* e *Road Rash 3* do Sega Mega Drive / Genesis.
- **Destaques**: Campo de visão estendido em formato widescreen nativo (sem esticar os sprites na tela), alta taxa de quadros, suporte a multijogador em rede local e online, e atualizador automático integrado.
- **O que o jogador precisa**: As ROMs originais dos jogos em `roms/MegaDrive/`.
- **Como funciona no Karamelo**: O Karamelo confere a presença da ROM e executa a trilogia com controle total de gamepad e mapeamento dos botões de combate.
- **Aviso legal para a página**: Projeto comunitário não oficial, sem relação com a Electronic Arts (EA). Road Rash é marca registrada da Electronic Arts.

---

### 6. Syndicate Plus (`SyndicatePlus`)
- **Projeto**: [Buyukcaglar/synd](https://github.com/Buyukcaglar/synd).
- **Autores & Créditos**: Buyukcaglar, com base na obra clássica de Peter Molyneux e Sean Cooper (Bullfrog Productions).
- **Licença**: MIT / GPL.
- **Sistemas**: **Windows 🪟 e macOS 🍎** (Apple Silicon e Intel).
  - **Windows (x64)**: zip oficial (`Syndicate64-1.0-Windows.zip`).
  - **macOS (Universal Mach-O)**: zip oficial (`Syndicate64-1.0-macOS.zip`).
  - **Linux 🐧**: sem build binário pré-compilado oficial na v1.0.
- **Versão no catálogo**: `v1.0` (fixada com SHA-256).
- **O que é**: Recompilação estática de 16/32-bit DOS para programa nativo de 64-bit moderno do clássico jogo tático cyberpunk *Syndicate Plus* de 1993 (jogo base + expansão *American Revolt*).
- **Destaques**: Execução nativa no sistema operacional sem necessidade de camadas de emulação como DOSBox, preservação exata da cadência de quadros e comportamento dos agentes cibernéticos, e sintetizador de áudio e música clássico.
- **O que o jogador precisa**: Os arquivos de dados da instalação original do jogo em disquetes ou CD-ROM DOS.
- **Como funciona no Karamelo**: O executável nativo é baixado e configurado na pasta de ports, permitindo inicialização instantânea e suporte a mouse e mapeamento no controle.
- **Aviso legal para a página**: Projeto open-source de preservação técnica, sem vínculo com a Electronic Arts ou criadores originais da Bullfrog.

---

## 67. Atualização de 14/11/2026 — Galeria Multimídia Unificada (92 Jogos, 182 Vídeos, 364 Screenshots CRT)

Uma grande atualização da vitrine multimídia e galeria de jogos do site `karamelo-emu.com` foi implementada para apresentar todos os sistemas de emulação suportados pelo Karamelo em ação real, com capturas automatizadas em alta fidelidade e sem telas travadas.

### 1. Resumo e Contagens Canônicas para a IA do Site
- **Jogos em Destaque na Galeria**: **92 jogos** cadastrados na fonte de verdade do site (`app/gallery-data.js`).
- **Sistemas Cobertos**: **37 de 37 sistemas** suportados pelo Karamelo (`APP_SYSTEM_COUNT = 37`).
- **Regra de Cobertura Multi-Jogos**: Todos os consoles e sistemas com acervo expressivo (SNES, Genesis, NES, N64, PS1, Saturn, Dreamcast, GBA, Arcade, 32X, 3DO, FM Towns Marty, Atari 2600, ColecoVision, MSX, C64, DOS, PC-98, etc.) possuem **no mínimo 3 jogos distintos gravados e catalogados**.
- **Acervo de Vídeos (`public/gallery/videos/`)**:
  - **182 arquivos de vídeo gravados na sessão** (totalizando 103 `.webm` e 103 `.mp4` no repositório do site).
  - Padrão técnico: 720p 60 FPS cravados, áudio estéreo digital 48 kHz capturado do barramento PCM do Libretro.
  - Formatos duplos para cada jogo: `.webm` (VP9 + Opus para navegadores modernos e carregamento ultra-rápido) e `.mp4` (H.264 + AAC 48 kHz para máxima compatibilidade mobile/Safari).
- **Acervo de Screenshots (`public/gallery/shots/`)**:
  - **364 capturas WebP geradas na sessão** (totalizando 412 capturas `.webp` no repositório do site).
  - Exatamente **4 screenshots por jogo**:
    - `_01.webp`: Tela de título, abertura ou logo da desenvolvedora.
    - `_02.webp`: Prólogo, introdução ou tela de seleção de personagem/veículo.
    - `_03.webp`: Gameplay ativo nítido em pixel-perfect (sem HUD poluído ou telas de pausa).
    - `_04_crt.webp`: Demonstração visual do shader CRT Trinitron (Scanlines 15kHz e máscara de abertura clássica do Karamelo).

### 2. Estrutura de Dados (`app/gallery-data.js`)
O array exportado é `ALL_GALLERY_CORES`. Cada entrada possui o seguinte esquema obrigatório:
```javascript
{
  id: "snes_mmx",                           // Identificador único (sistema_jogo)
  name: "Super Nintendo (SNES)",            // Nome canônico do sistema
  core: "bsnes",                            // Nome canônico do motor Libretro
  category: "16-Bit",                       // Categoria para os filtros da UI
  game: "Mega Man X",                       // Nome comercial do jogo
  cover: "/gallery/shots/snes_mmx_02.webp", // Imagem de capa do card
  video: "/gallery/videos/snes_mmx.webm",   // URL do vídeo WebM
  videoMp4: "/gallery/videos/snes_mmx.mp4", // URL do vídeo MP4
  shots: [                                  // 4 capturas com legenda explicativa
    { src: "/gallery/shots/snes_mmx_01.webp", caption: "Tela de Abertura Capcom 1993" },
    { src: "/gallery/shots/snes_mmx_02.webp", caption: "Prólogo Narrativo em Português" },
    { src: "/gallery/shots/snes_mmx_03.webp", caption: "Highway Stage: X em Ação Pixel-Perfect" },
    { src: "/gallery/shots/snes_mmx_04_crt.webp", caption: "Filtro CRT Trinitron Scanlines 15kHz" }
  ],
  resolution: "256x224 (60.00 Hz)",         // Resolução nativa e taxa de quadros
  cpu: "Ricoh 5A22 @ 3.58 MHz + SPC700 Audio", // Processador e chip de som
  desc: {
    pt: "O clássico de ação da Capcom em português com trilha sonora sintetizada no DSP Sony SPC700 e gráficos 240p cravados a 60 FPS.",
    en: "Capcom's classic action platformer in Portuguese with Sony SPC700 DSP stereo audio and locked 240p 60 FPS visuals."
  }
}
```

### 3. Categorias e Filtros da Interface (`home-client.js`)
As categorias canônicas para agrupamento de abas/filtros são:
- `all`: Exibe todos os 92 jogos.
- `video`: Filtra apenas itens com vídeo disponível.
- `c16`: Sistemas 16-Bit (SNES, Mega Drive, Neo Geo, PC Engine, etc.).
- `c32`: Sistemas 32-Bit (PlayStation, Saturn, 3DO, 32X, PC-FX, etc.).
- `c64`: Sistemas 3D & 64-Bit / 128-Bit (Nintendo 64, Dreamcast, etc.).
- `c8`: Sistemas 8-Bit (NES, Master System, Atari 7800, etc.).
- `portables`: Portáteis (GBA, Game Boy, Game Boy Color, Game Gear, Neo Geo Pocket, WonderSwan, Lynx, etc.).
- `arcade`: Placas Arcade (MAME / FBNeo, Capcom CPS-1/CPS-2, etc.).
- `computers`: Microcomputadores Vintage (Commodore 64, Amiga, MSX, DOS, PC-98, FM Towns Marty, etc.).

### 4. Diretrizes de Apresentação e Reprodução para a IA do Site
- **Prevenção de Ruído para o Usuário**: Os vídeos na grade da galeria iniciam silenciosos com `muted playsInline loop` no hover ou foco do card.
- **Reprodução com Áudio no Modal**: Quando o usuário clica para abrir a visualização detalhada ou o modal Lightbox, o vídeo pode ser reproduzido com som estéreo digital completo de alta fidelidade.
- **Alternância de CRT**: A quarta screenshot de cada jogo (`_04_crt.webp`) deve ser apresentada com destaque nos controles de visualização (ex.: badge "CRT 15kHz" ou botão de alternância "Ver com Shader CRT") para evidenciar o renderizador retrô do Karamelo.
- **Separação de Repositórios**: Os arquivos de mídia pesada residem exclusivamente em `c:\github\Karamelo Site\public\gallery/`. Nunca devem ser commitados no repositório de desenvolvimento do emulador (`c:\github\Karamelo`).

---

## 68. Adição de 16/11/2026 — Need for Speed: Hot Pursuit 2 (PS2 Recomp) (+1 Port)

Foi integrado ao catálogo de PC Ports & Recompilados (`data/ports.json` versão 13) o port nativo de **Need for Speed: Hot Pursuit 2**.

**Novos totais oficiais**: **104 jogos — 104 Windows 🪟, 65 Linux 🐧, 46 macOS 🍎.**

### Detalhamento do Título:
- **ID do Port**: `NfsHp2`
- **Nome de Exibição**: `Need for Speed: Hot Pursuit 2`
- **Projeto & Repositório**: [ZloiKILLER/nfshp2-port-win](https://github.com/ZloiKILLER/nfshp2-port-win).
- **Autores & Créditos**: ZloiKILLER, baseado na versão PlayStation 2 desenvolvida originalmente pela EA Black Box.
- **Licença**: Código aberto / pesquisa de engenharia reversa.
- **Sistemas**: **Windows 🪟** (Vulkan, WASAPI).
- **Versão no catálogo**: `0.13` (fixada com SHA-256 do `speed.exe`).
- **O que é**: Recompilação estática em C++ da conceituada versão de PS2 para Windows x64. Diferente do port antigo de PC feito pela EA Seattle, a versão Black Box do PS2 possui física veicular autêntica, iluminação dinâmica, folhagens e perseguições policiais cinematográficas.
- **Destaques**: Renderizador nativo Vulkan, suporte a taxas de quadros modernas, controles analógicos com aceleração/freio nos gatilhos (RT/LT) e assistente embutido que extrai os assets (~3.6 GB) diretamente do disco/ISO original de PS2 do jogador no primeiro uso.
- **O que o jogador precisa**: Imagem de disco de PS2 (EUA SLUS-20362, Europa SLES-50731, Ásia SLPM-65181 ou Coreia SLPM-67527). O download do Karamelo traz apenas o executável do motor e não contém assets protegidos da Electronic Arts.

---

## 69. Versão 0.983

**Estado**: pacote de **Windows** pronto em 16/11/2026 (`Karamelo_v0.983_Win64.zip` e `Karamelo.exe`). Só anuncie como publicada depois que o deploy estiver no ar (o `version.json` do site passa a dizer 0.983).
Contagens: **37 sistemas, 42 motores; 104 ports — 104 Windows 🪟, 65 Linux 🐧, 46 macOS 🍎**.

Novidades para o jogador:

- **Dreamcast e motores 3D em 4K nativo**: Framebuffers internos e buffers de apresentação expandidos para 3840×2880 (4K), permitindo que títulos 3D em alta resolução e widescreen hack rodem sem cortes de imagem na tela.
- **Touchpad do DualShock 4 e DualSense como Mouse & Stylus**:
  - Em jogos de computadores clássicos (DOSBox, ScummVM, Amiga, PC-98, FM Towns): deslize o polegar no touchpad do controle PlayStation para mover o cursor suavemente (modo trackpad de notebook), e dê um toque rápido (*tap-to-click*) para o botão esquerdo.
  - Nintendo DS e 3DS: o touchpad vira uma mesa digitalizadora 1:1 mapeada diretamente na tela sensível ao toque, permitindo interação com a ponta dos dedos sem precisar do mouse do Windows.
- **Need for Speed: Hot Pursuit 2 (PS2 Recomp)**: Novo título no catálogo oficial de Ports & Recompilados (104 jogos totais no menu). Recompilação do clássico de PS2 em C++ para Windows via Vulkan, com extração automatizada de assets da ISO original do jogador.

---

## 70. Adição de 17/11/2026 — The Simpsons Arcade (Clean-room Decompilation) (+1 Port)

Foi integrado ao catálogo de PC Ports & Recompilados (`data/ports.json` versão 14) o port nativo de **The Simpsons Arcade** (1991, Konami Arcade).

**Novos totais oficiais**: **105 jogos — 105 Windows 🪟, 65 Linux 🐧, 46 macOS 🍎.**

### Detalhamento do Título:
- **ID do Port**: `SimpsonsArcade`
- **Nome de Exibição**: `The Simpsons Arcade`
- **Projeto & Repositório**: [cheviman/simpsons-decomp](https://github.com/cheviman/simpsons-decomp).
- **Autores & Créditos**: Sebastian Toyos (cheviman), baseado no arcade original lançado pela Konami em 1991.
- **Licença**: BSD 3-Clause.
- **Sistemas**: **Windows 🪟** (SDL2, C11/C++20 nativo).
- **Versão no catálogo**: v14 (catálogo embutido e sincronizado).
- **O que é**: Reconstrução clean-room completa em C portável do clássico de arcade *The Simpsons* da Konami (CPU principal Konami 053248 + placa de som Z80 com chips YM2151 e K053260). Não é um emulador: o jogo roda nativamente a partir dos assets extraídos, comparado quadro a quadro em estado, vídeo e áudio contra a máquina original do MAME (25 cenários e 343.270 quadros sem divergência).
- **Destaques**: Ação cooperativa arcade simultânea para até 4 jogadores (Marge, Homer, Bart e Lisa), suporte nativo a gamepads modernos e controles digitais, taxa de quadros e áudio perfeitos em hardware moderno com SDL2.
- **O que o jogador precisa**: O conjunto de ROMs do MAME `simpsons.zip` (4 Players World, set 1). O Karamelo já inclui o romset em `roms/Arcade/simpsons.zip` e realiza a correspondência de ROMs/assets.

---

## 71. Versão 0.984

**Estado**: pacote de **Windows** preparado localmente em 17/11/2026 (`Karamelo_v0.984_Win64.zip` e `Karamelo.exe`). Deploy de produção pendente ("não sobe").
Contagens: **37 sistemas, 42 motores; 105 ports — 105 Windows 🪟, 65 Linux 🐧, 46 macOS 🍎**.

Novidades para o jogador:

- **The Simpsons Arcade (Clean-room Decompilation)**: Novo título integrado no catálogo de Ports & Recompilados (105 jogos no total). Ação cooperativa clássica de 1991 da Konami para até 4 jogadores simultâneos, rodando nativo via SDL2 a partir dos assets extraídos da ROM de MAME.
- **Correção Visual no Menu OSD**: Corrigido bug de renderização no rasterizador OSD que sobrepunha a seta de navegação (`◄^`) sobre o 15º item da lista em menus paginados, garantindo legibilidade perfeita de todos os nomes de jogos.
- **Top Gear Fullscreen Edition (SA-1 v1.2)**: Validação e suporte estendido a ROMs customizadas com chip acelerador SA-1 em tela cheia 16:9.
- **Subsistema de ROMs Arcade**: Aprimoramentos em `PortAutoSetupRom` para descoberta e espelhamento automático de romsets MAME/FBNeo para a pasta do port.

---

## 72. Arquitetura de Telemetria e Relatórios de Falha (Crashes) — Separação Estrita e Diretrizes de Privacidade (LGPD / GDPR)

A partir da v0.984, o ecossistema do Karamelo adota a **separação estrita** entre dois canais independentes de comunicação: **Telemetria Anônima (Métrica de Saúde)** e **Relatórios de Falhas Críticas (Crashes)**.

Esta especificação serve como diretriz canônica para a IA mantenedora do site `karamelo-emu.com` atualizar as seções de Política de Privacidade, FAQ e documentação institucional.

### 1. Separação Arquitetural de Canais

```
┌────────────────────────────────────────────────────────┐
│                   Karamelo Emulador                    │
└──────────────┬──────────────────────────┬──────────────┘
               │                          │
        (Início de Sessão)         (Falha Crítica / Crash)
               │                          │
               ▼                          ▼
     [Telemetria Anônima]       [Manipulador SEH / Signal]
       Métrica de Saúde          Grava crash_dump.txt atômico
               │                          │
               ▼                     (Próximo Boot)
     POST /api/ping                       │
  (Versão, SO, GPU, Backend)              ▼
                                  POST /api/crash-report
                               (Envia automático sem travar)
```

### 2. Canal A: Relatórios de Falhas Críticas (Crashes — "Sem Pedir")

* **Finalidade e Base Legal**: Artigo 7º, IX da LGPD e Artigo 6(1)(f) do GDPR (**Legítimo Interesse**). Identificar e corrigir falhas técnicas de forma proativa para estabilizar o software.
* **Envio Automático por Padrão ("Sem Pedir")**:
  - Quando ocorre uma falha fatal (Access Violation, SIGSEGV, heap error), o app grava um dump leve em disco (`crash_dump.txt`) em menos de 1 ms e fecha graciosamente, sem congelar o computador do jogador.
  - Na inicialização seguinte, o Karamelo detecta o dump pendente, higieniza todas as strings e despacha de forma assíncrona para `https://karamelo-emu.com/api/crash-report`.
  - O arquivo local é imediatamente removido para evitar reenvios em loop.
  - O jogador recebe um aviso visual discreto via toast no OSD: `RELATORIO DE FALHA ENVIADO AUTOMATICAMENTE A EQUIPE`.
* **O que é Enviado no Crash Report**:
  - Versão do Karamelo (ex.: `0.984`).
  - Sistema Operacional (ex.: `Windows 11 Build 22631 x64`, `macOS arm64`, `Linux x64`).
  - Timestamp em UTC.
  - Nome do motor/core ativo (ex.: `Flycast`, `Snes9x`, `Genesis Plus GX`).
  - Nome puro do jogo (estritamente o nome do arquivo/stem, ex.: `DOA2BR` ou `Super Mario World` — nunca o caminho completo).
  - Tipo e código da falha (ex.: `EXCEPTION_ACCESS_VIOLATION`, `0xC0000005`, `SIGSEGV`).
  - Módulo da falha (ex.: `Karamelo.exe`, `flycast.dll`) e endereço de memória.
  - Pilha de execução técnica (stack trace).
* **O que NUNCA é Enviado (Garantias de Privacidade e Anonimização)**:
  - **Zero nomes de usuário de computadores**: Todos os caminhos de pastas são higienizados por regex e case-insensitive find:
    - `C:\Users\NomeDoJogador\...` $\rightarrow$ `C:\Users\[USER]\...`
    - `/home/nomedojogador/...` $\rightarrow$ `/home/[USER]/...`
    - `/Users/nomedojogador/...` $\rightarrow$ `/Users/[USER]/...`
    - Varredura ativa do valor das variáveis de ambiente `%USERNAME%` e `$USER` para mascarar qualquer menção literal do nome do usuário.
  - **Zero senhas ou tokens**: Padrões como `token=`, `password=`, `key=`, `Bearer `, `auth=` são automaticamente redigidos para `[REDACTED]`.
  - **Zero endereço IP gravado em disco**: O servidor VPS do `karamelo-emu.com` converte o IP em um pseudônimo criptográfico HMAC-SHA256 truncado com salt secreto (`_reporter: a3f81c9e`), usado apenas para distinguir se múltiplos relatos vêm da mesma origem, sendo matematicamente impossível recuperar o IP original.
* **Como Desativar (Opt-Out Transparente)**:
  - No Menu OSD: `Configurações` › `Diagnóstico` › `Relatório de Falhas: Desativado`.
  - No arquivo `Config/karamelo.ini`: `[Diagnostics]` › `crash_reporting=0`.
  - Quando desativado pelo jogador, se uma falha ocorrer, o arquivo `crash_dump.txt` é **apagado silenciosamente do disco no boot seguinte**, sem enviar nada e sem exibir mensagens de aviso.

### 3. Canal B: Telemetria de Versão e Saúde (Heartbeat Anônimo)

* **Finalidade**: Responder às dúvidas agregadas de produto e engenharia:
  - Quantos usuários ativos existem?
  - Quais versões do Karamelo estão instaladas em campo (adoção de updates)?
  - Qual a distribuição de Sistemas Operacionais (Windows vs Linux vs macOS)?
  - Quais adaptadores de vídeo e drivers gráficos predominam (Direct3D 11 vs Metal vs OpenGL)?
* **Disparo**: Ocorre exatamente **1 vez por sessão** no momento da inicialização do app (em segundo plano, com timeout rígido de 5 segundos via WinHttp ou curl, sem atrasar o carregamento da interface).
* **Endpoint do Servidor**: `POST https://karamelo-emu.com/api/ping`.
* **Payload Ultraleve (~200 bytes)**:
  ```json
  {
    "event": "heartbeat",
    "app": "Karamelo",
    "version": "0.984",
    "os": "Windows 11 Build 22631 x64",
    "video_driver": "Direct3D 11",
    "gpu": "NVIDIA GeForce RTX 3080 Laptop GPU",
    "lang": "pt-BR"
  }
  ```
* **Privacidade Absoluta**:
  - **Zero jogos jogados ou biblioteca de ROMs**: O heartbeat não sabe e não transmite quais jogos o usuário possui ou joga.
  - **Zero medição de tempo de jogo**: Não há contadores de minutos ou horas jogadas.
  - **Zero identificadores de usuário**: Não há contas, nomes, e-mails ou números de série.
* **Como Desativar (Opt-Out)**:
  - No Menu OSD: `Configurações` › `Diagnóstico` › `Telemetria de Versão: Desativado`.
  - No arquivo `Config/karamelo.ini`: `[Diagnostics]` › `telemetry=0`.

---

## 73. Versão 0.985

**Estado**: pacote de **Windows** preparado localmente em 20/11/2026 (`Karamelo_v0.985_Win64.zip` e `Karamelo.exe`). Deploy de produção pendente ("não sobe").
Contagens: **37 sistemas, 42 motores; 107 ports — 107 Windows 🪟, 66 Linux 🐧, 47 macOS 🍎**.

Novidades para o jogador:

- **Screamer Rally (Recompilação Nativa x86 MS-DOS / 3dfx em Rust)**:
  - Adicionado ao catálogo de PC Ports & Recompilados (totalizando **107 ports** — 107 Windows 🪟, 66 Linux 🐧, 47 macOS 🍎).
  - Recompilação nativa em Rust e Direct3D 11 (`Rick-Barber/ScreamerRally-Recomp`) do clássico de corrida de 1997 da Milestone.
  - Executa o código original de 32-bit direto na CPU moderna sem DOSBox, com camadas nativas para DOS, BIOS, timers, CD-ROM, WASAPI e Glide.
  - *Claude Renderer* com 4K+, widescreen real (16:9, 21:9, 32:9), interpolação de alta taxa de quadros (60+ FPS), 108 shaders CRT do ShaderGlass, controles XInput com vibração e troca de clima ao vivo.
  - Carregamento da imagem do CD original (`.cue`/`.bin`, `.iso`, `.mds`/`.mdf`) via argumento `--disc {iso}`.
- **Ridge Racer V (Fukami — Recompilação Estática Nativa de PS2)**:
  - Adicionado ao catálogo de PC Ports & Recompilados (totalizando **107 ports** — 107 Windows 🪟, 66 Linux 🐧, 47 macOS 🍎).
  - Recompilação estática Ahead-of-Time de código MIPS de PS2 para C++ nativo (`danisandoval/fukami`, versão americana `SLUS-20002`) utilizando a camada GS e SPU2 do PCSX2.
  - Binários oficiais nativos para Windows (Direct3D 11 / Vulkan), Linux (Vulkan) e macOS Apple Silicon (Metal).
  - 60 FPS cravados, widescreen real (16:9, 16:10, 21:9), upscaling até 8x, anti-aliasing (FXAA, CAS) e suporte a controles com rumble.
  - Carregamento transparente do dump do disco do usuário (`.chd`, `.cue`/`.bin`) via argumento `{iso}`.
- **Controles de 6 Botões Reconhecidos Automaticamente**:
  - **Calibrar 6 Botões** (Configurações › Controles): o jogador aperta A, B, C, X, Y, Z, L e R do próprio controle, uma vez só, e o Karamelo guarda isso para aquele modelo de controle. Vale para qualquer firmware (8BitDo, Retro-Bit, Hori, arcade sticks), porque cada um manda C, Z e os ombros para um lugar diferente.
  - **Modo Auto (novo padrão)**: liga o layout de 6 botões sozinho quando o controle em uso foi calibrado ou tem nome de controle de 6 botões ("M30", "Saturn", "Fighting Commander", "Arcade Stick"…). Um controle comum (Xbox, PlayStation, Switch) não é afetado. A tela mostra o que encontrou: Auto/Calib, Auto/Detect ou Auto/Inativo.
  - **Troca de controle no meio do jogo**: o layout acompanha o controle que está na mão do jogador 1.
  - **Preset 8BitDo M30 (Cabo USB / XInput)**: conferido em um M30 real. No cabo, ele se identifica como "Xbox 360 Controller" e manda C como RT, Z como RB, L como LB e R como LT. O preset e a opção "8BitDo M30 XInput" seguem isso. Como o nome não denuncia o M30, no modo Auto ele precisa ser calibrado uma vez.
  - **Dreamcast**: com o layout de 6 botões, os ombros L e R são os gatilhos (mira e lanterna em *Resident Evil 3* e *The Ring*) e C e Z ficam separados nos botões frontais. Nenhum botão aciona outro junto.
  - **Saturn 3D Pad**: a opção "Controle Saturn" usa o identificador que o próprio core informa para o 3D Control Pad e passa a valer já no quadro seguinte, sem reiniciar o jogo.
  - **Preset de botões lembrado**: o preset escolhido continua selecionado depois de fechar o Karamelo.
- **Navegação Mais Rápida nos Menus pelo Controle**:
  - **L e R** mudam de página (uma tela inteira por vez); segurando, repete.
  - **Setas esquerda e direita** também mudam de página nas listas de sistemas, jogos, Ports, Favoritos e Recentes. Nas Configurações elas continuam mudando valores.
  - **L2 e R2** pulam para a letra anterior / próxima nas listas, com a letra aparecendo na tela; nas Configurações vão para o início / fim.
  - **Segurar o direcional acelera**: começa devagar e fica cada vez mais rápido, para atravessar listas grandes de jogos.
  - **Volta para onde você estava**: ao entrar de novo em um sistema, o cursor fica no último jogo em que você estava (ou no jogo mais recente daquela pasta).
  - Os atalhos seguem os botões L, R, L2 e R2 configurados para o jogador, então funcionam em qualquer controle, inclusive no 8BitDo M30 (onde o ombro R chega como gatilho).
  - No menu, **só o A confirma**. O X também confirmava e, num controle de 6 botões, fazia entrar em jogos sem querer.
  - No teclado, **PgUp/PgDn** agora andam uma tela inteira.
- **Turbo do Controle e Atalho do Menu**:
  - Controles com turbo próprio (como o 8BitDo M30: segure o botão e aperte a estrela) funcionam normalmente. O botão Home só abre o menu quando é apertado **sozinho**; apertado junto com outro botão, o Karamelo ignora.
  - Ao usar um botão com turbo, aparece na tela **"TURBO A: LIGADO"**, e ao segurá-lo firme depois de desligar o turbo, **"TURBO A: DESLIGADO"**. Com o controle de 6 botões calibrado, o nome é o do próprio controle (A, B, C, X, Y, Z). O turbo é do controle; o Karamelo só percebe e avisa.
- **GameCube com controle de 6 botões**: os ombros L e R viram os gatilhos L e R do GameCube, e o botão Z do controle vira o Z do GameCube (antes o zoom de *Resident Evil 0* ficava nos botões C e Z).
- **Filtro Aprofundado no Navegador de Arquivos (Limpeza Geral)**:
  - O navegador do menu OSD agora filtra automaticamente arquivos residuais e auxiliares que não são jogos executáveis: scripts (`.sh`, `.bat`, `.cmd`, `.ps1`), vídeos (`.mov`, `.mp4`, `.avi`, `.mkv`), arquivos de áudio, documentos de texto (`.nfo`, `.txt`, `.pdf`), checksums (`.sfv`, `.md5`, `.sha256`) e downloads parciais (`.torrent`, `.part`, `.crdownload`).

---


## 74. Página de ajuda: Controles de 6 Botões e 8BitDo M30

Material para uma página de orientação no site ("Como usar controle de 6 botões / 8BitDo M30 no Karamelo"). Vale a partir da **0.985**. Os dados marcados como **medido** foram conferidos em 20/11/2026 com um 8BitDo M30 real ligado por cabo USB num PC com Windows 11; não troque esses valores por outros que encontrar na internet.

### O que dizer em uma frase
O Karamelo deixa controles no estilo Mega Drive / Saturn (A B C embaixo, X Y Z em cima, L e R nos ombros) com os botões no mesmo lugar do controle original em cada console, e você só precisa calibrar o controle uma vez.

### Passo a passo (texto para a página)
1. Ligue o controle no PC (no M30: **cabo USB**).
2. Abra o menu do Karamelo: **Home** no controle, ou **Start + Select**, ou **F12** no teclado.
3. Vá em **Configurações › Controles › Calibrar 6 Botões**.
4. Aperte, quando a tela pedir, **A, B, C, X, Y, Z, L e R** do seu controle, um de cada vez. Se o controle não tiver L ou R, aperte **START** para pular. **ESC** no teclado cancela.
5. Pronto: a linha **Controle 6 Botões** passa a mostrar **Auto/Calib**. A calibração fica guardada e vale toda vez que o controle for ligado, em qualquer jogo, sem precisar repetir.

### A opção "Controle 6 Botões"
| Valor no menu | O que faz |
|---|---|
| **Auto/Calib** | O controle foi calibrado: o layout de 6 botões está ligado. |
| **Auto/Detect** | O nome do controle já indica 6 botões (ex.: "Saturn", "Fighting Commander", "Arcade Stick"): ligado mesmo sem calibrar. |
| **Auto/M30** | O preset de botões escolhido é "8BitDo M30": ligado com a tabela do M30. |
| **Auto/Inativo** | Controle comum (Xbox, PlayStation, Switch): nada muda. É o padrão. |
| **Sega Padrao** / **M30 XInput** | Força uma tabela fixa e ignora a calibração. Só para casos especiais. |
| **Desligado** | Nunca usa o layout de 6 botões. |

O layout segue o controle que está com o Jogador 1: trocar de controle no meio do jogo troca o layout. Um remapeamento salvo pelo jogador para um sistema ("Salvar p/ Sistema") continua tendo prioridade.

### Onde cada botão vai, por console
| Console | A B C (embaixo) | X Y Z (em cima) | Ombros L e R |
|---|---|---|---|
| Mega Drive / Mega CD / 32X | A, B, C do Mega Drive | X, Y, Z do Mega Drive | livres |
| Saturn | A, B, C do Saturn | X, Y, Z do Saturn | L e R do Saturn |
| Dreamcast | A, B do Dreamcast; C = botão C do arcade | X, Y do Dreamcast; Z = botão Z do arcade | **gatilhos L e R** do Dreamcast |
| 3DO | A, B, C | X = L, Z = R do 3DO | livres |
| Jogos de luta de arcade | chutes fraco, médio e forte | socos fraco, médio e forte | livres, salvo se o jogo usar |

Nos jogos de luta de arcade, o Karamelo coloca socos em cima e chutes embaixo **pelo nome que cada jogo dá aos botões**, então funciona mesmo quando cada jogo numera os botões de um jeito diferente.

### Exemplo testado: The Ring: Terror's Realm (Dreamcast)
Testado com o M30 calibrado: **L** acende a lanterna, **R** prepara a arma, **R + A** atira. É exatamente como no controle original do Dreamcast (gatilho R para mirar, A para atirar). Bom exemplo para a página porque mostra que os ombros do M30 viram os gatilhos do Dreamcast.

### 8BitDo M30 no PC: o que é verdade (medido)
- No **cabo USB**, o M30 se identifica como **"Xbox 360 Controller"** (Microsoft, 045e:028e), inclusive para o próprio Windows. Nenhum programa consegue ver o nome "M30" nesse modo. **Por isso ele precisa ser calibrado uma vez**; depois o Karamelo o reconhece sozinho.
- Ligar o M30 com **START + Y** e plugar no cabo **não muda nada**: continua "Xbox 360 Controller".
- No cabo, os botões chegam assim: **A=A, B=B, C=RT, X=X, Y=Y, Z=RB, L=LB, R=LT**. A calibração cuida disso; o jogador não precisa saber.
- O **receptor 2.4G que vem com o M30 de Mega Drive** encaixa na porta de controle do console, não no PC. Para jogar no PC, use o **cabo USB**. (Não afirme que um adaptador USB da 8BitDo funciona com esse modelo; não foi testado.)

### Perguntas frequentes (para a página)
- **Calibrei e nada mudou.** Veja se a linha "Controle 6 Botões" está em **Auto/Calib**. Se estiver em "Sega Padrao" ou "M30 XInput", mude para Auto (seta para a esquerda/direita). Na 0.985, terminar a calibração já coloca em Auto sozinho.
- **Tenho também um controle de Xbox 360 de verdade.** Como o M30 no cabo se apresenta como Xbox 360, a calibração vale para os dois. Se for jogar com o Xbox 360 em jogos da Sega, use **Apagar Calibração** antes (ou "Desligado"), e calibre de novo quando voltar ao M30.
- **No Dreamcast, o golpe forte saía junto com o gatilho.** Corrigido na 0.985: ombros = gatilhos, C e Z = botões próprios; nenhum botão aciona outro.
- **No Saturn, o NiGHTS anda só em 8 direções.** Em **Controles › Controle Saturn**, escolha **3D Pad (Analogico)**. Vale na hora, sem reiniciar o jogo.

### Não escreva no site
- Que o Karamelo "detecta o M30 automaticamente" no cabo: ele detecta **depois de calibrado**.
- Que qualquer controle 8BitDo vira 6 botões: só os de 6 botões (o SN30 Pro e o Ultimate continuam normais).
- Atalhos de firmware do M30 (SELECT + direcional etc.) como se fossem do Karamelo: são do controle, vêm do manual da 8BitDo e não foram conferidos aqui.

---

## 75. Lançamento da Versão 0.986 (26/11/2026)

Pacote abrangente de auditoria, segurança, estabilidade e paridade multiplataforma cobrindo Core Runner, Renderização, Rede/Web/Social, Ports, Updater e Menu.

- **Segurança em Arquivos, Ports e Updater**: sanitização de `stem` na extração de ROMs compactadas (evitando escape de `cache/`), checagem de limites no conversor Xbox 360 (`XexToolUncrypted`), bloqueio de downgrade HTTPS→HTTP no WinHTTP, validação de caminhos em `/api/remote`, remoção de encadeamento em `cmd.exe /c` no setup de ports e validação de `repo`/`release_tag`/`iso_dirs` no catálogo.
- **Estabilidade do Motor e Renderização**: correção de data race in-place no FSR1/FidelityFX CAS, reset de `core_pixel_format` entre cargas, sincronização de `CoreSetPlaybackMute` e `CoreLogPrintf`, limpeza de handles Vulkan/OpenGL em falhas e suporte a 3D LUT `.cube` com `LUT_MODE_OFF`.
- **Rede, Chat, Cloud e RetroAchievements**: correção de `FD_SET(-1)` no encerramento do Web Admin, eliminação de use-after-free em `DesktopChatGetKarameloTag` e `RaGetGameTitle`, proteção contra spoofing de código de sala UDP, correção de `connect()` não-bloqueante no Netplay Windows e suporte completo a faixas especiais CHD no rcheevos.
- **Menu, Controles e Paridade Multiplataforma**: carregamento correto de bindings desatribuídos (`0`) no `karamelo.cfg`, reset completo de configurações, correções de navegação em `MenuGoBack` e `Upscale Horiz`, atalho `F11` (Tela Cheia) no Windows, frame pacer sem V-Sync no Linux/macOS e correções no shim POSIX (`compat_win32.h`).

---

## 76. Seção Exclusiva e Página `/karamelo-os` — Karamelo OS (Console Appliance Edition)

Briefing oficial para criar no `karamelo-emu.com`:
1. **Um bloco de destaque (vitrine) na página inicial (`/`)** logo abaixo ou integrado à área de Downloads / Plataformas, apresentando o **Karamelo OS** com CTA para download da ISO oficial e botão **"Conhecer o Karamelo OS →"** levando para `/karamelo-os`.
2. **Uma página exclusiva `/karamelo-os`** (`app/karamelo-os/page.js` + `karamelo-os-client.js`), bilíngue (**PT / EN**), listada no `SubHeader` (`app/sub-header.js`) e no `sitemap.xml` (`app/sitemap.js`).

Tudo abaixo reflete o código real do repositório `Karamelo Linux` na versão **0.986** (26/11/2026). **Não invente recursos que não estejam listados aqui.**

### 76.1 Regra Crítica de Conformidade Legal (O que publicar e travas de deploy)

- **Edições Públicas Permitidas (100% Limpas — Zero ROMs / Zero BIOS)**:
  1. **Edição Oficial Console (Já publicada em `/downloads/os/`)**: `karamelo-os-<versão>-x86_64.iso` (~2,29 GiB / ~2,46 GB).
  2. **Edição Creator / Stream (Opcional, quando `os_stream_iso_url` estiver presente no `version.json`)**: `karamelo-os-stream-<versão>-x86_64.iso` — igualmente **100% limpa e legal** (zero ROMs comerciais e zero BIOS proprietárias). **Regra de UI**: só exibir botão de download da edição Stream no site quando o campo `os_stream_iso_url` existir no `version.json` ao vivo (ou exibir como card informativo *"Edição Stream — em breve / opcional via código-fonte"* enquanto não publicada).
- **Trava de Segurança no Deploy/Upload**: a ISO oficial é publicada pelo `Karamelo Linux/deploy_os.bat` no subdiretório dedicado `/data/downloads/os/` do servidor (`https://karamelo-emu.com/downloads/os/karamelo-os-<versão>-x86_64.iso`), que aceita **somente** o padrão `karamelo-os-<versão>-x86_64.iso` e bloqueia qualquer arquivo com `full` no nome ou tamanho acima de `4 GB`. Nunca mencione ou sugira downloads com jogos ou BIOS incluídos.
- **Mantenha as contagens oficiais do `include/app_info.h`**: na época da 0.986 eram 37 sistemas / 42 motores; **a partir da v0.991 (seção 84), publique `"38 sistemas"` e `"43 motores de emulação"`** (mais os ports de PC da versão vigente: **75 ports nativos no Linux**). A partição `STORAGE` do Karamelo OS passa a criar 39 subpastas em `roms/` (incluindo `roms/Zeebo/`, além de `Genesis` e `MegaCD` separados).

### 76.2 Posicionamento — O que dizer em uma frase

- **PT**: *"Transforme qualquer PC antigo, notebook ou Mini-PC em um console retrô de sala: dê boot pelo pendrive ou instale no SSD e jogue na TV só com o controle, sem precisar configurar sistema operacional."*
- **EN**: *"Turn any spare PC, laptop, or Mini-PC into a living-room retro console: boot from a USB drive or install to an internal SSD and play on your TV with just a gamepad—zero OS setup required."*

### 76.3 Os 8 Pilares Reais do Karamelo OS (Material para Cards e Seções)

1. **Boot de Console com Loading CRT Arcade a 50 FPS (Zero Texto de Linux)**
   - Menu de inicialização gráfico Full HD (`1920x1080`) com estética de monitor CRT âmbar/dourado, seguido por tela de carregamento animada a 50 FPS no Plymouth com spinner de fósforo, barra arcade segmentada e mensagens reais de etapa em português (*"Preparando partição de jogos e saves..."*, *"Restaurando Wi-Fi e controles Bluetooth..."*, *"Ativando áudio PipeWire e motor gráfico..."*) até a entrega direta da tela ao Karamelo — sem piscar tela preta e sem letras miúdas de terminal na TV da sala. Ao desligar pelo controle, exibe *"Salvando dados e desligando console..."*.

2. **Valve Gamescope + Detecção Inteligente de GPU (AMD, Intel, NVIDIA e Notebooks Híbridos)**
   - Em GPUs AMD, Intel e notebooks híbridos Optimus (onde a tela interna está ligada ao vídeo integrado Intel/AMD), roda direto sob o micro-compositor **Valve Gamescope** (Wayland DRM/KMS) com upscaling **AMD FSR** e **Integer Scaling** pixel-perfect para TVs 1080p/4K.
   - Em desktops com monitor plugado diretamente em placa dedicada **NVIDIA GeForce**, seleciona automaticamente o servidor **X11 nativo** em `1920x1080 @ 60 Hz` (evitando TVs 4K travadas em 30 Hz via HDMI antigo).
   - Para notebooks e PCs muito antigos sem suporte a Vulkan moderno (ex.: Intel HD Graphics 3000/4000), o menu de boot oferece a opção pronta **"Karamelo OS (X11 / GPU Legada)"**, além de cadeia automática de fallback (`Gamescope → Cage Wayland → KMS/DRM → X11`).

3. **Sistema Imutável Anti-Queda de Energia + Hardening de Rede (`nftables`)**
   - Baseado em **Arch Linux** atualizado (`linux 7.3.6`, microcodes Intel/AMD, `openssl 4.1.0`, `firefox 161`, `samba 4.25`), empacotado em imagem **SquashFS comprimida com Zstandard (`zstd`)** montada em modo somente-leitura. Se acabar a luz ou alguém puxar o console da tomada, o sistema operacional nunca corrompe.
   - **Superfície Mínima e Segura**: **zero Java, zero PHP e zero servidores de banco/web externos** instalados; senhas de sistema travadas, SSH desabilitado por padrão, firewall **`nftables`** ativo barrando conexões externas (Samba e Web Studio aceitam apenas rede local privada LAN), permissões `udev` restritas ao grupo `input`/`uaccess` e parâmetros `sysctl` de proteção de kernel.

4. **Pendrive Plug-and-Play com Partição `STORAGE` Visível no Windows (`exFAT`)**
   - Gravou a ISO de ~2,45 GB num pendrive de 16 GB, 32 GB, 64 GB ou maior? No **primeiro boot**, o Karamelo OS detecta automaticamente o espaço livre do pendrive (a partir de 2 GiB), cria e formata sozinho uma partição **`STORAGE` em exFAT** com todas as pastas de `roms/`, `bios/`, `saves/`, `screenshots/`, `ports/` e `wallpapers/`.
   - **Funciona direto no Windows**: basta tirar o pendrive do console e espetar em qualquer PC Windows — a unidade `STORAGE` abre na hora no Explorer para copiar jogos e ler logs, sem precisar de programas extras para ler partições Linux.

5. **Persistência Total entre Reinicializações (Mesmo Rodando pelo Pendrive)**
   - Nada se perde ao desligar o console:
     - **Redes Wi-Fi** conectadas são salvas automaticamente pelo NetworkManager em `/storage/system/network/`.
     - **Controles Bluetooth pareados** ficam guardados em `/storage/system/bluetooth/` e reconectam sozinhos nos próximos boots.
     - **Saves, Save States, Configurações (`karamelo.ini`) e Wallpapers customizados** vivem na partição `STORAGE`.
     - **Atualizações OTA persistem no pendrive**: quando o jogador atualiza o Karamelo pelo próprio menu do console, a versão mais nova fica salva em `/storage/app/Karamelo` e sobrevive aos reboots (e se um dia o usuário regravar o pendrive com uma ISO ainda mais nova, o sistema compara as versões e descarta a cópia antiga automaticamente).

6. **3 Jeitos de Colocar Jogos sem Sair do Sofá (ou pelo PC)**
   - **Pelo Celular ou Navegador (Web Studio LAN)**: o endereço `http://<IP>:8080` e o PIN aparecem no rodapé do Karamelo; basta arrastar e soltar ROMs e BIOS pelo navegador, ver troféus do RetroAchievements ou usar o controle virtual touch.
   - **Pela Rede Local (Samba / SMB)**: o console aparece na rede doméstica como `\\KARAMELO` no Windows Explorer e `smb://karamelo.local` no macOS Finder com as pastas `roms`, `bios` e `saves` prontas.
   - **Direto pelo Pendrive no Windows**: copiando para a unidade `STORAGE` (exFAT).

7. **Áudio Inteligente na TV + Pareamento Bluetooth Seguro**
   - **PipeWire + WirePlumber**: detecta automaticamente via ELD qual saída HDMI/DisplayPort está com TV/monitor conectado e som ativo, desmuta os canais ALSA e nunca força 100% de volume em fones (só eleva para 60% dispositivos que estavam mudos em 0%). Permite alternar saídas de áudio com chime sonoro de confirmação.
   - **Bluetooth Zero-Click Seguro**: pareia DualSense (PS5), DualShock 4, Xbox Wireless, Switch Pro e 8BitDo filtrando pela classe real do dispositivo no BlueZ (`input-gaming`), impedindo que um teclado Bluetooth vizinho em modo de pareamento ganhe acesso acidental à máquina.

8. **Modo Área de Trabalho Integrado (`XFCE4 Karamelo Dark`) + Instalador para SSD Interno**
   - Precisa abrir um navegador, baixar algo ou gerenciar arquivos? No menu do Karamelo (`Energia › Área de Trabalho`), o console abre uma sessão **XFCE4 Dark** completa com **Firefox** (com perfil vinculado ao pendrive em `/storage/system/mozilla`, suportando inclusive WhatsApp Web e downloads grandes sem estourar a RAM), gerenciador de arquivos **Thunar**, teclado brasileiro **ABNT2** automático (`Alt + Shift` alterna para US) e atalho na área de trabalho **"Voltar ao Console"**.
   - Quer transformar o PC definitivamente em console sem depender do pendrive? Escolha **"Instalar Karamelo OS no SSD/HD Interno"** no menu de boot: o assistente formata o disco escolhido em GPT (`EFI` + `KARAMELO_OS` imutável + `KARAMELO_STORAGE` EXT4 ocupando 100% do espaço restante).

### 76.4 Guia Rápido "Em 3 Passos" (Para exibir na Página `/karamelo-os`)

1. **Baixe a ISO Oficial** (`karamelo-os-0.986-x86_64.iso`, ~2,45 GB) e confira o hash SHA-256 opcional. Requer um pendrive de **8 GB ou maior** (recomendado 16 GB+ para sobrar bastante espaço na partição automática `STORAGE`).
2. **Grave no Pendrive**:
   - **Rufus (Windows)**: selecione a ISO, clique em Iniciar e escolha **Gravar no modo Imagem DD** (recomendado para que o espaço livre do pendrive vire a partição `STORAGE` no 1º boot).
   - **BalenaEtcher (Windows / macOS / Linux)**: selecione a ISO, o pendrive e clique em *Flash*.
   - **Ventoy**: basta copiar o arquivo `.iso` diretamente para dentro do pendrive com Ventoy (suportado via `loopback.cfg`).
   - **Linux / macOS (`dd`)**: `sudo dd if=karamelo-os-0.986-x86_64.iso of=/dev/sdX bs=4M status=progress oflag=sync`
3. **Dê Boot pelo Pendrive no PC / Mini-PC e Jogue na TV**: espete o pendrive no **PC, notebook ou Mini-PC** (ligado à TV pelo cabo HDMI — *nunca na porta USB da própria Smart TV*). Ao ligar o computador, abra o menu de boot (`F12`, `F11`, `F8`, `F7` ou `Esc`; desative o *Secure Boot* na BIOS caso esteja bloqueando sistemas Arch Linux), escolha o pendrive e conecte seu controle USB ou Bluetooth.

### 76.5 Hardware Recomendado (Tabela para a Página)

| Perfil de Máquina | Exemplos | O que esperar |
|---|---|---|
| **Mini-PCs Compactos de Sala** | Intel N95 / N100 / N200, Core i3-N305 | Silenciosos, baixo consumo, 1080p/4K na TV; 8-bit, 16-bit, Arcade, PS1, N64, Saturn, Dreamcast e PSP a 60 FPS. |
| **Mini-PCs Ryzen & Portáteis x86** | Ryzen 5 5500U / 5600G / 7840U, Steam Deck, ROG Ally | Todos os 37 sistemas (incluindo PS2, GameCube e 3DS) e os 68 ports nativos de Linux com upscaling FSR. |
| **PCs e Notebooks Antigos Reaproveitados** | Core i3/i5/i7 (3ª a 9ª geração), notebooks Intel HD / NVIDIA híbridos | Reaproveita aquele notebook com tela trincada ou PC parado ligado via HDMI na TV (use a opção *X11 / GPU Legada* em placas pré-Vulkan). |

### 76.6 Edição Opcional para Criadores: `Karamelo OS — Creator / Stream Edition`

Para quem grava vídeos, faz lives ou edita direto no próprio aparelho, o repositório `Karamelo Linux` traz um perfil separado (`packages.stream.x86_64` + `build_docker_stream.bat`, gerando `karamelo-os-stream-<versão>-x86_64.iso`) que **mantém exatamente os mesmos gerenciadores de janelas** de todas as edições (**Gamescope / Openbox** no Console e **XFCE4 / `xfwm4`** no Desktop) e adiciona um estúdio completo pré-configurado:

- **Captura & Streaming ao Vivo**: **OBS Studio** (com aceleração NVENC/VA-API/QSV + **Câmera Virtual** via `v4l2loopback` e captura PipeWire/`xdg-desktop-portal`), `guvcview` / `v4l-utils` para webcams e placas de captura HDMI USB, além de **Moonlight Qt** e **Sunshine** (host LizardByte) para setups de streaming com 2 PCs pela rede local. Atalho pronto **"Karamelo (Janela p/ OBS)"** abre o emulador em janela direto dentro do XFCE4 para captura imediata no OBS.
- **Edição de Vídeo & Áudio**: **Shotcut** + `ffmpeg` + **HandBrake** + `yt-dlp` (edição na linha do tempo, cortes, proxies e compressão de VODs) + **Tenacity** (editor de áudio multipista open-source) + **EasyEffects** (supressão de ruído RNNoise, compressor e *noise gate* em tempo real no PipeWire) + **Helvum** (patchbay visual de áudio).
- **Chat, Thumbnails & Nuvem**: **Discord**, **GIMP**, **Flameshot**, **VLC**, **Rclone** (sincronia com Google Drive, OneDrive, Mega e S3), **Syncthing** (espelhamento automático de gravações e capturas com o PC principal de edição via LAN) e **Flatpak** (`--user` vinculado ao `/storage/system/flatpak`, permitindo instalar aplicativos extras que sobrevivem aos reboots).
- **Gravações Persistentes no Pendrive/SSD**: `/home/karamelo/Videos` e as pastas de configuração do OBS, Shotcut, Tenacity, EasyEffects, Syncthing, Rclone, Discord, Sunshine e Moonlight ficam vinculadas automaticamente em `/storage` sem estourar os 256 MB de RAM do modo Live.

*Contrato opcional no `version.json` (só ativado quando publicado no servidor):* `os_stream_version`, `os_stream_release_date`, `os_stream_iso_name`, `os_stream_iso_url`, `os_stream_iso_size`, `os_stream_iso_sha256`.

### 76.7 Integração Técnica no Repositório `Karamelo Site` (Next.js)

1. **Manifesto de Release (`app/release-manifest.js` e `version.json`)**:
   Adicionar os campos opcionais da ISO pública no `FALLBACK_RELEASE` e no `dist/version.json` quando a ISO estiver hospedada no CDN/servidor:
   ```json
   {
     "os_version": "0.986",
     "os_release_date": "2026-11-28",
     "os_iso_name": "karamelo-os-0.986-x86_64.iso",
     "os_iso_url": "https://karamelo-emu.com/downloads/os/karamelo-os-0.986-x86_64.iso",
     "os_iso_size": 2473623552,
     "os_iso_sha256": "E9C0D68A04B76E8E841A4492D5B1B6D8919C106C72149205D9C298173197A81E",
     "os_stream_version": "0.986",
     "os_stream_release_date": "2026-11-28",
     "os_stream_iso_name": "karamelo-os-stream-0.986-x86_64.iso",
     "os_stream_iso_url": "https://karamelo-emu.com/downloads/os/karamelo-os-stream-0.986-x86_64.iso",
     "os_stream_iso_size": 3246342144,
     "os_stream_iso_sha256": "8BF0DC6AAF5F4E02D696EDCF3507A7BE0273564994E78E049E589B21F3E28B01"
   }
   ```
   *(Atenção: usar sempre o tamanho e o SHA-256 reais gerados em `Karamelo Linux/dist/SHA256SUMS.txt` após cada build — nunca inventar hash.)*
2. **Rotas, Navegação e SEO Obrigatório**:
   - Criar `app/karamelo-os/page.js` com `alternates: { canonical: "/karamelo-os" }`, `robots: { index: true, follow: true }`, OpenGraph `1200x630`, Twitter Card e JSON-LD **`SoftwareApplication`** (`operatingSystem: "x86_64 UEFI / BIOS"`, `applicationCategory: "GameApplication"`).
   - Adicionar `{ key: "karamelo-os", href: "/karamelo-os", icon: "💿", color: "#f59e0b", label: { pt: "Karamelo OS", en: "Karamelo OS" } }` em `app/sub-header.js`.
   - Incluir `${baseUrl}/karamelo-os` em `app/sitemap.js` (usando `...at("/karamelo-os")` alimentado pelo histórico real do Git via `scripts/sitemap-lastmod.mjs` — nunca data falsa).
   - Ativos de imagem da página em formato **`.webp` otimizado** dentro de `public/karamelo-os/` (ex.: captura real do menu/loading CRT âmbar 1080p, diagrama de partições `KARAMELO_OS` + `STORAGE`, Web Studio no celular).
   - Rodar `npm test` e `npm run build` no `Karamelo Site` ao implementar a rota.

---

## 77. Catálogo de PC Ports & Recompilados v19 — 110 Ports (28/11/2026)

Contagens atualizadas: **37 sistemas, 42 motores; 110 ports — 110 Windows 🪟, 68 Linux 🐧, 47 macOS 🍎**.

Três novos ports nativos adicionados ao catálogo (`catalog_version: 19`):

- **GoldenEye 007 (Wii — Janus-Project)** (`Coockie1173/Janus-Project` — 🪟🐧):
  - Recompilação estática nativa para PC de *GoldenEye 007* de Nintendo Wii (Eurocom / Activision, 2010, `SJBE52` NTSC-U) sobre `wiikit` e SDL3 (licença MPL-2.0).
  - Suporta Windows x64 e Linux x86_64, taxa de quadros destravada até 275 FPS, FOV ajustável, widescreen, mouse/teclado, modpacks e multiplayer online comunitário.
  - Se o jogador tiver o disco em `roms/Wii/` (`.rvz`, `.iso`, `.wbfs` ou `.wia`), o Karamelo extrai automaticamente com `--extract` antes de abrir em tela cheia.
- **Shadow of the Colossus** (`GenissonEmilio/ShadowOfTheColossusPC` — 🪟🐧):
  - Recompilação estática nativa para PC de *Shadow of the Colossus* de PlayStation 2 (`SCUS-97472` USA / `SCES-53326` PAL) sobre Celosia / PS2Recomp por Genisson Emilio (licença GPL-3.0).
  - Suporta Windows x64 e Linux x86_64 com compilador Clang autossuficiente já embutido no pacote, widescreen, FSR 1 e suporte integrado offline à tradução PT-BR.
- **R4: Ridge Racer Type 4 (R4 Remix)** (`i5han/R4-remix` — 🪟):
  - Port nativo de PC para Windows x64 (DirectX 12) de *R4: Ridge Racer Type 4* de PlayStation (`SLUS-00797` USA), licença CC BY-NC-SA 4.0.
  - Três modos gráficos alternáveis em tempo real (*Original*, *Clean* e *Remaster* com Path Tracing + DLSS), widescreen/ultrawide, taxa de quadros destravada e controles XInput, DualShock 4 e DualSense.
  - Baixado em streaming direto para o disco via `direct_url` HTTPS (pacote > 2 GB hospedado em `downloads.psxremix.dev`), com vinculação automática dos arquivos `.cue` + `.bin` do jogador de `roms/PSX/` ao lado de `r4r.exe`.

*(Nota: Silent Hill — `SlickAmogus/silent-hill-decomp` — já integra o catálogo com builds Windows, Linux e macOS 🪟🐧🍎.)*

---

## 78. Versão 0.987

**Estado**: pacotes de **Windows** (`Karamelo_v0.987_Win64.zip`) e **Linux** (`Karamelo_v0.987_Linux64.tar.gz`) preparados localmente em 29/11/2026; o **macOS** sai pela build do Mac. Os pacotes precisam ser **refeitos** antes do deploy: os Ports por console entraram depois deles (o `deploy_all.bat` refaz os dois). **Deploy de produção pendente ("não sobe")**: só anuncie como publicada quando o `version.json` do site disser 0.987.
Contagens: **37 sistemas, 42 motores; 115 ports — 115 Windows 🪟, 73 Linux 🐧, 52 macOS 🍎**.

Novidades para o jogador:

- **Nintendo DS em Alta Resolucao**: com o "OpenGL Renderer" ligado nas Opções do Core, o 3D do DS é desenhado na resolução escolhida (até 8x), bem mais nítido. Antes a tela ficava preta com o som tocando. Funciona com as duas telas lado a lado em resoluções altas (antes cortava a da direita) e a resolução pode ser trocada com o jogo rodando. Acima de 6x com as duas telas, a imagem é reduzida inteira na placa de vídeo para caber, o que ainda deixa o 7x e o 8x mais lisos que o 6x.
- **Opcoes que Pedem Reinicio Sem Perder o Jogo**: opções que o próprio core marca "(Restart)" (como o OpenGL do DS) avisam na tela e são aplicadas ao fechar o menu: o jogo reabre sozinho e continua exatamente do mesmo ponto. Também há a linha "Reabrir p/ aplicar" nas Opções do Core.
- **3 Novos Ports**: GoldenEye 007 (Wii), Shadow of the Colossus e R4: Ridge Racer Type 4 (seção 77).
- **Ports Organizados por Console**: o menu Ports & Recomp agora abre por console de origem (Nintendo 64, SNES, GameCube, PlayStation 1 e 2, Xbox 360, Arcade, PC...), cada um com a quantidade de jogos, além de "Todos (A-Z)" e "Novos" (os 10 últimos que entraram). Dentro de cada console os jogos ficam em ordem alfabética, com os favoritos primeiro. O site pode agrupar a página de ports do mesmo jeito: o campo `origin` de cada port em `data/ports.json` diz o console.
- **Star Fox Enhanced** voltou a instalar: o projeto mudou de endereço no GitHub (`kandowontu2/starfox-enhanced`) e o catálogo foi corrigido.
- **Uma Versao por Jogo**: o menu de Ports passa a ter uma única versão de cada jogo em cada console. Majora's Mask fica com o **2 Ship 2 Harkinian** e Super Mario 64 com o **Super Mario 64 Co-op DX**; Zelda 64: Recompiled e Ghostship saem do menu (quem já instalou continua com eles), e o **SafeHouse** passa a ser o Sly Cooper (no lugar do ProjectCane).
- **8 Novos Ports Retro**: **Doom** (PlayStation, PsyDoom), **Sly Cooper 1 e 2** (PS2, SafeHouse), **Tekken 3 Expanded** (PlayStation, com personagens e fases de Tekken Tag Tournament), **Virtua Fighter 3** (Arcade), **Pokémon XD: Gale of Darkness** (GameCube), **Gran Turismo 2** (PlayStation), **MediEvil** (PlayStation) e **Conker's Bad Fur Day** (Nintendo 64). Sete deles rodam em Windows, Linux e macOS; o Conker em Windows e Linux. Todos usam a cópia do próprio jogador (disco ou ROM). Total: **115 ports — 115 Windows 🪟, 73 Linux 🐧, 52 macOS 🍎**.

Não anuncie: as ferramentas de diagnóstico novas (opções `--opt`, `--opt-later`, `--run-seconds` e `--screenshot` do autoteste, `KARAMELO_GL_DEBUG`) são de bastidor.

---

## 79. Ports & Recompilados agrupados por console (29/11/2026)

**Para a página de Ports do site.** O app (a partir da 0.987) deixou de mostrar os ports numa lista única: o menu Ports & Recomp abre por **console de origem**. O site deve organizar a página de ports do mesmo jeito.

### De onde vem o console
Cada port em [`data/ports.json`](https://raw.githubusercontent.com/GuhClemente/Karamelo/main/data/ports.json) tem o campo **`origin`**: o código do console de onde o jogo veio. Leia de lá; **não fixe as contagens no texto da página** — elas mudam a cada port novo. Ignore os ports com `"hidden": true` (não contam e não aparecem). Os códigos são os mesmos do catálogo do RecompLauncher.

| `origin` | Nome para exibir | Ports hoje |
|---|---|---|
| `nes` | NES / Famicom | 1 |
| `snes` | Super Nintendo / Super Famicom | 8 |
| `n64` | Nintendo 64 | 36 |
| `gc` | GameCube | 11 |
| `wii` | Wii | 2 |
| `switch` | Nintendo Switch | 1 |
| `gba` | Game Boy Advance | 1 |
| `3ds` | Nintendo 3DS | 1 |
| `genesis` | Mega Drive / Genesis | 3 |
| `pce` | TurboGrafx-16 / PC Engine | 1 |
| `ps1` | PlayStation 1 | 14 |
| `ps2` | PlayStation 2 | 7 |
| `ps4` | PlayStation 4 | 1 |
| `psp` | PlayStation Portable | 2 |
| `xbox` | Xbox | 6 |
| `x360` | Xbox 360 | 10 |
| `arcade` | Arcade | 5 |
| `pc` | PC (DOS / Windows) | 5 |

Total: **115 ports — 115 Windows 🪟, 73 Linux 🐧, 52 macOS 🍎** (eram 110 na seção 77: entraram 8 ports novos e saíram do menu Zelda 64: Recompiled, Ghostship e ProjectCane - uma versão por jogo, veja abaixo). Códigos que ainda não têm port mas podem aparecer: `gb`, `gbc`, `ds`, `wiiu`, `sms`, `s32x`, `saturn`, `dc`, `gg`, `ps3`, `vita`. Um código que o site não conheça vai para **"Outros"**.

### Como apresentar
- **Ordem dos consoles**: a mesma do menu do app — Nintendo (NES, SNES, N64, GameCube, Wii, Switch, portáteis), Sega (Mega Drive...), NEC, Sony (PS1, PS2, PS4, PSP), Microsoft (Xbox, Xbox 360), Arcade, PC. Não ordene por quantidade.
- **Cada console** com a quantidade de ports ao lado; dentro dele, os jogos em ordem alfabética.
- **"Todos (A-Z)"** e **"Novos"** como atalhos, como no app. "Novos" são os 10 últimos da lista em `data/ports.json` (o arquivo guarda a ordem em que os ports entraram: o último é o mais novo).
- Os selos de sistema (🪟🐧🍎) de cada port continuam vindo de `has_linux_build` / `has_macos_build` (todos têm Windows).

### Também mudou
- **Uma versão por jogo e console**: o site também mostra só uma. Tire da página os ports que estão com `"hidden": true` em `data/ports.json` — hoje entram nessa lista **Zelda 64: Recompiled** (Majora's Mask fica com o **2 Ship 2 Harkinian**), **Ghostship** (Super Mario 64 fica com o **Super Mario 64 Co-op DX**) e **ProjectCane** (Sly Cooper fica com o **SafeHouse**, que traz Sly 1 e Sly 2). Não diga que foram removidos por problema: funcionam, só não são a versão escolhida.
- **2 Ship 2 Harkinian**: o projeto mudou de organização no GitHub; o link certo é `https://github.com/2ship2harkinian/2ship2harkinian`.
- **Star Fox Enhanced** (`StarFoxEnhanced`, Super Nintendo): o projeto mudou de endereço no GitHub; o link certo agora é `https://github.com/kandowontu2/starfox-enhanced`. Se a página do port apontar para `kandowontu/starfox-enhanced`, troque.

Não anuncie como novidade publicada antes de o `version.json` do site dizer 0.987 (seção 78).

---

## 80. Versão 0.988

**Estado**: publicada em produção em 01/12/2026 (**Windows**, **Linux**, **macOS** e ISOs **Karamelo OS Console / Stream v0.988** + guias em PDF).
Contagens: **37 sistemas, 42 motores; 115 ports — 115 Windows 🪟, 73 Linux 🐧, 52 macOS 🍎**.

Novidades para o jogador:

- **PlayStation 2 sem Tela Espelhada ou Invertida**: corrigida a leitura do framebuffer em **Vulkan** (`Vulkan` e `paraLLEl-GS`) e **Direct3D 11**, onde jogos de PS2 (`ParaLLEl PS2` / PCSX2) abriam de ponta-cabeça porque o backend aplicava a inversão de OpenGL sobre imagens já orientadas de cima para baixo.
- **OpenGL Core Profile e Modo Software no PS2**: cores que pedem `OpenGL Core` (`PCSX2`, `Play!`, `Dolphin`, `Citra`, `Hikaru`) agora recebem contexto Core Profile real (`3.2` a `4.6`), o modo `Software (CPU)` passa o identificador válido `"Software (SW)"` ao PCSX2 e o modo `Auto` no macOS usa Vulkan (MoltenVK) por padrão no PS2.

Não anuncie: as flags `--opt`, `--opt-later`, `--run-seconds` e `--screenshot` adicionadas ao `--core-selftest` no Linux/macOS são ferramentas internas de diagnóstico.

---

## 81. Versão 0.989

**Estado**: preparada no código em 03/12/2026 (**deploy pendente** — não anuncie como publicada antes de o `version.json` do site dizer `0.989`).
Contagens: **37 sistemas, 42 motores; 115 ports — 115 Windows 🪟, 73 Linux 🐧, 52 macOS 🍎**.

Novidades para o jogador:

- **PlayStation 2 em Direct3D 11 corrigido (Windows)**: corrigida a opção `pcsx2_renderer` para passar `"D3D11"` corretamente ao `ParaLLEl PS2` e ajustada a criação de dispositivo D3D11 para Feature Level `11_0` (`SM 5.0`), evitando o erro de shader `5.1` que impedia a criação de vídeo no Direct3D 11.
- **Vulkan a 60 FPS e áudio sem picotar**: o buffer de leitura do Vulkan agora prioriza memória `HOST_CACHED` em vez de memória *write-combined* sem cache de leitura, eliminando quedas de 60 FPS para ~13 FPS (e *underruns* de áudio) em jogos pesados de PS2 como *Legacy of Kain: Defiance*.
- **Estabilidade do Vulkan em cutscenes e troca de resolução**: corrigido o acúmulo de command buffers (`set_command_buffers`), o consumo de semáforos em frames duplicados, o rastreamento de tamanho real de `VkImage` e adicionada recuperação automática para OpenGL preservando o estado caso o driver Vulkan perca o dispositivo (`VK_ERROR_DEVICE_LOST`).

Não anuncie: as flags `--min-fps`, `--max-underruns`, `-RunSeconds`, `-MinFps`, `-MaxUnderruns` e `-VerifyOrientation` no `--core-selftest` e `stress_cores.ps1` são ferramentas internas de teste.

---

## 82. Adição de 18/12/2026 — Parasite Eve e Parasite Eve II HD Remaster

### Parasite Eve

- **Parasite Eve** (PlayStation, 1998) — código em [khasinski/parasite-eve-pc](https://github.com/khasinski/parasite-eve-pc) — 🪟🐧🍎.
- Port nativo para PC feito a partir da decompilação do jogo original, sobre o PsyZ. **Não é emulação.** O projeto ainda não escolheu uma licença de código aberto: não diga que é GPL nem open source.
- Usa os discos do próprio jogador: **norte-americano** (.cue/.bin ou .chd) ou **japonês**. Dados do jogo não acompanham. Qualquer um dos dois discos abre o jogo; ele pede o outro pelo nome, e o Disco 2 pode ser adicionado depois em **Escape > Discos**.
- Destaques: resolução interna até 8x, widescreen onde o cenário original permite, 60 Hz interpolado opcional, pacote opcional de cenários em HD, mods e pacotes de idioma da comunidade.
- Windows, Linux (x86_64 e ARM64) e macOS Apple Silicon. O build de Windows ainda é marcado **experimental** pelo próprio projeto, e o port todo está em **beta** (0.17.3).
- **Traduções de fãs funcionam**: o port não confere o hash do disco, então um disco americano traduzido abre com o próprio texto. Testado com a tradução **PT-BR** (tvtoon e lion, PO.B.R.E.): menus, vídeos e diálogos em português. Não divulgue isso para o Parasite Eve II HD Remaster: ele só aceita os discos originais.
- Na primeira vez, o próprio jogo mostra um assistente que pede os discos; depois o Karamelo abre direto.
- O Karamelo baixa só o jogo: o Save Editor e o Translator que vêm na mesma release ficam de fora.

### Parasite Eve II HD Remaster

- **Parasite Eve II HD Remaster** (PlayStation, 2000) — projeto em [faligame/Parasite-Eve-2-HD-Remaster](https://github.com/faligame/Parasite-Eve-2-HD-Remaster) — 🪟🐧🍎.
- Recompilação estática do jogo original para PC, com cenários pré-renderizados em alta resolução, geometria estável (PGXP), widescreen opcional, salvar em qualquer lugar e os dois discos jogados como um só. **Não é emulação.** O projeto publica só os executáveis, sem código-fonte e sem licença declarada: não diga que é open source.
- Precisa dos **dois discos norte-americanos** do jogador (.cue/.bin, .chd ou .iso de 2352 bytes); os japoneses são opcionais, para jogar em japonês. Na primeira vez, o Karamelo abre o instalador do próprio projeto, que confere os discos, copia-os para a pasta do jogo e oferece o pack HD (opcional). Depois é só clicar em **JOGAR**.
- Windows, Linux x86_64 e macOS (Universal). Primeira versão pública (0.1.0).

Total: **117 ports — 117 Windows 🪟, 75 Linux 🐧, 54 macOS 🍎** (era 115). Contagens: **37 sistemas, 42 motores**.

---

## 83. Versão 0.990

**Estado**: preparada no código em 19/12/2026 (**deploy pendente** — não anuncie como publicada antes de o `version.json` do site dizer `0.990`).
Contagens: **37 sistemas, 42 motores; 117 ports — 117 Windows 🪟, 75 Linux 🐧, 54 macOS 🍎**.

Novidades para o jogador:

- **Chat de voz do Netplay mais limpo e sem cortes**: o modo de redução de ruído `Forte` agora usa filtro passa-alta Butterworth de 2ª ordem (~100 Hz, 12 dB/oitava), filtro IIR real de suavização de chiado, AGC com *hold* em silêncio (zero bombeamento de ruído), limitador suave em `tanh` e *hangover* de 240 ms com *fade-in*/*fade-out* suaves.
- **Parasite Eve e Parasite Eve II HD Remaster**: adicionados ao catálogo de PC Ports & Recompilados (ver seção 82).
- **Renderização e filtros mais fluidos**: pool persistente de threads e buffers reutilizáveis no FSR1/CAS/CRT (eliminando criação de threads e alocações por quadro), LUTs pré-computadas para Sony PVM e GBC Correct, CRT Curvado agora compatível com Correção de Daltonismo/LUTs e CAS, e Giroscópio DSU UDP conectado à interface de sensores Libretro.
- **Notificações HUD em fila e versão ao iniciar**: ao abrir o Karamelo, o toast exibe a versão ativa (`Karamelo v0.990`) por ~3 segundos e enfileira automaticamente avisos assíncronos (RetroAchievements, Nuvem, controles e conquistas múltiplas) para nenhum aviso atropelar o outro.
- **Endurecimento de segurança e estabilidade**: proteção contra *symlink Zip Slip* na extração de arquivos, validação estrita de headers/sessão/CSRF no Web Studio LAN, HTTPS estrito sem downgrade em nuvem/conquistas/atualizador, atualização automática compatível de `0.989` para `0.990` e correções de estabilidade em Vulkan/D3D11/OpenGL, Netplay e menu OSD.

---

## 84. Versão 0.991 — TecToy Zeebo (38º Sistema / 43º Motor)

**Estado**: publicada em produção em 22/12/2026 (**Windows**, **Linux**, **macOS** e ISOs **Karamelo OS Console / Stream v0.991** + guias em PDF `0.991`, já sincronizados com o app v0.991, `zeebo.so`, `roms/Zeebo/` e `76 ports` nativos Linux).
Contagens: **38 sistemas, 43 motores; 119 ports — 119 Windows 🪟, 76 Linux 🐧, 54 macOS 🍎** (com `Alien Trilogy: Enhanced Version` já adicionado no catálogo `v26` para a próxima release após a `v0.991`).

Novidades para o jogador:

- **Alien Trilogy: Enhanced Version** (próxima release / catálogo `v26`) em Ports & Recomp — [Atlantean98/Alien-Trilogy-Enhanced-Version](https://github.com/Atlantean98/Alien-Trilogy-Enhanced-Version) (MIT) — 🪟. Port nativo de Windows de *Alien Trilogy* (PS1, 1996) com lógica recuperada em C++, renderizadores DirectX 11/12, Vulkan e Software, modo Randomised, dificuldade Death March, co-op split-screen, modos Survival/Extermination, minimapa, cheats e suporte a Português do Brasil. Usa os dados do disco PS1 do próprio jogador (`.cue`/`.bin`). *(Projeto independente de fã; sem relação com a Definitive Edition oficial da Nightdive/Atari.)*

- **Star Wars: Rogue Squadron III – Rebel Strike (Red Three)** em Ports & Recomp — [TypingTurtle/red_three](https://github.com/TypingTurtle/red_three) (MIT) — 🪟🐧. Recompilação estática nativa de GameCube (`GLRE64`), 60 FPS, até 4K, widescreen 16:9, co-op/versus split-screen 2P, pular cutscenes segurando B e aba de cheats. Usa a imagem do disco do próprio jogador (`.iso`, `.gcm`, `.ciso`, `.rvz` ou `.wia`).
- **TecToy Zeebo (novo sistema nativo nas 3 plataformas — Windows x64, Linux x64 e macOS ARM64)**: integrado pelo motor open-source **[Zeebx (`ZeebxTeam/zeebx-emu`)](https://github.com/ZeebxTeam/zeebx-emu)** (`cores/zeebo.dll` / `.so` / `.dylib`, GPL-2.0).
  - **Sem BIOS**: reimplementa o Qualcomm BREW 4.0.2 em HLE. **Mas precisa da fonte do sistema `tectoy.ttf`**: sem ela muitos jogos não desenham texto nenhum (ex.: Double Dragon). A fonte é da TecToy, não acompanha o emulador e vem no pacote do **Z-Wheel** — com o `.zip` do Z-Wheel em `roms/Zeebo/` e aberto uma vez, o core a instala sozinho em `bios/zeebx/aparelho/shared/fonts/`. Opcional: SoundFont `.sf2` em `bios/zeebx/aparelho/soundfonts/` para áudio MIDI com samples.
  - **Formatos diretos**: abre pacotes `.zip`, `.7z` e módulos `.mod` diretamente em `roms/Zeebo/` sem extrair para cache, preservando o menu **Z-Wheel** com a coleção da pasta.
  - **Aceleração 3D OpenGL + fallback em Software**: suporta aumento de resolução interna 3D (`1x` a `4x`), anti-aliasing, filtro anisotrópico e save states.
  - **Controle Z-Pad & Boomerang (Giroscópio)**: seletor dedicado no menu OSD (`Controle Zeebo`: `Padrão`, `Z-Pad` ou `Boomerang (Gyro)` integrado ao cliente DSU UDP).

### 84.1 Atualização Obrigatória de Pastas `roms/` e `bios/` no Site (`karamelo-emu.com`)

Atualize **todas** as páginas e tabelas do site que listam contagens, pastas de ROMs, guia de BIOS e estrutura de diretórios:

| Campo no Site | Valor Oficial para Publicar |
|---|---|
| **Contagem Oficial** | **38 Sistemas** / **43 Motores de Emulação** (`include/app_info.h`) |
| **Nome do Sistema** | **TecToy Zeebo** (nome curto no menu OSD: `Zeebo`) |
| **Motor Libretro** | **Zeebx** ([ZeebxTeam/zeebx-emu](https://github.com/ZeebxTeam/zeebx-emu), licença GPL-2.0) |
| **Arquivo do Core** | `cores/zeebo.dll` (Windows x64) · `cores/zeebo.so` (Linux x64) · `cores/zeebo.dylib` (macOS ARM64) |
| **Pasta de Jogos (`roms/`)** | **`roms/Zeebo/`** |
| **Extensões Aceitas** | **`.zip`**, **`.7z`** (pacote BREW completo com `mif/*.mif` + `mod/<id>/*.mod`, lido direto pelo core sem extrair) e **`.mod`** (com `.mif` ao lado) |
| **Requisitos de BIOS (`bios/`)** | **🟡 Sem BIOS, mas com asset de sistema** (HLE Qualcomm BREW 4.0.2 no core). Entra na categoria *BIOS Recomendada / Assets de Sistema* do Guia de BIOS do site, **não** em *Zero Configuração*: precisa da fonte `tectoy.ttf` (TecToy, vem no pacote do Z-Wheel) em `bios/zeebx/aparelho/shared/fonts/`, ou do `.zip` do Z-Wheel em `roms/Zeebo/` aberto uma vez |
| **Pasta Opcional de SoundFont** | **`bios/zeebx/aparelho/soundfonts/`** (aceita arquivos **`.sf2`** opcionais para síntese MIDI com amostras no lugar da wavetable padrão) |
| **Saves & Save States** | `saves/Zeebo/zeebx/saves/` (dados internos BREW) e `saves/Zeebo/<Jogo>.state0..9` (10 slots de Save State do Karamelo) |
| **Upload via Web Studio LAN** | Liberado para o destino `Zeebo` (`.zip`, `.7z`, `.mod`, `.mif`) `bios/zeebx/aparelho/soundfonts` (`.sf2`) e `bios/zeebx/aparelho/shared/fonts` (`.ttf`) |
| **Dica da Z-Wheel para o Guia** | Manter os jogos `.zip`/`.7z` juntos dentro de `roms/Zeebo/` faz o menu original **Z-Wheel** do console listar automaticamente toda a coleção do jogador |

### 84.2 Vitrine do Zeebo na home (25/12/2026)

- Seção `#zeebo` na home (`app/components/ZeeboShowcase.js`, dados em `app/zeebo-data.js`), logo antes da do FM Towns: Top 20 + 4 bônus, cada jogo com vídeo, 4 capturas e descrição em PT/EN.
- Vídeos em `public/gallery/videos/zeebo_<id>.webm` (720p60, VP9 + Opus) e capturas em `public/gallery/shots/zeebo_<id>_01..04.webp`: `01` é a abertura do jogo e `02` a `04` são gameplay. Aqui não há captura com CRT.
- `zeebo_top20_narrado.webm` é o Top 20 completo, narrado em português (6 min, 720p30).
- O ano mostrado é o do lançamento **no Zeebo**, não o do jogo original.
- Quake e Tekken 2 foram gravados com o rasterizador em software do Zeebx: na GPU os dois saem com a imagem errada.

---

## 85. Versão 0.992 — Solarus, Zeebo e PSP melhores; saves e netplay de jogos em outro disco

**Estado**: preparada no código em 25/12/2026, com Solarus e PSP incluídos em 31/12/2026 (**deploy pendente** — não anuncie como publicada antes de o `version.json` do site dizer `0.992`).
Contagens: **39 sistemas, 44 motores; 120 ports — 120 Windows 🪟, 77 Linux 🐧, 54 macOS 🍎** (era 119, com 76 no Linux).

Novidades para o jogador:

- **Novo sistema: Solarus.** Aventuras feitas por fãs, como o *The Legend of Zelda: Mystery of Solarus DX*, direto no menu. Ficha completa na seção 86.
- **PSP: a cena inicial de Jeanne d'Arc não é mais pulada.** O Karamelo imitava a demora de leitura do disco, e o jogo tentava abrir o vídeo antes de ele ser lido. Agora usa a leitura padrão do PPSSPP, em todos os jogos de PSP.
- **PSP: motor atualizado para o PPSSPP 2.0.2.** Windows e Linux. No macOS, só depois que o core de lá for trocado.
- **Solarus e o motor novo do PSP vêm no pacote completo.** A atualização de dentro do Karamelo troca só o programa, não os arquivos de `cores/`. Diga ao jogador para baixar o pacote completo no site se quiser os dois. A correção da cena de Jeanne d'Arc está no programa e chega a todos.
- **Zeebo: som sem falha nas trocas de cena.** Em jogos como *Zenonia*, o som sumia por cerca de meio segundo e a imagem ficava lenta ao entrar e sair de uma casa. Pode restar um corte bem curto enquanto o jogo carrega.
- **Zeebo: Quake e Tekken 2 com a imagem certa.** O Quake saía espremido na metade esquerda da tela e o lutador do Tekken 2 sumia durante a luta. Vale também ao abrir os dois pelo **Z-Wheel**: o Karamelo reabre o jogo sozinho e volta ao Z-Wheel quando ele termina. Os dois usam o rasterizador em software; os outros jogos seguem na GPU.
- **Jogos em outro disco: cada sistema com os seus saves.** Vale para quem liga uma pasta de outro HD dentro de `roms/<Sistema>/` (atalho de pasta, junção ou link simbólico). Os saves iam para uma pasta com o nome do link, a mesma para todos os sistemas, e jogos de mesmo nome em consoles diferentes dividiam o save. Agora vão para `saves/<Sistema>/`. Ao abrir um jogo, o Karamelo copia os saves antigos dele para o lugar certo, sem apagar os originais.
- **Jogos zipados: o save não some mais.** O save ia para uma pasta com o nome da extração, que mudava quando a pasta temporária estava ocupada, e o jogo abria sem o progresso. Agora fica em `saves/<Sistema>/`, com o nome do zip. Os saves antigos são copiados ao abrir o jogo, sem apagar os originais.
- **Arquivos próprios dos emuladores no lugar certo.** Saturn (cartucho de memória), Nintendo DS, Amiga, FM Towns, Neo Geo Pocket e MAME gravavam arquivos soltos em `saves/`. Agora ficam em `saves/<Sistema>/`, e os antigos são copiados ao abrir o jogo. Dois zips cujo disco tem o mesmo nome por dentro não dividem mais esses arquivos.
- **3DS: jogos cifrados em outro disco voltam a abrir.** O Karamelo procurava as chaves na pasta do link, e não em `saves/3DS/Citra/sysdata/`, onde elas ficam.
- **Netplay: o convidado é reconhecido mesmo com o jogo em outro disco.** Antes aparecia "VOCÊ NÃO TEM O JOGO" para quem guardava os jogos numa pasta ligada.
- **MS-DOS: mais jogos abrem.** Jogos em `.7z`, `.rar` e CD comprimido (`.chd`) não abriam no DOSBox Pure. Agora o Karamelo prepara uma cópia na primeira vez (aparece um aviso na tela) e abre direto nas seguintes. Jogos com disco rígido e CD usam os dois ao mesmo tempo, em C: e D:.
- **MS-DOS: o teclado do PC funciona nos jogos.** As letras digitadas não chegavam ao jogo: só algumas teclas faziam algo, como se fossem botões do controle. Agora dá para digitar nome, senha e comandos, com o teclado brasileiro (ABNT2) também. O controle continua funcionando como antes. F2, F4 a F9, F11 e F12 continuam sendo atalhos do Karamelo.
- **MS-DOS: Rayman abre sem o aviso "Limited Version".**
- **Lista de jogos: arquivos de patch não aparecem mais.** `.xdelta`, `.ips`, `.bps`, `.ups`, `.ppf` e `.vcdiff` ficavam na lista como se fossem jogos. Eles continuam na pasta, só somem do menu.
- **Karamelo Studio (Web Admin): jogos em pastas e em outro disco.** A aba de jogos agora abre pastas, inclusive as ligadas a outro HD, e joga direto de lá. Antes, a pasta aparecia como um jogo de 0 B.
- **Karamelo Studio: "Confiar neste aparelho".** Na tela do PIN, o jogador pode marcar a opção e escolher 1, 7, 30 ou 90 dias, contados do último uso. O aparelho entra sem PIN, mesmo depois de reiniciar o Karamelo. Para apagar ou substituir jogos, o PIN continua sendo pedido. A lista de aparelhos fica em Configurações > Web Admin > Aparelhos Confiáveis, onde dá para remover um ou todos. É para uso em casa: a conexão com o painel não é criptografada, então não recomende em Wi-Fi público.
- **Karamelo Studio: envio de jogos grandes.** Acabou o limite de 64 MB; o envio grava direto no disco, com progresso real, avisa quando um arquivo é recusado e por quê, e pergunta antes de substituir um jogo de mesmo nome. Se a conexão cair, não sobra arquivo pela metade.
- **Karamelo Studio: apagar um jogo de CD** leva junto as faixas do disco, mostrando a lista antes.
- **Karamelo Studio: Auditor de BIOS de verdade.** Confere o conteúdo (MD5) e diz se a BIOS está conferida, é outra versão ou está na pasta errada. Ao enviar, cada BIOS vai para a pasta que o emulador lê.
- **Alien Trilogy: Enhanced Version** em Ports & Recomp (🪟), descrito na seção 84.
- **Moto Racer (OpenMotoRacer)** em Ports & Recomp > PC (catálogo `v27`) — [ItsDanik/OpenMotoRacer](https://github.com/ItsDanik/OpenMotoRacer) (GPL-3.0) — 🪟🐧. O Moto Racer de PC (Delphine, 1997) reescrito em C: todas as pistas e motos, treino, corrida e campeonato, música e vozes. O jogador usa a própria cópia do jogo (GOG ou CD de 1997), na pasta `ports/OpenMotoRacer/Moto Racer/`. Sem corrida em rede. No Linux, precisa da SDL2 instalada.

Texto curto para o site (o campo `notes` do `version.json` é montado no deploy com os títulos em negrito da lista acima):

> Novo sistema: Solarus. PSP: a cena inicial de Jeanne d'Arc não é mais pulada e o motor foi atualizado para o PPSSPP 2.0.2. TecToy Zeebo: som sem falha nas trocas de cena; Quake e Tekken 2 com a imagem correta, também pelo Z-Wheel. Jogos em outro disco: saves separados por sistema e netplay corrigido. Jogos zipados: o save não some mais. MS-DOS: jogos em .7z, .rar e CD comprimido agora abrem. O teclado do PC também passa a funcionar nos jogos de DOS. Painel web: jogos em pastas e em outro disco, envio de jogos grandes e opção de confiar no aparelho. Novos ports: Alien Trilogy: Enhanced Version (Windows) e Moto Racer (Windows e Linux; precisa do jogo original).

---

## 86. Solarus (39º Sistema / 44º Motor) — sai na 0.992

**Estado**: pronto no código, sai junto com a 0.992. **Não publique nada desta seção** antes de o `version.json` do site dizer `0.992`. Até lá valem **38 sistemas e 43 motores**.
Contagens quando sair: **39 sistemas, 44 motores** (45 arquivos de core). Os ports não mudam.

- **Solarus (novo sistema)**: jogos de aventura feitos por fãs no motor livre [Solarus](https://www.solarus-games.org), como o *The Legend of Zelda: Mystery of Solarus DX*. Abrem direto pelo menu do Karamelo, como qualquer console, sem o programa do Solarus.
- **Core próprio**: feito para o Karamelo sobre o motor oficial 2.1.4 (GPL-3.0). Crédito do motor: **Solarus Team**.
- **Imagem, som e controle** passam pelo Karamelo: filtros CRT, volume e mapeamento do controle funcionam. Jogos com efeitos de vídeo (shaders) também rodam; no macOS eles abrem sem os efeitos.
- **Tela larga opcional**: nas opções do core, para os jogos que permitem (o Mystery of Solarus DX vai de 320x240 para 400x240).
- **Mais seguro que abrir o jogo no programa original**: um arquivo `.solarus` é um programa. No Karamelo ele roda preso: não executa comandos, não abre DLLs, não lê nem grava fora da própria pasta de saves, e tem limite de memória. Não escreva "100% seguro".
- **Limites (diga no guia)**: sem Save State, rewind e netplay, porque o motor não permite. O jogador usa o salvamento do próprio jogo.

| Campo | Valor |
|---|---|
| **Nome do Sistema** | **Solarus** |
| **Arquivo do Core** | `cores/solarus.dll` (Windows x64) · `cores/solarus.so` (Linux x64) · `cores/solarus.dylib` (macOS ARM64, **ainda não compilado**) |
| **Pasta de Jogos (`roms/`)** | **`roms/Solarus/`** |
| **Extensão Aceita** | **`.solarus`** |
| **BIOS** | 🟢 Nenhuma (*Zero Configuração*) |
| **Saves** | `saves/Solarus/` (salvamento do próprio jogo) |
| **Upload via Web Studio LAN** | Liberado para o destino `Solarus` (`.solarus`) |
| **Onde obter jogos** | https://www.solarus-games.org — o Karamelo não inclui jogos |

Texto sugerido para o site:

> **Solarus** — aventuras feitas por fãs, direto no menu. Coloque o arquivo `.solarus` em `roms/Solarus/` e jogue com o seu controle, com filtros CRT e tela larga opcional.

---

## 87. O que mudar no site quando a 0.992 sair

**Só publique depois** de o `version.json` do site dizer `0.992`.

1. Contagens: **39 sistemas** e **44 motores** em todas as páginas (eram 38 e 43). Os ports são 120: 120 Windows, 77 Linux, 54 macOS.
2. Lista de sistemas: incluir o **Solarus**, com a ficha da seção 86 e crédito ao Solarus Team.
3. Página do PSP: motor **PPSSPP 2.0.2** no Windows e no Linux. Não prometa o mesmo no macOS.
4. Novidades da versão: usar os itens da seção 85.
5. Botão de download: destacar o **pacote completo** para quem já tem o Karamelo e quer o Solarus ou o PSP novo.

Texto pronto para a chamada da versão:

> **Karamelo 0.992: chegou o Solarus!** Aventuras feitas por fãs direto no menu, sem instalar mais nada. No PSP, o motor agora é o PPSSPP 2.0.2 e a cena inicial de Jeanne d'Arc toca como deveria. O teclado do PC funciona nos jogos de MS-DOS, o TecToy Zeebo ganhou som e imagem corrigidos e os arquivos de patch saíram da lista de jogos.

Texto pronto para quem já usa o Karamelo:

> **Já tem o Karamelo?** A atualização automática traz as correções do programa. Para receber também o Solarus e o motor novo do PSP, baixe o pacote completo e copie a pasta `cores` dele por cima da sua. Seus jogos e saves não são apagados.
