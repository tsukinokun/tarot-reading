"""Wikimedia Commons からカードの絵と BGM を取得し、カードの .tmat を生成する。

    python -I Tools/fetch_assets.py            足りない物だけ取得する
    python -I Tools/fetch_assets.py --force    全部取り直す

カード: 「RWS Tarot 1910」の 78 枚（Pamela Colman Smith, 1910, Public domain）
BGM   : Satie「ジムノペディ」第1番・第2番（Michael Laucke）、Debussy「月の光が降り注ぐテラス」（Marcelle Meyer）、
        Chopin 夜想曲 Op.72-1・Op.55-2（Musopen）。いずれも録音が Public domain
書体  : Shippori Mincho（FONTDASU, SIL Open Font License 1.1）。google/fonts の GitHub から取得

取得した各ファイルの出典・作者・ライセンスは Tools/asset_sources.json に書き出す（CREDITS.md の元）。
"""

from __future__ import annotations

import io
import json
import sys
import time
import urllib.error
import urllib.parse
import urllib.request
from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parent.parent
CARD_DIR = ROOT / "Assets" / "Textures" / "Cards"
MAT_DIR = ROOT / "Assets" / "Materials" / "Cards"
MUSIC_DIR = ROOT / "Assets" / "Music"
FONT_DIR = ROOT / "Assets" / "Fonts"
SOURCES = ROOT / "Tools" / "asset_sources.json"

API = "https://commons.wikimedia.org/w/api.php"
HEADERS = {"User-Agent": "TarotAssetFetcher/0.1 (personal hobby project)"}
CARD_WIDTH = 600  # 3D の卓で見るには十分。縦は元の比率（約 1.68 倍）

MAJOR = [
    "The Fool", "The Magician", "The High Priestess", "The Empress", "The Emperor",
    "The Hierophant", "The Lovers", "The Chariot", "Strength", "The Hermit",
    "Wheel of Fortune", "Justice", "The Hanged Man", "Death", "Temperance",
    "The Devil", "The Tower", "The Star", "The Moon", "The Sun", "Judgement", "The World",
]
SUITS = ["Wands", "Cups", "Swords", "Pentacles"]
COURT = {1: "Ace", 11: "Page", 12: "Knight", 13: "Queen", 14: "King"}

# 元は FLAC だが、Commons が自動で作る MP3 版（同じ録音・同じライセンス）を取る。5 曲で 52 MB → 約 1/4
MUSIC = {
    "gymnopedie1.mp3": "File:Satie Gymnopedie No 1 performed by Michael Laucke.flac",
    "gymnopedie2.mp3": "File:Satie Gymnopedie No 2 performed by Michael Laucke.flac",
    "debussy_terrasse.mp3": "File:Claude Debussy - Préludes (Livre II) - VII. La Terrasse des audiences du clair de lune (Marcelle Meyer, 1956).flac",
    "nocturne_op72_1.mp3": "File:Chopin - Nocturne No. 19 in E minor, Op. 72 No. 1 (Luke Faulkner).flac",
    "nocturne_op55_2.mp3": "File:Chopin - Nocturne No. 16 in E-flat major, Op. 55 No. 2 (Xuan He).flac",
}

FONT_BASE = "https://raw.githubusercontent.com/google/fonts/main/ofl/shipporimincho/"
FONTS = {
    # 保存名: (取得するファイル, .dfont の名前, FaceName, 基準の大きさ)
    "ShipporiMincho-Regular.ttf": ("ShipporiMincho-Regular.ttf", "Mincho.dfont", "Shippori Mincho", 40),
    "ShipporiMincho-Bold.ttf": ("ShipporiMincho-Bold.ttf", "MinchoBold.dfont", "Shippori Mincho Bold", 48),
}


