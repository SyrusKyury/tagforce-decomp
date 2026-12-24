# F335: Full mouse support

Exploration, duels, deck building, menus and dialogs playable with the mouse alone.

- Request: [#335](https://github.com/SyrusKyury/tagforce-decomp/issues/335). Design issue: [#336](https://github.com/SyrusKyury/tagforce-decomp/issues/336). Design lead: SyrusKyury, with an LLM.
- Tested revision: `3ee61c7`. The source was read and the map projection was checked numerically. **The game was not run** for this design (no disc in the design environment).
- Work packages: [WORKPACKAGES.csv](WORKPACKAGES.csv).

Every claim about existing behavior is marked **[O]** observed in the source at the tested revision, **[I]** inferred from it, or **[U]** unknown. No [I] or [U] item may be treated as fact in an implementation: section 4.8 says who resolves each one.

## 1. Product intent

The port gives the game PSP buttons and nothing else, so a PC player needs a keyboard or a gamepad for everything. This feature adds a pointer that the game's own screens understand. It delivers roadmap item R1 and the drag interaction that R3 (card editor) needs.

### User journeys

1. **Story day.** Click NEW GAME, click through the dialogue, click a spot in the room: the character walks there around the furniture. Click a student: the character walks over and talks. Right-click: the action menu opens. Click a place on the campus map to travel.
2. **Duel.** Rest the pointer on a card to read it. Click a card in the hand, then *Summon*. Click the tributes. Click the phase panel, then *Battle*. Click a monster, *Attack*, click the target. Answer the chain question with a click.
3. **Pointer.** Open *Controls*, pick one of the pointer images or load your own. In the game the pointer changes when it is over something clickable.
4. **Deck.** Right-click a card of the trunk to add it, right-click a card of the deck to remove it, drag a card to the Side Deck, scroll with the wheel, click the filter icon, leave and save.

### Goals

- Every screen reachable in a story day, a duel and a deck edit works with the mouse alone.
- EDOPro-style buttons where the request asks for them: hover reads, left acts, right cancels or moves a deck card, wheel scrolls.
- The player always sees where the pointer is and whether a click will do something.
- The game's rules, legality checks, sounds and animations stay the only ones. The mouse is another way to reach the same functions.

### Non-goals

Redesigned screens, touch or pen input, relative mouse look, changed duel rules, the card editor's drag and drop (R3), new translations, ad hoc multiplayer screens, mouse button remapping, animated pointers.

## 2. Requirements

| ID | Requirement | Observable acceptance |
|---|---|---|
| R01 | Pointer position in game pixels | At any window size, letterboxing, fullscreen, display density and render scale, a click maps to the 480x272 pixel under the pointer, with an error of at most 1 game pixel. A click on the black bars is outside the game |
| R02 | No lost or repeated input | A press and release between two game frames still gives exactly one click. One click acts at most once |
| R03 | Devices coexist | Keyboard and gamepad behave as today. A resting pointer never moves a cursor. The pointer takes over when it moves or clicks |
| R04 | Lists and buttons | Hover moves the cursor, left accepts the entry under the pointer, wheel scrolls, right cancels. Disabled entries refuse, as they do now |
| R05 | Empty space is safe | A left click outside every active target never confirms the current selection |
| R06 | Text and dialogs | A left click anywhere advances a text window that waits for the player. A window with choices needs a click on a choice |
| R07 | Click to walk | Left click on walkable ground walks there around obstacles. A new click replaces the destination. Any direction button, a menu, a script or a room change cancels it. Double click runs |
| R08 | Click to interact | Left click on a character or an event cell walks to it and interacts once. The path never crosses an exit, unless the exit was clicked |
| R09 | Exploration menus | Scene action menu, bag, calendar and PDA pages, hour picker, message choices and campus map open, work and close with the mouse |
| R10 | Duel reading | Hover shows the card in the game's info panel, under the visibility rules of the field cursor. The wheel scrolls its text |
| R11 | Duel actions | Left click on a card or zone opens the game's action window with only the legal actions, or performs the single legal choice when a target is asked |
| R12 | Phases and piles | A click on the phase panel leads to the game's phase question, and a click on a phase picks it when the engine allows it. Clicking a pile offers the game's actions for it |
| R13 | Duel cancel | Right click cancels where the game allows it. It never ends a phase |
| R14 | Duel prompts | Card lists, pickers, numbers, coin, dice, yes/no, chain, phase and position questions work with the mouse |
| R15 | Deck reading and moving | Hover selects and describes. Right click adds or removes one copy. Drag moves a card to the pane or tab dropped on. The game's limits and messages apply |
| R16 | Deck tools | Tabs, sort, filter, search, layout, deck operations, help, undo and exit are reachable with the mouse |
| R17 | Other screens | Title, options, shop, tutorials, database, password, recipes, limit list, records, conversion machine, card selection, deck swap and the duel result work with the mouse |
| R18 | Page controls | In the browser and the desktop app, the page's hiding bars do not cover or swallow clicks meant for the game. They stay reachable |
| R19 | Opt out | One setting turns the mouse off. The game then behaves exactly as at the tested revision |
| R20 | Integrity | Saves, duel rules, random numbers, scripted pads and the byte match of every module are unchanged |

| R21 | Visible pointer | Over the game a custom pointer is shown, readable on light and dark backgrounds. It has distinct states: normal, clickable, refused, dragging, busy. It hides while the pad is in use and returns when the mouse moves |
| R22 | Choice of pointer | The player picks one of at least six bundled images, a size, or an image of their own. The choice is kept on the device. A bad file is refused with a reason and the previous pointer stays |

**Quality constraints.** Reading the pointer adds no wait and no allocation per frame. Hit testing costs at most 0.2 ms per frame, and a path search at most 1 ms, on the reference machine named in the handoff. No new runtime dependency.

## 3. Existing system and evidence

### 3.1 Input today

| Fact | Evidence |
|---|---|
| All game input passes through `sceCtrlPeekBufferPositive` and `sceCtrlReadBufferPositive`; `pad_fill` ORs `host_buttons()` and centers the stick (`0x8080`) | [O] `platform/pc/kernel.c` |
| `pad_update` peeks once per main loop pass and builds `trig`, `rep` and `release`; screens read it through `pad_get()` | [O] `src/BOOT/pad.c`, `src/BOOT/sys.c` |
| The movie player reads the pad on its own, with the blocking call | [O] `src/BOOT/movie.c` |
| Accept and cancel are swapped by region: `region_pick_value(0)` accepts, `region_pick_value(1)` cancels | [O] `src/BOOT/menu_widget.c` |
| In the browser the page writes a button word with `web_set_pad` from the main thread, while the game runs on a pthread | [O] `platform/web/web_host.c` |
| SDL polls events on the main thread; the X11 host polls in `host_pump` | [O] `platform/pc/video/sdl_window.c`, `platform/pc/window.c` |
| All hosts present 480x272 centered, aspect kept, with the same integer formula | [O] `host_present` in `platform/pc/window.c` and `platform/web/web_host.c` |
| The visible browser canvas is `#view`. The page reveals its bars when the pointer is within 72 CSS pixels of the top or 92 of the bottom | [O] `platform/web/index.html`, `platform/web/ui/core.js` |
| Scripted input exists for tests: `TAGFORCE_PAD`, `TAGFORCE_PADFILE`, counted in pad polls | [O] `platform/pc/window.c`, `platform/web/web_host.c` |

### 3.2 Adding port code to matching sources

`src/` must still compile to the original bytes. Port-only code inside it is guarded by `#ifndef __MWERKS__`, and the custom cards already use this at many call sites through `include/host_effects.h` and `include/host_cards.h` [O]. The bulk of the logic lives in `platform/pc` (`cards.c`) [O]. This design uses the same two mechanisms. Both link scripts compile every `platform/pc/*.c` [O], so a new file there needs no build change.

### 3.3 Screens

| Area | What exists and is reused | Evidence |
|---|---|---|
| Shared widget | `MenuWidget` draws lists and OK/YES/NO/CANCEL buttons and takes input in `menu_input`. More than 50 source files call `menu_update`. Its geometry is fully determined by the fields `menu_draw` uses. Widgets with `draw_all` draw their own content | [O] `src/BOOT/menu_widget.c`, `include/menu.h` |
| Room map | Cells of 0.5 units. `fld_map_walkable`, `fld_map_attr`, `fld_map_height`, `fld_pos_to_cell`. The camera is orthographic: 64 pixels per unit, eye at the player + (4, 4, 4) | [O] `src/libfield/f_map.c`, `src/libfield/f_cam.c` |
| Walking | `fld_player_input` turns the pad into a direction, `fld_player_move` normalizes it to 0.1 units and slides along walls and characters. While running, both are called **twice per frame** | [O] `src/libfield/f_player.c` |
| `field_player.lock` | Input runs when `lock != 0`, although the header comment says "input disabled". Follow the code | [O] `src/libfield/f_player.c`, `include/libfield.h` |
| Interaction | Standing on a marked or door cell leaves the room at once. Triangle talks to the character in front (`field_scene.pad8c[0]`) or runs the event of the cell. Accept opens the scene action menu, a `MenuWidget` that holds event/talk, info, bag, calendar and leave | [O] `fld_scene_input` in `src/libfield/f_scene.c`, `fld_sctab_open` in `src/libfield/f_hud.c` |
| Campus map | 14 places at fixed pixels (`fbm_pos`), `blocked` mask, cursor states | [O] `src/libfield/f_bmap.c` |
| Duel cursor | `dd_cursor_set(player, zone, idx, save)` puts the cursor anywhere. The next cursor update shows the card with the right visibility and tells the listeners | [O] `src/libduel_draw/dd_field_cursor.c`, `dd_cursor_model.c` |
| Duel legality | `dv_08835AEC(side, zone, idx)` returns the legal actions as bits, in main and battle phases and in every "choose a target" mode. Bit `0x800` marks a selectable target. `dv_08835924()` returns the engine's input mode (2 main, 3 battle, 4 to 10 a choice) | [O] `src/libduel_eng/ai_08835AEC.c`, `ai_08834734.c` |
| Duel action window | `func_08820F88` opens a `MenuWidget` with only the legal actions, or acts at once when the only action is the choice of a target | [O] `src/libduel_draw/dd_action_menu.c` |
| Field projection | The action window projects a zone or a hand card to screen pixels with the current matrices and fixed constants | [O] `func_088215A0`, repeated in `popup_place` |
| Phase change | Leaving the main or battle phase calls `dv_08836028()`. The engine then asks with prompt kind 4 and a mask of reachable phases, drawn by `func_08821D20` as six entries. The file comment calls this window "battle position choice" | [O] calls and mask in `src/libduel_eng/ai_08842C24.c`, `ai_08837500.c`, `duel_dialog.c`. The entries are the six phases in order: confirmed by the maintainer, and consistent with the bits tested (`8` battle, `0x20` end) |
| Tutorial | The lessons restrict the player through `dd_act_set_filter` and the action hook, both inside the path above | [O] `src/libduel_draw/dd_api.c`, `src/libtutorial/tut_script.c` |
| Deck lists | Each pane has its rectangle, grid and row geometry in `DkLayout`. `dk_flight_quick` moves the cursor's card to its first destination with all limits. `dk_flight_open` lists the destinations and returns the reason of a refusal. `dk_flight_undo` takes a move back | [O] `include/libdeck.h`, `src/libdeck/dk_input.c`, `dk_move.c` |
| Copies of the deck screen | `libselect_card`, `libdeck_swap` and `libdeck_tutorial` repeat its code and layouts under other names | [O] headers and matching function names |

## 4. Strategy and architectural decisions

### 4.1 Alternatives

| Option | Verdict |
|---|---|
| A. Turn mouse motion into d-pad presses until the cursor arrives | Rejected. Slow, plays a sound per step, cannot click to walk, and guesses the state of each screen from outside |
| B. Read the drawn sprites to find menus, then press buttons | Rejected. It depends on what a frame looks like, not on what the game knows, and fails on 3D fields |
| C. A host overlay with its own duel and deck screens | Rejected. A second interface with its own rules to keep in step |
| **D. A pointer service in the host, and small guarded adapters where each screen already reads the pad** | **Selected.** Exact geometry, original rules, sounds and animations, one frame of latency, no change to the matching build |

### 4.2 Architecture

```text
browser page        SDL window         X11 window        TAGFORCE_POINTER script
     \                  |                  /                     /
      +-----------------+-----------------+---------------------+
                        | post events (host thread)
             platform/pc/pointer.c: queue, mapping, frame snapshot
                        | host_pointer_begin_frame, from sceCtrlPeek (game thread)
        +---------------+------------------+---------------------+
        |               |                  |                     |
   MenuWidget      field adapters     duel adapters        deck and other
   (BOOT)          + pointer_path.c   + pointer_duel.c     screen adapters
        |               |                  |                     |
        +------ the functions the pad already reaches ------------+
```

| Component | Responsibility | Owner task |
|---|---|---|
| `include/host_pointer.h`, `platform/pc/pointer.c` | Event queue, mapping, per-frame snapshot, consumption, right-click rule, grid hit test | W01-A |
| `platform/pc/kernel.c` | Begins the pointer frame in the pad peek; scripted pointer | W01-B |
| Host windows and page | Post raw events, nothing else | W01-C, W01-D, W01-E |
| `include/host_pointer_path.h`, `platform/pc/pointer_path.c` | Pure room projection, cell picking, path search | W04-A |
| `include/host_pointer_duel.h`, `platform/pc/pointer_duel.c` | Pure projection and picking of cards and zones | W05-A |
| Adapters in `src/` | Compare the pointer with the screen's own geometry, then call the function the pad calls | W02 to W06 |

**Dependency rule.** `platform/pc/pointer*.c` never includes a game header and never reads game state. Adapters pass numbers in. This keeps the shared logic testable without the game.

### 4.3 Frame and consumption model

1. A host thread posts events into a single-producer, single-consumer ring.
2. `sceCtrlPeekBufferPositive` calls `host_pointer_begin_frame` once, on the game thread, before it fills the pad. The snapshot stays constant until the next peek.
3. The active screen reads the snapshot and **takes** an edge when it uses it. A taken edge is gone for that frame, so two layers cannot both act on one click.
4. Edges that nobody takes are dropped at the next frame. A click during a fade does nothing later.

**Press or release.** A left click acts on the press, as in the pad code, except where dragging is possible (deck panes), which act on the release.

**Right click.** Most screens only need "right means cancel". `host_pointer_begin_frame` therefore returns the region's cancel button for one frame when the right button goes down, and `pad_fill` ORs it into the pad. A screen that gives the right button its own meaning calls `host_pointer_own(HOST_POINTER_RIGHT)` every frame it is active. The claim lasts until the end of the next frame, so a screen that closes cannot leave it behind. This serves about 20 modules without touching each of them.

**Left click is never turned into the accept button.** That is what makes R05 hold: accepting needs an adapter that found a target.

**Clickable places.** Many screens draw their rows, tabs and icons with their own code, and the place depends on the language, the scrolling or an animation. Copying that arithmetic into an adapter would go wrong in silence. So the code that draws a thing also reports its rectangle with `host_pointer_zone`, and the code that reads the pad asks `host_pointer_zone_at` which thing is under the pointer. The answer comes from the last drawn frame, which is what the player sees. `MenuWidget` and the 3D scenes keep their own hit tests.

**Parts of an animation.** Some screens draw their buttons with an EHF animation: the keypad of the password machine, the phase panel of the duel, the choice of who goes first. The source holds no coordinates for them, so the first version of this plan asked for measures on a running game. The file itself has them. `ehf_frame_box` compares two frames of the animation, for example a key at rest and the same key lit, and returns the rectangle of what is different. It reads the file that the game has loaded, so it also follows another language or a replaced file.

**Movies.** The blocking read used by the movie player runs `host_pointer_movie_frame` instead of a normal frame. It gives the accept button while the left button is held or was clicked, so a click skips a movie exactly when the game allows a skip. It also empties the queue, so the click that ended a movie never acts on the screen after it.

### 4.4 Exploration

**Projection.** With `d = point - player`, from the constants of `fcam_setup` and `fcam_view`:

```text
sx = 240 + 64 * (d.x - d.z) / sqrt(2)
sy = 136 - 64 * (2 * d.y - d.x - d.z) / sqrt(6)
```

A script compared both formulas with a generic look-at plus orthographic projection on 20,000 random points. The largest difference was below 1e-11 pixels, and the inverse for a known height was equally exact. A cell is about 45 x 26 pixels on screen, so it is an easy target.

**Picking.** Ground height varies, so the adapter does not invert the formula. It projects the four corner vertices of every candidate cell and tests which quad holds the pointer. When several do, the one nearest the camera (largest `x + y + z`) wins.

**Path.** Breadth-first search over cells, eight neighbors. A diagonal step needs both orthogonal cells free, because `fld_chr_collide` tests the corners of the character. A cell is free when `fld_map_walkable(x, z, 1)` is nonzero and `fld_map_attr(x, z)` is not 5, the same test the collision code uses. Marked and door cells are blocked unless one is the destination (R08), because standing on them leaves the room. A click on a blocked cell goes to the reachable cell nearest to it, if it is within two cells; otherwise nothing happens.

**Any room size, constant cost.** A click can only hit a cell that is on screen. With the projection above, the farthest visible cell is 10 cells away on flat ground, and 18 with 4 units of height difference (computed). The search therefore works on a window of 64 x 64 cells centered on the player and never on the whole room. Memory is constant and there is no limit on the size of a room. A synthetic full-window search with 25% random walls took 0.14 ms on average and 0.21 ms at worst in the design environment, against 42 ms for a whole 1024 x 1024 room.

If the only way around leaves the window, the character walks to the reachable cell of the window closest to the destination and the search runs again from there. Each leg must end closer to the destination than the one before, with at most four legs. This prevents walking back and forth. When no leg gets closer, the character stays at the best point reached.

**Following.** `fld_player_input` asks the follower for a direction when no direction button is down. It must be a pure function of the player's position within a frame, since running calls it twice. A waypoint is reached within 0.1 units, one step of the game. After 30 frames without progress the path is searched once more with the blocking character's cell closed. A second failure cancels.

**Interaction.** For a character, the goals are the walkable cells from which `fld_npc_facing` can accept it. On arrival the adapter turns the player with `fld_dir_nearest`, waits until `field_scene.pad8c[0]` is that character, and hands `fld_scene_input` one Triangle press. An event cell works the same way. If the condition is not met within 10 frames the request is dropped.

**Menus.** Right click on the map opens the scene action menu (the accept button's command). It already leads to the bag, the calendar, talk/examine, info and leave.

### 4.5 Duels

**Picking.** The adapter saves the matrices that the action window uses, during the 3D pass of the field. It projects the 62 x 88 card quad of each hand card at its real position, then each zone from `dd_slot_xform`. Hand cards win over the field, and nearer cards win over farther ones. Nothing is picked while the field is not drawn (scene flag 8), while input is off, or in a tag partner's turn.

**Pointer to action.**

| Pointer | Field mode does | Existing function |
|---|---|---|
| Moves onto a new location | Puts the cursor there | `dd_cursor_set` |
| Left on a location | Puts the cursor there, then accepts | `func_08820F88` |
| Left on the phase panel, engine mode 2 or 3 | Ends the current step, so that the engine asks for the phase | `dv_08836028` |
| Right, engine mode 4 to 10 | Cancels the choice | The pad's cancel path |
| Right, any other mode | Opens the card popup: detail, end phase, options, help | `popup_open` |
| Wheel | Scrolls the card text | `dd_info_scroll` |

The accept path already filters actions through the engine's mask, the tutorial's hook and the tutorial's filter, so R11 needs no new rule. The right button must not reach the pad in main and battle phases: there, releasing cancel calls `dv_08836028`, which would break R13.

**One-click phases.** When the panel's phase regions are known (Q2), a click on *Battle* stores that phase. The phase question answers itself only if the entry is enabled, and the wish is forgotten as soon as any other prompt or action appears. Until Q2 is resolved, the whole panel opens the question and the player clicks the phase there. That already satisfies R12.

**Chain questions.** The engine shows some optional chain questions only while accept is held, and skips others while cancel is held (`src/libduel_draw/dd_event_cmd.c`) [O]. Holding the left or right mouse button counts as holding those buttons at that point.

### 4.6 Deck editor

| Pointer | Result |
|---|---|
| Moves onto a card | That pane and card become the cursor; the strip describes the card |
| Left press, then move 4 pixels or more | Starts a drag |
| Drop on another pane or tab | Opens the move as Circle does and confirms the destination that matches, when the game offers it and it is not full. Otherwise the card stays, with the game's message |
| Left double click | Card action menu |
| Right on a card | `dk_flight_quick`. If it refuses, `dk_flight_open` supplies the reason or the choice window |
| Right on empty space | Cancel, as the pad: deck check and exit question |
| Left on a tab, a sort or filter icon, the scroll bar | The matching command |
| Wheel | Scrolls the pane under the pointer by one row |
| Middle | The help of the editor, as START. No icon on the screen leads there |

Going through `dk_flight_*` keeps copy limits, forbidden cards, rented cards, the undo history and animations correct. The adapter never edits a list.

### 4.7 Pointer image

**Drawn by the system, not by the game.** The game shows 30 or 60 frames per second and a pointer drawn in the frame would trail the hand. The browser, the desktop app and SDL use a system cursor made from the image, which moves without delay. The X11 host has no color cursor without a new library, so it hides the system cursor and draws the image in `host_present`, after the game picture.

**States.** Adapters already know what is under the pointer. Each calls `host_pointer_hint` in the frame, and the host reads the result:

| State | Shown when |
|---|---|
| Normal | Nothing to click |
| Clickable | An enabled entry, a legal card or zone, walkable ground, a character, an open place |
| Refused | A disabled entry, a place that cannot be entered, a full deck |
| Dragging | A deck card is being dragged |
| Busy | The screen takes no input: fades, loading, the opponent's turn |

The highest state reported in a frame wins, in the order dragging, refused, clickable, busy, normal. In a duel the state never tells more than the pad's cursor does: an illegal action and a hidden card look the same as with the pad.

**Bundled images.** At least six original sets, drawn for this project under its license, as PNG at 64 x 64 with one file per state and a small JSON with the name and the hot spot. They live in `platform/web/ui/cursors/`, which the page build already copies whole. No image may show characters, cards, logos or other material of the game or its owners.

**The player's own image.** PNG or WebP, at most 1 MB and 512 x 512 pixels. SVG is refused, because it can hold scripts and external links. The page decodes it, scales it to the chosen size and draws it again, so only pixels are kept. The player clicks the hot spot on a preview; the default is the top left corner. One image serves every state: the page adds a small mark in a corner for clickable, refused, dragging and busy. The image stays on the device and is never uploaded.

**Size.** Small, medium, large (24, 32 and 48 CSS pixels), default medium. Browsers may ignore large cursors, so 48 is the largest offered [I: to be confirmed in W01-G].

**Fallback.** If an image cannot be loaded or the system refuses it, the normal system arrow is shown. The pointer is never invisible while the mouse is active.

### 4.8 Decisions and open questions

The maintainer answered the open questions on 2026-12-23:

- Right click on the map opens the scene action menu. Right click in a duel with nothing to cancel opens the card popup. Double click runs.
- Q1: clicking anywhere on a character's figure must work. Q2: one click on a phase. Q4: suspending the mouse on a camera where picking is wrong is acceptable. Q5: no refusal by room size, walk as far as possible instead (section 4.4). Q6: ad hoc play is out of scope, possibly a later feature.
- Q3: the six entries are Draw, Standby, Main 1, Battle, Main 2 and End, in that order.


What is left are measurements on the running game. None blocks the approval of this design.

| ID | Question | Resolved by | Fallback |
|---|---|---|---|
| Q1 [O] | Pixel size of a character on the room map, for clicks on the body instead of the feet | W04-B, from the quads that `src/libfield/f_chrdraw.c` draws at the camera's scale: 51 x 84 pixels for a model, 51 x 80 for a sprite, 256 x 171 for the flat figure 0x3A, all around the feet | None needed. W07-B compares them with the picture |
| Q2 | Rectangle of each phase in the phase panel (animation `0x20003`) | W05-D, from the animation itself with `ehf_frame_box` | When the animation gives no rectangle, the whole panel opens the phase question |
| Q4 [I] | The saved matrices equal those of the action window on every field camera | W05-B, by comparing the picked zone with the window's anchor | Picking is off for that camera, and the pad still works |

### 4.9 Pad readers that need no adapter

An audit listed every file in `src/` that reads the pad or updates a menu and compared it with the scopes in WORKPACKAGES.csv. These files stay outside on purpose:

| Files | Reason |
|---|---|
| `src/BOOT/msgbox.c`, `src/libfield/f_choice.c`, `src/libduel_draw/dd_task_list.c` | They only use `MenuWidget`, which W02-A covers |
| `src/libduel_draw/dd_zone_cmd.c`, `src/libduel_draw/dd_cutin.c` | They only hurry or skip an animation. A right click reaches them as cancel; anything they accept with another button is a convenience, not a way forward |
| `src/libfield/f_main.c`, `src/libduel_draw/dd_debug_menu.c`, `src/libduel_draw/dd_scene.c`, `src/BOOT/main.c`, `src/BOOT/modmgr.c` | Development scenes, tests or the reset combination |
| `src/libfield/f_shadow.c`, `src/libduel_draw/dd_api.c`, `src/libdeck/dk_main.c` | They read the pad without acting on it, or pass it to a file that has an adapter |
| `src/BOOT/net_main.c` | Ad hoc play, out of scope |

## 5. Data model and compatibility

```c
typedef struct HostPointer {
    short x, y;              /* game pixels, 0..479 and 0..271; last valid position when outside */
    unsigned char inside;    /* the pointer is over the game picture */
    unsigned char active;    /* the mouse was used after the last pad button */
    unsigned char moved;     /* the position changed since the last frame */
    unsigned char held;      /* HOST_POINTER_* bits now down */
    unsigned char pressed;   /* went down since the last frame */
    unsigned char released;  /* went up since the last frame */
    unsigned char twice;     /* the press is a double click: 400 ms, 4 game pixels */
    signed char wheel;       /* whole steps, positive = up, clamped to -8..8 */
} HostPointer;
```

- **Ownership.** `pointer.c` owns the only instance. Callers receive a `const` pointer that is valid until the next pad peek and must not keep it.
- **Queue.** 64 entries. Consecutive moves merge. When the queue is full, moves and wheel steps are dropped first. If a button event cannot be stored, the queue marks a resync: the next frame releases all buttons and reports one `POINTER_OVERFLOW` warning.
- **Focus.** Losing focus or leaving the window releases every button without a click.
- **Saves and records.** Nothing is written to the game's saves, duel records or replays. The snapshot is not part of game state.
- **Setting.** Browser and desktop: `TF.get('mouse')`, default on. Native: `TAGFORCE_MOUSE=0` turns it off. Off means that `host_pointer()` always returns an inactive pointer and `begin_frame` returns 0.
- **Pointer image.** Page: the chosen set, size and hot spot in `TF.set('cursor')`, and the player's processed image in the browser's storage of the page. Unknown or damaged values fall back to the first bundled set. Native: `TAGFORCE_CURSOR` (a bundled name or a PNG path), `TAGFORCE_CURSOR_HOT=x,y`, `TAGFORCE_CURSOR_SIZE`.
- **Portability.** The port files compile as GNU89 and GNU99, 32-bit x86 and wasm32, because CI builds `kernel.c` and the window files as GNU89. Atomics use the `__atomic` builtins that GCC and Clang share. No blocking lock, because the browser's main thread must not wait.
- **Matching build.** All game-side code is inside `#ifndef __MWERKS__`. No structure of the game changes size or layout.

## 6. Function and interface contracts

Common to all: no allocation, no blocking, no logging in the normal path, no failure that leaves partial state. "Game thread" is the thread that calls `pad_update`. Existing contracts of `web_set_pad`, `host_buttons`, `pad_get`, `menu_update` and every `duel_*` and `dk_*` function stay unchanged.

### 6.1 Pointer service (`include/host_pointer.h`)

| Function | Contract |
|---|---|
| `int host_pointer_map(int px, int py, int win_w, int win_h, int *x, int *y)` | Pure. Maps window pixels to game pixels with the rectangle of `host_present`. Returns 1 inside the picture. Returns 0 outside or when a size is not positive, and leaves the outputs untouched. Any thread. Tests: P01, P02 |
| `void host_pointer_post_move(int px, int py, int win_w, int win_h)` | Queues a position. Producer thread only. Tests: P03, P05 |
| `void host_pointer_post_button(int button, int down)` | `button` is one `HOST_POINTER_*` bit; other values are ignored. A repeated down or up is ignored. Producer thread only. Tests: P03, P04 |
| `void host_pointer_post_wheel(int steps)` | Adds whole steps; the host keeps fractions. Producer thread only. Tests: P05 |
| `void host_pointer_post_leave(void)` | Pointer outside, all buttons up, no click reported. Producer thread only. Tests: P06 |
| `void host_pointer_enable(int on)` | Turning off empties the queue at the next frame. Any thread. Tests: P07 |
| `unsigned int host_pointer_begin_frame(unsigned int pad_buttons, unsigned int cancel, unsigned int now_ms)` | Drains the queue into the snapshot and advances the ownership claims. A nonzero `pad_buttons` clears `active`. Returns `cancel` for one frame when right went down inside the picture and nobody owns it, otherwise 0. Time is a parameter so that tests are deterministic. Game thread, once per pad peek. Tests: P03 to P09 |
| `unsigned int host_pointer_movie_frame(unsigned int accept, unsigned int now_ms)` | Runs in place of a frame during a movie. Returns `accept` when left is held or was clicked, otherwise 0, and leaves no edge in the snapshot. Game thread. Tests: suite `pad` |
| `void host_pointer_script(const char *text)` | Plays the text of `TAGFORCE_POINTER` (section 6.4) instead of the real mouse; null or empty restores it. The text is borrowed. Reports malformed entries once. Game thread, before the first frame. Tests: H03 |
| `const HostPointer *host_pointer(void)` | Current snapshot, never null. Game thread. Tests: P03 |
| `int host_pointer_take(unsigned int what)` | Returns 1 and clears the edge if `what` (`HOST_POINTER_LEFT`, `_RIGHT`, `_MIDDLE`, `_WHEEL`, `_LEFT_UP`) is pending in this frame, otherwise 0. Game thread. Tests: P08 |
| `void host_pointer_own(unsigned int what)` | Claims a button until the end of the next frame. Game thread. Tests: P09 |
| `int host_pointer_in(int x, int y, int w, int h)` | 1 when active, inside, and in the half-open rectangle. Zero or negative sizes contain nothing. Tests: P10 |
| `int host_pointer_grid(int x, int y, int cell_w, int cell_h, int cols, int rows)` | Index (row-major) of the cell under the pointer, or -1. Lists are grids with one column. Tests: P10 |
| `void host_pointer_hint(int state)` | Reports the state of what is under the pointer in this frame, one of `HOST_HINT_*`. The highest priority wins; other values are ignored. Resets to normal at each frame. Game thread. Tests: P11 |
| `int host_pointer_shown(void)` | Last complete frame's state, or `HOST_HINT_HIDDEN` while the pad is in use or the mouse is off. Lock-free, any thread. Tests: P11 |
| `void host_pointer_zone(int screen, int id, int x, int y, int w, int h)` | Called while drawing: the thing `id` (0 or more) of `screen` is in this rectangle. Kept for the next frame, and for two more when nothing is drawn. The last one drawn is on top. Holds 256 per frame; more are ignored. Game thread. Tests: P12 |
| `int host_pointer_zone_at(int screen)` | The `id` under the active pointer, or -1. A thing of another screen on top hides those below. Game thread. Tests: P12 |
| `int host_pointer_zone_place(int screen, int id, int *x, int *y, int *w, int *h)` | The rectangle of a thing in the last drawn frame, for sliders. Returns 0 and writes nothing when it was not drawn. Game thread. Tests: P12 |
| `int ehf_frame_box(void *ehf, int frame, int base, int box[4])` in `include/host_ehf.h`, `src/BOOT/ehf.c` | Rectangle (x, y, w, h) in game pixels of what an animation shows at `frame` and not, or differently, at `base`; `base` -1 means everything. Invisible parts and masks do not count. Returns 0 and writes nothing for frames that do not exist, no difference, or more than 512 parts. The animation goes on where it was. Slow: call it once and keep the result. Game thread. Tests: suite `ehf` |
| `int host_pointer_advance(void)` | For text windows: takes a left press anywhere in the picture. Tests: P08 |

### 6.2 Room map (`include/host_pointer_path.h`, pure, game thread)

| Function | Contract |
|---|---|
| `void host_path_project(const float player[3], const float point[3], float out[2])` | Formula of section 4.4. Tests: F01 |
| `int host_path_pick(const HostPathMap *map, const float player[3], float sx, float sy)` | Cell under the pixel as an index of the window, or -1. `HostPathMap` is a window of at most 64 x 64 cells: its origin in the room, its counts, a byte per cell (0 blocked, 1 free, 2 exit) and the borrowed vertex grid with its row width. Rejects null data and larger windows with -1. Tests: F02, F03 |
| `int host_path_find(const HostPathMap *map, int from, const int *goals, int n_goals, unsigned short *path, int capacity)` | Length of the shortest path to the nearest goal, 0 when already there, -1 when there is none, the input is invalid, or the path exceeds `capacity`. Neighbor order is fixed, so equal inputs give equal paths. Uses one static work area: not reentrant. Tests: F04 to F07 |
| `int host_path_nearest(const HostPathMap *map, int from, int goal)` | The cell reachable from `from` that is closest to `goal`, ties to the lower index; `from` itself when nothing is closer. Used for blocked cells and for the legs of a long walk. Tests: F13 |

### 6.3 Duel picking (`include/host_pointer_duel.h`, pure, game thread)

| Function | Contract |
|---|---|
| `int host_duel_project(const float mvp[16], const float p[3], float out[2])` | Pixel of a point, with the viewport constants of the action window. Returns 0 for a point behind the camera (`w <= 0`). Tests: D01 |
| `int host_duel_pick(const float mvp[16], const HostDuelTarget *t, int n, float x, float y)` | Index of the front-most target whose projected card quad holds the pixel, or -1. A target has a position, a rotation quaternion, a layer (hand before field) and the caller's location. Ties go to the lower index. Tests: D02 to D04 |

### 6.4 Host and tool entry points

| Interface | Contract |
|---|---|
| `web_pointer_move(px, py, w, h)`, `web_pointer_button(b, down)`, `web_pointer_wheel(steps)`, `web_pointer_leave()`, `web_pointer_enable(on)`, `web_pointer_hint()` | Exported to the page. Forward to the service from the browser's main thread, which is the only producer. `web_pointer_hint` returns `host_pointer_shown()`; the page reads it once per animation frame and changes the CSS cursor only when it differs. Tests: H01, H02 |
| `TF.cursor` in the page: `sets()`, `use(name, size)`, `install(file, hot)`, `remove()` | `install` returns a promise and rejects with a readable reason for a wrong type, size or damaged image, leaving the current pointer in place. Tests: C02 to C05 |
| `host_cursor_load(const char *spec, int size, HostCursor *out)` in `platform/pc/cursor.c` | Loads a bundled set or a PNG for the native hosts. Returns 0 and leaves `out` empty on failure; the caller keeps the system arrow. The caller frees with `host_cursor_free`. Tests: C06 |
| `TAGFORCE_POINTER="poll:x,y:buttons[:polls][:wheel],..."` | Scripted pointer in game pixels, with the semantics of `TAGFORCE_PAD`. A malformed entry is skipped with one warning. When set, host events are ignored. Tests: H03 |
| `tools/wasm_drive.py --mouse "x,y[,left\|right\|double\|wheel±n];..."` | Moves and clicks in game pixels through real browser events. Tests: H04 |

### 6.5 Adapter rules

Every adapter in `src/` follows the same contract, checked in review:

1. Guarded by `#ifndef __MWERKS__`, placed where the function reads the pad, in at most a few lines that call a static helper.
2. Runs only when the screen would accept the pad in that frame.
3. Hover changes a cursor only when `active && moved`, and plays the game's cursor sound only when the entry changed.
4. Takes the edge before acting. Acts by calling the function the pad path calls.
5. Never writes duel state, card lists or save data directly.
6. Reports a place with `host_pointer_zone` where the thing is drawn, when the screen has its own drawing code. In a test the real drawing code makes the places.
7. Calls `host_pointer_hint` for the target under the pointer, also when nothing is pressed.
8. Honors the game's own input switches: `MenuWidget.no_input` and `MenuWidget.pad`, `dd_input_on()`, `dd_no_input`, `field_player.lock`, `dkv.busy`.

**`MenuWidget` (W02-A)** is the central one. It mirrors the geometry of `menu_draw`, including `center`, `item_x`, `item_y`, horizontal lists, `rows` and `scroll`, the arrows and the four button sets. Hover sets the cursor or the button, a left press on an enabled entry follows the accept branch, and a disabled entry plays the refusal sound. The wheel moves `scroll` and never accepts. Widgets with `draw_all` receive no list handling, because their rows are not where the fields say: their modules bring their own adapter. `menu_draw` draws no buttons for them either, so the widget gives them no mouse at all.

## 7. Error handling and logging

Diagnostics use the host's existing `fprintf(stderr, ...)` traces, at most once per run for each code. None contains card, save or player data.

| Code | Severity | When | Recovery |
|---|---|---|---|
| `POINTER_OVERFLOW` | WARN | A button event did not fit the queue | All buttons released, input continues |
| `POINTER_SCRIPT` | WARN | Malformed `TAGFORCE_POINTER` entry | Entry skipped |
| `POINTER_IMAGE` | WARN | The pointer image is missing, too large or damaged | Previous pointer, or the system arrow |
| `POINTER_DUEL_CAMERA` | WARN | Matrices missing or not finite | Picking off until the next valid frame |

`TAGFORCE_POINTER_TRACE=1` prints the picked target and the action taken, for development only. In a duel it prints the location, never the identity of a hidden card.

## 8. Test and acceptance plan

`python3 tests/pointer/run.py <suite>` is delivered by W01-A. It compiles the listed C files with GCC as 32-bit GNU89, the reference target of the port, with stubs that abort when an unexpected game function is called. This is the approach of `tests/game-duel/build.py`. Fixtures are synthetic: no disc is needed. A missing compiler is reported as *not run*, never as passed. CI runs all suites.

| Tests | Prove | Counterexample that must fail |
|---|---|---|
| P01, P02 | Mapping at 1x, 4K, tall, wide and one-pixel windows; bars are outside | Scaling by the window instead of the picture |
| P03, P04 | Press and release inside one frame give one click; repeated downs are ignored | Sampling the button level only |
| P05 | Moves merge; the wheel clamps; overflow resyncs | Dropping a release |
| P06, P07 | Leaving, focus loss and disabling release without a click | A button stuck down |
| P08, P09 | One edge, one consumer; an ownership claim expires | A second layer acts on the same click |
| P10 | Half-open edges, empty rectangles, grid bounds | An off-by-one at the right edge |
| P11 | Hint priority, reset at each frame, hidden with the pad | A state that sticks after the target is gone |
| P12 | Zones: the last drawn frame counts, the top one wins, another screen covers, a frame without drawing keeps them for a moment, the limit | A zone that stays after its screen is gone |
| C01 to C06 | Every bundled set has all states, valid sizes and hot spots inside the image; wrong type, too large, damaged and SVG files are refused; hot spots scale with the size; the choice survives a reload; the arrow appears when loading fails | Accepting a file by its extension |
| H01 to H04 | Page, SDL and X11 events reach the service; scripts are deterministic; density scaling | Using CSS pixels as canvas pixels |
| M01 to M06 | Widget: every entry and button hit at its drawn place, for vertical, horizontal, centered, scrolled and disabled cases; empty space does nothing; a resting pointer leaves the pad in charge | Ignoring `scroll`; accepting on empty space |
| T01 | Every text window advances once per click and stops at choices | One click skipping two pages |
| F01 to F07 | Projection against a reference camera; overlapping heights; walls, diagonals, exits, unreachable goals, capacity, windows at the edge of a room | A path cutting a corner or crossing an exit |
| F08 to F13 | Follower: runs with two calls per frame, cancels on each condition, replans once, interacts once; long walks take legs that always get closer | Overshoot when running; a repeated talk; walking back and forth between two dead ends |
| D01 to D04 | Projection equal to the action window's anchor; overlap in the hand; rotated cards; points behind the camera | Field picked through a hand card |
| D05 to D10 | Field mode: hover, act, single target, right click per engine mode, tutorial filter, input off | Right click ending a phase |
| K01 to K08 | Deck: hit test per layout, drag threshold, each destination, full and forbidden cases, undo, wheel bounds | A move that bypasses a limit |
| S01 onward | Other screens: one test per state that reads the pad | A state reachable by mouse with no way out |

**Per-function coverage.** Each task's handoff maps every new production function, static helpers included, to a test in its suite.

**Regression.** For each touched module, `make MODULE=<module> verify` must print `ALL MATCH`. That needs the toolchain and a disc. A contributor without them says so in the handoff, and the maintainer runs it before merging. `TAGFORCE_MOUSE=0` with a recorded `TAGFORCE_PAD` run must give the same frames as the base revision.

**Runtime evidence (W07-B), with the North American disc:** the four journeys of section 1 with the mouse only, in the browser build; the same smoke route in the desktop app and the native Linux build; window sizes 960x544, 1920x1080, 1280x1024 and fullscreen at 100% and 150% density. The evidence in the repository is text only (steps, commands, results): screenshots of the game are game assets and must not be committed.

**Declared untested unless someone reports otherwise:** Windows and macOS desktop packages, touchpads with momentum scrolling, browsers other than Chromium, ad hoc play.

### Requirement coverage

| Requirement | Tasks | Tests |
|---|---|---|
| R01, R02 | W01-A, C, D, E | P01 to P05, H01, H02 |
| R03, R05, R19 | W01-A, W01-B, W02-A | P06, P07, M04, M06 |
| R04 | W02-A, W02-B | M01 to M05 |
| R06 | W02-C | T01 |
| R07, R08 | W04-A, W04-B | F01 to F13 |
| R09 | W04-B, W04-C, W04-D | S suites `field`, `campus`, `field-menus` |
| R10, R11, R13 | W05-A, W05-B | D01 to D10 |
| R12 | W05-B, W05-D | Suite `duel-phase` |
| R14 | W05-C, W05-E, W05-F | Suites `duel-prompts`, `duel-list`, `duel-panels` |
| R15, R16 | W06-A, W06-B, W06-C | K01 to K08 |
| R17 | W03, W05-G, W06-D, E, F | One suite per task |
| R18 | W01-C | H01 |
| R21, R22 | W01-A, W01-G, W01-H, and every adapter task for its hints | P11, C01 to C06 |
| R20 | All | Regression gates, W07-B |

## 9. Work packages

37 tasks in seven packages. [WORKPACKAGES.csv](WORKPACKAGES.csv) holds the exact scopes, acceptance and tests.

| Package | Content |
|---|---|
| W01 | Pointer service, clickable places, parts of animations, pad integration, browser, SDL, X11, test driver, pointer images |
| W02 | Shared widget, card detail viewer, text windows |
| W03 | Title, shop, duel start and result, small screens |
| W04 | Room map, campus map, exploration menus |
| W05 | Duel |
| W06 | Deck editor and the three screens derived from it |
| W07 | Documentation, integration and acceptance |

- **Critical path:** W01-A, W01-B, W02-A, W06-A, W06-B, W06-D, W07-B (seven tasks). The duel chain W05-B, W05-D is one shorter and carries the most unknowns, so it should start as early as possible.
- **Parallel work:** after W01-A, the hosts (W01-C, D, E) and the pure libraries (W04-A, W05-A) are independent. After W02-A, packages W03, W04, W05 and W06 can advance side by side.
- **First playable result:** W01-A, B, C and W02-A. Every standard menu then works in the browser. W01-G adds the custom pointer.
- **Shared contract owner:** the assignee of W01-A owns `include/host_pointer.h`. A later change to it needs a design revision, because every adapter depends on it.
- **No overlapping writes:** tasks that touch the same file depend on each other. The three copies of the deck screen follow W06-B, so the behavior is settled before it is repeated.

## 10. Delivery and rollback

1. Each task merges on its own. Until its adapter exists, a screen works with keyboard and gamepad as today, and right click already cancels.
2. Until W01-G, the browser shows the normal system arrow over the game.
3. The setting defaults to on from W01-B. If a regression appears, the maintainer can change the default to off in one line without reverting tasks.
4. **Rollback.** Reverting W01-G or W01-H brings the system arrow back. Reverting an adapter task restores that screen. Reverting W01-B disconnects the whole feature, since no snapshot is ever filled.
5. No migration: only the page's settings are stored, and unknown values fall back to the defaults.

**The maintainer accepts the feature when** all tasks are accepted, every requirement has passing evidence, the four journeys were completed with the mouse only on the browser build, every touched module matches, and the remaining limitations are listed in the README.

## 11. Revision impact

**Revision of 2026-12-24, W01-B only (contract revision 2).** Found while implementing it; no behavior the player sees changes.

- **Scope.** `tests/portable-audio/scheduler_test.c` links `platform/pc/kernel.c`, so it needs stand-ins for the functions that `kernel.c` now calls. `include/host_pointer.h` gains two functions.
- **Contract.** The first version said that a blocking read begins no frame. Clicks made during a movie would then have waited in the queue and acted on the next screen. `host_pointer_movie_frame` fixes that. `host_pointer_script` moves the script of section 6.4 into the service, where it can be tested without the game.
- **Affected tasks.** W01-B directly, and through it the tasks that depend on it. None of them has been accepted or started. W01-A stays accepted: its functions are unchanged.

**Revision of 2026-12-24, clickable places.** Found while preparing the screens that do not use `MenuWidget`; no behavior the player sees changes.

- **New task W01-I.** `host_pointer_zone`, `host_pointer_zone_at` and `host_pointer_zone_place` join the pointer service. Nothing that exists changes.
- **Why.** The first version had every adapter repeat the geometry of its screen. More than 20 screens draw with their own code, so there would be more than 20 copies that can disagree with the picture.
- **Affected tasks.** The screens with their own drawing code depend on W01-I: W03-A to E, W04-C, W04-D, W05-C to F and W06-A. Their paths, acceptance and tests stay the same. W07-B depends on every task. None of them has been started.

**Revision of 2026-12-24, parts of animations.** Found while preparing the password machine; no behavior the player sees changes.

- **New task W01-J.** `ehf_frame_box` finds the place of a button that only exists inside an EHF animation. It answers Q2 and the keypad without a measure on the running game.
- **Affected tasks.** W03-D and W05-D depend on it and go to the next contract revision, and so does W07-B. The acceptance of W05-D asks for the regions found by `ehf_frame_box` instead of measured ones. None of them has been accepted or merged.

**Revision of 2026-12-24, size of the characters.** Found while implementing W04-B; no behavior the player sees changes.

- **Q1.** The plan asked for a measure on the running game. The source states the size: the quads of `fld_chr_model_quads`, `fld_chr_sprite_quad` and `fld_sprite_quad`, at 64 pixels for one unit to the side and 64 x sqrt(2/3) for one unit up, the scale of the camera in section 4.4. Two independent forms agree: the sprite is placed in pixels and the model in units, and both give the size of the cell in their picture.
- **Affected tasks.** W04-B, whose acceptance asks for the size from the drawing code, and W07-B, which checks it in the game. Both go to the next contract revision. Neither has been accepted.

**Revision of 2026-12-24, tests that build the windows (W01-H only).** `tests/pointer/x11/` and `tests/portable-audio/CMakeLists.txt` compile `platform/pc/window.c` without the rest of the port. The pointer images add a file to it, so both have to know it. W01-H goes to the next contract revision; it has not been started.

**Revision of 2026-12-24, windows of the deck screens (W06-C to W06-F).** Found while implementing W06-C.

- **Scope.** The action menu, the layout picker, the sort menu, the filter values and the word search are the same windows, drawn by the same code under other names, in the editor, the card selection, the deck swap and the deck lessons. `include/host_pointer_deck.h`, which W06-A made for the panes, gets the places of these windows once. So the four tasks may change that header.
- **Order.** W06-C comes first. A later task may add to the header and must leave the suites of the earlier ones passing.
- **Help.** The editor shows no way to its help except START. The middle button opens it (section 4.6).
- **Affected tasks.** W06-C, D, E and F go to the next contract revision. None of them has been accepted.
