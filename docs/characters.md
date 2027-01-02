# Characters of the player

New duelists in the .zip of the card editor, with the cards, booster packs and decks they go with, for the three pages of the list of duelists:

| Page | He has |
|---|---|
| 1 | what page 2 has, friendship, sandwiches he likes or not, and a table of dialogues |
| 2 | what page 3 has, a big figure and a text on his page of the list |
| 3 | portrait, timetable, phrases, videos, decks |

## Use

1. Add your disc to the editor (*Add your disc*, at the end of the page): the rooms and the people of the game are seen then. Without it a room is a floor of cells, and what is a wall is not known.
2. In the editor, *New character*: name, dormitory (or *Other*), pictures, days and timetable. In *Where he is* each line is an hour: choose the room, and put him on its map with the mouse. A click on him turns him.
3. *New deck* in the list of characters. Without a deck he plays that of the one who lends what he has not, and is not in Free Duel.
4. Download the patch and install it in the game's page. *Rename* in the list of patches changes the name of the .zip.

```toml
id = "custom.kai"           # characters/kai/character.toml, and portrait.png or .jpg beside it; figure.png or .jpg for pages 1 and 2
name = "Kai"                # 1 to 20 characters
page = 1                    # 1, 2 or 3
rank = "blue"               # red, yellow, blue, teacher, other
like = 50                   # a student or teacher of page 3 (game_lists.txt): lends what the character has not of his own, see below
open = true                 # in Free Duel from the start; else after you beat him in the story
parts = [1, 2]              # of the story; without it all
from = "06-15"              # his first day on the map, "05-01" to "12-31"
to = "09-10"                # his last one
talk = ["Hello."]           # what he says, see below; all of these can be left out
challenge = ["Let's duel!"]
profile = "He came by sea." # pages 1 and 2: up to 900 characters
loves = ["I love this!"]    # page 1: what he says to a sandwich of this group

[sandwiches]                # page 1, by number, 1 to 50; one that is not here he likes
50 = "favourite"            # favourite, loves, enjoys, likes, soso, dislikes, hates
10 = "loves"

[[line]]                    # the table of dialogues, up to 900
say = "Sit with me!"
moment = "talk"             # any of the lists below; without it, talk
friendship = [4, 8]         # lowest and highest, 1 to 9
name = "Canteen"            # only for people
room = 9
parts = [1]
from = "06-01"
to = "06-30"                # each of these can be left out: then it holds always
worn = "game.ra-yellow"     # while the player wears this (docs/styles.md)
after = "custom.party"      # an event of the player (docs/events.md) that is over, with result = "won" and so on, or not = true

[[place]]
from = "08:00"              # a quarter of an hour from 05:45 to 23:45, until the next line
days = "week"               # Monday to Saturday; "sunday"; "all"
name = "Canteen"            # only for people
room = 9                    # room, x, z, dir; without them he is nowhere
x = 12
z = 7
dir = 3
walk = 2                    # how many cells he walks around; without it he stands
say = ["Hungry?", "Hi {player}!"]   # what he says there, one of them by chance
```

A deck is his with `character = "custom.kai"` (docs/recipes.md). On days that no deck of his has, he plays the one added last.

## Changing a character of the game

*Edit existing character* in the editor lists those of the game with their faces. The form opens for the chosen one: his pictures and his videos can be changed, the rest is seen and locked. What is left empty stays as the game has it.
The file itself can say more, and the editor keeps what it says:

```toml
id = "custom.jay"
changes = true
like = 2                    # who changes: 2 to 151, not one of the 26 free numbers
like_name = "Jaden Yuki"    # only for people
name = "Jay"                # the same as like_name: his own name stays, in every language
talk = ["Get your game on!"]
```

- Name, portrait, phrases, places, days, parts and videos for all; `profile` and the big figure up to number 40 (the others have none). `page`, `rank`, `open`, `sandwiches` and what he says to a sandwich stay his own.
  The big figure replaces all of his. His name changes where the game asks for it (lists, duels, the tags of the texts), not where a text has it written out.
