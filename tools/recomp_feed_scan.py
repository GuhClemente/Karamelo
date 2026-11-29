#!/usr/bin/env python3
"""Ports para avaliar, a partir do catalogo do RecompLauncher.

O RecompLauncher (github.com/elripalda/RecompLauncher, GPL-3.0) e um launcher
de recompilacoes e decompilacoes de jogos para PC. O catalogo que o proprio app
baixa fica em https://recomplauncher.com/pc-catalog.json: ~2100 projetos, cada
um com console de origem, repositorio, versao e data da release, sistemas com
build (Windows / Linux / macOS), downloads, estrelas, licenca, o que o jogador
precisa ter e se o codigo foi feito com IA. As novidades do dia saem no RSS
https://recomplauncher.com/feed.xml.

Este script cruza esse catalogo com data/ports.json e lista o que ainda nao
temos e ja tem release para Windows, por console, dos mais baixados para os
menos. E so descoberta: o catalogo deles nao filtra nada (o RSS ja trouxe um
"GTA VI nativo"), entao cada candidato passa pelo processo de
docs/PORTS_CATALOG.md antes de entrar. Nao muda nenhum arquivo do repositorio.

Uso:
  python tools/recomp_feed_scan.py                 # so o que apareceu desde a ultima vez
  python tools/recomp_feed_scan.py --all           # todos os candidatos
  python tools/recomp_feed_scan.py --feed          # so os do RSS (os recem-chegados)
  python tools/recomp_feed_scan.py --origin n64,ps1 --min-stars 50
  python tools/recomp_feed_scan.py --verify 20     # confere no GitHub a release dos 20 primeiros
  python tools/recomp_feed_scan.py --out relatorio.md

O que ja foi listado fica em cache/recomp_catalog_seen.json (fora do git).
--verify usa GITHUB_TOKEN ou o "gh auth token" (sem token: 60 consultas/hora).
"""
import argparse
import datetime
import json
import os
import re
import subprocess
import sys
import urllib.error
import urllib.request
import xml.etree.ElementTree as ET

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CATALOG = os.path.join(ROOT, "data", "ports.json")
SEEN = os.path.join(ROOT, "cache", "recomp_catalog_seen.json")
SOURCE = "https://recomplauncher.com/pc-catalog.json"
FEED = "https://recomplauncher.com/feed.xml"
UA = "Mozilla/5.0 (compatible; karamelo-catalog-scan)"


def get(url, timeout=60):
    req = urllib.request.Request(url, headers={"User-Agent": UA})
    with urllib.request.urlopen(req, timeout=timeout) as r:
        return r.read().decode("utf-8", "replace")


def gh_token():
    t = os.environ.get("GITHUB_TOKEN")
    if t:
        return t
    try:
        return subprocess.run(["gh", "auth", "token"], capture_output=True, text=True, check=True).stdout.strip()
    except Exception:
        return ""


def gh_api(path, token):
    req = urllib.request.Request("https://api.github.com/" + path,
                                 headers={"Accept": "application/vnd.github+json", "User-Agent": UA})
    if token:
        req.add_header("Authorization", "Bearer " + token)
    try:
        with urllib.request.urlopen(req, timeout=30) as r:
            return json.loads(r.read().decode("utf-8"))
    except urllib.error.HTTPError as e:
        if e.code in (404, 451):
            return None
        raise


def norm(s):
    return re.sub(r"[^a-z0-9]", "", (s or "").lower())


def our_keys():
    """Repos and names already in data/ports.json (hidden ones included)."""
    with open(CATALOG, encoding="utf-8") as f:
        ports = json.load(f)["ports"]
    repos = {p["repo"].lower() for p in ports if p.get("repo")}
    names = set()
    for p in ports:
        for k in (p.get("id"), p.get("display_name"), (p.get("repo") or "/").split("/")[1]):
            if k and len(norm(k)) > 4:
                names.add(norm(k))
    return repos, names


def feed_ids():
    """Catalog ids of the RSS items (their /game/<id> links)."""
    root = ET.fromstring(get(FEED))
    ids = []
    for it in root.iter("item"):
        m = re.search(r"/game/([^/?#]+)", it.findtext("link") or "")
        if m:
            ids.append(m.group(1))
    return ids


def ai_label(app):
    ai = app.get("ai")
    if not isinstance(ai, dict):
        return ""
    uses = "+".join(ai.get("uses") or [])
    return "IA (%s, segundo %s)" % (uses, "o autor" if ai.get("by") == "developer" else "o catalogo")


def verify(rows, token):
    """Latest GitHub release of each row, to catch a catalog entry that is out of date."""
    for r in rows:
        rel = gh_api("repos/%s/releases/latest" % r["repo"], token)
        if not rel:
            rels = gh_api("repos/%s/releases?per_page=5" % r["repo"], token) or []
            rel = next((x for x in rels if x.get("assets") and not x.get("draft")), None)
        if not rel:
            r["github"] = "sem release no GitHub"
        else:
            r["github"] = "%s (%s), %d arquivos" % (rel.get("tag_name", ""), (rel.get("published_at") or "")[:10],
                                                   len(rel.get("assets") or []))