def fetch_fonts(force: bool, sources: dict[str, dict]) -> None:
    """明朝体と OFL の文面を取得し、エンジンの .dfont を書く。"""
    FONT_DIR.mkdir(parents=True, exist_ok=True)
    license_path = FONT_DIR / "OFL-ShipporiMincho.txt"
    if force or not license_path.exists():
        license_path.write_bytes(http_get(FONT_BASE + "OFL.txt"))
    for name, (remote, dfont, face, size) in FONTS.items():
        out = FONT_DIR / name
        if force or not out.exists():
            print(f"[font] {remote}", flush=True)
            out.write_bytes(http_get(FONT_BASE + remote))
        (FONT_DIR / dfont).write_text(
            f"# 自動生成（Tools/fetch_assets.py）\nFaceName = {face}\nSourceFile = {name}\nSize = {size}\n", encoding="utf-8")
        sources[f"Assets/Fonts/{name}"] = {
            "title": f"Shippori Mincho ({remote})", "page": "https://github.com/google/fonts/tree/main/ofl/shipporimincho",
            "license": "OFL-1.1", "credit": "FONTDASU / Shippori Mincho Project Authors", "date": "",
        }


def card_titles() -> dict[str, str]:
    """カード ID → Commons のファイル名。ID はゲーム側の CardData と揃える。"""
    titles: dict[str, str] = {}
    for i, name in enumerate(MAJOR):
        titles[f"major{i:02d}"] = f"File:RWS Tarot 1910 - {i:02d} {name}.png"
    for suit in SUITS:
        for n in range(1, 15):
            suffix = f" ({COURT[n]})" if n in COURT else ""
            titles[f"{suit.lower()}{n:02d}"] = f"File:RWS Tarot 1910 - {suit} {n:02d}{suffix}.png"
    return titles


def http_get(url: str) -> bytes:
    """429 / 5xx は待ってやり直す。"""
    for attempt in range(6):
        try:
            with urllib.request.urlopen(urllib.request.Request(url, headers=HEADERS), timeout=60) as r:
                return r.read()
        except urllib.error.HTTPError as e:
            if e.code == 429 or e.code >= 500:
                wait = int(e.headers.get("Retry-After") or 0) or 5 * (attempt + 1)
                print(f"  HTTP {e.code}, {wait}s 待ってやり直し", flush=True)
                time.sleep(wait)
                continue
            raise
    raise RuntimeError(f"取得に失敗: {url}")


def image_info(titles: list[str], width: int | None) -> dict[str, dict]:
    """ファイル名 → imageinfo（50 件ずつ問い合わせる）。"""
    result: dict[str, dict] = {}
    for i in range(0, len(titles), 50):
        params = {
            "action": "query", "format": "json", "prop": "imageinfo",
            "titles": "|".join(titles[i:i + 50]),
            "iiprop": "url|size|extmetadata",
        }
        if width:
            params["iiurlwidth"] = str(width)
        data = json.loads(http_get(API + "?" + urllib.parse.urlencode(params)))
        normalized = {n["to"]: n["from"] for n in data["query"].get("normalized", [])}
        for page in data["query"]["pages"].values():
            title = normalized.get(page["title"], page["title"])
            if "imageinfo" not in page:
                raise RuntimeError(f"Commons に無い: {title}")
            result[title] = page["imageinfo"][0]
        time.sleep(1)
    return result


def mp3_urls(titles: list[str]) -> dict[str, str]:
    """音声のファイル名 → Commons が作った MP3 版の URL。"""
    params = {
        "action": "query", "format": "json", "prop": "videoinfo",
        "titles": "|".join(titles), "viprop": "derivatives",
    }
    data = json.loads(http_get(API + "?" + urllib.parse.urlencode(params)))
    normalized = {n["to"]: n["from"] for n in data["query"].get("normalized", [])}
    result: dict[str, str] = {}
    for page in data["query"]["pages"].values():
        title = normalized.get(page["title"], page["title"])
        for derivative in page.get("videoinfo", [{}])[0].get("derivatives", []):
            if derivative.get("type", "").startswith("audio/mpeg"):
                result[title] = derivative["src"]
        if title not in result:
            raise RuntimeError(f"MP3 版が無い: {title}")
    return result