- **The scenes of the story win.** The talks of ordinary days have the numbers 1 to 11 in the timetables of the disc; at hours with a higher one he stays where the game has him and says what it wrote.
  At hours when the game has him nowhere he can be put on the map if his scripts have an ordinary talk: not 137 and above, and in parts 2 and 3 not 11-18, 20, 23, 27-29, 34, 35 and 40.
- The six with an errand (see below) keep their words.
- His decks are recipes for his number (docs/recipes.md). With two changes to one character the patch installed last holds.
- In `characters.bin` it is a record with flag 2 under his own number. `host_character` is 0 for him, so he counts as one of the game everywhere; `host_character_changed` is 1.

## His own pictures

Beside `character.toml`, all of them optional, also for a changed character of the game. What he has of his own is always used; only what is missing is that of `like`: the figure on the map, the model and the voice in the scenes of a duel, the phrases.
A video takes the place of a scene, *Every other scene* that of all without one. The form lists what is his and what is lent (*What the game shows of him*).

| File | Size in pixels | |
|---|---|---|
| `portrait.png` or `.jpg` | a square: 40 x 40, best 320 x 320 | his face: lists, duels, the choice of a partner and the map of the island. The portraits of older patches (higher than wide, 51 x 84) still work: the square of 40 x 40 at (5, 13) of them is used |
| `map.png` | 357 x 336, best 1428 x 1344 | his walking figure, for every page |
| `figure.png` or `.jpg` | 256 x 256, best 1024 x 1024 | the big figure of the talks, pages 1 and 2: his normal face. It fills x 112 to 368 and y 16 to 272 of the screen; the window of the words covers it from line 194 on |
| `figure-happy.png`, `-angry`, `-sad`, `-surprised`, `-worried`, `-determined`, `-laughing`, `-hurt` | as `figure.png` | the same figure with an expression, one picture each. A step `say` of an event chooses one by its number (`face` = 2 to 9 in this order); for one that is missing `figure.png` is seen |
| `figure-page.png` or `.jpg` | as `figure.png` | the figure of his page in the list of duelists. Without it that page shows `figure.png` |

`map.png` is a sheet: 7 cells in a row, he stands and six steps of his walk, and 4 rows: he looks down left, up left, up right, down right. A cell is 51 x 84 dots in the game; larger ones of the same shape are made small. With the first two rows alone the others are seen in a mirror.
One single drawing (higher than wide) works too: he bobs while he walks. *Template* in the editor gives a sheet with a small figure for each cell, *Example from your disc* that of the one who lends what is missing.

Each picture has a *Template*. That of the big figure has lines for the top of the hair, the eyes, the mouth and the chin, and the part that the window covers. With your disc the lines are the middle values of all bust-ups of the game, and their shapes lie under them (`TFLooks.measure`);
without it they are an estimate. *Template from his big figure* is his own figure at the right place, to paint another face on it.

The sizes above are those the game counts with, not the limit of what is seen. A larger picture is shown up to three times (walking figures, outfits) or four times as large (faces, figures, expressions): `looks.bin` has it as a PNG beside the small one, `platform/pc/sharp.c` reads it when it is drawn
for the first time, and `ge.c` puts it in the place of the small one with the same coordinates (`include/host_sharp.h`). A look put together from pieces is made three times as large too; the pieces of the game in it keep their dots.

`platform/web/ui/lib/looks.js` makes `looks.bin`, `platform/pc/looks.c` reads a picture when somebody is seen; `host_chr_draw` (`src/libfield/f_chrdraw.c`) draws the figure of the map, `host_figure` (`f_bustup.c`) the expressions.

## On the screen of the game

The editor shows the phrase under the cursor in a window as large as that of the game, with his big figure and as many pages as the game makes of it (`game_view.js`; lines from `fmsg_paginate`, letters from
`platform/pc/font.c`). The frame of the window is plainer than the real one. With your disc, a character of the game can stand in his place, to compare the size. He is only shown, never put into the `.zip`.
The form of a card shows the panel of a duel in the same way, and how many lines of its text are seen at once.

## On the map of the island

