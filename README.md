# YuGiOh Ultimate Force

Community project for decompilation, PC port and extensible game systems.

**Community features:** [propose a feature, lead a design or claim a task](docs/features/README.md). See the [engineering contribution framework](docs/engineering/CONTRIBUTION-FRAMEWORK.md).

**LLM quick start:** [Create a feature](site/prompts/create-feature.md) · [Contribute to existing work](site/prompts/contribute.md).

*Yu-Gi-Oh! GX Tag Force* (PSP, Konami 2006, ULUS-10136) rebuilt as C source, running on a PC with no emulator, and
being turned into a game whose cards are data you can edit.

> **Nothing of the game is in this repository**: no ISO, no code from the disc, no assets, no binaries. You bring your
> own copy of the North American release, and everything built from it stays on your machine
> (see [Legal](#credits-and-legal)).

## What this is

Three pieces of work share the repository. Each has its own status and its own way in.

| Work | What it is | Where it stands |
|---|---|---|
| **Decompilation** | Every module of the game as C that recompiles, with the original compiler, to the same bytes | 99.0% of functions match byte for byte; the rest is kept as assembly with its C draft |
| **PC port** | The same C running in a browser (WebAssembly), in a desktop app, or natively on Linux | Boots, menus, story, tutorial, duels, saves, sound, music and movies work; a full duel with fusions, chains and traps and the whole story are not played through yet |
| **Custom card engine** | The duel module redesigned so cards are folders of data and scripts: inspect, change and create cards without rebuilding | Designed and split into 140 claimable parts; no code yet. [Live progress page](https://syruskyury.github.io/tagforce-decomp/) |

Matching the original byte for byte is how the decompiled code is verified, not the end goal: the goal is readable,
portable C with the game logic (duels, story, menus) kept apart from the PSP platform layer.

### Choose your way in

| I want to… | Go to |
|---|---|
| play the game | [Your disc](#your-disc), then [browser](#play-in-the-browser), [desktop app](#desktop-app) or [native Linux](#native-linux-build) |
| change how it looks | [Textures and mods](#textures-and-mods) |
| work on cards and the duel engine | [Custom card engine](#custom-card-engine) |
| decompile more functions | [Decompilation](#decompilation) |
| contribute with an AI coding agent | [Collaboration guide](docs/COLLABORATION.md) |

## Your disc

Only the North American release is supported. Check your dump:

| File | Size | SHA-1 | MD5 |
|---|---|---|---|
| the disc image (ULUS-10136) | 701693952 | `2b0ec3ea6bc453c806e4633aeea4ae00287959d2` | `9c84d00f5a4c19c38c38b45ac1be3cff` |
| `PSP_GAME/SYSDIR/BOOT.BIN` inside it | | `88e20f66bffbd76fc1a0fde8533e99577cd1288d` | `929102ff4b1e3a2ff83b025bc100eed0` |

Every way of playing starts by extracting the disc and converting its modules (Python 3.10+; `pycdlib` is the only
dependency):

```sh
git clone https://github.com/SyrusKyury/tagforce-decomp.git
cd tagforce-decomp

python3 -m venv .venv && .venv/bin/pip install pycdlib
.venv/bin/python tools/extract_iso.py /path/to/your-disc.iso extracted
mkdir -p build/elf
python3 tools/prx2elf.py extracted/PSP_GAME/SYSDIR/BOOT.BIN build/elf/BOOT.elf
for p in extracted/PSP_GAME/USRDIR/gmodule/*.prx; do
  python3 tools/prx2elf.py "$p" "build/elf/$(basename "$p" .prx).elf"
done
```

`extracted/`, `build/` and every `*.iso` are gitignored. Never commit them. The same in one command (on any OS, where
`pycdlib` is installed): `python3 tools/prepare_disc.py /path/to/your-disc.iso`.

**On Windows or macOS** use the Docker image that holds every tool (`docker compose run --rm dev`, see
[docs/COLLABORATION.md](docs/COLLABORATION.md#quick-start-install-docker-then-paste-a-prompt)), or WSL2; the commands below
are the Linux ones.

## Play in the browser

Any OS, a Chromium-based browser. You need the [emsdk](https://emscripten.org/docs/getting_started/downloads.html)
(the scripts look in `~/opt/emsdk`, or set `EMSDK`), `git` and the extraction above.

```sh
source ~/opt/emsdk/emsdk_env.sh
tools/wasm_ffmpeg.sh         # once: Atrac3+ and H.264 decoders for wasm (music and movies)
python3 tools/wasm_link.py   # build the game; ends with "0 undefined, 0 duplicate"
make wasm-serve              # serve it
```

Open <http://localhost:8000/index.html> and choose your ISO (or drop it on the page). The disc is read in place and
never uploaded. Without `tools/wasm_ffmpeg.sh` the game runs but music and movies are silent.

**There is no hosted copy of the game, on purpose.** The build contains data from your disc's modules, so it is for
your own use, like the ISO. The same goes for the desktop installers.

What the page offers:

- **Mouse**: the game can be played with it ([what each button does](#mouse)). *Options > Mouse* turns it off,
  *Options > Pointer* changes the image of the pointer.
- **Menus at the top**, always there: *Game* (disc image, places, saves), *Duel*, *Online*, *Cards*, *View* (full screen, the resolution,
  [textures](#textures-and-mods), the console), *Options* (speed, mouse, keys and gamepad, buttons on the screen, all cards unlocked) and
  *Help* (the keys, a diagnostic report, a memory dump). The line below says the speed, the pictures per second, the custom cards and
  the connection. In full screen both leave; rest the pointer at the very top or bottom edge to bring them back.
- **Resolution** in *View*: 480×272, 960×544, 1440×816 or 1920×1088. A larger one makes 3D sharper and shows the detail of HD
  texture packs; if the game becomes slow, take a smaller one. During the game the page asks before it reloads.
- **Speed**: *Normal*, *Fast*, *Faster*, *Extreme* (1, 2, 4 and 8 times), and **instant text** (whole dialogs at once), remembered between visits; **Fullscreen**.

Notes: the page needs the `Cross-Origin-Opener-Policy` and `Cross-Origin-Embedder-Policy` headers (threads need
`SharedArrayBuffer`); `make wasm-serve` sends them, a plain static host does not. Saves live in the browser's storage
(IndexedDB) per site address. Audio starts after your first key press or click. How it all works, the wasm pitfalls and
the audio design: [docs/wasm.md](docs/wasm.md).

## Desktop app

The same page in an Electron window: no browser, server or headers to manage. Needs Node.js 18+ and everything above.

```sh
make desktop-run     # builds the page, installs Electron, opens the window
make desktop-dist    # installer for the OS you are on, in platform/desktop/dist
```

### Building the Windows app

Two stages, because the page is built with Linux tools and the installer with Windows ones. You need Docker Desktop,
Git and Node.js 18+ (LTS). Your disc image goes in the repository folder.

```powershell
git clone https://github.com/SyrusKyury/tagforce-decomp.git; cd tagforce-decomp
# put your-disc.iso here, then stage 1: build the page in the container
docker compose run --rm dev bash -lc "python3 tools/prepare_disc.py your-disc.iso && tools/wasm_ffmpeg.sh && python3 tools/wasm_link.py && make wasm-web"
# stage 2: the installer, on Windows
cd platform\desktop
npm install
npm run dist:win        # NSIS installer and portable .exe in platform\desktop\dist
```

`npm run dist:win` first copies `build\web` into `platform\desktop\web` (`copy-web.js`, plain Node). If
electron-builder stops with "Cannot create symbolic link", turn on Windows Developer Mode (or run the terminal as
administrator) and run it again. This path is untested on Windows so far; fix what you find and send a pull request.
The macOS installer is built the same way with `npm run dist:mac` on a Mac, Linux with `npm run dist:linux`.

Installers: `.exe` (NSIS and portable) on Windows, `.AppImage` and `.deb` on Linux, `.dmg` and `.zip` on macOS. Each OS
builds its own. **Do not publish the result.** Details: [platform/desktop/README.md](platform/desktop/README.md).

## Native Linux build

The original reference port: 32-bit x86, X11, OpenGL, ALSA and FreeType used directly. You need `gcc` able to build
32-bit programs, the 32-bit X11, OpenGL, FreeType, ALSA and libpng libraries, Python 3.10+, `ffmpeg` and a TTF font.

```sh
# Arch (multilib enabled)
sudo pacman -S gcc lib32-gcc-libs lib32-glibc lib32-libx11 lib32-mesa lib32-freetype2 lib32-alsa-lib \
  lib32-libpng ffmpeg ttf-liberation python

# Debian/Ubuntu (package names vary between releases)
sudo dpkg --add-architecture i386 && sudo apt update
sudo apt install gcc-multilib libx11-dev:i386 libgl-dev:i386 libfreetype-dev:i386 libasound2-dev:i386 \
  libpng-dev:i386 ffmpeg fonts-liberation python3-venv

make host-link                              # a few minutes the first time
TAGFORCE_ROOT=extracted build/host/tagforce
```

You do not need the matching toolchain just to play. Run `make host-link` again after a `git pull`. There is also an
experimental SDL3 backend (`TAGFORCE_HOST_BACKEND=sdl make host-link`) and standalone host tests that need no game
data ([tests/portable-audio](tests/portable-audio/README.md)); CI runs them on Linux and Windows.

### Controls and options

Defaults (the browser and desktop *Options > Keys and gamepad* changes them, keyboard and gamepad; the left stick always moves the
D-pad):

| PSP | Keyboard |
|---|---|
| D-pad | arrow keys |
| ✕ confirm / ○ cancel | `Z` / `X` |
| △ (duel menu) / □ | `S` / `A` |
| L / R | `Q` / `W` |
| START / SELECT | `Enter` / `Backspace` |

When the game asks for your name, type it and press `Enter` (`Esc` cancels). The native build keeps saves in
`~/.local/share/tagforce/ms0` and reads these variables:

| Variable | Default | What it does |
|---|---|---|
| `TAGFORCE_ROOT` | current directory | folder with the extracted disc (`PSP_GAME/` inside) |
| `TAGFORCE_SAVE` | `~/.local/share/tagforce/ms0` | save folder |
| `TAGFORCE_SCALE` | `2` | window size per PSP pixel (`3` = 1440×816) |
| `TAGFORCE_RENDER_SCALE` | `TAGFORCE_SCALE` | internal resolution per PSP pixel (`4` = 1920×1088): sharper 3D, needed for HD textures |
| `TAGFORCE_MODS` | `mods` | folder with the mods |
| `TAGFORCE_CARDS` | none | file with your own cards ([docs/game-cards.md](docs/game-cards.md)) |
| `TAGFORCE_BANLISTS` | none | file with lists of forbidden and limited cards ([docs/banlists.md](docs/banlists.md)); the page makes it |
| `TAGFORCE_RECIPES` | none | file with recipes for the characters ([docs/recipes.md](docs/recipes.md)); the page makes it |
| `TAGFORCE_PACKS` | none | file with your own booster packs, made by the page together with the cards |
| `TAGFORCE_AUDIO` | default ALSA device | ALSA device name, or `0` for no sound |
| `TAGFORCE_TTF` | Liberation Sans, then DejaVu Sans | font file for the in-game text |
| `TAGFORCE_MOUSE` | on | `0` turns the mouse off |
| `TAGFORCE_CURSOR` | `classic` | image of the pointer: `classic`, `night`, `glove`, `target`, `blade`, `crystal`, or the path of a PNG |
| `TAGFORCE_CURSOR_SIZE` | `32` | size of the pointer in pixels, 16 to 128 |
| `TAGFORCE_CURSOR_HOT` | `0,0` | the point of your own PNG that clicks, `x,y` in its pixels |

### Mouse

Menus, the map, duels and the deck editor work with the mouse alone. The keyboard and the gamepad work as before, and you
can change from one to the other at any time: the pointer hides while you use them. The game keeps its own rules, so what
the gamepad cannot do is refused with the mouse too.

| | Left button | Right button | Wheel |
|---|---|---|---|
| **Menus and windows** | the entry or button under the pointer | back, or "no" | scrolls |
| **Text** | shows the whole page, then the next one | | |
| **Rooms** | walk there, use a thing or a door; on a person: go there and open the menu; on the PDA in the corner: open it; double click to run | on a person: go there and talk; elsewhere: action menu | |
| **Campus map** | travel to a place | back to where you were | |
| **Duel** | the actions of a card, a target, or a phase on the phase panel | cancels a choice; otherwise the card menu | text of the card |
| **Lists of cards in a duel** | marks a card, or takes the mark back; double click also confirms | takes the last mark back, or leaves the list | scrolls |
| **Deck editor, card selection, side deck** | rest on a card to read it, drag it to another list or tab, double click for its menu | on a card: moves one copy; elsewhere: leave | scrolls the list or the text |

The **middle button** shows the field while you answer a question in a duel, hides the windows of a lesson while you hold it,
and opens the help in the deck editor.

Good to know:

- **Tips in the rooms**: beside the pointer you see what each button does there: go, menu, talk, exit, enter, pick up. On the plain
  floor the tip goes away when the pointer rests.
- **Closing a window**: in duels and in the deck screens a click beside a window closes it, as the right button does. A yes or no
  question stays open.
- **Where a click only selects.** Packs in the shop, decks in the recipe viewer and pages of the help are selected with a
  click and not by passing over them. In the shop and in the recipe viewer a second click accepts. The shop asks nothing
  before it buys.
- **Options** (title, PDA, duel): a click or the wheel changes a value, and the right button **keeps** the changes and leaves.
- **Phases**: a click on a phase of the panel goes there when the rules allow it, otherwise the game asks as always. The
  icons in the window of the game work as well.
- **Optional chains**: where the game looks at which button you hold, hold the left button to be asked and the right one not to be.
- **Deck editor**: the icons at the foot of a list sort it, turn the order around and filter it. Undo is in the menu of a card.
- **Card lists in a duel**: a click on the title opens the options of the list. **Limit list**: a click on the title opens its
  menu, and one on the open tab changes between names and pictures. **Album**: a click on the page number opens the letters.
- **Lessons**: what a lesson does not allow is refused. While its window waits, the right button asks whether to leave. In the
  deck building lessons you can also click the blinking pictures of the buttons.

**The pointer** shows what a click would do: normal, clickable, refused, dragging or busy. In the browser and the desktop app,
*Controls > Pointer* has six sets in three sizes, and *Use your own image* takes a PNG or WebP of up to 1 MB and 512 x 512
pixels, which stays on your device; click the picture at the point that should click. On native Linux use the `TAGFORCE_CURSOR`
variables of the table above (PNG only).

To add a set for everybody, draw five images (normal, clickable, refused, dragging, busy) of your own and list them in
[sets.json](platform/web/ui/cursors/sets.json); the six sets there are made by
[draw_sets.py](tests/pointer/cursor/draw_sets.py). No material of the game.

Known limits: multiplayer over ad hoc and touch screens have no mouse support. In a duel the mouse on the field pauses while
the camera moves too far to tell what is under the pointer. The parts were tested one by one without the disc, and the
browser build was played for a while; the desktop app, native Linux and macOS have not been played with the mouse yet.

## Cards of your own

Cards made in the [card editor](https://syruskyury.github.io/tagforce-decomp/demo/cards.html) enter the game from the *Cards* menu of the browser and desktop port, as a `.zip`. They can be sold in booster packs of
your own, on a second page of the shop, and have a password for the password machine. What works, and what nobody has tried in the game yet, is in
[docs/game-cards.md](docs/game-cards.md).

## Textures and mods

Texture patches are [PPSSPP texture packs](https://www.ppsspp.org/docs/reference/texture-replacement/): a `.zip` with a
`textures.ini` and PNGs named by the hash of the texture they replace. The port looks a texture up by that hash when the
game loads it and shows yours, so packs made for the emulator work as they are, any size (HD included), and a patch holds
only what it changes. Nothing on the disc is modified. Mods change only what you see, never the game code.

**Browser and desktop**: the *View* menu. HD textures show their detail only at a higher *Resolution*, in the same menu.

| Item | What it does |
|---|---|
| Export textures in use | a pack of the textures the game has used so far (PNG plus `textures.ini`). Draw over some, keep only those: that is a patch |
| Install patch… | installs a pack; it lists with an on/off switch and a remove button. Reload and pick the disc again to apply a change |
| Extract all game images | every image and movie of the disc (about 17,000 PNG and 47 `.h264`, 330 MB) named like the game's files, as a zip. A reference to look at and draw over; it replaces nothing by itself |

Textures are saved the first time the game decodes each one, so they appear as you play, and an existing file is never
replaced. A pack of a few hundred MB is fine in the browser, the 1.5 GB HD pack is not. `TAGFORCE_ASSETS=0` turns the
extraction off. The files are lossless PNG (editable anywhere, fast to write while playing), not AVIF or WebP.

**Native Linux**: the same files are plain folders. `assets/textures` holds the textures in use, `mods/<name>/` a pack
unzipped (without `mods/mods.txt` every folder is on, alphabetical, first wins), and `python3 tools/assets_export.py`
writes every image to `assets/export` in about 20 seconds. The first time a movie plays, its H.264 video is copied (not
re-encoded) to `assets/movies/<name>.mp4`; replace it with a better one of the same length and the game uses it. Packs
with `hash = quick` are not supported yet (`xxh32` and `xxh64` are).

```sh
python3 tools/mod_houses.py ~/Downloads/"GXTagForce1-Houses Pack" Ra       # protagonist outfit: Ra, Obelisk or Slifer in HD
python3 tools/mod_hd.py ~/Downloads/"TAG FORCE 1 HD" official              # HD textures (official or anime art); --copy to not link 1.5 GB
TAGFORCE_RENDER_SCALE=4 TAGFORCE_ROOT=extracted build/host/tagforce         # HD textures show only at a higher internal resolution
```

`TAGFORCE_TEXMOD_LOG=1` prints each replaced texture and the name of each one with no replacement.

## Custom card engine

The duel module is being redesigned so that a card is a folder you can open: its stats, art, effects (in a restricted
Lua) and where it appears. You can change a card, create one and play against the CPU without rebuilding the game, and
an unmodified install behaves like the original. The design keeps the game's C engine as the one scheduler and adds
data and Lua on top of it, one verified behavior at a time; it is **not** a rewrite, and it is US edition only.

- [Product definition and acceptance journeys](docs/duel-engine/PRODUCT.md) · [Specification](docs/duel-engine/TF1-Duel-Engine-Specification.md)
  · [Migration strategy](docs/duel-engine/MIGRATION-STRATEGY.md) · [all the design documents](docs/duel-engine/README.md)
- The work is cut into 14 items and **140 parts** ([BACKLOG.csv](docs/duel-engine/BACKLOG.csv),
  [SUBTASKS.csv](docs/duel-engine/SUBTASKS.csv)), arranged in lanes so many can run at once; an item has at most 20
  parts. Nothing is built yet: the first step is read-only evidence from the C source.
- **[Progress page](https://syruskyury.github.io/tagforce-decomp/)**: every part as a square (accepted, in review,
  in progress, ready, blocked), who holds each claim, the open pull requests and the roadmap.

### Taking part: install Docker, then paste a prompt

Install Docker and `git`, fork and clone the repository, run `docker compose run --rm dev` (every tool is inside, on any
OS), log in to `gh` and `claude` once, and paste the prompt from the
[progress page](https://syruskyury.github.io/tagforce-decomp/) into Claude. It proposes a part, opens the claim, works in
its own worktree and opens the pull request. Steps in [docs/COLLABORATION.md](docs/COLLABORATION.md). The loop, by hand or
by agent:

1. `python3 tools/collab.py list` shows the parts that are ready.
2. Open a **claim** issue titled `claim: <part>` (for example `claim: W01-A`). A bot accepts or refuses it: the part must
   be ready, free, and you may hold at most 2 open claims. Idle claims are released after 14 days plus a warning.
3. `python3 tools/collab.py start <part> --issue <N>` makes an isolated worktree and branch and prints the prompt for
   your agent.
4. Work, verify, run `python3 tools/collab.py check`, and open a pull request that says `Claims #<N>`. CI rejects game
   data, oversized files, invalid claims and missing handoffs. A person reviews; nobody accepts their own work, and
   agents never merge.

## Decompilation

Needs Linux x86_64 (WSL works), Python 3.10+, `curl`, your extracted disc and the matching toolchain:

```sh
tools/setup_toolchain.sh   # wibo, mwccpsp 3.0.1 build 219, objdiff-cli in tools/ext/, pspdev in ~/opt/pspdev, .venv
make MODULE=BOOT check     # split with splat, compile src/BOOT, link, compare: prints MATCH
make check-all             # every module: 23 lines ending in MATCH
```

| Module | What it is | Code matching | Functions matching |
|---|---|---|---|
| `BOOT` | runtime: init, main loop, VFS, scenes, sound, graphics, EHF animation, network, save data | 97.7% | 2177 / 2205 |
| `libduel_eng` | duel engine: rules, card effects, CPU player | 98.8% | 3424 / 3429 |
| `libduel_draw` | duel presentation | 98.6% | 1606 / 1609 |
| `libstory` | story mode | 99.8% | 675 / 676 |
| the other 19 gmodules | title, field map, shop, deck editor, duel scene, tutorials, card album, … | 100% | 3117 / 3117 |
| **total** | | **99.0%** | **10999 / 11036** |

Numbers from 2026-11-18 (`python3 tools/bytematch.py`); per-file progress in [docs/progress.md](docs/progress.md).

To decompile a function:

1. Pick a range with no C: `MODULE=libduel_eng python3 tools/list_funcs.py --gaps` (open a claim first).
2. Read the asm (`tools/func_asm.sh func_XXXXXXXX`) and, with the Ghidra export, the pseudocode (`tools/decomp_view.py LO HI`).
3. Write the C in `src/<module>/<file>.c` under a `// @range LO-HI` header, and name the functions in
   `symbols/<module>.txt` (`tools/sym_update.py`).
4. Compare: `python3 tools/check_file.py <module> src/<module>/<file>.c`, and
   `tools/func_diff.sh src/<module>/<file>.c <function>` for the differences.
5. A function that will not match stays as asm (`// @asm LO-HI`) with its C under `#ifdef NON_MATCHING`.
6. `make MODULE=<module> verify` must print `ALL MATCH` before every commit.

Changes meant only for the port go in `platform/` or behind `#ifndef __MWERKS__`, so the matching build never
changes. The source shapes that make `mwccpsp` emit the original code are in [CONTRIBUTING.md](CONTRIBUTING.md) and
[docs/build.md](docs/build.md). AI agents also follow [AGENTS.md](AGENTS.md).

## Roadmap

Done: **[mouse support](#mouse)**, with drag and drop in the deck editor. Done, still to be recorded with
the game: **resolution changing** (render up to 1080p from the page and the desktop app). Planned, not started
([docs/ROADMAP.md](docs/ROADMAP.md)): **multiple languages** (picked automatically from the browser).

## Repository layout

| Path | Contents |
|---|---|
| `src/<module>/` | reconstructed C, one file per contiguous range of the original |
| `include/` | headers: PSP SDK (`psp.h`), runtime subsystems, duel state (`duel.h`) |
| `symbols/`, `config/` | names of functions and data (the source of truth for naming); splat configs |
| `platform/pc/`, `platform/web/`, `platform/desktop/` | PSP calls on the PC; the WebAssembly port and its page; the Electron shell |
| `tools/` | ISO and PRX conversion, data formats, the matching and wasm builds, collaboration and progress tools |
| `docs/` | technical documentation (mostly Brazilian Portuguese); `docs/duel-engine/` is the card engine design (English) |
| `site/` | the progress page published with GitHub Pages |
| `tests/` | standalone host tests that need no game data |
| `reference/TF1Effects/` | archived EU-edition research for the card engine; reference only |

Start with [docs/architecture.md](docs/architecture.md) (the runtime), [docs/gmodules.md](docs/gmodules.md) (each
module), [docs/formats.md](docs/formats.md) (EHP, GIM, CIP, card database), [docs/build.md](docs/build.md) and
[docs/wasm.md](docs/wasm.md).

How the game itself is built: `PSP_GAME/SYSDIR/BOOT.BIN` is the runtime and loads modules on demand from
`USRDIR/gmodule/*.prx` (title, field, story, shop, deck, `duel_eng`, `duel_draw`, `duel_mgr`, …), which export their
functions by name. They are unencrypted relocatable PSP ELFs built with `MW MIPS C Compiler (2.4.1.01)`;
`tools/prx2elf.py` applies the relocations at `0x08804000` so the tools see a static ELF. Game data lives in EHP
archives, card images in CIP files, the card database in `duelsys/cardinfo_*.ehp` and audio in `psp_snddat.bin`.

## Credits and legal

Built on [splat](https://github.com/ethteck/splat), [spimdisasm](https://github.com/Decompollaborate/spimdisasm),
[wibo](https://github.com/decompals/wibo), the [decomp.me](https://decomp.me) compiler collection,
[objdiff](https://github.com/encounter/objdiff), [pspdev](https://github.com/pspdev/pspdev),
[Ghidra](https://github.com/NationalSecurityAgency/ghidra) with
[ghidra-allegrex](https://github.com/kotcrab/ghidra-allegrex), [Emscripten](https://emscripten.org),
[FFmpeg](https://ffmpeg.org) (LGPL, built locally for the browser), [Electron](https://www.electronjs.org) and
[ygo-tf-5-decomp](https://github.com/angelof-exe/ygo-tf-5-decomp). The decompilation started from
[thiago-cipitelli/tagforce-decomp](https://github.com/thiago-cipitelli/tagforce-decomp). `reference/TF1Effects` carries
its own notice ([PSPModBase, MIT](reference/TF1Effects/LICENSE.PSPModBase)).

This is an unofficial fan project, not affiliated with or endorsed by Konami. Yu-Gi-Oh! is a trademark of its
respective owners. The repository contains no game code, assets or binaries: you need your own legally obtained copy
of the game, and anything built from it (the extracted files, the wasm build, the desktop installers) is for your own
use and must not be redistributed. The code and tools here are licensed under the
[GNU General Public License v3.0](LICENSE).
