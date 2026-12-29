# F458: Videos for custom cards

A custom card can have a short video for its Summon, its attack, its activation and each of its effects, and a custom Field Spell a moving or still background. All optional.

- Request: [#458](https://github.com/SyrusKyury/tagforce-decomp/issues/458). Design issue: [#459](https://github.com/SyrusKyury/tagforce-decomp/issues/459). Design lead: SyrusKyury, with an LLM.
- Tested revision: `b5797d2`. The source was read. **The game was not run and nothing was prototyped** for this design.
- Work packages: [WORKPACKAGES.csv](WORKPACKAGES.csv).

Claims about existing behavior are marked **[O]** observed in the source at the tested revision, **[I]** inferred from it, or **[U]** unknown.

## 1. Product intent

**Journey.** In the card editor the player opens an Elemental Hero of the own making, chooses a video from the computer under *Summon* and another under *Attack*, sees them in the preview and saves. In a duel the monster is Summoned, the video fills the screen, any button skips it, and the duel goes on.

**Goals:** the five moments of the request; one format that plays the same in the browser, the desktop app and native Linux; a duel that never depends on a video.

**Non-goals:** 3D models, videos for the game's own cards, cutting or joining videos, videos in the project's own duel engine (`duel/`), sharing videos of others in the repository.

## 2. Requirements

| ID | Requirement | Observable acceptance |
|---|---|---|
| R01 | Summon and attack | The video of the card plays at each face-up Summon and at each declared attack, for both players, person or computer. Never for a Set |
| R02 | Activation | A Spell or Trap with a video plays it when it is activated |
| R03 | Effects | An effect with a video plays it when it is activated, before it resolves. With both, the one of the effect plays instead of the one of the card, not after it |
| R04 | Field background | While a custom Field Spell with a background is active, the video plays in a loop without sound, or the still picture is there, instead of the usual field |
| R05 | The duel waits | Nothing of the duel moves during R01 to R03. Any button or a click skips the video |
| R06 | Off | The game's own option that turns off the scenes also turns these off. *Cards > Videos of cards* turns off only these |
| R07 | Rules | With and without videos a duel with the same seed has the same moves and result |
| R08 | Failure | A missing, damaged or unreadable video is skipped with one line in the console, and the duel goes on |
| R09 | Editor | A video of any format that the browser can open is converted when it is chosen, with a progress line and *Cancel*. Longer than 5 seconds: the first 5 are taken, and the page says so. Preview and *Remove* for each |
| R10 | Files | The videos are in the card's folder in the `.zip`. A patch without videos stays byte for byte the same |
| R11 | Speed | When the duel is sped up the video goes at that speed, without sound |
| R12 | Nothing else changes (later, on request: the game's own movies are shown for the player and every opponent, not only for the character they were made for) | Cards without videos and the game's own movies behave as at the tested revision. The byte match of every module is unchanged |

## 3. Existing system and evidence

**The game already does this for some of its cards.**
- **[O]** `dd_movies` (`src/libduel_draw/dd_chara06.c`) is a list of 49 movies by card and kind, 0 Summon and 1 attack: Flame Wingman has `movie/fwm_summon.pmf` and `movie/fwm_attack.pmf`.
- **[O]** `dmgr_ev_40` and `dmgr_ev_attack` (`src/libduel_mgr/dmgr_event.c`) put an event of type 9 in the queue of scenes; `dmgr_events_draw` runs it with `dd_movie_show(card, kind, 2)`, which returns only when the movie is over or skipped.
- **[O]** They do it only when the owner is a character of the story whose card is in `dmgr_cutin_attack`. For the person both leave early.
- **[O]** The host calls of the engine are 0x0B for an attack, 0x40 with card and way for a card that comes to the field, 0x43 and 0x47 for activations. `dmgr_cutins_off` answers 1 in two kinds of duel, while others watch, and when flag 0 of the options is off.
- **[O]** The engine makes call 0x40 only for a face-up Summon (`a->b5` in `ai_08820618.c`): way 0 to 3 a Normal Summon with that many Tributes, 4 a Flip Summon, 5 and 6 a Special Summon. The handler of the game ignores 4; a video does not.
- **[O]** No host call says "this link is activated". 0x43 is an announcement of the activation of a card, 0x47 is about a card that is turned, and 0x20 points at a card, also for effects that are not activated. The link is sure, with its cost paid, where `ai_08850164.c` calls `host_did(HOST_DID_ACTIVATED, ...)`.
- **[O]** The engine makes one step for each picture of the game, and the queue of scenes runs in the same picture, after it (`dmgr_draw`). So a scene that is put in the queue by a step is shown before the next one.

**Playing.**
- **[O]** The game's movies are H.264 in the PSP's own container. The browser build decodes them with its own FFmpeg, which has no reader for MP4 or WebM (`tools/wasm_ffmpeg.sh`); the native builds start the `ffmpeg` program.
- **[O]** A decoded frame goes to video memory with `sceDmacMemcpy` and is shown with `sceDisplaySetFrameBuf` (`src/BOOT/movie.c`).
- **[O]** The port has a PNG reader and no JPEG reader.

**Background.**
- **[O]** `dd_field_draw` draws two slots with a 3D model each; `dd_field_set` gives a custom card the usual field.
- **[U]** Whether the usual model also contains the table under the cards. If so, a background replaces only what is around it, or needs a table of its own.
- **[U]** The cost of a background on a slow computer.

**Files.**
- **[O]** One file of a patch can have 8 MB, the unpacked archive 256 MB. The names `summon.*` and `attack.*` are already accepted in the folder of a card.

## 4. Strategy and architectural decisions

| Question | Rejected | Chosen |
|---|---|---|
| Where | New hooks in the engine | The game's own queue of scenes: it already stops the duel for a movie |
| Format in the patch | MP4 or WebM as given: each browser reads other ones, the game's FFmpeg reads none, and native Linux would need `ffmpeg` | Our own clip: JPEG pictures of 480×272 and plain sound. Every browser can make it; one small reader plays it everywhere |
| Who converts | The page of the game, at every installation | The editor, once, when the file is chosen |
| JPEG reader | Building FFmpeg again; the browser's own, across threads | `stb_image` (public domain, one file) in `third_party/`, with only JPEG turned on |
| Player | Making the game's `.pmf` files | A small loop of the port that shows a frame the way the game's movie player does |
| Effect of a video | A new field in the Lua | A file with the name of the effect: `effect-a.lua` and `effect-a.clip` |

Merging this design confirms these defaults, which the maintainer has seen: at every Summon and not only the first, also for the opponent's cards, sound for all but the background, 5 seconds at most.

## 5. Data model and compatibility

**Files** in the folder of a card: `summon.clip`, `attack.clip`, `activate.clip`, `field.clip`, `effect-NAME.clip`.

**A clip**, little endian:

| At | Size | |
|---|---|---|
| 0 | 4 | `TFCL` |
| 4 | 2 | version, 1 |
| 6 | 2 | pictures each second: 30, or 15 for a background |
| 8 | 4 | number of pictures, 1 to 150. 1 is a still picture |
| 12 | 4 | sound: number of 16-bit samples, mono, 22050 each second; 0 for none, at most 110250 |
| 16 | 4 (n+1) | where each picture begins; the last one is the end of the pictures and the beginning of the sound |

Each picture is a baseline JPEG of exactly 480×272. A source of another shape is fitted with black bars; a background is cut to fill.

- **Size [I]:** 15 to 25 KB for each picture, so 2 to 4 MB for 5 seconds. The editor lowers the quality until the file has at most 6 MB, and refuses it if even the lowest does not fit.
- **`clips.bin`**, made by the page from the installed patches and read through `TAGFORCE_CLIPS`: a header, a table (slot of the card, moment, number of the effect, offset, size) and the clips. The game reads the table at the start and one clip when it is needed. At most 128 MB together; what does not fit is left out, and the Cards menu says which.
- **`cards.bin`, saves:** unchanged.
- **Older versions:** an older page refuses files that it does not know in a card's folder or ignores them; W01-B finds out which and writes it in the documentation.

## 6. Function and interface contracts

| Function | Contract | Tests |
|---|---|---|
| `clip_open(data, size, *clip)` in `platform/pc/clip.c` | Pure. Checks every number and offset of section 5; 0 when anything is wrong | T01 |
| `clip_frame(clip, i, rgba)` | One picture into a buffer of the caller; 0 when the JPEG is wrong or has another size | T01 |
| `host_clip_find(card, moment, effect)` | A number, -1 for none and for the game's cards. For an effect without one, that of the card | T02 |
| `host_clip_play(number)` | On the game's thread. Returns after the last picture or a button. Time comes from the vertical blank, so a slow computer drops pictures and does not take longer. Owns and frees its memory. Leaves the picture memory as `dd_movie_show` leaves it | T03 |
| `host_clip_scenes(args)` in `dmgr_event.c` | Under `#ifndef __MWERKS__`, after the handler of the game, so that its own scene comes first: puts the video in the queue for 0x0B, 0x40 and the call below. Never touches the engine | T04 |
| `host_clip_activated(act)` in `host_effects.h`, called next to the `host_did` above | Finds which effect of the player's card the link is and makes host call 0x50, which nobody else uses, with player, card and effect. Reads the duel and changes nothing | T04, T06 |
| `host_clip_field(card)` in `dd_field.c` | Under the same guard: the texture of the background, or none | T05 |
| `TFClip.make(file, options, progress)` in the editor | Goes through the video picture by picture and gives the bytes; can be cancelled | E01 |
| `TFClip.check(bytes)` | The same checks as `clip_open`, for the page and the compilers | T01 |

**States of a scene:** waiting in the queue, playing, over. It can be skipped only while it plays. The end of the duel empties the queue as it does today.

## 7. Error handling and logging

| Case | Behavior |
|---|---|
| The browser cannot open the file | The editor: `This browser cannot read this video.` Nothing changes |
| No room for the file | The editor says how much is too much |
| A wrong clip in a patch | The card is installed without that video, and the Cards menu says it |
| A wrong picture during playback | The video ends there; one line `clip: CARD moment: reason` |
| No memory | The video is skipped; one line |

## 8. Test and acceptance plan

| ID | Test | Wrong versions it must reject |
|---|---|---|
| T01 | Good clips; every byte of the header and the table changed; cut files. C and JavaScript give the same answer. With the address sanitizer | an offset that is not checked |
| T02 | The table for several cards, moments and effects; order of R03 | the card's video after the effect's |
| T03 | The player with a false clock and a false pad: length, skip, speeds, dropped pictures, memory given back | time counted in pictures |
| T04 | The game's `dmgr_event.c` with each host call, for the person and the computer, Set and Summon, option off; the queue before and after for cards without videos | playing for a Set; only for the computer |
| T05 | The game's `dd_field.c` with and without a background, changing Field Spells in the middle | a background that stays |
| T06 | Random duels of `tests/game-duel`: the same moves with and without videos | |
| E01 | Editor in Chromium with a video made by the test: choose, preview, cancel, remove, save, import again | |

Existing suites that must pass: `tests/game-cards`, `tests/game-duel`, `tests/game-packs`, `tests/pointer`, `duel/content`, `python3 tools/port_guard.py`.

**Budget:** a picture is read and shown in less than 16 ms on the maintainer's computer, and a background costs less than 3 ms for each picture of the game. W01-A measures the reader; W03-A measures the background before anything is built on it.

**With the game (W04-A):** each moment once for each player, skipped and not, with sound, sped up; on the browser and the desktop app. Platforms without a record are listed as not run.

## 9. Work packages

- **W01-A** the clip and its player, **W01-B** the files in the patch and the page. In parallel.
- **W02-A** the moments in the duel, after both. **W02-B** the editor, after W01-B.
- **W03-A** the background, after W02-A. It begins with the two unknowns of section 3. If the table is part of the model, or the budget does not hold, it comes back to the maintainer with the choices before going on. The other videos do not wait for it.
- **W04-A** the record with the game and the documentation.

F457 and F434-W03-B change the editor and `game_cards.js` too: whoever comes later merges `main` first.

## 10. Delivery and rollback

Each task leaves a game that works: without clips no new code runs in a duel. The player goes back with *Videos of cards* off or without the patch; the project by reverting W02-A. The maintainer accepts the feature with the record of W04-A.
