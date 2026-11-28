#!/bin/bash
# Publica no site karamelo-emu.com o que esta em /data/downloads.
#
# Este arquivo mora em /root/ no servidor, de proposito: /data/downloads e
# servido publicamente, entao um script de deploy la dentro fica exposto em
# https://karamelo-emu.com/downloads/fix_server.sh - foi o que aconteceu.
#
# Como funciona de verdade:
#
# A aplicacao no Coolify ja tem um bind mount de /data/downloads para
# /app/public/downloads. O arquivo colocado em /data/downloads ja esta dentro
# do container no mesmo instante - nao existe nada para copiar. Copiar,
# alias, foi o que a primeira versao deste script fazia, para TODOS os
# containers em execucao, enchendo o coolify-proxy e o buildkit com centenas
# de MB de release.
#
# O que falta e so uma coisa: o Next.js em modo standalone monta a lista de
# arquivos de public/ no boot. Arquivo que aparece com o servidor no ar nao e
# servido (404) e arquivo que some passa a dar 500 - ambos mesmo com o disco
# correto. Por isso publicar = reiniciar o app.

set -u

SRC=/data/downloads
DOMAIN=karamelo-emu.com

echo "=== 1. Conteudo de $SRC ==="
chmod -R 755 "$SRC" 2>/dev/null || true
ls -1 "$SRC"

echo ""
echo "=== 2. Removendo pacotes de versoes anteriores ==="
# Cada release deixava o zip da anterior para tras, e o disco acumulava 300 MB
# por versao publicada. O que fica e so o pacote que o version.json anuncia -
# ninguem baixa uma versao antiga de proposito, e o auto-update nunca pede.
#
# A versao corrente vem do proprio version.json que acabou de subir, e nao de
# um parametro: se o manifesto e o zip discordarem, o site esta quebrado de
# qualquer jeito e apagar seria a menor das preocupacoes.
#
# Isto roda ANTES do restart de proposito. O Next.js standalone monta a lista
# de arquivos de public/ no boot, entao arquivo apagado com o app no ar passa a
# responder 500 ate alguem reiniciar. Apagando antes, o mesmo restart que
# publica o novo pacote ja esquece o antigo.
ATUAL=""
ATUAL_LINUX=""
ATUAL_MACOS=""
ATUAL_OS=""
ATUAL_STREAM=""
if [ -f "$SRC/version.json" ]; then
    ATUAL=$(grep -o '"zip_url"[^,]*' "$SRC/version.json" | sed 's|.*/||; s|"||g')
    ATUAL_LINUX=$(grep -o '"linux_tar_url"[^,]*' "$SRC/version.json" | sed 's|.*/||; s|"||g')
    ATUAL_MACOS=$(grep -o '"macos_tar_url"[^,]*' "$SRC/version.json" | sed 's|.*/||; s|"||g')
    ATUAL_OS=$(grep -o '"os_iso_url"[^,]*' "$SRC/version.json" | sed 's|.*/||; s|"||g')
    ATUAL_STREAM=$(grep -o '"os_stream_iso_url"[^,]*' "$SRC/version.json" | sed 's|.*/||; s|"||g')
fi

# Trava de seguranca no servidor: remover imediatamente qualquer ISO interna (*full*) caso apareca
find "$SRC" -maxdepth 2 -type f -iname "*full*.iso" -exec rm -f {} + 2>/dev/null || true

if [ -z "$ATUAL" ] || [ ! -f "$SRC/$ATUAL" ]; then
    echo "  [AVISO] nao consegui identificar o pacote Win64 atual pelo version.json."
    echo "  Nada foi apagado do Windows - conferir a mao e melhor que apagar por engano."
else
    echo "  mantendo Win64: $ATUAL"
    apagados=0
    for z in "$SRC"/Karamelo_v*_Win64.zip; do
        [ -f "$z" ] || continue
        base=$(basename "$z")
        [ "$base" = "$ATUAL" ] && continue
        tam=$(du -h "$z" | cut -f1)
        if rm -f "$z"; then
            echo "  apagado:  $base ($tam)"
            apagados=$((apagados + 1))
        else
            echo "  [ERRO] nao consegui apagar $base"
        fi
    done
    [ "$apagados" = "0" ] && echo "  nenhuma versao Win64 antiga para apagar."
fi

if [ -n "$ATUAL_LINUX" ] && [ -f "$SRC/$ATUAL_LINUX" ]; then
    echo "  mantendo Linux64: $ATUAL_LINUX"
    apagados_linux=0
    for z in "$SRC"/Karamelo_v*_Linux64.tar.gz "$SRC"/Karamelo_v*_Linux64.zip; do
        [ -f "$z" ] || continue
        base=$(basename "$z")
        [ "$base" = "$ATUAL_LINUX" ] && continue
        tam=$(du -h "$z" | cut -f1)
        if rm -f "$z"; then
            echo "  apagado Linux:  $base ($tam)"
            apagados_linux=$((apagados_linux + 1))
        else
            echo "  [ERRO] nao consegui apagar $base"
        fi
    done
    [ "$apagados_linux" = "0" ] && echo "  nenhuma versao Linux64 antiga para apagar."
