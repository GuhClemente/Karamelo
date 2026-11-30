# Catálogo de Ports & Recomp

Desde a v0.9.78 a lista de ports nativos não está mais no código C++. Ela é um
arquivo de dados:

| Arquivo | Papel |
|---|---|
| `data/ports.json` | **Fonte da verdade.** Um objeto por port. |
| `include/ports_catalog_json.h` | Cópia embutida no executável, gerada por `tools/embed_ports.py`. Não editar à mão. |
| `https://karamelo-emu.com/downloads/ports.json` | Cópia publicada. O app baixa em segundo plano e usa a partir do próximo início. |
| `Config/ports_cache.json` (na pasta do app) | Onde o app guarda o catálogo baixado. |

Por que embutido **e** online: o auto-update troca só o executável. Um
`ports.json` solto ao lado dele nunca chegaria a quem atualizou pelo app, por
isso o binário sempre carrega uma cópia própria. O catálogo online só vale se
for **mais novo** (`catalog_version` maior) e passar na validação; um arquivo
corrompido ou antigo é ignorado e o app segue com o embutido.

## Adicionar ou alterar um port

1. Edite `data/ports.json`. Os campos estão documentados em
   `include/port_catalog.h` (`struct PortDefinition`). Os obrigatórios são `id`
   (vira a pasta `ports/<id>/`; só letras, números, `_` e `-`) e
   `display_name`. Os demais são opcionais e só aparecem quando diferem do
   padrão, mas **todo port deve ter `origin`**: o console de onde o jogo veio,
   com o mesmo código do catálogo do RecompLauncher (`n64`, `snes`, `gc`,
   `wii`, `ps1`, `ps2`, `psp`, `xbox`, `x360`, `genesis`, `arcade`, `pc`...).
   O menu de Ports agrupa a lista por ele (Ports & Recomp > Nintendo 64...), e
   o teste `PortCatalogEveryPortHasOrigin` reprova o build sem ele. O
   `tools/recomp_feed_scan.py` já mostra o código de cada candidato (é o
   título de cada seção do relatório).
2. **Aumente `catalog_version`** em 1. Sem isso, quem já tem o app não troca
   para o catálogo novo.
3. Atualize as contagens em `CREDITS.md` (tabela e a linha
   "**X de Y têm build Linux** e **Z de Y têm build macOS**"), `docs/SITE_SYNC.md`,
   `src/web_admin.cpp`, `CLAUDE.md` e `AGENTS.md`.
4. Rode `python tools/embed_ports.py` e depois `compile.bat`.
   Os testes (`tests/test_port_catalog.cpp`) reprovam o build se:
   - o JSON for inválido, tiver `id` repetido ou caminho que saia da pasta do port;
   - o cabeçalho embutido estiver diferente de `data/ports.json`;
   - as contagens do `CREDITS.md` não baterem com o catálogo.
5. Commite `data/ports.json` e `include/ports_catalog_json.h` juntos.
6. Publique:
   - **só o catálogo**, sem release do app: `deploy_ports_catalog.bat`;
   - ou junto de uma release: os scripts `deploy_all.bat`, `upload_to_server.bat`,
     `deploy_linux.sh` e `deploy_macos.sh` já enviam `data/ports.json`.

## Uma versão por jogo e console

O menu mostra **uma única versão de cada jogo em cada console**. Duas versões
do mesmo jogo só fazem o jogador perguntar qual abrir, e dobram a manutenção.
Antes de adicionar um port, procure no `data/ports.json` (inclusive entre os
`hidden`) se o jogo já está lá com o mesmo `origin`. Se estiver, só troque
quando a versão nova for melhor, por esta ordem:

1. Build para mais sistemas (Windows, Linux, macOS).
2. Ativa: release nos últimos 12 meses.
3. Mais usada: downloads e estrelas (o `tools/recomp_feed_scan.py` mostra os
   dois).
4. Não feita com IA (o relatório do mesmo script marca).

A versão que sai **não é apagada**: fica com `"hidden": true` e o motivo em
`notes`, para quem já instalou continuar com a pasta (Zelda 64: Recompiled e
Ghostship, em 29/11/2026). O mesmo jogo em **consoles diferentes** não é
duplicata (GoldenEye 007 de N64 e de Wii, por exemplo), nem um jogo de fã feito
a partir de outro (Infinite Mario 64).

## Conferir o que o app carregou

- `karamelo.log` registra uma linha `[PORT-CATALOG]` por início: qual catálogo
  (embutido ou baixado), a versão e quantos ports.
- `Karamelo.exe --dump-port-catalog arquivo.json` grava o catálogo em uso no
  mesmo formato do `data/ports.json`.
