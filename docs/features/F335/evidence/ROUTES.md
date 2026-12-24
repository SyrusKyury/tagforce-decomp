# What to try on the running game (F335-W07-B)

The tests without the disc are done; this is the rest. Write a date, a build and *ok* or what happened behind each line, in a file beside this one.
Text only: pictures of the game do not belong in the repository.

Build the current `main` (`python3 tools/wasm_link.py`, `make wasm-serve`). Put the keyboard away: use only the mouse.

## 1. Story day

1. NEW GAME, the name, the dialogue: each click shows the whole page or the next one, never two pages.
2. In a room, click a free place behind a table: the character walks around it. Double click: it runs.
3. Click a person far away: the character goes there and the menu opens. Right click: they talk. Click the face and the feet: both work.
   The tips beside the pointer say so; look at them also on an exit, a door and the PDA in the corner, and click the PDA.
4. Click a door, then a place on the campus map. A closed place refuses.
5. Right click: the action menu. PDA: calendar, mails, options. Change a volume and leave with the right button: it is kept.
6. Shop: the first click on a pack selects it, the second buys. Bought cards: sort, mark, read one.
7. Save.

## 2. Duel

1. Rock-paper-scissors and who goes first: is the choice under the pointer the one that is taken?
2. Rest on cards in the hand and on both sides of the field: the card under the pointer is the one described, also with cards in defense position.
3. Summon with a tribute, set a card, use an effect with a target, answer a chain question. Hold the left button where the game looks for a held one.
4. **Click each phase on the panel of the duel.** Click it also in the window of the game (right click, phases). A phase that is not allowed asks.
5. Attack a monster, attack directly.
6. The middle button during a question shows the field. The graveyard opens, and its list sorts and filters.
7. The mouse works on the field from every camera. If a line `POINTER_DUEL_CAMERA` is in the console, write down when.
8. **The banner at the end goes away with a left click**, and the result pages turn.

## 3. Pointer

1. *Controls > Pointer*: each set, each size, your own image and its point. Reload: the choice is kept.
2. It changes over something to click, over something refused, and while a card is dragged. It hides when a key is pressed.
3. *Mouse* off: the game behaves as without this feature. On again.

## 4. Deck

1. Right click adds and removes a card. Drag one to the side deck, to a tab, and beside the lists. A fourth copy is refused.
2. Tabs, the three icons, the wheel, the scroll bar, in more than one layout.
3. Double click: each entry of the menu once, undo last. The middle button opens the help.
4. Leave with too few cards, then save a good deck.
5. **The recipe viewer from the PDA shows its cards** (black before #412).
6. The side deck between two duels of a match. A card rental or the conversion machine.

## 5. Lessons

1. One duel lesson and **each deck building lesson from beginning to end**. Write down where you do not know what to click.
2. In each: something that the lesson does not ask for is refused, and the right button asks whether to leave.

## 6. Small screens

Password machine (each key), album (turn pages, open a card near each corner), limit list, duel records, list of duelists, lab, card viewer.

## 7. Other builds and sizes

- The browser at 960x544, 1920x1080, 1280x1024 and fullscreen, at 100% and 150%: click the corners of a menu entry.
- The desktop app and the native Linux build (`TAGFORCE_HOST_BACKEND=sdl` as well): title, one room, one duel.

## 8. Commands

- `make MODULE=<module> verify` prints `ALL MATCH` for: BOOT libcardalbum libcharalist libconv_machine libdeck libdeck_swap libdeck_tutorial libduel_draw libduel_mgr libduelrecord libfield liblabo liblimitlist libpassword librecipe_viewer libselect_card libshop libtitle libtutorial libtutoriallist 
- The same `TAGFORCE_PAD` run with `TAGFORCE_MOUSE=0` on this build and on 9a186e9 gives the same frames.