def report(rows, origins, title_note):
    today = datetime.date.today().isoformat()
    lines = ["# Ports para avaliar - %s" % today, "",
             "Fonte: %s (%s). Nada aqui entra no catalogo sem o processo de docs/PORTS_CATALOG.md."
             % (SOURCE, title_note), ""]
    if not rows:
        lines.append("Nenhum candidato novo.")
        return "\n".join(lines)
    by_origin = {}
    for r in rows:
        by_origin.setdefault(r["origin"], []).append(r)
    order = sorted(by_origin, key=lambda o: -sum(x["downloads"] for x in by_origin[o]))
    lines.append("%d candidatos em %d consoles." % (len(rows), len(order)))
    lines.append("")
    for o in order:
        group = sorted(by_origin[o], key=lambda r: (-r["downloads"], -r["stars"]))
        lines += ["## %s (%d)" % (origins.get(o, o), len(group)), "",
                  "| Jogo | Projeto | Repo | Release | Sistemas | Downloads | Estrelas | Licenca | Obs. |",
                  "|---|---|---|---|---|---|---|---|---|"]
        for r in group:
            obs = [x for x in (r["setup"], r["ai"], r.get("github", "")) if x]
            lines.append("| %s | [%s](https://recomplauncher.com/game/%s) | `%s` | %s (%s) | %s | %d | %d | %s | %s |" % (
                r["game"].replace("|", "/"), r["name"].replace("|", "/"), r["id"], r["repo"],
                r["version"], r["released"], ", ".join(r["systems"]), r["downloads"], r["stars"],
                r["license"] or "-", "; ".join(obs)))
        lines.append("")
    return "\n".join(lines)


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--all", action="store_true", help="todos os candidatos, inclusive os ja listados antes")
    ap.add_argument("--feed", action="store_true", help="so os itens do RSS (recem-chegados)")
    ap.add_argument("--origin", help="so estes consoles (ids do catalogo: n64,ps1,ps2,snes,gc,...)")
    ap.add_argument("--min-stars", type=int, default=0)
    ap.add_argument("--with-pc", action="store_true", help="inclui ports de jogos de PC (origem 'pc')")
    ap.add_argument("--verify", type=int, default=0, metavar="N", help="confere no GitHub os N primeiros")
    ap.add_argument("--out", help="grava o relatorio neste arquivo (.md) em vez de imprimir")
    args = ap.parse_args()

    data = json.loads(get(SOURCE))
    apps = data.get("apps") or []
    origins = {o.get("id"): o.get("name") for o in data.get("origins") or [] if isinstance(o, dict)}
    print("catalogo do RecompLauncher: %d projetos (atualizado %s)" % (len(apps), data.get("updated", "?")),
          file=sys.stderr)

    repos, names = our_keys()
    only = set(args.origin.split(",")) if args.origin else None
    in_feed = set(feed_ids()) if args.feed else None
    seen = {}
    if os.path.exists(SEEN) and not args.all and not args.feed:
        with open(SEEN, encoding="utf-8") as f:
            seen = json.load(f)

    rows = []
    for a in apps:
        repo = a.get("repo") or ""
        if not repo or repo.lower() in repos:
            continue
        if norm(a.get("name")) in names or norm(repo.split("/")[-1]) in names:
            continue
        if a.get("soon") or a.get("archived") or not a.get("version"):
            continue                                  # no release yet, or abandoned
        if "windows" not in (a.get("systems") or []):
            continue                                  # Windows is where every port has to run
        origin = a.get("origin") or "other"
        if origin in ("mobile", "other") or (origin == "pc" and not args.with_pc):
            continue
        if only and origin not in only:
            continue
        if (a.get("stars") or 0) < args.min_stars:
            continue
        if in_feed is not None and a.get("id") not in in_feed:
            continue
        if a.get("id") in seen:
            continue
        rows.append({
            "id": a.get("id", ""), "name": a.get("name", ""), "game": a.get("game", "") or a.get("name", ""),
            "origin": origin, "repo": repo, "version": a.get("version", ""), "released": a.get("released", ""),
            "systems": [s.replace("macos", "macOS").capitalize() if s != "macos" else "macOS"
                        for s in a.get("systems") or []],
            "downloads": a.get("downloads") or 0, "stars": a.get("stars") or 0,
            "license": a.get("license", ""),
            "setup": "pede preparacao" if a.get("setup_required") else "",
            "ai": ai_label(a),
        })

    rows.sort(key=lambda r: (-r["downloads"], -r["stars"]))
    if args.verify and rows:
        verify(rows[:args.verify], gh_token())

    note = "so o RSS" if args.feed else ("todos" if args.all else "novos desde a ultima vez")
    text = report(rows, origins, note)
    if args.out:
        with open(args.out, "w", encoding="utf-8", newline="\n") as f:
            f.write(text + "\n")
        print("relatorio: %s (%d candidatos)" % (args.out, len(rows)), file=sys.stderr)
    else:
        sys.stdout.reconfigure(encoding="utf-8")
        print(text)

    if not args.feed:
        for r in rows:
            seen[r["id"]] = datetime.date.today().isoformat()
        os.makedirs(os.path.dirname(SEEN), exist_ok=True)
        with open(SEEN, "w", encoding="utf-8") as f:
            json.dump(seen, f, indent=1)
    return 0


if __name__ == "__main__":
    sys.exit(main())