fi

if [ -n "$ATUAL_MACOS" ] && [ -f "$SRC/$ATUAL_MACOS" ]; then
    echo "  mantendo macOS: $ATUAL_MACOS"
    apagados_macos=0
    for z in "$SRC"/Karamelo_v*_macOS*.tar.gz "$SRC"/Karamelo_v*_macOS*.zip; do
        [ -f "$z" ] || continue
        base=$(basename "$z")
        [ "$base" = "$ATUAL_MACOS" ] && continue
        tam=$(du -h "$z" | cut -f1)
        if rm -f "$z"; then
            echo "  apagado macOS:  $base ($tam)"
            apagados_macos=$((apagados_macos + 1))
        else
            echo "  [ERRO] nao consegui apagar $base"
        fi
    done
    [ "$apagados_macos" = "0" ] && echo "  nenhuma versao macOS antiga para apagar."
fi

if [ -n "$ATUAL_OS" ] && [ -f "$SRC/os/$ATUAL_OS" ]; then
    echo "  mantendo Karamelo OS ISO: os/$ATUAL_OS"
    apagados_os=0
    for iso in "$SRC"/os/karamelo-os-*.iso; do
        [ -f "$iso" ] || continue
        base=$(basename "$iso")
        [ "$base" = "$ATUAL_OS" ] && continue
        [ -n "$ATUAL_STREAM" ] && [ "$base" = "$ATUAL_STREAM" ] && continue
        tam=$(du -h "$iso" | cut -f1)
        if rm -f "$iso"; then
            echo "  apagada ISO antiga: os/$base ($tam)"
            apagados_os=$((apagados_os + 1))
        else
            echo "  [ERRO] nao consegui apagar os/$base"
        fi
    done
    [ "$apagados_os" = "0" ] && echo "  nenhuma versao antiga do Karamelo OS para apagar."
fi

echo ""
echo "=== 3. Procurando o container do site ($DOMAIN) ==="
APPS=""
for c in $(docker ps -q); do
    name=$(docker inspect -f '{{.Name}}' "$c" | sed 's|^/||')
    case "$name" in
        *proxy*|coolify|coolify-db|coolify-redis|coolify-realtime|coolify-sentinel|buildx_*)
            continue ;;
    esac
    if docker inspect "$c" | grep -qi "$DOMAIN"; then
        APPS="$APPS $c"
        echo "  encontrado: $name"
    fi
done

if [ -z "$APPS" ]; then
    echo ""
    echo "  [ERRO] Nenhum container em execucao tem $DOMAIN nos labels."
    echo "  Nada foi publicado. Confira o dominio da aplicacao no Coolify."
    exit 1
fi

echo ""
echo "=== 4. Reiniciando o app para o Next.js reler public/ ==="
for c in $APPS; do
    name=$(docker inspect -f '{{.Name}}' "$c" | sed 's|^/||')
    if docker restart "$c" >/dev/null 2>&1; then
        echo "  reiniciado: $name"
        docker exec -u 0 "$c" mkdir -p /data/crash-reports 2>/dev/null || true
        docker exec -u 0 "$c" chown -R 1001:65533 /data 2>/dev/null || true
    else
        echo "  [ERRO] falha ao reiniciar $name."
        exit 1
    fi
done

echo ""
echo "=== 5. Aguardando o app voltar ==="
up=0
for i in $(seq 1 20); do
    if curl -sf -o /dev/null --max-time 5 "https://$DOMAIN/downloads/version.json"; then
        echo "  no ar."
        up=1
        break
    fi
    sleep 3
done
[ "$up" = "1" ] || echo "  [AVISO] o app nao respondeu a tempo; conferindo mesmo assim."

