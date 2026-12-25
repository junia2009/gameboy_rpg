#!/usr/bin/env python3
"""やおよろず かんぜん こうりゃくぼん を つくる

  python3 tools/guide/build_guide.py            # build/native/uriboy_guide を うごかして web/guide/ を つくりなおす
  python3 tools/guide/build_guide.py --data DIR  # すでに かきだした そざい (data.json など) を つかう

できるもの: web/guide/index.html と web/guide/img/ (マップ・ちびがみ・ひとの え)。
てがきの ぶんしょうは tools/guide/content.py。ページを めくる しくみは web/guide/book.js / book.css。
ひつようなもの: Python 3 と Pillow。
"""
import argparse
import html
import json
import os
import shutil
import subprocess
import sys
import tempfile

from PIL import Image

sys.path.insert(0, os.path.dirname(__file__))
import content as C  # noqa: E402

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
OUT = os.path.join(ROOT, "web", "guide")
KEY = (255, 0, 255)

# ---------------------------------------------------------------- そざい
def export(data_dir):
    if data_dir:
        return data_dir
    exe = os.path.join(ROOT, "build", "native", "uriboy_guide")
    if not os.path.exists(exe):
        sys.exit("build/native/uriboy_guide が ない: cmake --build build/native --target uriboy_guide")
    d = tempfile.mkdtemp(prefix="guide_")
    subprocess.run([exe, d], check=True, stdout=subprocess.DEVNULL)
    return d


def keyed(src, dst):
    im = Image.open(src).convert("RGBA")
    px = im.load()
    for y in range(im.height):
        for x in range(im.width):
            r, g, b, _ = px[x, y]
            if abs(r - 255) < 9 and g < 9 and abs(b - 255) < 9:
                px[x, y] = (0, 0, 0, 0)
    im.save(dst, optimize=True)


def images(d):
    img = os.path.join(OUT, "img")
    if os.path.exists(img):
        shutil.rmtree(img)
    for sub in ("maps", "chibi", "back", "look", "kira", "shade"):
        os.makedirs(os.path.join(img, sub))
    for f in os.listdir(os.path.join(d, "maps")):
        im = Image.open(os.path.join(d, "maps", f)).convert("RGB")
        im = im.quantize(colors=255, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.NONE)
        im.save(os.path.join(img, "maps", f.replace(".ppm", ".png")), optimize=True)
    for sub in ("chibi", "back", "look"):
        for f in os.listdir(os.path.join(d, sub)):
            keyed(os.path.join(d, sub, f), os.path.join(img, sub, f.replace(".ppm", ".png")))


    for f in os.listdir(os.path.join(d, "shade")):
        Image.open(os.path.join(d, "shade", f)).convert("RGB").save(os.path.join(img, "shade", f.replace(".ppm", ".png")), optimize=True)
    for i in C.KIRA_SHOW:
        keyed(os.path.join(d, "kira", f"{i}.ppm"), os.path.join(img, "kira", f"{i}.png"))


# ---------------------------------------------------------------- データ
D = None
NAME = "きみ"


def t(s):
    """ゲームの もじを HTML に ({N} → きみ、かいぎょう → <br>)"""
    return html.escape(s.replace("{N}", NAME)).replace("\n", "<br>")


def flat(s):
    return html.escape(s.replace("{N}", NAME).replace("\n", ""))


def tname(i):
    return D["types"][i]["name"]


def tchip(i, big=False):
    ty = D["types"][i]
    return f'<span class="type{" big" if big else ""}" style="--tc:#{ty["color"]}">{html.escape(ty["name"])}</span>'


def sp(i):
    return D["species"][i]


def chibi(i, cls="chibi"):
    return f'<img class="{cls}" src="img/chibi/{i}.png" alt="{html.escape(sp(i)["name"])}">'


def look(i, cls="look"):
    return f'<img class="{cls}" src="img/look/{i}.png" alt="">'


def mapname(i):
    return flat(D["maps"][i]["name"])


def weak_to(types):
    """この タイプたちに こうかばつぐんの タイプ"""
    out = []
    for a in range(len(D["types"])):
        if any(D["types"][a]["eff"][d] == 200 for d in types):
            out.append(a)
    return out


STARTERS = {0: "ほのこ", 1: "しずまる", 2: "めぶき"}
STARTER_ORDER = [0, 1, 2]  # ミナモの 3つの てもちは「きみが ほのこ / しずまる / めぶき」の じゅん


def trainers_on(mi):
    """マップの みちの ひと (おなじ ばしょの ミナモ 3つは 1つに まとめる)"""
    m = D["maps"][mi]
    out = []
    seen = {}
    for n in m["npcs"]:
        if n["trainer"] < 0:
            continue
        key = (n["x"], n["y"])
        if key in seen:
            seen[key]["ids"].append(n["trainer"])
            continue
        e = {"x": n["x"], "y": n["y"], "look": n["look"], "ids": [n["trainer"]]}
        seen[key] = e
        out.append(e)
    return out


BOSS_IDS = {ch["boss"] for ch in C.CHAPTERS}
BADGE_OF = {}


# ---------------------------------------------------------------- ページ
PAGES = []  # (id, kind, html, chapter or None)
ANCHOR = {}


def page(pid, body, kind="", chapter=None, title=""):
    PAGES.append({"id": pid, "kind": kind, "body": body, "chapter": chapter, "title": title})
    ANCHOR[pid] = len(PAGES)


def head(ch, text, sub=""):
    n = C.CHAPTERS.index(ch) + 1 if ch else ""
    tag = f'<span class="chno">だい{n}しょう</span>' if ch else ""
    return f'<header class="phead">{tag}<h2>{text}</h2>{f"<small>{sub}</small>" if sub else ""}</header>'


def legend_key(items):
    return '<div class="mkey">' + "".join(f'<span><i class="{"pin" if c == "pin" else "mk " + c}">{s}</i>{l}</span>' for c, s, l in items) + "</div>"


