#!/usr/bin/env python3
"""No screen is forgotten (R04, R17): every file of the game that reads the pad knows the mouse, or is named here with the reason why it
needs nothing. A new screen fails this test until somebody decides. It reads the sources only."""
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
READS = re.compile(r"\bpad_get\(\)|\bdd_pad\(\)|\btrig\b|region_pick_value\(")
MOUSE = re.compile(r"host_pointer|menu_mouse|_mouse_|_mouse\(")

AD_HOC = "ad hoc play, which this feature leaves out"
PICTURE = "draws the picture of a button"
NO_INPUT = "reads it for something else than a choice of the player"
OTHER = "its windows are menus of the game, which know the mouse"
WITHOUT = {
    "BOOT/main.c": NO_INPUT, "BOOT/pad.c": "the pad itself", "BOOT/deck.c": NO_INPUT, "BOOT/net_main.c": AD_HOC,
    "BOOT/modmgr.c": "a text menu of the developers",
    "BOOT/sndapi.c": NO_INPUT,
    "libcardalbum/ca_list.c": "a held button turns the pages faster; the wheel does that",
    "libdeck/dk_main.c": "passes the pad on", "libdeck/dk_osk.c": "the name input of the host", "libdeck/dk_parts.c": PICTURE,
    "libdeck_swap/ds_osk.c": "the name input of the host", "libdeck_swap/ds_parts.c": PICTURE, "libdeck_tutorial/dt_parts.c": PICTURE,
    "libduel_draw/dd_debug_menu.c": "a menu of the developers that the game never opens",
    "libduel_draw/dd_scene.c": "the test program of the module, and a held button that skips an effect",
    "libduel_draw/dd_zone_cmd.c": "the cancel button hurries a scene", "libduel_eng/leave_field.c": NO_INPUT,
    "libduel_mgr/dmgr_partner.c": NO_INPUT, "libfield/f_cam.c": NO_INPUT, "libfield/f_hud.c": OTHER, "libfield/f_main.c": NO_INPUT,
    "libfield/f_shadow.c": NO_INPUT, "libfield/f_talk.c": "L hides the text; its choices are menus of the game",
    "libhtml_view/html_viewer.c": "the browser of the PSP", "librecipe_viewer/rv_menu.c": OTHER, "libselect_card/sc_parts.c": PICTURE,
    "libshop/shop_parts.c": PICTURE, "libtitle/t_fdadhoc.c": AD_HOC, "libtitle/t_fdlobby.c": AD_HOC,
    "libtitle/t_fdnet.c": AD_HOC, "libtitle/t_fdvscpu.c": AD_HOC, "libtitle/t_lang.c": "its list is a menu of the title, which knows the mouse",
    "libtitle/t_osk.c": "the name input of the host", "libtitle/t_partner.c": NO_INPUT, "libtitle/t_state.c": OTHER,
    "libtutorial/tut_script.c": NO_INPUT,
}


def code(path):
    """The text without comments."""
    return re.sub(r"/\*.*?\*/|//[^\n]*", "", path.read_text(encoding="utf-8", errors="replace"), flags=re.S)


def main():
    problems, known = [], 0
    for path in sorted((ROOT / "src").glob("*/*.c")):
        name, text = path.relative_to(ROOT / "src").as_posix(), code(path)
        reads, mouse = bool(READS.search(text)), bool(MOUSE.search(text))
        known += reads and mouse
        if reads and not mouse and name not in WITHOUT:
            problems.append(f"src/{name} reads the pad and does not know the mouse. Give it the mouse, or say here why not")
        if name in WITHOUT and (mouse or not reads):
            problems.append(f"src/{name} is in the list, but {'it knows the mouse now' if mouse else 'it reads no pad'}")
    problems += [f"src/{n} is in the list and does not exist" for n in WITHOUT if not (ROOT / "src" / n).exists()]
    print("\n".join(problems) or f"  {known} files that read the pad know the mouse, {len(WITHOUT)} need nothing")
    return 1 if problems or known < 50 else 0


if __name__ == "__main__":
    sys.exit(main())
