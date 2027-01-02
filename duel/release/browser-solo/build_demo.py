#!/usr/bin/env python3
"""Builds the browser page of the synthetic duel (solo.js with the wasm embedded, index.html, and cards.html with
its scripts: the custom card patches) into a directory (W-demo).

usage: build_demo.py OUTDIR      needs emcc: $EMSDK (default ~/opt/emsdk) or emcc already on the PATH
Exit 0 with the files written; exit 2 and nothing written when no emcc is found, so a missing tool is never taken for a build.
The cards are synthetic. The one thing of the game is card_sheet.png, the frames and icons of the card editor (© Konami), and the names of its cards (game_cards.json). Stdlib only, Python 3.11+.
"""
import base64
import hashlib
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import check_solo  # noqa: E402


def card_names():
    """What the pages know of the game's cards, as a script: number -> name, and the lists of game_lists.txt."""
    known = json.loads((HERE / "game_cards.json").read_text(encoding="utf-8"))
    return (f"var TF_GAME_CARDS = {json.dumps([[int(n), name] for n, name in known.items()], ensure_ascii=False)};\n"
            # numbers this list had once for cards the disc has under another: patches still name them
            "var TF_GAME_MOVED = { 4867: 4837, 5165: 4041 };\n"
            # the names of the characters and the Fusion Monsters of the game, for the deck form
            f"var TF_GAME_LISTS = {json.dumps((HERE / 'game_lists.txt').read_text(encoding='utf-8'), ensure_ascii=False)};\n")


def find_env():
    env = check_solo.emcc_env()
    if env is not None:
        return env
    if shutil.which("emcc"):
        return os.environ.copy()
    return None


def copy_pages(out):
    """Everything of the pages except solo.js."""
    content = HERE.parents[1] / "content"
    for source in (HERE / "index.html", HERE.parents[2] / "platform/web/ui/favicon.svg", HERE / "cards.html", HERE / "cards.js", HERE / "creator.js", HERE / "creator.css", HERE / "select_search.js", HERE.parents[2] / "third_party/react/react.js", HERE / "editor.js", HERE / "pack_editor.js", HERE / "pack_opening.js", HERE / "ban_editor.js", HERE.parents[2] / "platform/web/ui/lib/banlists.js", HERE / "card_table.js", HERE / "card_facts.js", HERE / "disc.js", HERE / "tune.js", HERE / "game_view.js", HERE / "room_view.js", HERE / "web_art.js", HERE / "deck_editor.js", HERE / "person_editor.js", HERE / "event_editor.js", HERE / "event_stage.js", HERE / "event_conditions.js", HERE / "style_editor.js", HERE.parents[2] / "platform/web/ui/lib/styles.js", HERE.parents[2] / "platform/web/ui/lib/looks.js", HERE / "clip_editor.js", HERE / "card_face.js", HERE / "lua_editor.js", HERE / "lab_duel.js", HERE.parents[2] / "platform/lab/lab.js", HERE.parents[2] / "platform/web/ui/lib/game_cards.js",
                   HERE.parents[1] / "lua" / "api" / "lua_assist.js", content / "compile-js" / "compile_catalog.js",
                   content / "patch-js" / "card_patch.js", content / "patch-js" / "card_writer.js"):
        shutil.copy(source, out / source.name)
    sample = base64.b64encode((HERE / "sample.tfcards").read_bytes()).decode()
    sheet = base64.b64encode((HERE / "card_sheet.png").read_bytes()).decode()
    filters = HERE / "filter_icons.png"                  # made by tools/filter_icons.py from a disc; without it most filters have only words
    filters = base64.b64encode(filters.read_bytes()).decode() if filters.exists() else ""
    names = json.loads((HERE / "choice_icons.json").read_text(encoding="utf-8"))
    order = sorted(set(names.values()))
    choices = f"var TF_CHOICES = {json.dumps({'sheet': base64.b64encode((HERE / 'choice_icons.png').read_bytes()).decode(), 'count': len(order), 'at': {k: order.index(v) for k, v in names.items()}})};\n"
    (out / "card_sheet.js").write_text(f'var TF_SHEET = "{sheet}";\nvar TF_FILTERS = "{filters}";\n' + choices, encoding="ascii")
    (out / "game_card_names.js").write_text(card_names(), encoding="utf-8")
    api = (HERE.parents[1] / "lua" / "api" / "lua_api.json").read_text(encoding="utf-8")
    (out / "lua_api.js").write_text(f"var TF_LUA_API = {api.strip()};\n", encoding="utf-8")
    (out / "at3_wasm.js").write_text('var TF_AT3 = "";\n', encoding="ascii")      # build_at3 writes the real one
    (out / "sample_cards.js").write_text(f'var TF_SAMPLE = "{sample}";\n', encoding="ascii")


