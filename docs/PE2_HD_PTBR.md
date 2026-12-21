# Parasite Eve II HD Remaster em PT-BR

O port **Parasite Eve II HD Remaster** (faligame, catálogo `ParasiteEve2HD`) roda a
tradução brasileira de fãs **"V6"** quando o motor `pe2.exe` recebe os discos BR
direto, sem passar pelo `PE2Launcher`. Confirmado em 21/12/2026 com o port v0.1.1,
no Windows: diálogos em português, com acentos, a 60 fps.

Este documento registra como isso foi descoberto, como montar, o que falta conferir
e como levar isso aos usuários do Karamelo. **Hoje é uso pessoal**: o Karamelo ainda
não faz isso sozinho, e o `docs/SITE_SYNC.md` continua sem anunciar PT-BR para o PE2.

---

## 1. Por que funciona

- O port é uma recompilação do executável americano (SLUS-01042/01055). O código
  vem do `pe2.exe`; **os dados do jogo vêm do disco**: fases, diálogos e vídeos.
- Os idiomas do próprio port (inglês, espanhol, francês, alemão, italiano e japonês)
  vêm do **pacote HD criptografado** (`.pe2p`). **Sem o pacote**, o motor usa o
  idioma do disco: `logs/traduccion_ui.log` diz "Idioma: el del disco (en)".
- A tradução BR V6 é um patch sobre o disco americano. Logo, com o disco BR, o
  "idioma do disco" passa a ser o português.
- O `PE2Launcher` recusa o disco BR, porque confere o SHA-1 do Redump. Já o
  `pe2.exe`, aberto direto, aceita.

O pacote HD não é tocado em nenhum momento: nada aqui abre, altera ou contorna a
criptografia dele.

## 2. Os discos

| Disco | Arquivo em `roms/PlayStation` | Tamanho | SHA-1 |
|---|---|---|---|
| USA 1 (Redump) | `Parasite Eve II (USA, Canada) (Disc 1).bin` | 588.978.432 | `e8c7e3c93ea2a0e7d73a170af646fd132ac5b984` |
| USA 2 (Redump) | `Parasite Eve II (USA, Canada) (Disc 2).bin` | 607.735.632 | `5f7295bc9d039575a661f3294c7f70c8f117b7f6` |
| BR V6 CD1 | `Parasite Eve II (V6) (BR) (CD1).bin` | 588.997.248 | `41c5fb0c009b0027a806f30b5be702040e049898` |
| BR V6 CD2 | `Parasite Eve II (V6) (BR) (CD2).bin` | 607.754.448 | `e9e36ea7a53592d615e6e7f7e2f06380d784e618` |

Os SHA-1 USA são os que o `PE2Launcher.exe` exige (estão gravados nele). A cópia do
BR V6 baixada do romsportugues é idêntica à do MiSTer (mesmo SHA-1); só o `.cue` dela
estava errado, apontando para `Parasite Eve II (USA) (Disc 1).bin`.

### O que a V6 muda no disco 1 (comparação arquivo a arquivo do ISO9660)

| Arquivo | Muda? | Observação |
|---|---|---|
| `STAGE0.CDF` | sim | 16 KB maior: empurra os arquivos seguintes 8 setores |
| `STAGE1/2/3.CDF` | sim | mesmo tamanho; dados das fases e diálogos |
| `STAGE0.HED` | sim | índice do `STAGE0` (447 bytes) |
| `INIT.BS` | sim | imagem de título |
| `INTER0.STR` | sim | vídeos |
| `SLUS_010.42` | sim | executável: 2.191 bytes em 27 trechos |
| `DUMMY.DMY` | não | só se desloca (50 MB de enchimento no fim do disco) |

Mesmo com o deslocamento, o motor roda o disco BR. Por isso não foi preciso montar
um disco USA híbrido com os arquivos BR, o plano B que ficou registrado aqui.

## 3. Como montar (manual)

1. Instale o port pelo Karamelo e rode o `PE2Launcher` uma vez com os **discos USA**.
   Ele confere os discos e grava `game.toml`, `settings.toml` e os `*.cfg`.
2. Copie a pasta `ports/ParasiteEve2HD` inteira para `ports/ParasiteEve2HD_BR_teste`,
   **sem** `disco/`, `saves/`, `logs/` e `cache/`; crie essas quatro vazias.