def meta(info: dict, key: str) -> str:
    return (info.get("extmetadata", {}).get(key, {}) or {}).get("value", "")


def write_tmat(card_id: str) -> None:
    MAT_DIR.mkdir(parents=True, exist_ok=True)
    (MAT_DIR / f"{card_id}.tmat").write_text(
        "# 自動生成（Tools/fetch_assets.py）。古い紙の質感: 金属感なし・ざらつき強め\n"
        "ShadingModel = PBR\n"
        "BaseColor    = 1, 1, 1, 1\n"
        "Metallic     = 0\n"
        "Roughness    = 0.85\n"
        "Specular     = 0.3\n"
        f"AlbedoMap    = Assets/Textures/Cards/{card_id}.jpg\n",
        encoding="utf-8",
    )


def main() -> int:
    sys.stdout.reconfigure(encoding="utf-8")
    force = "--force" in sys.argv
    CARD_DIR.mkdir(parents=True, exist_ok=True)
    MUSIC_DIR.mkdir(parents=True, exist_ok=True)
    sources: dict[str, dict] = json.loads(SOURCES.read_text(encoding="utf-8")) if SOURCES.exists() else {}

    # --- カード ---
    titles = card_titles()
    infos = image_info(list(titles.values()), CARD_WIDTH)
    for n, (card_id, title) in enumerate(titles.items(), 1):
        out = CARD_DIR / f"{card_id}.jpg"
        info = infos[title]
        if force or not out.exists():
            print(f"[{n:2d}/78] {title}", flush=True)
            img = Image.open(io.BytesIO(http_get(info["thumburl"]))).convert("RGB")
            if img.width != CARD_WIDTH:
                img = img.resize((CARD_WIDTH, round(img.height * CARD_WIDTH / img.width)), Image.LANCZOS)
            img.save(out, "JPEG", quality=88, optimize=True)
            time.sleep(0.5)
        write_tmat(card_id)
        sources[f"Assets/Textures/Cards/{card_id}.jpg"] = {
            "title": title, "page": info["descriptionurl"], "license": meta(info, "LicenseShortName"),
            "credit": meta(info, "Credit"), "date": meta(info, "DateTimeOriginal"),
        }

    # --- BGM ---
    infos = image_info(list(MUSIC.values()), None)
    mp3 = mp3_urls(list(MUSIC.values()))
    for name, title in MUSIC.items():
        out = MUSIC_DIR / name
        info = infos[title]
        if force or not out.exists():
            print(f"[music] {title} (MP3 版)", flush=True)
            out.write_bytes(http_get(mp3[title]))
            time.sleep(0.5)
        sources[f"Assets/Music/{name}"] = {
            "title": title, "page": info["descriptionurl"], "license": meta(info, "LicenseShortName"),
            "credit": meta(info, "Credit"), "date": meta(info, "DateTimeOriginal"),
            "format": "MP3 transcode by Wikimedia Commons",
        }
    # 前に取った FLAC 版の記録は外す（ファイルは手で消す）
    for key in [k for k in sources if k.startswith("Assets/Music/") and k.endswith(".flac")]:
        del sources[key]

    # --- 書体 ---
    fetch_fonts(force, sources)

    SOURCES.write_text(json.dumps(sources, ensure_ascii=False, indent=2), encoding="utf-8")
    bad = {k: v["license"] for k, v in sources.items() if v["license"] not in ("Public domain", "CC0", "OFL-1.1")}
    if bad:
        print("!! PD / CC0 / OFL でない素材があります:", bad)
        return 1
    print(f"完了: カード {len(titles)} 枚, BGM {len(MUSIC)} 曲（PD）, 書体 {len(FONTS)} 本（OFL）")
    return 0


if __name__ == "__main__":
    sys.exit(main())
