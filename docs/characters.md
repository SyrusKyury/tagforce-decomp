# Characters of the player

New duelists in the .zip of the card editor, with the cards, booster packs and decks they go with. For now those of **page 3** of the list (students and teachers).

## Use

1. In the game, walk to where he should stand and look where he should look: *Tools*, *Save this place*, and a name. The list is under it; *Export places* makes a file for another browser.
2. In the editor, *New character*: name, portrait, dormitory, the student or teacher he is like, his days and his timetable. The saved places are there by themselves: both pages are on one site.
3. *New deck* in the list of characters. Without a deck he plays that of the student he is like, and is not in Free Duel.
4. Download the patch and install it in the game's page. *Rename* in the list of patches changes the name of the .zip.

```toml
id = "custom.kai"           # characters/kai/character.toml, and portrait.png or portrait.jpg beside it
name = "Kai"                # 1 to 20 characters
page = 3
rank = "blue"               # red, yellow, blue, teacher
like = 50                   # the number of a student or teacher of page 3 (game_lists.txt)
open = true                 # in Free Duel from the start; else after you beat him in the story
parts = [1, 2]              # of the story; without it all
from = "06-15"              # his first day on the map, "05-01" to "12-31"
to = "09-10"                # his last one
talk = ["Hello."]           # what he says, see below; all of these can be left out
challenge = ["Let's duel!"]

[[place]]
from = "08:00"              # a quarter of an hour from 05:45 to 23:45, until the next line
days = "week"               # Monday to Saturday; "sunday"; "all"
name = "Canteen"            # only for people
room = 9                    # room, x, z, dir as the game saved them; without them he is nowhere
x = 12
z = 7
dir = 3
walk = 2                    # how many cells he walks around; without it he stands
say = ["Hungry?", "Hi {player}!"]   # what he says there, one of them by chance
```

A deck is his with `character = "custom.kai"` (docs/recipes.md). On days that no deck of his has, he plays the one added last.

## What he says

Lists of phrases, up to 200 characters each; one of the list is said by chance, and `{player}` becomes the player's name. The game breaks lines and pages by itself.

| | |
|---|---|
| `say` in a `[[place]]` | when you talk to him while that line of the timetable holds |
| `talk` | when you talk to him and the line has none |
| `gift` | when you give him an item or a card |
| `challenge`, then `accept` or `refuse` | when you ask him for a duel, and after the first or another answer to the question of the script |
| `beaten`, `won` | after the duel: you beat him, he beat you |

The scripts are still those of the student he is like: they keep the questions, the duel, the presents and what the game itself says. `host_talk_words` (`src/libstory/s_ev.c`) puts his phrase in place of the first
thing the other one would say in that moment and leaves out the rest of it. A moment without a phrase is as the other one says it.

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

Without one for the scene and without `other` the student he is like is seen. They are switched off with the videos of the cards, and where the game's own scenes are off.

## What he borrows

Model, moves and voice in the scenes of a duel without a video, figure on the map, the words he has no phrase for, and the presents and friendship of the talk scripts are those of `like`. While the other one is nowhere he talks as at another hour of the day.
Name, dormitory, portrait, days, places, decks, record and friendship are his own.

## How

- **26 numbers.** `charmap_table` (`src/BOOT/wstr.c`) has 26 characters without a rank, which no list shows: 47-49, 89-101, 108, 116, 122, 124, 128, 130, 132-135. The save has a place for each. A number belongs to an id
  for good, and is given to another only when all are taken.
- `platform/web/ui/lib/characters.js` makes `characters.bin`; `platform/pc/characters.c` reads it, and its first comment is the format. A wrong character is left out alone.
- `charmap_lookup` and `charmap_lookup3` answer with the face and the voice of the lender: the duel, the map and the lists ask them for everything else. `HOST_PORTRAIT` draws the picture in the four functions that draw one.
- `src/libstory/s_msg.c` loads the tables and words of the lender; `st_chr_update` puts his own place over them; `host_speaker` (`s_idmap.c`) makes the number of the lender mean him while his words run.
- A room holds 32 people. From 28 on, characters of the player stay out of it.
- `host_scene_video` (`src/libduel_mgr/dmgr_event.c`) puts a video in the queue of scenes in place of one of his; `clips.bin` has them with those of the cards, under 0x8000 + his number.

That the 26 numbers are unused is read from the code: the disc was not looked at.

## Tests

`python3 -m unittest discover -s tests/game-characters` runs the game's own code with a file the page makes. `python3 tests/game-characters/page_check.py` saves places and installs a character in Chromium;
`tests/deck-builder/page_check.py` makes one in the editor.