The faces of the characters of page 1 of the author who are somewhere now stand under the arrow of that place, after the marks the game has for its own friends, and beside the room in the list of the academy: up to five in one place (`host_people_bg`, `include/host_mark_field.h`).
Those of pages 2 and 3 are never marked there, one without a face of his own is not, and neither is the partner.

## The rooms

`duel/release/browser-solo/room_view.js` reads a room of the author's disc (`field/map/bg_*.ehp`) and draws it with WebGL: the model (`TGMS`, `src/BOOT/tms.c`: materials, triangles and strips, 24 bytes a corner), its pictures (`GIM`), and the height map (`.hmp`, `FieldMap`: cells of half a unit, which
can be walked on, and how high they are). The view is that of the game (`fcam_view`: from 4, 4, 4, parallel, 64 pixels a unit), the light that of the day. Doors, things that move and people are not drawn. The rooms are read once and kept in the browser, each by itself; nothing of them is in the `.zip`.

In the editor the parts of a character are at the left, as those of a card: *Who he is*, *Where he is*, *What he says*, *Table of dialogues*, *Sandwiches*, *Videos*.

## What he says

Lists of phrases, up to 200 characters each; one of the list is said by chance, and `{player}` becomes the player's name. The game breaks lines and pages by itself.
A phrase can begin with his expression: `"{happy} Hello!"`, with the words of the files above (`{angry}`, `{sad}`...). That holds in every list, in `say` of a `[[place]]` or a `[[line]]` and in `[team]`. Without one he has the normal face; without a picture for it too.
In the editor the expression stands beside each phrase, and the phrase is shown with it.

| | |
|---|---|
| `first` | the first time you meet, in place of "My name is..." |
| `say` in a `[[place]]` | when you talk to him while that line of the timetable holds |
| `talk` | when you talk to him and the line has none |
| `partner` | when you ask him to be your partner |
| `joined` | some duel you for that first: when you beat them |
| `gift` | when you offer him a card, or a sandwich he does not take: pages 2 and 3 take none |
| `favourite`, `loves`, `enjoys`, `likes`, `soso`, `dislikes`, `hates` | page 1: you gave him a sandwich of this group |
| `challenge` | when you ask him for a duel |
| `accept`, `refuse` | in the second part of the story he names a number of medals: your yes and your no |
| `beaten`, `won`, `draw` | after the duel: you beat him, he beat you, nobody won |

The scripts are still those of the one who lends what he has not: they keep the questions, the duel and what the game itself says. `host_talk_words` (`src/libstory/s_ev.c`) puts his phrase in place of the first thing the
other one would say in that moment and leaves out the rest of it. A moment without a phrase is as the other one says it. Three things always stay: what stands right before a question, how many medals he wants, and
that you have none. `host_events` gives him the talk, the refusal of a present and the duel at every hour, also while the other one is nowhere. The Deck Recipe that he gives after a lost duel is his own.

Six students and teachers have an errand in the story, which would come along with their talks (45, 46, 58, 59, 60, 85): the editor does not offer them. 41 and 112 say nothing in the second part; there the next number speaks.

Of the phrases that hold now the game takes those that fit best, and one of them by chance: one that follows an event (`after`) or looks at what the player wears (`worn`), a phrase of the timetable, then one for this room, then one for this friendship, then one for these days, then the lists.

*Fill what is empty with ready phrases* writes general ones where there is nothing. The table takes rows of a spreadsheet: friendship, place, period, moment, phrase.

## How he becomes the partner

In the first part of the story the player can ask him to be his partner. Without a `[[way]]` he answers as the one who lends what he has not.

```toml
[team]                      # all of it can be left out
join = "all"                # all the ways are needed; "one": the player chooses one of them, 4 at most
asks = "Bring me a dragon." # before he gets something, or before the choice
missing = "Not yet."        # he lacks something
duel = "Let's see."         # before the duel;  lost: when the player loses it;  yes: when he is the partner

[[way]]                     # up to 8
kind = "card"               # number or id, count; keep = true: he only has to show it
number = 4007
name = "Blue-Eyes White Dragon"   # only for people
```