3. Na cópia, troque em `bios.cfg`, `disc.cfg`, `disc_jp.cfg`, `game.toml`,
   `game_jp.toml`, `settings.toml` e `settings_jp.toml` todo caminho
   `...\ParasiteEve2HD\...` por `...\ParasiteEve2HD_BR_teste\...`. **Senão a cópia
   grava os saves na instalação original.**
4. Aponte os discos para os BR:
   - `game.toml` → `[game] discs = ["C:/.../roms/PlayStation/Parasite Eve II (V6) (BR) (CD1).cue", "...(CD2).cue"]`
     (barras normais: o TOML não aceita `\` simples);
   - `settings.toml` → `[disc] path` no BR CD1;
   - `disc.cfg` → caminho do BR CD1.
   O `cue_name` de `[prepare_disc]` continua o nome americano.
5. Abra o **`pe2.exe` da cópia**, nunca o `PE2Launcher` dela: o `settings.toml` já
   traz `skip_launcher = true`.

A instalação original continua em inglês, com saves próprios. A cópia lê os discos
BR de `roms/PlayStation` sem alterá-los.

O `pe2.exe` também aceita `--disc <cue>`, mas a lista dos dois discos (troca para o
disco 2) vem do `game.toml`. Por isso a pasta separada é o jeito limpo.

## 4. Bug dos acentos nos menus (21/12/2026)

**O sintoma.** Os diálogos saem certos, mas as listas de escolha e os títulos das
caixas saem trocados. Exemplos, na loja de armas do início:
- "SELEÇÃO" aparece como `SEL#""O`;
- "Seguranî as Manoplas" sai com letras trocadas;
- "Reinado Louï" também.

**A causa.** O port redesenha esses textos com fontes TTF próprias (Rubik e Saira,
em `texto_fuente/fuentes.txt`):
- Para saber que letra desenhar, ele procura a imagem de cada letra da fonte do
  jogo em `texto_fuente/caracteres.txt`, pela "impressão digital" dela.
- Esse arquivo vem no pacote HD. Sem ele, o port cai na tabela de códigos americana.
- A tradução BR reaproveitou códigos de símbolos que o jogo não usava (`#`, `"`,
  `ï`, `î`...) para desenhar Ç, Ã e outros acentos na fonte do disco. O port vê o
  código e desenha o símbolo americano.

Os diálogos escapam porque, sem o pacote, continuam na fonte do próprio jogo, a do
disco BR.

**A correção (na cópia).** O port não tem chave para desligar essa fonte: testado,
`PE2_TEXT_FONT = 0` no `fuentes.txt` não muda nada. Mas, sem o arquivo da fonte, ele
não tem com o que redesenhar e segue em frente, sem travar. O log mostra
`textofuente: no se abre la fuente ...`.

Por isso, no `texto_fuente/fuentes.txt` da cópia, as duas fontes latinas apontam
para um arquivo que não existe:

```
PE2_TEXT_FONT_FILE = texto_fuente/fuentes/desligada-ptbr.ttf
PE2_TEXT_FONT_FILE_THICK = texto_fuente/fuentes/desligada-ptbr.ttf
```

As fontes japonesas ficam como estavam. O original está em
`texto_fuente/fuentes.txt.original`.

**Confirmado no jogo (21/12/2026).** Os menus passam a usar a letra do disco BR:
"SELEÇÃO", "Reinado Louco" e "Segurando as Manoplas" saem certos. O texto perde o
redesenho em alta definição do port, mas fica com a letra original ampliada, igual
aos diálogos.

Plano B, caso um dia se queira a fonte HD com acentos:
1. Rodar com `PE2_TEXT_FONT_TRACE` para listar as impressões digitais das letras
   novas (`celda sin caracter huella ...`).
2. Ensiná-las ao port em `texto_fuente/caracteres_extra.txt`. O formato de cada
   linha, lido do executável, é `%15s %31s %u %u %399s`; o significado de cada
   campo ainda está por confirmar.

### Bug do frasco: é do widescreen do port, não da tradução (21/12/2026)

**O sintoma.** Com o widescreen ligado (`panoramico=1` em `opciones_pe2.ini`), ao
pegar um item:
- a imagem dele, por exemplo o Frasco da garagem, sai no canto de cima, sobre a
  caixa "ITENS";
- a janela onde ela deveria girar fica vazia.

O retrato da Aya no menu também sai cortado no canto.

**A causa.** No widescreen, o port empurra o HUD para os cantos e leva junto esses
elementos do menu.

**Confirmado no jogo.** Com `panoramico=0` (4:3), o frasco aparece dentro da janela,
certo. Na cópia PT-BR o widescreen fica desligado; o original está em
`opciones_pe2.ini.antes_4x3`.

A tradução não é a causa: das 644 palavras que ela muda no executável, só uma é
instrução, na caixa "Sim / Não". Deve acontecer também na versão em inglês, e vale
avisar o faligame.

**Em aberto.** O 6º item do menu de status sai "SASOE" (entre OPÇÕES e SAIR). Esses
rótulos são imagens do disco BR. Falta comparar com o item acima de EXIT na versão
em inglês e com o mesmo disco BR no PS1 do Karamelo.

## 5. O que ainda não foi conferido

- **Menus e nomes de itens**: parte deles fica no executável, que o port não usa
  (roda o código americano recompilado). Podem aparecer em inglês.
- **Troca para o disco 2**: a cópia já aponta para o BR CD2, mas ninguém chegou lá.
- **Pacote HD**: fica de fora. Ele só abre com os discos originais.
- **Linux e macOS**: só testado no Windows.
- **Atualização do port**: o port se atualiza sozinho (foi da v0.1.0 para a v0.1.1 na
  primeira execução). A cópia fica na versão de quando foi feita.

## 6. Levar isso aos usuários do Karamelo

O Karamelo não distribui disco nem tradução: o usuário precisa ter os discos BR V6
dele em `roms/PlayStation`, como em qualquer port que pede disco.

Proposta de recurso no port runner (`src/port_runner.cpp`):

1. Ao abrir o PE2 HD, se houver em `roms/` um disco com o SHA-1 do BR V6 CD1, o menu
   oferece **"Jogar em PT-BR (tradução de fãs)"** ao lado do jogo normal.
2. Nessa opção, o Karamelo mantém a pasta irmã `ports/ParasiteEve2HD_ptbr`:
   - copia de novo os programas a cada atualização do port;
   - reescreve os caminhos dos configs (passos 2 a 4 acima);
   - preserva `saves/` e `logs/` dela.
3. Abre o `pe2.exe` dessa pasta. `detached_process` já cobre a espera pelo `pe2.exe`.
4. Exige que o port tenha sido instalado antes com os discos USA, porque o
   `PE2Launcher` é quem prepara a BIOS e os configs.

Antes de publicar:
- **Falar com o faligame.** O launcher dele existe para garantir discos originais;
  abrir o motor direto com outro disco é permitido pelos próprios arquivos dele
  (`skip_launcher`, "Safe to hand-edit"), mas anunciar isso no Karamelo sem o OK
  dele pode azedar a relação. O ideal continua sendo ele acrescentar `pt` no port.
- **Créditos da tradução.** Nomear os autores da V6 no aviso da opção. O nome deles
  não está anotado aqui: confirmar antes.
- **SITE_SYNC.** Só anunciar PT-BR no site quando o recurso existir.

## 7. A versão "60Hz v1.3"

`Parasite Eve II (FR) (60Hz v1.3) (Disc 1/2)` é um patch de fãs: o **jogo em francês
reconstruído sobre o executável americano** (`SLUS_010.42`, NTSC, 60 Hz), com o texto
francês dentro dele ("Lobby du motel"). A versão PAL francesa original roda a 50 Hz.
"v1.3" é a versão desse patch.

Diferenças em relação à BR V6:

| | BR V6 | FR 60Hz v1.3 |
|---|---|---|
| Idioma | português | francês |
| Base | disco USA | disco USA, com os dados franceses |
| Executável | USA alterado, mesmo tamanho | 6 KB maior |
| Fases (`STAGE*.CDF`) | quase do tamanho do USA | até 3 MB maiores |
| Disco 1 | 588.997.248 bytes | 598.539.312 bytes |

Para PT-BR ela não serve: é outra tradução, sobre outros arquivos. Pela mesma base
americana, provavelmente roda no port HD do mesmo jeito (em francês), mas isso não
foi testado, e o port já tem francês oficial com o pacote HD.