def build_lab(out):
    """The original game's duel engine (tools/lab_build.py) as lab_wasm.js; False without clang and wasm-ld."""
    sys.path.insert(0, str(HERE.parents[2] / "tools"))
    import lab_build
    module = out / "lab.wasm"
    if lab_build.build(module) is None:
        return False
    (out / "lab_wasm.js").write_text(f'var TF_LAB = "{base64.b64encode(module.read_bytes()).decode()}";\n', encoding="ascii")
    module.unlink()
    return True


def build_at3(out):
    """The decoder of the game's music (tools/at3_build.py) as at3_wasm.js. Without it the editor says that it cannot play that music."""
    sys.path.insert(0, str(HERE.parents[2] / "tools"))
    import at3_build
    module = out / "at3.wasm"
    try:
        made = at3_build.build(module)
    except (OSError, subprocess.SubprocessError) as problem:
        made = None
        print(f"the decoder of the music was not built: {problem}")
    if made is None:
        return False
    notice = (f"/* The ATRAC3+ decoder of FFmpeg {at3_build.TAG}, (c) its authors, under the GNU Lesser General Public License 2.1 or later: ffmpeg-license.txt, https://github.com/FFmpeg/FFmpeg\n"
              "   How it is built, and the file that is linked with it: tools/at3_build.py and platform/lab/at3 of https://github.com/SyrusKyury/tagforce-decomp */\n")
    (out / "at3_wasm.js").write_text(f'{notice}var TF_AT3 = "{base64.b64encode(module.read_bytes()).decode()}";\n', encoding="ascii")
    shutil.copy(at3_build.SOURCES / "COPYING.LGPLv2.1", out / "ffmpeg-license.txt")
    module.unlink()
    return True


def stamp_scripts(out):
    """Each script and style gets its content's hash in the address. A browser keeps files for some minutes: without it a new page can run with an
    old script, or the other way round."""
    def stamped(m):
        return f'{m[1]}"{m[2]}?v={hashlib.sha256((out / m[2]).read_bytes()).hexdigest()[:12]}"'
    for page in ("index.html", "cards.html"):
        text = (out / page).read_text(encoding="utf-8")
        (out / page).write_text(re.sub(r'(<script src=|<link rel="stylesheet" href=)"([^"?]+)"', stamped, text), encoding="utf-8")


def build(outdir, env):
    out = Path(outdir)
    out.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory() as tmp:
        js = Path(tmp) / "solo.js"
        cc = check_solo.emcc_build(env, str(js), check_solo.WEB_FLAGS)
        if cc.returncode or not js.exists():
            return False, cc.stderr[-1500:]
        shutil.copy(js, out / "solo.js")
    copy_pages(out)
    if not build_lab(out):
        return False, "no clang and wasm-ld for the duels of the original game"
    if not build_at3(out):
        print("without the decoder of the game's music")
    stamp_scripts(out)
    return True, ""


def main(argv):
    if len(argv) != 2:
        print(__doc__)
        return 2
    env = find_env()
    if env is None:
        print("NOT BUILT: emcc not found (set EMSDK or put emcc on the PATH)")
        return 2
    ok, err = build(argv[1], env)
    print("built: " + (str(Path(argv[1]) / "index.html") if ok else "FAILED\n" + err))
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv))