def map_figure(mi, maxw=404, maxh=380, show_legends=False, numbered=True, extra=""):
    m = D["maps"][mi]
    W, H = m["w"] * 16, m["h"] * 16
    sc = min(maxw / W, maxh / H, 2.0)
    w, h = round(W * sc), round(H * sc)
    pct = lambda v, tot: f"{v / tot * 100:.3f}%"
    parts = [f'<img class="mapimg" src="img/maps/{mi}.png" alt="{mapname(mi)}の マップ">']
    # ひと
    tr = trainers_on(mi)
    tr_pos = {(e["x"], e["y"]): k + 1 for k, e in enumerate(tr)}
    for n in m["npcs"]:
        key = (n["x"], n["y"])
        talk = " ".join(n["talk"])
        if n["trainer"] < 0 and "ものしり" in talk:
            continue  # クリアの あとの ひと
        if n["trainer"] >= 0 and n["trainer"] != tr[tr_pos[key] - 1]["ids"][0]:
            continue
        style = f'left:{pct(n["x"] * 16, W)};top:{pct(n["y"] * 16 - 4, H)};width:{pct(16, W)}'
        parts.append(f'<img class="npc" src="img/look/{n["look"]}.png" style="{style}" alt="">')
        cx, cy = pct(n["x"] * 16 + 16, W), pct(n["y"] * 16 - 6, H)
        if n["trainer"] >= 0 and numbered:
            boss = n["trainer"] in BOSS_IDS
            parts.append(f'<b class="pin{" boss" if boss else ""}" style="left:{cx};top:{cy}">{tr_pos[key]}</b>')
        elif any(q["map"] == mi and (q["x"], q["y"]) == key for q in D["quests"]):
            parts.append(f'<i class="mk quest" style="left:{cx};top:{cy}">？</i>')
        elif "やすませて" in talk or "げんきに なった" in talk:
            parts.append(f'<i class="mk heal" style="left:{cx};top:{cy}">♥</i>')
        elif "おまもりや" in talk:
            parts.append(f'<i class="mk charm" style="left:{cx};top:{cy}">守</i>')
        elif "おだんごは いかが" in talk:
            parts.append(f'<i class="mk shop" style="left:{cx};top:{cy}">🍡</i>')
    for p in m["props"]:
        cx, cy = pct(p["x"] * 16 + 16, W), pct(p["y"] * 16 - 2, H)
        if p["treasure"] >= 0:
            n_ = [k for k, q in enumerate(D["treasures"]) if q["map"] == mi].index(p["treasure"])
            parts.append(f'<i class="mk chest" style="left:{cx};top:{cy}">{"ABCDEF"[n_]}</i>')
        txt = " ".join(p["text"])
        if p["kind"] == 4:
            parts.append(f'<i class="mk box" style="left:{cx};top:{cy}">⛩</i>')
        elif p["kind"] == 2 and ("おんせん" in txt or "ほこら" in txt and "てを あわせ" in txt):
            parts.append(f'<i class="mk heal" style="left:{cx};top:{cy}">♥</i>')
    if show_legends:
        for L in m["legends"]:
            parts.append(f'<img class="legend" src="img/chibi/{L["species"]}.png" style="left:{pct(L["x"] * 16 - 8, W)};'
                         f'top:{pct(L["y"] * 16 - 16, H)};width:{pct(32, W)}" alt="">')
            parts.append(f'<i class="mk star" style="left:{pct(L["x"] * 16 + 20, W)};top:{pct(L["y"] * 16 - 18, H)}">★</i>')
    # でぐち (おなじ いきさきは まとめて 1つ)
    groups = {}
    for wp in m["warps"]:
        groups.setdefault(wp["to"], []).append(wp)
    for to, ws in groups.items():
        if D["maps"][to]["indoor"] and not m["indoor"]:
            continue  # たてものの いりぐちは かかない
        x = sum(w_["x"] for w_ in ws) / len(ws)
        y = sum(w_["y"] for w_ in ws) / len(ws)
        edge = "s" if y >= m["h"] - 1 else "n" if y <= 0 else "w" if x <= 0 else "e" if x >= m["w"] - 1 else "c"
        arrow = {"n": "▲", "s": "▼", "w": "◀", "e": "▶", "c": "●"}[edge]
        style = f'left:{pct(x * 16 + 8, W)};top:{pct(y * 16 + 8, H)}'
        parts.append(f'<span class="exit {edge}" style="{style}">{arrow} {mapname(to)}</span>')
    return (f'<figure class="map" data-zoom="{mi}" style="width:{w}px;height:{h}px">' + "".join(parts) + extra +
            '<span class="zoomhint">タップで おおきく</span></figure>')


def team_html(team, size="s"):
    return '<span class="team">' + "".join(
        f'<span class="mon {size}">{chibi(s_)}<em>Lv{lv}</em></span>' for s_, lv in team) + "</span>"


def trainer_rows(mi):
    rows = []
    for k, e in enumerate(trainers_on(mi)):
        ids = e["ids"]
        tr = D["trainers"][ids[0]]
        boss = ids[0] in BOSS_IDS
        if len(ids) == 3:  # ミナモ
            teams = "".join(
                f'<div class="variant"><small>きみが {STARTERS[STARTER_ORDER[v]]}</small>{team_html(D["trainers"][i]["team"])}</div>'
                for v, i in enumerate(ids))
        else:
            teams = team_html(tr["team"])
        prize = f'<div class="prize">🎁 {flat(tr["prize"])}</div>' if tr["prize"] else ""
        rows.append(
            f'<li class="trow{" boss" if boss else ""}{" rival" if len(ids) == 3 else ""}"><b class="pin">{k + 1}</b>{look(e["look"])}'
            f'<div class="tinfo"><strong>{flat(tr["name"])}</strong><span class="reward">{tr["reward"]} もん</span>'
            f'{teams}{prize}</div></li>')
    return rows


def enc_table(mi):
    """ゲームが じっさいに つかう ひょう: {ちびがみ: (さいしょうLv, さいだいLv, [あさ, ひる, ゆうがた, よるの %])}"""
    w = {}
    for k, table in enumerate(D["maps"][mi]["encTod"]):
        tot = sum(e[3] for e in table) or 1
        for s_, lo, hi, wgt in table:
            a, b, r = w.get(s_, (lo, hi, [0, 0, 0, 0]))
            r[k] += wgt / tot * 100
            w[s_] = (min(a, lo), max(b, hi), r)
    return w


def enc_cards(mi):
    sky = D["maps"][mi]["sky"]
    pct = lambda v: "ー" if v <= 0 else f"{max(1, round(v))}"
    cards = []
    for s_, (lo, hi, r) in sorted(enc_table(mi).items(), key=lambda e: (min(e[1][2]) == 0, next((k for k in range(4) if e[1][2][k]), 0) if min(e[1][2]) == 0 else 0, -sum(e[1][2]))):
        when = [k for k in range(4) if r[k] > 0]
        guest = sky and len(when) < 4
        cls = " guest" if guest else " rare" if max(r) <= 8 else ""
        tag = f'<em>{"・".join(TODS[k][0] for k in when)}だけ</em>' if guest else ""
        rate = ('<span class="tods">' + "".join(f'<i style="background:{TODS[k][2]}"{"" if r[k] else " class=no"}>{pct(r[k])}</i>' for k in range(4)) + "</span>"
                if sky else f'<span class="rate">{pct(r[0])}%</span>')
        cards.append(f'<div class="enc{cls}">{tag}{chibi(s_)}<strong>{flat(sp(s_)["name"])}</strong>'
                     f'{tchip(sp(s_)["type"])}<span>Lv{lo}{"〜" + str(hi) if hi != lo else ""}</span>{rate}</div>')
    return cards


def tips_box(mi):
    tips = list(C.TIPS.get(mi, []))
    chests = [q["what"] for q in D["treasures"] if q["map"] == mi]
    if chests:
        tips.append("つづら: " + "　".join(f"{'ABCDEF'[k]} {w}" for k, w in enumerate(chests)))
    if not tips:
        return ""
    return '<div class="tips"><b>こうりゃく メモ</b><ul>' + "".join(f"<li>{html.escape(x)}</li>" for x in tips) + "</ul></div>"