| `kind` | |
|---|---|
| `card` | above |
| `sandwich` | `sandwich` = 1 to 50, `count` |
| `money` | `amount` in DP |
| `duel` | the player has to beat him |
| `question` | `ask`, `answers` (2 to 5), `right` = the number of the right one, `wrong` = what he says to the others |
| `friendship`, `won` | `least`: the level, or the duels won against him |
| `event` | `event` = the id of an event that has happened, with `result` as in docs/events.md |

What he gets is taken last, when all has gone well. `TFEvents.ofCharacter` makes an event of it (`start = "partner"`), which takes one of the 150 places; for anything else write that event yourself.
In the game `host_talk_answer` (`src/libstory/s_ev.c`) goes on with its script when the second answer of his talk is chosen and the player is alone.

## Friendship

Page 1, in the first part of the story. A level for each 1000 points, 1 to 9. A sandwich gives 1000, 500, 250, 100 or 50 points, or takes 50 or 500; a duel you win 300, 150 or 50, by your Life Points, one you lose 5.
The gains are those of the main characters' own scripts below level 9. Theirs stop at each level until a scene of the story has passed; he has no such scenes and goes on. The bar in the list of duelists shows the points.

He is never "the best friend" of the story's scenes, which are written for the characters of the game (`deck_find_best_slot`).

## Videos in a duel

`scene-NAME.clip` in his folder takes the place of a scene where the game shows him, over the whole screen and with its sound. The editor makes them of any video the browser plays (5 seconds at most). NAME:

| | |
|---|---|
| `start` | the duel begins |
| `draw` | his turn: he draws |
| `summon` | he Summons a monster face-up |
| `activate` | he plays a Spell, a Trap or an effect; once when the game would say the same card twice |
| `attack` | he attacks |
| `damage` | he takes damage |
| `win`, `lose` | the end |
| `other` | every scene without a video of its own: Setting a card, paying Life Points, a draw game... |

Without one for the scene and without `other` the one who lends what he has not is seen. They are switched off with the videos of the cards, and where the game's own scenes are off.

## What he borrows

Model, moves and voice in the scenes of a duel without a video, figure on the map, the words he has no phrase for, and how the talk scripts go are those of `like`.
Name, dormitory (`other` is the group 6 of the game's own lists), portrait, days, places, decks, record and friendship are his own.

## How

- **26 numbers.** `charmap_table` (`src/BOOT/wstr.c`) has 26 characters without a rank, which no list shows: 47-49, 89-101, 108, 116, 122, 124, 128, 130, 132-135. The save has a place for each. A number belongs to an id
  for good, and is given to another only when all are taken.
- `platform/web/ui/lib/characters.js` makes `characters.bin`; `platform/pc/characters.c` reads it, and its first comment is the format. A wrong character is left out alone.
- `charmap_lookup` and `charmap_lookup3` answer with the face and the voice of the lender: the duel, the map and the lists ask them for everything else. `HOST_PORTRAIT` draws the picture in the four functions that draw one.
- `src/libstory/s_msg.c` loads the tables and words of the lender; `st_chr_update` puts his own place over them; `host_speaker` (`s_idmap.c`) makes the number of the lender mean him while his words run.
- `host_befriend` (`src/libstory/s_ev.c`) gives the points. `libstory` names his figure to `libfield` as `HOST_FIGURE` + his number, and `src/libfield/f_bustup.c` draws the picture where a bust-up would be; `src/libcharalist` does the same on his page.
- A room holds 32 people. From 28 on, characters of the player stay out of it.
- `host_scene_video` (`src/libduel_mgr/dmgr_event.c`) puts a video in the queue of scenes in place of one of his; `clips.bin` has them with those of the cards, under 0x8000 + his number.

The files of the disc agree: in both parts of the story these 26 have a timetable without a room.

## Tests

`python3 -m unittest discover -s tests/game-characters` runs the game's own code with a file the page makes. `python3 tests/game-characters/page_check.py` saves places and installs a character in Chromium;
`tests/deck-builder/page_check.py` makes one in the editor.
