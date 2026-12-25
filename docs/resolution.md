# Resolution changing: plan (roadmap item R2)

Status: **the design is now [F433](features/F433/FEATURE.md)**, which replaces the plan below. P1, P2 and faster fast-forward are done; P0 (numbers) is its record; sharper text (P3) is not part of it. This document says what exists today, what the item needs, in which order, and
how each step is checked. Base: `071ba7c4`.

Every statement is marked:
- *observed in the source*: read in this repository at the base commit
- *inferred*: worked out from the source, but not run
- *unknown*: still open

Nothing here was measured on a running game.

## Goal (from [ROADMAP.md](ROADMAP.md))

Render the game at a resolution the player chooses, up to 1080p (1920×1088 internal, 4× the PSP's 480×272):

- from the page and from the desktop app, not only through an environment variable of the native build
- covering what breaks above the original size: UI scaling, texture packs made for higher resolutions, and frame cost in
  the browser

## What exists today (observed in the source)

| Piece | Where | What it does |
|---|---|---|
| Render scale | `platform/pc/ge.c:135-138,202-210` (`ge_rs`) | Read **once**, in `gl_setup`. It comes from `TAGFORCE_RENDER_SCALE`, else `TAGFORCE_SCALE`, else **2**, and is clamped to 1..8. |
| Scaled frame buffers | `ge.c:262-280` (`fbo_get`) | Every frame buffer the game draws into gets a GL texture and a depth/stencil buffer of `fbw × 512` times the scale. Up to 32 of them (`NFBO`). |
| What the game sees | `ge.c:135-137` | The game's own view stays at PSP size: EDRAM, transfers and the CPU's view of a frame buffer. The game code needs no change for a higher scale. |
| CPU reads of a frame | `ge.c:300-313` (`fb_read_bind`) | Shrinks the scaled frame to PSP size with one `GL_LINEAR` blit. The comment there notes that above 2× this samples only 2×2 texels, so the CPU's copy aliases. |
| CPU writes into a frame | `ge.c:316-332` (`fb_write`) | Uploads at PSP size, then stretches with `GL_NEAREST`. |
| Display | `platform/web/web_host.c:127,147-176`, `platform/pc/window.c:326-347` | The canvas or window back buffer is created at `480·s × 272·s`. The frame is fitted to the real size with `GL_LINEAR`, keeping the aspect ratio. |
| Passing variables to the browser build | `platform/web/ui/core.js:230-233`, `platform/web/pre.js:110` | `Module.webEnv` is copied into the game's environment before it starts. The page already fills it from `?env=NAME=VALUE,…`. |
| Page settings | `platform/web/ui/core.js:15-16`, `ui/features/10-speed.js` | Settings are kept in `localStorage` under `tf.<name>`. A feature file adds one control to the menu (`TF.add`). |
| Desktop app | `platform/desktop/main.js` | Loads the same `index.html` from a local server, so it gets every page setting for free. |
| Game text | `platform/pc/font.c:1-10,85-87` | Glyphs are drawn by FreeType at `TAGFORCE_TTF_PX` (default 18) into the game's 28×28 atlas slots. The atlas is a PSP-size texture. |

**Inferred from the above:**

- The browser build already renders at **2×** (960×544) when no variable is given.
- Anyone can try other scales today with `index.html?env=TAGFORCE_RENDER_SCALE=4`. This plan builds on that path; it does
  not need a new mechanism.

## What breaks or costs more above the original size

| # | Issue | Evidence | Mark |
|---|---|---|---|
| B1 | **Memory.** One `512 × 512` frame buffer at scale `s` takes `512s × 512s × (4 + 4)` bytes. That is 8 MiB at 2×, 18 MiB at 3× and 32 MiB at 4×. How many of the 32 slots the game really uses is unknown. | arithmetic on `ge.c:270-273` | inferred; count unknown |
| B2 | **CPU readback.** `fb_read_bind` → `glReadPixels` blocks until the GPU finishes, and costs more at a higher scale. Above 2× the shrunk copy aliases, which matters where the game reads a frame back (screen effects, captures). | `ge.c:300-313` | observed (code); cost not measured |
| B3 | **Text stays at PSP sharpness.** Glyphs live in a PSP-size atlas, so at 4× text is magnified, not redrawn. | `font.c:1-10` | inferred |
| B4 | **2D art stays at PSP sharpness** unless a texture pack replaces it. The README already says HD packs need a higher internal resolution. | `README.md` (Textures and mods) | observed (doc) |
| B5 | **Movies** are 480×272 H.264 and are upscaled. | `README.md`, `docs/wasm.md` | inferred |
| B6 | **Changing the scale while running** is not supported. `ge_rs` is read once, and the canvas size is set once in `host_gfx_init`. | `ge.c:202-210`, `web_host.c:127` | observed |
| B7 | **WebGL limits.** A device whose `MAX_TEXTURE_SIZE` or memory cannot hold `512·s` textures fails when the frame buffers are created. There is no fallback today: `fbo_get` does not check for GL errors. | `ge.c:262-280` | inferred |
| B8 | **Depth clamp.** WebGL2 has no `GL_DEPTH_CLAMP`, so geometry past the depth range is clipped in the browser but not in the native build. This happens at every scale, but it is easier to see at a high one. | `ge.c:243-245` | observed (comment) |

## Plan

Each phase ends in its own small pull request, and each can be reviewed and reverted alone.

### P0 · Measure first (no code change)

In the browser build, at `?env=TAGFORCE_RENDER_SCALE=1,2,3,4`, record:

- milliseconds per frame (`Module._web_frames()` over a fixed time)
- how many frame buffers are created (`fbo_get`'s `nfbo`, through a temporary log)
- whether any WebGL error appears

Do this on six screens:

1. title
2. field map
3. a duel with a summon animation
4. the card information screen
5. a movie
6. the deck editor

Use `tools/wasm_drive.py` as in [COLLABORATION.md](COLLABORATION.md#looking-at-the-running-game-for-agents). Keep
screenshots local and record numbers only. The result decides P1's maximum scale and default.

### P1 · A "Resolution" setting in the page and the desktop app

- Add a new `platform/web/ui/features/35-resolution.js`. It is a select with **1× (480×272), 2× (960×544, default),
  3× (1440×816) and 4× (1920×1088)**, stored as `tf.rscale`, and placed next to Speed and Fullscreen.
- Before the game starts, put `TAGFORCE_RENDER_SCALE` into `Module.webEnv` (`core.js:231`). A value given in `?env=`
  still wins, for debugging.
- Because of B6, a change applies the next time the disc is picked. The hint says so, as the *Textures* menu already does
  ("Reload and pick the disc again").
- The desktop app needs nothing: it serves the same page, and `localStorage` follows its fixed origin.
- No change to `ge.c` in this phase.

### P2 · Fail soft on weak devices

- In `fbo_get`, check `glGetError` after allocating the texture and the depth buffer. On failure, log once, halve
  `ge_rs` down to 1, and rebuild the frame buffers. Report the scale actually used to the page, so the setting can show it.
- Add a clamp to `MAX_TEXTURE_SIZE / 512` in `gl_setup` (today the only limit is 8).

### P3 · Fix what breaks above 2×

| Fix | For | Notes |
|---|---|---|
| Box or mip shrink in `fb_read_bind` when `ge_rs > 2` | B2 | The comment in `ge.c:301` already names this fix |
| Sharper text: draw glyphs at `TAGFORCE_TTF_PX × ge_rs` into a host-side atlas, and swap it in where the game draws the PSP atlas | B3 | Biggest item; may be split off. Unknown: whether the atlas can be swapped like a texture-pack texture (`texmod.c`), which would avoid touching the game's drawing |
| Documentation: say that 2D art and movies stay at PSP sharpness without a pack | B4, B5 | README and the in-page hint |

### P4 · Runtime change (optional, last)

Recreate the frame buffers and resize the canvas without restarting. This only happens if P0 shows that picking the disc
again is a real annoyance. It touches shared state (`fbos[]`, `tmp_fbo`), so it needs its own review.

## How each phase is checked

| Phase | Check |
|---|---|
| P0 | A table of numbers per scale and screen, from one named browser and GPU, in the pull request |
| P1 | Choosing 4× and starting shows a 1920×1088 canvas (`emscripten_get_canvas_element_size`). Choosing 1× shows 480×272. `?env=` overrides the setting. The desktop app keeps the choice after a restart |
| P2 | A forced failure (debug variable, or a scale above the device limit) falls back to a lower scale with one log line, and the game keeps running |
| P3 | A screen that reads a frame back looks the same at 1× and 4× after shrinking. Text in the card information screen is sharper at 4× than at 1× |
| All | `make wasm-web` builds. The native build with `TAGFORCE_RENDER_SCALE` behaves as before. No screenshot or game file is committed |

## Open questions (unknown)

- How many frame buffers the game creates in a duel (B1). This decides whether 4× is safe on low-memory devices.
- Whether any game screen depends on reading its own frame back at full detail (B2).
- Whether the text atlas can be replaced through the texture-pack path (P3).
- The right default: 2× is today's behaviour. P0 may show that 1× is needed on weak devices.

## Not in this item

- Aspect ratios other than 480:272 (widescreen 16:9 or ultrawide) would need changes to the game's camera and layout.
  They are a separate question.
- Making HD texture packs: this item only makes them visible.