def area_pages(ch, mi):
    m = D["maps"][mi]
    keys = [("pin", "1", "みちの ひと"), ("heal", "♥", "かいふく"), ("shop", "🍡", "だんごや"), ("box", "⛩", "おやしろ"), ("quest", "？", "おねがい"), ("charm", "守", "おまもり")]
    body = head(ch, mapname(mi), f'{m["w"]}×{m["h"]} マス') + map_figure(mi, maxh=318 if mi in (7, 10, 14, 17, 20, 23, 27, 29) else 380, show_legends=(mi == 31)) + legend_key(keys) + tips_box(mi)
    page(f"map{mi}", body, "map", ch, mapname(mi))
    # データの ページ (ながければ つづきへ)
    enc = enc_cards(mi)
    rows = [r for r in trainer_rows(mi)]
    if not enc and not rows:
        return
    blocks = []
    if enc:
        blocks.append(("enc", 34 + ((len(enc) + 3) // 4) * (118 if m["sky"] else 92)))
    for r in rows:
        blocks.append(("tr", r, 170 if "rival" in r else 66 + (20 if "prize" in r else 0)))
    budget = 492
    cur, used, n = [], 0, 0

    def flush(last):
        nonlocal cur, used, n
        if not cur:
            return
        html_ = head(ch, mapname(mi) + (" つづき" if n else ""), "" if n else "ちびがみ と みちの ひと")
        tr_open = False
        for b in cur:
            if b[0] == "enc":
                key = ("(でやすさ%: " + "".join(f'<i class="tkey" style="background:{c}">{n}</i>' for n, _, c in TODS) + ")") if m["sky"] else "(%は でやすさ)"
                html_ += f'<h3 class="sec">やせいの ちびがみ <small>{key}</small></h3><div class="encs{" sky" if m["sky"] else ""}">' + "".join(enc) + "</div>"
            else:
                if not tr_open:
                    html_ += '<h3 class="sec">みちの ひと <small>(ばんごうは マップの ●)</small></h3><ul class="trainers">'
                    tr_open = True
                html_ += b[1]
        if tr_open:
            html_ += "</ul>"
        page(f"data{mi}" + (f"_{n}" if n else ""), html_, "data", ch, mapname(mi))
        n += 1
        cur, used = [], 0

    for b in blocks:
        hgt = b[-1] + (30 if b[0] == "tr" and not any(x[0] == "tr" for x in cur) else 0)
        if used + hgt > budget and cur:
            flush(False)
        cur.append(b)
        used += hgt
    flush(True)


def boss_page(ch):
    tid = ch["boss"]
    tr = D["trainers"][tid]
    # しれんの へやを さがす
    room, lk = None, 0
    for mi, m in enumerate(D["maps"]):
        for n in m["npcs"]:
            if n["trainer"] == tid:
                room, lk = mi, n["look"]
    types = sorted({sp(s_)["type"] for s_, _ in tr["team"]})
    strong = weak_to(types)
    badge = next((b for b in D["badges"] if b["trainer"] == tid), None)
    mons = "".join(
        f'<div class="bmon">{chibi(s_, "chibi big")}<strong>{flat(sp(s_)["name"])}</strong>{tchip(sp(s_)["type"])}'
        f'<span>Lv{lv}</span></div>' for s_, lv in tr["team"])
    quote = "".join(f"<p>{t(x)}</p>" for x in tr["before"][:1])
    emblem = (f'<div class="emblem" style="--tc:#{D["types"][badge["type"]]["color"]}"><b>{html.escape(badge["name"])}</b>'
              f'<small>の しるし</small></div>') if badge else '<div class="emblem final"><b>⚔</b><small>さいごの たたかい</small></div>'
    body = (head(ch, "ボス こうりゃく", mapname(room)) +
            f'<div class="boss"><div class="bossart">{look(lk, "portrait")}{emblem}</div>'
            f'<div class="bossname"><strong>{flat(tr["name"])}</strong><span>しょうきん {tr["reward"]} もん</span>'
            f'<div class="quote">{quote}</div></div></div>'
            f'<h3 class="sec">てもち</h3><div class="bmons">{mons}</div>'
            f'<h3 class="sec">こうかばつぐんの タイプ</h3><div class="strong">{"".join(tchip(x, True) for x in strong)}</div>'
            f'<div class="tips bt"><b>こうりゃくの カギ</b><p>{html.escape(ch["boss_tip"])}</p></div>')
    page(f"boss{tid}", body, "boss", ch, "ボス")


def chapter_opener(ci, ch):
    # めだつ ちびがみ: この しょうで はじめて でてくる やせいの ちびがみ から 3びき
    seen_before = set()
    for c2 in C.CHAPTERS[:ci]:
        for mi in c2["maps"]:
            seen_before |= {e[0] for e in D["maps"][mi]["enc"]}
    new = []
    for mi in ch["maps"]:
        for e in sorted(D["maps"][mi]["enc"], key=lambda e: e[3]):
            if e[0] not in seen_before and e[0] not in new:
                new.append(e[0])
    if ci == 0:
        new = [0, 1, 2]
    feat = new[:3]
    tr = D["trainers"][ch["boss"]]
    lk = next(n["look"] for m in D["maps"] for n in m["npcs"] if n["trainer"] == ch["boss"])
    goals = "".join(f"<li>{html.escape(g)}</li>" for g in ch["goals"])
    areas = " → ".join(mapname(mi) for mi in ch["maps"] if not D["maps"][mi]["indoor"])
    body = (f'<div class="opener" style="--bg:url(img/maps/{ch["maps"][-1] if ci else 0}.png)">'
            f'<div class="opbg"></div><div class="chbig">だい{ci + 1}しょう</div><h1>{html.escape(ch["title"])}</h1>'
            f'<p class="opsub">{html.escape(ch["sub"])}</p>'
            f'<div class="opart">{"".join(chibi(s_, "chibi hero") for s_ in feat)}{look(lk, "portrait small")}</div></div>'
            f'<p class="lead">{html.escape(ch["story"])}</p>'
            f'<div class="route"><b>ルート</b> {areas}</div><div class="route"><b>ボス</b> {flat(tr["name"])}</div>'
            f'<div class="goals"><b>この しょうの もくひょう</b><ol>{goals}</ol></div>')
    page(f"ch{ci + 1}", body, "opener", ch, ch["title"])


def small_maps_page(ch, mis):
    body = head(ch, "ねっこむらの たてもの") + '<div class="houses">'
    for mi in mis:
        body += f'<div><h3 class="sec">{mapname(mi)}</h3>' + map_figure(mi, maxw=190, maxh=150, numbered=False) + tips_box(mi) + "</div>"
    page("houses", body + "</div>", "map", ch, "たてもの")


def trial_page(ch, mi):
    body = head(ch, mapname(mi), "しれんの へや") + map_figure(mi, maxw=260, maxh=200) + tips_box(mi)
    rows = trainer_rows(mi)
    body += '<h3 class="sec">しれんの あいて</h3><ul class="trainers">' + "".join(rows[::-1]) + "</ul>"
    page(f"map{mi}", body, "map", ch, mapname(mi))


# ---------------------------------------------------------------- まえがき
def front_pages():
    starters = "".join(chibi(i, "chibi hero") for i in (0, 1, 2))
    amateru = next(i for i, s_ in enumerate(D["species"]) if s_["name"] == "あまてる")
    page("cover", f'''<div class="coverart">
  <div class="sun"></div>
  <div class="ctop">うりぼーい せんよう カセット</div>
  <h1>{C.TITLE}</h1>
  <div class="csub">ー ちびがみの くに ー</div>
  <div class="cbadge">{C.SUBTITLE}</div>
  <div class="camaterasu">{chibi(amateru, "chibi giant")}</div>
  <div class="cstarters">{starters}</div>
  <div class="cfoot">188ひき ぜんぶ のってる！ マップ・ボス・でんせつ かんぜん こうりゃく</div>
</div>''', "cover", None, "ひょうし")
    page("toc", "__TOC__", "toc", None, "もくじ")
    story = "".join(f"<p>{html.escape(x)}</p>" for x in C.STORY)
    chars = "".join(f'<li>{look(lk, "portrait small")}<div><strong>{html.escape(n)}</strong><p>{html.escape(d)}</p></div></li>'
                    for lk, n, d in C.CHARACTERS)
    page("story", head(None, "ものがたり") + f'<div class="story">{story}</div>'
         f'<div class="storyart">{"".join(chibi(i, "chibi hero") for i in (19, 22, 34))}</div>', "", None, "ものがたり")
    page("chars", head(None, "とうじょう じんぶつ") + f'<ul class="chars">{chars}</ul>', "", None, "じんぶつ")
    ctrls = "".join(f"<tr><th>{html.escape(k)}</th><td>{html.escape(v)}</td></tr>" for k, v in C.CONTROLS)
    basics = "".join(f'<div class="basic"><b>{html.escape(k)}</b><p>{html.escape(v)}</p></div>' for k, v in C.BASICS)
    page("howto", head(None, "あそびかた") +
         '<div class="sp"><div class="sp-screen">やおよろず</div><div class="sp-pad">✚</div><div class="sp-ab"><i>B</i><i>A</i></div></div>'
         f'<table class="ctrl">{ctrls}</table><div class="basics">{basics}</div>', "", None, "あそびかた")
    # スターター
    cards = ""
    for i in (0, 1, 2):
        s_ = sp(i)
        line = [i]
        while sp(line[-1])["evolves"] >= 0:
            line.append(sp(line[-1])["evolves"])
        evo = " → ".join(f'<span class="evo">{chibi(x)}<small>{flat(sp(x)["name"])}{"" if k == 0 else " Lv" + str(sp(line[k - 1])["evolveLv"])}</small></span>'
                         for k, x in enumerate(line))
        cards += (f'<div class="starter">{chibi(i, "chibi hero")}<div><strong>{flat(s_["name"])}</strong>{tchip(s_["type"], True)}'
                  f'<p>{t(s_["about"])}</p><div class="evos">{evo}</div></div></div>')
    page("starters", head(None, "さいしょの 3びき", "どの こを えらぶ？") + cards +
         '<div class="tips"><b>えらびかた の ヒント</b><ul><li>ほのこ (ひ) … こうげきが つよい。さいしょの ミズキ (みず) には くろう する。</li>'
         '<li>しずまる (みず) … バランス がた。ひの やしろの ホムラに つよい。</li>'
         '<li>めぶき (き) … ぼうぎょが たかい。ミズキ に つよく、さいしょが いちばん らく。</li></ul></div>', "", None, "さいしょの 3びき")
    type_chart()
    tactics_pages()
    handy_page()
    raise_pages()
    living_pages()
    world_map()


def type_chart():
    n = len(D["types"])
    hdr = "".join(f'<th class="tv" style="--tc:#{D["types"][d]["color"]}"><span>{html.escape(tname(d))}</span></th>' for d in range(n))
    rows = ""
    for a in range(n):
        cells = ""
        for d in range(n):
            e = D["types"][a]["eff"][d]
            cells += '<td class="good">◎</td>' if e == 200 else '<td class="bad">△</td>' if e == 50 else "<td></td>"
        rows += f'<tr><th style="--tc:#{D["types"][a]["color"]}">{html.escape(tname(a))}</th>{cells}</tr>'
    page("types", head(None, "タイプ あいしょう ひょう") +
         '<p class="lead small">ひだりが こうげきする わざの タイプ、うえが まもる ちびがみの タイプ。'
         '<b class="good">◎</b> こうかばつぐん (2ばい)　<b class="bad">△</b> いまひとつ (はんぶん)</p>'
         f'<table class="tchart"><tr><th class="corner">わざ＼あいて</th>{hdr}</tr>{rows}</table>'
         '<div class="tips"><b>おぼえかた</b><ul><li>ひ → き・かね・ゆき、みず → ひ・つち、き → みず・つち</li>'
         '<li>ひかり と よる は おたがいに ばつぐん。たま は たま と さとに つよい。</li>'
         '<li>おなじ タイプどうしは いまひとつ (さと いがい)。</li></ul></div>', "", None, "タイプあいしょう")


WORLD = {  # ワールドマップの ばしょ (x, y) は 0〜100。たびの じゅんに へびの ように ならべる
    0: (10, 94), 4: (10, 79), 5: (10, 64), 6: (10, 49), 8: (10, 34), 9: (10, 18),
    11: (36, 6), 12: (36, 22), 13: (36, 38), 15: (36, 54), 16: (36, 70), 18: (44, 88),
    21: (70, 96), 22: (88, 84), 19: (62, 70), 24: (62, 52), 25: (86, 58), 26: (88, 42),
    28: (62, 34), 30: (62, 18), 31: (76, 6), 32: (90, 18),
}
LINKS = [(0, 4), (4, 5), (5, 6), (6, 8), (8, 9), (9, 11), (11, 12), (12, 13), (13, 15), (15, 16), (16, 18), (18, 21),
         (21, 22), (18, 19), (19, 24), (24, 25), (25, 26), (24, 28), (28, 30), (30, 31), (31, 32)]
NO_LINES = set()


def tactics_pages():
    rows = "".join(f'<div class="stcard" style="--sc:{col}"><b>{n}</b><div><p>{e}</p>'
                   f'<p class="stuse">{use}</p><small>きかない タイプ: {no}</small></div></div>' for n, col, e, no, use in C.STATUSES)
    tips = "".join(f"<li>{x}</li>" for x in C.STATUS_TIPS)
    page("status", head(None, "じょうたいへんか", "バトルの カギ！") + rows +
         f'<div class="tips"><b>こうりゃく メモ</b><ul>{tips}</ul></div>', "", None, "じょうたいへんか")
    rows = "".join(f'<tr><td><b>{flat(i["name"])}</b></td><td>{t(i["desc"])}</td><td>{i["price"]}もん</td>'
                   f'<td>{"はじめから" if i["badges"] == 0 else "しるし " + str(i["badges"]) + "つ"}</td></tr>' for i in D["items"])
    page("items", head(None, "どうぐ カタログ", "だんごやで かえる") +
         f'<table class="moves items"><tr><th>どうぐ</th><th>こうか</th><th>ねだん</th><th>ならぶ とき</th></tr>{rows}</table>'
         '<div class="tips"><b>こうりゃく メモ</b><ul><li>しるしが ふえると、どの まちの だんごやでも しなものが ふえる。</li>'
         '<li>でんせつの ちびがみには、HPを へらして ねむらせてから きわみだんご！ (ひかりの あまてるは ねむらない)</li></ul></div>', "", None, "どうぐ")


TODS = [("あさ", "5じ〜9じ", "#fff0d0"), ("ひる", "9じ〜16じ", "#e4f4ff"), ("ゆうがた", "16じ〜19じ", "#ffdcc0"), ("よる", "19じ〜5じ", "#d4d8f4")]


def handy_page():
    cards = "".join(f'<div class="hcard"><b>{n}</b><p>{x}</p></div>' for n, x in C.HANDY)
    page("handy", head(None, "べんり ちょう", "しっていると とくを する") + cards +
         f'<div class="opart">{chibi(2, "chibi hero")}{chibi(60, "chibi hero")}</div>', "", None, "べんり ちょう")


def raise_pages():
    def arrows(n):
        ks = [("こうげき", n[1]), ("ぼうぎょ", n[2]), ("すばやさ", n[3])]
        up = "".join(f'<b class="up">{k}▲</b>' for k, v in ks if v > 0)
        dn = "".join(f'<b class="dn">{k}▼</b>' for k, v in ks if v < 0)
        return up + dn or "<span>バランスが いい</span>"
    cells = "".join(f'<div class="ncell"><strong>{flat(n[0])}</strong>{arrows(n)}</div>' for n in D["natures"])
    hs = "".join(f'<tr><td class="hh">{"♥" * k}<i>{"♥" * (5 - k)}</i></td><td>{e}</td></tr>' for k, e in C.HEARTS)
    page("bond", head(None, "なかよし と せいかく", "いっしょに たびを しよう！") +
         '<p class="lead small">いっしょに あるいたり、バトルに かったり すると なかよく なる。なかまの「ようす」で「かまう」と もっと なかよし！ なまえも つけられるぞ。</p>'
         f'<table class="moves hearts"><tr><th>なかよし</th><th>バトルで こんな ことが…</th></tr>{hs}</table>'
         f'<h3>せいかく</h3><div class="ngrid">{cells}</div>', "data", None, "なかよし")
    where = {}
    for tr_, ch in D["leaderCharms"]:
        where.setdefault(ch, []).append(flat(D["trainers"][tr_]["name"]))
    for k, ch in enumerate(D["dayCharms"]):
        where.setdefault(ch, []).append(["にち", "げつ", "か", "すい", "もく", "きん", "ど"][k] + "ようび")
    where.setdefault(11, []).append("とう 10かい")
    where.setdefault(12, []).append("とう 20かい")
    where.setdefault(10, []).append("とう 30かい")
    rows = "".join(f'<tr><td><b>{flat(c[0])}</b></td><td>{flat(c[1])}</td><td>{"・".join(where.get(i + 1, []))}</td></tr>' for i, c in enumerate(D["charms"]))
    page("charms", head(None, "おまもり ずかん", "1ぴきに 1つ もたせよう") +
         f'<table class="moves charms"><tr><th>おまもり</th><th>こうか</th><th>てに いれる</th></tr>{rows}</table>'
         '<div class="tips"><b>こうりゃく メモ</b><ul><li>「○ようび」は かわせの さと・あさひの みやの おまもりやに ならぶ ひ。さいしょに はなすと 1つ もらえる！</li>'
         '<li>やしろの ぬしは、かった あとに もういちど はなすと くれる。</li></ul></div>', "data", None, "おまもり")


def living_pages():
    heads = "".join(f'<th style="background:{c};color:#4a2c18">{n}<br><small>{h}</small></th>' for n, h, c in TODS)
    rows = ""
    for mi in dict.fromkeys(q[0] for q in D["guests"]):
        g = {q[1]: q for q in D["guests"] if q[0] == mi}
        rows += f"<tr><td><b>{mapname(mi)}</b></td>" + "".join(
            f'<td style="background:{TODS[k][2]}">{chibi(g[k][2], "gmini")}{flat(sp(g[k][2])["name"])}</td>' for k in range(4)) + "</tr>"
    page("clock", head(None, "とけいと つながる せかい", "いまは なんじ？") +
         '<p class="lead small">うりぼーいの とけいに あわせて、あさ・ひる・ゆうがた・よるが かわる。その じかんにしか あえない「おきゃくさん」を さがそう！</p>'
         f'<table class="moves guests"><tr><th>ばしょ</th>{heads}</tr>{rows}</table>', "data", None, "とけいと せかい")
    pairs = "".join(f'<div class="kpair"><div>{chibi(i)}<i>→</i><img class="chibi" src="img/kira/{i}.png" alt="きらめく {flat(sp(i)["name"])}"></div>'
                    f'<b>{flat(sp(i)["name"])}</b></div>' for i in C.KIRA_SHOW)
    tips = "".join(f"<li>{x}</li>" for x in C.KIRA_TIPS)
    page("kira", head(None, "きらめく ちびがみ", "80かいに 1かいの きせき") +
         '<p class="lead">「きらきらっ！」という おとと ほしが でたら、それは いろの ちがう とても めずらしい ちびがみ。'
         'もし であえたら、あわてず おだんごを さしだそう！</p>'
         f'<div class="kgrid">{pairs}</div><div class="tips"><b>こうりゃく メモ</b><ul>{tips}</ul></div>', "", None, "きらめく ちびがみ")


def world_map():
    nodes = ""
    lines = ""
    for a, b in LINKS:
        (x1, y1), (x2, y2) = WORLD[a], WORLD[b]
        lines += f'<line x1="{x1}" y1="{y1}" x2="{x2}" y2="{y2}"/>'
    town = {0, 6, 9, 13, 16, 19, 22, 24, 28}
    for mi, (x, y) in WORLD.items():
        ci = next((k for k, c in enumerate(C.CHAPTERS) if mi in c["maps"]), 0)
        cls = "wtown" if mi in town else "wroute"
        nodes += (f'<a class="wnode {cls}" href="#map{mi}" data-goto="map{mi}" style="left:{8 + x * .84:.1f}%;top:{8 + y * .84:.1f}%">'
                  f'<i>{ci + 1}</i><span>{mapname(mi)}</span></a>')
    page("world", head(None, "ちびがみの くに ぜんたいマップ") +
         f'<div class="world"><svg viewBox="0 0 100 100" preserveAspectRatio="none">{lines}</svg>{nodes}</div>'
         '<p class="lead small">ばしょを タップすると その ページへ。まるの すうじは なんしょうで いく ばしょか。<b>■</b> まち・さと　<b>●</b> みち・やま</p>', "", None, "ぜんたいマップ")


# ---------------------------------------------------------------- でんせつ・ずかん・わざ
def legend_pages():
    ch_post = {"title": "クリアの あと", "sub": "でんせつの ちびがみ", "maps": []}
    body = (f'<div class="opener post"><div class="opbg"></div><div class="chbig">おまけ</div><h1>でんせつの ちびがみ</h1>'
            f'<p class="opsub">エンディングを みたら また たびに でよう</p><div class="opart">'
            + "".join(chibi(i, "chibi hero") for i in range(176, 188, 4)) +
            '</div></div><p class="lead">エンディングの あと、くにの あちこちに 10たいの でんせつの ちびがみが すがたを あらわす。'
            'ちびがみを 150 なかまに すると、ねっこむらに さいごの かみさま おおくにが やってくる。'
            'ねっこむらの「ものしり」が うわさを おしえてくれるぞ。</p>'
            '<div class="tips"><b>でんせつの たたかいかた</b><ul><li>みんな Lv70。マップに すがたが みえていて、はなしかけると しょうぶ。</li>'
            '<li>かつか おだんごで なかまに すると いなくなる。にげれば なんどでも いどめる。</li>'
            '<li>たおして しまっても だいじょうぶ。ためしの とうで 1かい かつか、たかまの さかきで エンディングを もういちど みると もどってくる。</li>'
            '<li>HPを ぎりぎりまで へらしてから おだんご！ レベルが たかいほど なかまに なりやすい。</li></ul></div>')
    page("legends", body, "opener", None, "でんせつ")
    allL = []
    for mi, m in enumerate(D["maps"]):
        for L in m["legends"]:
            allL.append((mi, L))
    order = {name: k for k, (_, name, _) in enumerate(C.LEGEND_PLACES)}
    allL.sort(key=lambda e: sp(e[1]["species"])["no"])
    for k in range(0, len(allL), 3):
        cards = ""
        for mi, L in allL[k:k + 3]:
            s_ = sp(L["species"])
            place = next((p for p in C.LEGEND_PLACES if p[0] == mi), (mi, mapname(mi), ""))
            m = D["maps"][mi]
            fx = (L["x"] * 16 + 8) / (m["w"] * 16) * 100
            fy = (L["y"] * 16) / (m["h"] * 16) * 100
            crop = (f'<div class="crop" style="background-image:url(img/maps/{mi}.png);background-size:{m["w"] * 16 * 1.0}px {m["h"] * 16}px;'
                    f'background-position:{fx:.1f}% {fy:.1f}%"><img src="img/chibi/{L["species"]}.png" alt=""></div>')
            cards += (f'<div class="lcard">{chibi(L["species"], "chibi big")}<div class="linfo"><span class="no">No.{s_["no"]}</span>'
                      f'<strong>{flat(s_["name"])}</strong>{tchip(s_["type"])} <span>Lv{L["level"]}</span>'
                      f'<p>{t(s_["about"])}</p><p class="where">📍 {html.escape(place[1])} … {html.escape(place[2])}</p></div>{crop}</div>')
        page(f"legend{k}", head(None, "でんせつの ちびがみ", f"{k + 1}〜{min(k + 3, len(allL))}") + cards, "data", None, "でんせつ")


def extra_pages():
    qs = D["quests"]
    for k in range(0, len(qs), 7):
        cards = "".join(f'<div class="qcard">{look(q["look"])}<div><strong>{flat(q["title"])}</strong><small>📍 {mapname(q["map"])}</small>'
                        f'<p>▶ {flat(q["goal"])}</p><p class="qprize">🎁 {flat(q["prize"])} x{q["prizeN"]} と {q["money"]}もん</p></div></div>' for q in qs[k:k + 7])
        page("quests" if k == 0 else f"quests{k}", head(None, "おねがいごと", f"{k + 1}〜{min(k + 7, len(qs))}") + cards +
             ('<p class="lead small">きいた おねがいは、メニューの じぶんの なまえ → Aボタンの「おねがい てちょう」で みられるぞ。</p>' if k == 0 else ""),
             "data", None, "おねがいごと")
    cards = ""
    for r in D["rematches"]:
        tr = D["trainers"][r["trainer"]]
        cards += (f'<div class="rcard"><strong>{flat(tr["name"])}</strong><div>' +
                  "".join(f'<span>{chibi(s_, "gmini")}<small>{lv}</small></span>' for s_, lv in r["team"]) + "</div></div>")
    page("rematch", head(None, "もういちど しょうぶ！", "クリアの あと") +
         '<p class="lead small">やしろの ぬしと たかまがはらの ミナモに なんどでも いどめる。みんな ほんきの てもち！ かつと 5000もん。</p>' +
         f'<div class="rgrid">{cards}</div><p class="lead small">ミナモの きりふだは、きみの さいしょの ちびがみに よって かわる。</p>', "data", None, "さいせん")
    rows = "".join(f'<tr><td><b>{f}かい</b></td><td>{flat(n)} x{c}</td></tr>' for f, n, c in D["tower"])
    page("tower", head(None, "ためしの とう", "どこまで のぼれる？") +
         '<p class="lead">あさひの みやに そびえる さんじゅうの とう。エンディングの あとに ひらく、うでだめしの ばしょだ。かつたびに あいては つよくなる！</p>'
         f'<div class="opart">{look(18, "look hero")}{chibi(182, "chibi hero")}{look(14, "look hero")}</div>'
         f'<table class="moves"><tr><th>かい</th><th>ごほうび (ちびがみも かいふく！)</th></tr>{rows}</table>'
         '<div class="tips"><b>こうりゃく メモ</b><ul><li>5かい かつごとに ひとやすみ。それまでは くすりで しのごう。</li>'
         '<li>10かい・20かい…は「とうの ぬし」。さいごに でんせつの ちびがみを だしてくる。</li>'
         '<li>まけても だいじょうぶ。ちびがみは げんきに なって もどってくる (きろくは のこる)。</li>'
         '<li>31かいからは ごほうびが また さいしょから くりかえす。</li></ul></div>', "data", None, "ためしの とう")


def shade_pages():
    li = lambda xs: "".join(f"<li>{x}</li>" for x in xs)
    page("shade", head(None, "かげの まき", "エンディングの つづき") + f'<p class="lead">{C.SHADE_STORY}</p>' +
         f'<div class="tips"><b>いきかた</b><ul>{li(C.SHADE_HOW)}</ul></div>'
         f'<div class="tips"><b>コツ</b><ul>{li(C.SHADE_TIPS)}</ul></div>', "data", None, "かげの まき")
    page("boons", head(None, "かみおろし", "12の ちから") +
         '<p class="lead">ちびがみを じぶんに やどして、Bボタンで ちからを つかう。タイプごとに ぜんぶ ちがうぞ！</p>' +
         '<table class="moves boons"><tr><th>かみおろし</th><th>タイプ</th><th>Bボタンで…</th></tr>' +
         "".join(f'<tr><td><b style="color:{c}">{n}</b></td><td>{t_}</td><td>{x}</td></tr>' for n, c, t_, x in C.SHADE_BOONS) + '</table>' +
         f'<div class="opart">{chibi(3)}{look(0)}{chibi(0)}</div>', "data", None, "かみおろし")
    page("shade2", head(None, "たそがれの しんでん", "かげの まき 1") + '<div class="shgrid">' +
         "".join(f'<div class="shcard"><img src="img/shade/{k}.png" alt="{n}"><b>{n}</b><p>{x}</p></div>' for k, (n, x) in enumerate(C.SHADE_SPOTS)) +
         f'</div><div class="tips"><b>もんばん ケルベ</b><ul>{li(C.SHADE_BOSS)}</ul></div>', "data", None, "たそがれの しんでん")


def city_pages():
    li = lambda xs: "".join(f"<li>{x}</li>" for x in xs)
    page("city", head(None, "オリュンの みやこ", "かげの まき 2") + f'<p class="lead small">{C.CITY_STORY}</p><div class="shgrid">' +
         "".join(f'<div class="shcard"><img src="img/shade/{k + 4}.png" alt="{n}"><b>{n}</b><p>{x}</p></div>' for k, (n, x) in enumerate(C.CITY_SPOTS)) + '</div>', "data", None, "オリュンの みやこ")
    page("city2", head(None, "みやこの しかけ", "かげの まき 2") +
         "".join(f'<div class="hcard"><b>{n}</b><p>{x}</p></div>' for n, x in C.CITY_TRICKS) +
         f'<div class="tips"><b>せいどうの きょじん タロ</b><ul>{li(C.CITY_BOSS)}</ul></div>'
         f'<div class="tips"><b>じぶんの かげ</b><ul>{li(C.CITY_SHADOW)}</ul></div>', "data", None, "みやこの しかけ")

    page("dawn", head(None, "あけがたの とう", "かげの まき 3") + f'<p class="lead small">{C.DAWN_STORY}</p><div class="shgrid">' +
         "".join(f'<div class="shcard"><img src="img/shade/{k + 8}.png" alt="{n}"><b>{n}</b><p>{x}</p></div>' for k, (n, x) in enumerate(C.DAWN_SPOTS)) + '</div>', "data", None, "あけがたの とう")
    page("dawn2", head(None, "とうの てっぺんへ", "かげの まき 3") +
         "".join(f'<div class="hcard"><b>{n}</b><p>{x}</p></div>' for n, x in C.DAWN_TRICKS) +
         f'<div class="tips"><b>おう ゼノス</b><ul>{li(C.DAWN_ZENOS)}</ul></div>'
         f'<div class="tips"><b>くろい おひさま</b><ul>{li(C.DAWN_SUN)}</ul></div>', "data", None, "とうの てっぺんへ")
    page("dawn3", head(None, "かえりみち", "かげの まき 3") + '<div class="shgrid"><div class="shcard" style="grid-column:1/-1"><img src="img/shade/12.png" alt="かえりみち"></div></div>'
         f'<div class="tips"><b>ふりかえらずに はしれ！</b><ul>{li(C.DAWN_HOME)}</ul></div>', "data", None, "かえりみち")

    mi = next(k for k, m in enumerate(D["maps"]) if m["name"] == "オリュンの みやこ")
    page("musubi", head(None, "むすびの まき", "かげの まきの つづき") + f'<p class="lead small">{C.MUSUBI_STORY}</p>'
         f'<div class="shgrid"><div class="shcard" style="grid-column:1/-1"><img src="img/maps/{mi}.png" alt="オリュンの まち" style="width:66%;margin:0 auto;display:block"><b>あるける ように なった オリュンの みやこ</b></div></div>'
         f'<div class="tips"><b>すすめかた</b><ul>{li(C.MUSUBI_HOW)}</ul></div>', "data", None, "むすびの まき")
    page("musubi2", head(None, "だれと だれ？", "むすびの まき (こたえ)") +
         '<table class="moves"><tr><th>むらの ひと</th><th>みやこの ひと</th><th>ふたりの ねがい</th></tr>' +
         "".join(f"<tr><td>{a}<br><small>{w}</small></td><td>{b}</td><td>{x}</td></tr>" for a, w, b, x in C.MUSUBI_PAIRS) + "</table>", "data", None, "だれと だれ？")
    page("musubi3", head(None, "いとむすび", "むすびの まき") + '<div class="shgrid" style="grid-template-columns:repeat(3,1fr)">' +
         "".join(f'<div class="shcard"><img src="img/shade/{13 + k}.png" alt="{n}"><b>{n}</b></div>' for k, n in enumerate(("もんだい", "とちゅう", "こたえ"))) + '</div>'
         f'<div class="tips"><b>きまり</b><ul>{li(C.MUSUBI_RULE)}</ul></div><div class="tips"><b>コツ</b><ul>{li(C.MUSUBI_TIPS)}</ul></div>', "data", None, "いとむすび")
    page("musubi4", head(None, "ふたつの くにの おまつり", "むすびの まき") +
         f'<div class="tips"><b>むらが にぎやかに なる</b><ul>{li(C.MUSUBI_TOWN)}</ul></div><div class="tips"><b>おまつりの よる</b><ul>{li(C.MUSUBI_FEST)}</ul></div>', "data", None, "おまつり")


    mi = next(k for k, m in enumerate(D["maps"]) if m["name"] == "もりの おくの さと")
    page("sato", head(None, "さとづくり", "もりの おくの さと") + f'<p class="lead small">{C.SATO_STORY}</p>'
         f'<div class="shgrid"><div class="shcard" style="grid-column:1/-1"><img src="img/maps/{mi}.png" alt="もりの おくの さと" style="width:56%;margin:0 auto;display:block"><b>さとの ちず</b></div></div>'
         f'<div class="tips"><b>くらしの きほん</b><ul>{li(C.SATO_HOW)}</ul></div>', "data", None, "さとづくり")
    page("sato2", head(None, "すむ こと たてもの", "さとづくり") +
         f'<div class="tips"><b>ちびがみと くらす</b><ul>{li(C.SATO_LIVE)}</ul></div>'
         '<table class="moves"><tr><th>たてもの</th><th>き</th><th>いし</th><th>いいこと</th></tr>' +
         "".join(f"<tr><td>{a}</td><td>{w}</td><td>{x}</td><td>{e}</td></tr>" for a, w, x, e in C.SATO_HOUSES) + "</table>"
         f'<div class="tips"><b>たてかた</b><ul>{li(C.SATO_BUILD)}</ul></div>', "data", None, "すむ こと たてもの")
    cell = {"★": ("#48a0e0", ""), "●": ("#8c8c94", "いわ"), "梅": ("#f5b5cc", "うめ")}
    grid = "".join(f'<td style="width:34px;height:23px;padding:0;text-align:center;font-size:10px;border:1px solid #fff;background:{cell.get(c, ("#a9d38a", ""))[0]}">{cell.get(c, ("", ""))[1]}</td>' if k % 6 else
                   f'<tr><td style="width:34px;height:23px;padding:0;text-align:center;font-size:10px;border:1px solid #fff;background:{cell.get(c, ("#a9d38a", ""))[0]}">{cell.get(c, ("", ""))[1]}</td>' for k, c in enumerate("".join(C.SATO_DIG_MAP)))
    page("sato3", head(None, "たんぼに みずを", "さとづくり (こたえ)") +
         f'<div class="tips"><b>みぞの ほりかた</b><ul>{li(C.SATO_DIG)}</ul></div>'
         f'<table style="border-collapse:collapse;margin:8px auto">{grid}</table><p class="lead small" style="text-align:center">うえが いけ、したが たんぼ。あおい ところを ほる (14かい)</p>', "data", None, "たんぼに みずを")
    page("sato4", head(None, "さとの まいにち", "さとづくり") +
         f'<div class="tips"><b>くらしの できごと</b><ul>{li(C.SATO_LIFE)}</ul></div><div class="tips"><b>あらしの ひ</b><ul>{li(C.SATO_STORM)}</ul></div>', "data", None, "さとの まいにち")


def where_found():
    w = {}
    for mi, m in enumerate(D["maps"]):
        for s_, lo, hi, _ in m["enc"]:
            w.setdefault(s_, []).append(mapname(mi))
        for L in m["legends"]:
            w.setdefault(L["species"], []).append(mapname(mi) + " (でんせつ)")
    for mi, k, s_, _, _ in D["guests"]:
        if mapname(mi) not in w.get(s_, []):
            w.setdefault(s_, []).append(f"{mapname(mi)} ({TODS[k][0]})")
    for i in (0, 1, 2):
        w.setdefault(i, []).append("さいしょの 3びき")
    return w


def zukan_pages():
    where = where_found()
    pre = {}
    for i, s_ in enumerate(D["species"]):
        if s_["evolves"] >= 0:
            pre[s_["evolves"]] = (i, s_["evolveLv"])
    order = sorted(range(len(D["species"])), key=lambda i: sp(i)["no"])
    per = 6
    first = True
    for k in range(0, len(order), per):
        cards = ""
        for i in order[k:k + per]:
            s_ = sp(i)
            bars = "".join(f'<span class="bar"><small>{lab}</small><i style="width:{min(100, s_[key] / 1.3):.0f}%"></i><em>{s_[key]}</em></span>'
                           for lab, key in (("HP", "hp"), ("こう", "atk"), ("ぼう", "def"), ("すば", "spd")))
            evo = ""
            if i in pre:
                evo += f'<span class="evo-l">← {flat(sp(pre[i][0])["name"])} Lv{pre[i][1]}</span>'
            if s_["evolves"] >= 0:
                evo += f'<span class="evo-r">Lv{s_["evolveLv"]} → {flat(sp(s_["evolves"])["name"])}</span>'
            loc = "・".join(dict.fromkeys(where.get(i, []))) or (f'{flat(sp(pre[i][0])["name"])}から しんか' if i in pre else "？？？")
            cards += (f'<div class="zcard">{chibi(i, "chibi big")}<div class="zhead"><span class="no">No.{s_["no"]:03d}</span>'
                      f'<strong>{flat(s_["name"])}</strong>{tchip(s_["type"])}</div><div class="bars">{bars}</div>'
                      f'<p class="about">{t(s_["about"])}</p><div class="evol">{evo}</div><p class="loc">📍 {loc}</p></div>')
        a, b = sp(order[k])["no"], sp(order[min(k + per, len(order)) - 1])["no"]
        pid = "zukan" if first else f"zukan{k}"
        first = False
        page(pid, head(None, "ちびがみ ずかん", f"No.{a:03d} 〜 No.{b:03d}") + f'<div class="zgrid">{cards}</div>', "zukan", None, "ずかん")


def move_pages():
    mv = sorted(enumerate(D["moves"]), key=lambda e: (e[1]["type"], e[1]["power"]))
    per = 24
    for k in range(0, len(mv), per):
        rows = "".join(f'<tr><td>{flat(m["name"])}</td><td>{tchip(m["type"])}</td><td>{m["power"] or "ー"}</td>'
                       f'<td>{m["acc"]}</td><td>{m["note"]}</td></tr>' for _, m in mv[k:k + per])
        page("moves" if k == 0 else f"moves{k}", head(None, "わざ いちらん", "タイプ・いりょく じゅん") +
             f'<table class="moves"><tr><th>わざ</th><th>タイプ</th><th>いりょく</th><th>めいちゅう</th><th>こうか</th></tr>{rows}</table>',
             "data", None, "わざ")


def back_pages():
    parade = "".join(chibi(i) for i in range(0, 188, 9))
    page("end", f'''<div class="coverart back">
  <h2>おしまい</h2>
  <p>188ひきの ちびがみと、<br>ずっと いっしょに。</p>
  <div class="parade">{parade}</div>
  <p class="small">やおよろず かんぜん こうりゃくぼん<br>うりぼーい せいさくしつ</p>
</div>''', "cover", None, "うらびょうし")


def toc_html():
    def row(label, pid, cls=""):
        return f'<li class="{cls}"><a href="#{pid}" data-goto="{pid}"><span>{label}</span><i></i><b>{ANCHOR[pid]}</b></a></li>'
    items = [row("ものがたり", "story"), row("とうじょう じんぶつ", "chars"), row("あそびかた", "howto"), row("さいしょの 3びき", "starters"),
             row("タイプ あいしょう ひょう", "types"), row("じょうたいへんか", "status"), row("どうぐ カタログ", "items"), row("べんり ちょう", "handy"), row("なかよし と せいかく", "bond"), row("おまもり ずかん", "charms"), row("とけいと つながる せかい", "clock"), row("きらめく ちびがみ", "kira"), row("ぜんたい マップ", "world")]
    for ci, ch in enumerate(C.CHAPTERS):
        items.append(row(f"だい{ci + 1}しょう　{html.escape(ch['title'])}", f"ch{ci + 1}", "chap"))
    items += [row("でんせつの ちびがみ", "legends", "chap"), row("おねがいごと", "quests", "chap"),
              row("さいせん", "rematch"), row("ためしの とう", "tower"), row("かげの まき", "shade", "chap"), row("むすびの まき", "musubi", "chap"), row("ちびがみ ずかん", "zukan", "chap"), row("わざ いちらん", "moves")]
    return head(None, "もくじ") + '<ul class="toc">' + "".join(items) + "</ul>"


# ---------------------------------------------------------------- くみたて
def build():
    front_pages()
    for ci, ch in enumerate(C.CHAPTERS):
        chapter_opener(ci, ch)
        rest = list(ch["maps"])
        if ci == 0:
            area_pages(ch, 0)
            small_maps_page(ch, [1, 2, 3])
            rest = [4, 5, 6, 7]
        for mi in rest:
            m = D["maps"][mi]
            if m["indoor"] and m["w"] <= 9:
                trial_page(ch, mi)
            elif mi not in (0,):
                area_pages(ch, mi)
        boss_page(ch)
    legend_pages()
    extra_pages()
    shade_pages()
    city_pages()
    zukan_pages()
    move_pages()
    back_pages()
    # みひらきで ひょうしが みぎに くるよう、うらびょうしの まえを ぐうすうに
    if len(PAGES) % 2 == 1:
        PAGES.insert(len(PAGES) - 1, {"id": "memo", "kind": "", "chapter": None, "title": "メモ",
                                      "body": head(None, "たびの メモ") + '<div class="memo"></div>'})
        for k, p in enumerate(PAGES):
            ANCHOR[p["id"]] = k + 1
    for p in PAGES:
        if p["body"] == "__TOC__":
            p["body"] = toc_html()

    out = []
    for k, p in enumerate(PAGES):
        ci = C.CHAPTERS.index(p["chapter"]) if p["chapter"] in C.CHAPTERS else -1
        color = ""
        if ci >= 0:
            b = next((x for x in D["badges"] if x["trainer"] == C.CHAPTERS[ci]["boss"]), None)
            color = f' style="--cc:#{D["types"][b["type"]]["color"]}"' if b else ' style="--cc:#7a5cc0"'
        foot = "" if p["kind"] == "cover" else f'<footer class="pfoot"><span>{html.escape(p["title"])}</span><b>{k + 1}</b></footer>'
        out.append(f'<section class="page k-{p["kind"] or "text"}" id="{p["id"]}" data-title="{html.escape(p["title"])}"{color}>'
                   f'<div class="pin-in">{p["body"]}</div>{foot}</section>')
    tpl = open(os.path.join(OUT, "template.html"), encoding="utf-8").read()
    doc = tpl.replace("<!--PAGES-->", "\n".join(out))
    open(os.path.join(OUT, "index.html"), "w", encoding="utf-8").write(doc)
    print(f"{len(PAGES)} ページ -> web/guide/index.html")


def main():
    global D
    ap = argparse.ArgumentParser()
    ap.add_argument("--data")
    a = ap.parse_args()
    d = export(a.data)
    D = json.load(open(os.path.join(d, "data.json"), encoding="utf-8"))
    images(d)
    build()


if __name__ == "__main__":
    main()
