# F433: Choose the rendering resolution, in a Graphics menu

The page and the desktop app get a *Graphics* menu: the size the game is drawn at, and everything of the *Textures* menu.

- Request: [#433](https://github.com/SyrusKyury/tagforce-decomp/issues/433). Design issue: [#438](https://github.com/SyrusKyury/tagforce-decomp/issues/438). Design lead: SyrusKyury, with an LLM.
- Tested revision: `be0036d`. The source was read. **The game was not run** for this design.
- Work packages: [WORKPACKAGES.csv](WORKPACKAGES.csv). An earlier plan with more background: [resolution.md](../../resolution.md).

Claims about existing behavior are marked **[O]** observed in the source at the tested revision, **[I]** inferred from it, **[M]** reported by the maintainer from the running game, or **[U]** unknown.

## 1. Product intent

**Before the game.** The player opens *Graphics*, picks a size, opens the disc and plays at that size. The choice stays for the next time.

**During the game.** The player picks another size. The page says that it needs a reload and that what is not saved is lost, and reloads only after a click on *Reload now*.

**Fast-forward.** At 1920×1088 a speed of 4× is clearly faster than 1×.

**Goals:** a choice in the menu; no black screen on a weak device; fast-forward that works at each size.

**Non-goals:** a change of size without a reload, other aspect ratios, sharper text of the game, filters. Text is a request of its own: the letters live in a picture of the size of the PSP.

## 2. Requirements

| ID | Requirement | Observable acceptance |
|---|---|---|
| R01 | Menu | One menu *Graphics* with *Resolution* at the top and all entries of *Textures* below. The menu *Textures* is gone |
| R02 | Sizes | 480×272, 960×544, 1440×816, 1920×1088. Without a choice 960×544, as today. The choice is remembered, also in the desktop app |
| R03 | Reload | A change during the game asks first. Nothing reloads by itself |
| R04 | Weak device | When a size cannot be created, the game goes on at the next smaller one. The page says which size is used and remembers that one. When the graphics card drops the game, the page says so instead of staying black |
| R05 | Fast-forward | Above 1× a frame that will not be shown is not drawn. About 60 frames per second are shown, as today |
| R06 | Nothing is lost | Pictures that the game makes for later use are always drawn. At 1× every frame is drawn, as today |
| R07 | Same picture | What the game reads back from the screen has the size of the PSP at every setting |

## 3. Existing system and evidence

- **[O]** `ge_rs` (`platform/pc/ge.c`) multiplies the size of every frame buffer. It is read once, from `TAGFORCE_RENDER_SCALE`, else 2.
- **[O]** The page hands variables to the game through `Module.webEnv`, today only from the address.
- **[O]** `fbo_get` creates a buffer of 512×512 times the scale and does not look at errors. At 4× one takes 32 MB.
- **[O]** `display_frame` shows about one frame every 15.5 ms in fast-forward, but `prim` has drawn all of them.
- **[M]** At 4× the game works, lags on the maintainer's computer, and fast-forward has almost no effect.
- **[I]** At 4× speed three of four frames are drawn for nothing. Drawing is what costs more at a larger size, so leaving them out gives most of the speed back.
- **[O]** What the CPU reads back goes through a copy of the size of the PSP (`fb_read_bind`). At 3× it takes the middle of each pixel, at 4× the mean of the four in the middle.
- **[I]** That is the place where the PSP itself takes the color, so R07 needs no change.
- **[U]** The cost in numbers, and whether a screen of the game shows a buffer again that it has drawn only once. The record of W02-A gives the numbers.

## 4. Strategy and architectural decisions

| Question | Rejected | Chosen |
|---|---|---|
| Change the size | While the game runs: every buffer and the canvas would change under it | At the next start, with a question |
| What to leave out in fast-forward | Whole lists: the game waits for their signals and reads what they leave behind | Only the drawing (`prim`) into a buffer that is shown on the screen |
| Which frames | One of every *n*: uneven when the computer cannot keep up | Those that end before the next picture is due |
| Pictures the game keeps | Leave them out as well: a card would stay empty | Always drawn: their buffer is never one of the screen |
| Device too weak | An error message only | The next smaller size, with what was drawn so far |

**Risk:** a screen that copies the picture of the frame before gets, in fast-forward, one that is a few hundredths of a second older. `TAGFORCE_DRAW_ALL=1` draws everything again, to compare.

## 5. Data model and compatibility

`localStorage`: `tf.resolution`, 1 to 4, nothing until the first choice. A value in the address (`?env=TAGFORCE_RENDER_SCALE=`) wins. The native Linux build keeps its variable. Saves do not change.

## 6. Function and interface contracts

| Function | Contract | Tests |
|---|---|---|
| `frame_unseen(now, last_shown, frame_time, speed)` | 1 when the frame that begins now ends less than 15.5 ms after the last one shown, and the speed is above 1 | S01 |
| `prim` | Moves its addresses on as before; draws nothing when the frame is unseen and its buffer is one of the screen | S02 |
| `display_frame` | Shows only frames that were drawn | S02 |
| `scale_down(void)` | The next smaller scale: every buffer again, with its picture. 0 when it is 1 already | S03 |
| `web_render_scale(void)` | The scale in use; 0 when the graphics card has dropped the game | S03, S04 |
| `ui/features/40-graphics.js` | The menu. Puts `TAGFORCE_RENDER_SCALE` into `Module.webEnv` before the game starts | S04 |

## 7. Error handling and logging

- A size that is too large: one line in the log and one in the status of the page.
- A dropped graphics card: the page keeps the next smaller size for the next start and asks for a reload.

## 8. Test and acceptance plan

| ID | Test | Wrong versions it must reject |
|---|---|---|
| S01 | Simulated clocks at speeds 1, 2, 4, 8, with a fast and a slow computer | frames left out at 1×; more or fewer than about 60 shown per second |
| S02 | `ge.c` with a recorded GL and display lists: what is drawn, shown, and where the addresses end | a picture for later left out; a frame shown that was not drawn; addresses that stay behind |
| S03 | The same GL refusing a size: the scale goes down, buffers and pictures are there | stops at the first refusal; a picture lost |
| S04 | The page in a browser: menu, choice before and during the game, address, smaller size | reload without a question; the address loses |

**With the game (W02-A):** title, a room, a duel with a Summon, the card information and the deck editor at each size, with frames per second at 1× and 4×; a texture pack at 4×.

## 9. Work packages

The renderer first, then the menu that offers the sizes, then the record.

## 10. Delivery and rollback

The player goes back to 960×544 in the menu. The two code tasks can be reverted one by one, the menu first. The maintainer accepts the feature with the record of W02-A.