echo ""
echo "=== 6. Conferindo o que o site esta servindo ==="
fail=0
for f in "$SRC"/*; do
    [ -f "$f" ] || continue
    base=$(basename "$f")
    # O site limita o ports.json a 6 pedidos por minuto por IP (cabecalhos
    # X-Ratelimit-Limit: 6 e, no 429, Retry-After: 60). Este servidor e um IP
    # so, e deploys e testes seguidos gastam a cota - foi o "429 ports.json"
    # da 0.9.78, com o arquivo no ar. No 429 espera o Retry-After que o site
    # manda (ate 70 s) e tenta de novo; 5xx de app ainda subindo espera pouco.
    # E, antes de tudo, um pedido a cada 11 s: no maximo 6 por minuto, entao a
    # checagem nao estoura o limite (8 arquivos, ~1,5 min).
    [ -n "${checados:-}" ] && sleep 11
    checados=1
    for tentativa in 1 2 3; do
        hdr=$(curl -s -o /dev/null -D - -w 'HTTP_CODE:%{http_code}' --max-time 30 "https://$DOMAIN/downloads/$base")
        code=${hdr##*HTTP_CODE:}
        case "$code" in
            429)
                espera=$(printf '%s\n' "$hdr" | tr -d '\r' | awk 'tolower($1)=="retry-after:" {print $2}')
                case "$espera" in ''|*[!0-9]*) espera=60 ;; esac
                [ "$espera" -gt 70 ] && espera=70
                echo "  ...  $base: 429, esperando ${espera}s (limite do site)"
                sleep $((espera + 1)) ;;
            5??|000) sleep $((tentativa * 5)) ;;
            *) break ;;
        esac
    done
    printf '  %-4s %s\n' "$code" "$base"
    [ "$code" = "200" ] || fail=1
done

if [ -n "$ATUAL_OS" ] && [ -f "$SRC/os/$ATUAL_OS" ]; then
    hdr_os=$(curl -sI -o /dev/null -w 'HTTP_CODE:%{http_code}' --max-time 20 "https://$DOMAIN/downloads/os/$ATUAL_OS")
    code_os=${hdr_os##*HTTP_CODE:}
    printf '  %-4s os/%s\n' "$code_os" "$ATUAL_OS"
    [ "$code_os" = "200" ] || fail=1
fi
if [ -n "$ATUAL_STREAM" ] && [ -f "$SRC/os/$ATUAL_STREAM" ]; then
    hdr_st=$(curl -sI -o /dev/null -w 'HTTP_CODE:%{http_code}' --max-time 20 "https://$DOMAIN/downloads/os/$ATUAL_STREAM")
    code_st=${hdr_st##*HTTP_CODE:}
    printf '  %-4s os/%s\n' "$code_st" "$ATUAL_STREAM"
    [ "$code_st" = "200" ] || fail=1
fi

echo ""
echo "=== 7. Conferindo binarios x version.json ==="
# Cada binario do auto-update tem que ter o SHA-256 que o manifesto anuncia,
# senao o app baixa, recusa pelo hash e o jogador fica sem atualizar. Na 0.9.78
# um deploy do Windows rodando junto com o do Mac subiu um manifesto com o hash
# do Karamelo_mac antigo por cima do novo, e nada acusou.
for par in "Karamelo.exe:exe" "Karamelo_linux:linux_bin" "Karamelo_mac:macos_bin"; do
    arq=${par%%:*}; chave=${par##*:}
    esperado=$(grep -o "\"${chave}_sha256\"[^,}]*" "$SRC/version.json" 2>/dev/null | sed 's/.*: *"//; s/".*//' | tr 'A-F' 'a-f')
    [ -n "$esperado" ] || { echo "  --   $arq (sem hash no manifesto)"; continue; }
    if [ ! -f "$SRC/$arq" ]; then
        echo "  FALTA $arq (o manifesto anuncia, o servidor nao tem)"; fail=1; continue
    fi
    real=$(sha256sum "$SRC/$arq" | cut -d' ' -f1)
    if [ "$real" = "$esperado" ]; then
        echo "  ok   $arq"
    else
        echo "  ERRO $arq: arquivo ${real:0:12}... manifesto ${esperado:0:12}..."; fail=1
    fi
done

if [ -n "$ATUAL_OS" ]; then
    esperado_os=$(grep -o '"os_iso_sha256"[^,}]*' "$SRC/version.json" 2>/dev/null | sed 's/.*: *"//; s/".*//' | tr 'A-F' 'a-f')
    if [ -n "$esperado_os" ]; then
        if [ ! -f "$SRC/os/$ATUAL_OS" ]; then
            echo "  FALTA os/$ATUAL_OS (o manifesto anuncia, o servidor nao tem)"; fail=1
        else
            real_os=$(sha256sum "$SRC/os/$ATUAL_OS" | cut -d' ' -f1)
            if [ "$real_os" = "$esperado_os" ]; then
                echo "  ok   os/$ATUAL_OS"
            else
                echo "  ERRO os/$ATUAL_OS: arquivo ${real_os:0:12}... manifesto ${esperado_os:0:12}..."; fail=1
            fi
        fi
    fi
fi

echo ""
if [ "$fail" = "0" ]; then
    echo "=== PUBLICADO ==="
else
    echo "=== [FALHA] algum arquivo nao esta sendo servido - veja os codigos acima ==="
    exit 1
fi