- `Karamelo.exe --list-ports` lista o que cada port resolveu no disco.

## Port que compila no primeiro uso

O Project Tandem não traz o jogo pronto, e o launcher dele abre o jogo e fecha.
Quatro campos cobrem esse caso, e todos são opcionais:

| Campo | O que faz |
|---|---|
| `setup_relpath` | Instalador do projeto, relativo à pasta do port. |
| `setup_args` | Argumentos do instalador. Aceita `{iso}`, como `launch_args`. |
| `setup_done_relpath` | Enquanto este arquivo não existir, o instalador roda antes do launcher, em um console próprio. Se ele falhar, o launcher não inicia. |
| `detached_process` | Nome do executável do jogo. O Karamelo só volta quando esse processo, rodando de dentro da pasta do port, fechar. |

Os campos só funcionam a partir da v0.98. Um app mais antigo ignora os quatro e
abriria só o launcher, que recusa por falta de instalação. Por isso, publique um
catálogo com port desse tipo **junto com a release** do app, e não sozinho com
`deploy_ports_catalog.bat`.

## Campo `notes`

Texto livre para quem mantém o catálogo (por que um flag está assim, quando a
release foi conferida). O app nunca lê. As notas que existiam como comentário
na antiga tabela C++ foram trazidas para este campo.

## Versão e SHA-256 fixos

Cada port com repositório no GitHub tem, no catálogo:

- `release_tag`: a release exata que o app instala. Uma release nova do projeto
  não muda nada para o jogador até o catálogo ser atualizado.
- `asset_sha256`: o SHA-256 de cada arquivo daquela release que o app pode
  baixar. Arquivo fora da lista ou com hash diferente é recusado e apagado -
  um repositório invadido ou um arquivo trocado na release não chega ao PC
  do jogador.

Port sem esses campos (hoje: os que não publicam release com arquivos e o
Foxhollow, que usa feed próprio) continua instalando a release mais nova, como
antes.

`tools/pin_ports.py` preenche e atualiza os dois campos (usa o `digest` que o
GitHub publica; quando falta, baixa o arquivo e calcula):

```
python tools/pin_ports.py               # fixa os ports ainda sem versão
python tools/pin_ports.py --update       # move todos para a release mais nova
python tools/pin_ports.py --port ID --update
python tools/pin_ports.py --check        # só lista quem tem versão nova
```

Ele sobe `catalog_version` e regera o cabeçalho embutido quando algo muda.

## Automação (GitHub Actions)

- `.github/workflows/build.yml`: build e testes no Windows, Linux e macOS em
  todo push e pull request. Os testes incluem as checagens do catálogo.
- `.github/workflows/ports.yml`:
  - **PR que mexe no catálogo**: compila e instala de verdade cada port
    novo ou alterado (`tools/validate_ports.ps1`, que roda
    `Karamelo.exe --install-port`). Port que não instala reprova o PR.
  - **Toda segunda-feira**: roda `pin_ports.py --update`, instala os ports
    com versão nova e abre um PR com a tabela do resultado. Nada chega ao
    jogador sem o merge e o `deploy_ports_catalog.bat`.

## Descobrir ports novos

`python tools/recomp_feed_scan.py` cruza o catálogo do
[RecompLauncher](https://github.com/elripalda/RecompLauncher) (GPL-3.0) com o
`data/ports.json` e lista o que ainda não temos **e já tem release para
Windows**, por console, do mais baixado para o menos. A fonte é o
`https://recomplauncher.com/pc-catalog.json` que o próprio launcher baixa (~2100
projetos, com console de origem, repositório, versão, sistemas, downloads,
estrelas, licença e se o código foi feito com IA); `--feed` limita aos
recém-chegados do RSS `https://recomplauncher.com/feed.xml`.

- Sem opção: só o que apareceu desde a última execução (o que já foi listado
  fica em `cache/recomp_catalog_seen.json`). `--all` lista tudo de novo.
- Filtros: `--origin n64,ps1,ps2,snes,gc` (ids de console do catálogo deles),
  `--min-stars N`, `--with-pc` (ports de jogos de PC).
- `--verify N` confere no GitHub a release dos N primeiros (o catálogo deles
  pode estar atrasado). `--out arquivo.md` grava o relatório.

É só descoberta: o catálogo deles não filtra nada (o RSS já trouxe um "GTA VI
nativo"), lista vários projetos do mesmo jogo, e boa parte se declara feita com
IA. Cada candidato ainda passa pelo processo de [Adicionar ou alterar um
port](#adicionar-ou-alterar-um-port), e o check do PR acima instala de verdade.
