# Events of the player

New scenes on some days of the story, with characters of the game and of the author, in the .zip of the card editor. They say something, ask, begin a duel, give cards, DP and friendship, and one can follow another.

## Use

1. In the editor, *New event*: when it happens at the left, the scene at the right. *Play the scene* shows it as it goes on, with the buttons of the player's choices.
2. With the author's disc (*Add your disc*) the figures of the game are drawn there with their expressions, and a duel can be with any deck that he has in the story (docs/recipes.md).
3. *Where* has the rooms of the game. With the disc the room is seen behind the scene; `room` is all that the file keeps.
4. Download the patch, install it in the game's page. The console names the events, and what one still needs.

```toml
id = "custom.meeting"        # events/meeting/event.toml
name = "First meeting"
start = "auto"               # by itself, while the player walks around; or "talk", in place of what `who` would say
who = 2                      # with "talk": number of a character, 2 to 151, or the id of one of a patch
parts = [1]                  # of the story; without it all
from = "06-15"               # first and last day: after it the event is lost
to = "06-20"
at = "08:00"                 # quarters of an hour; without them all day
until = "12:00"
days = "week"                # Monday to Saturday; "sunday"; "all"
room = 9                     # only in this room
friend = 2                   # only with this friendship, 1 to 9: a level for each 1000 points; without friend, that of `who`
friendship = [3, 9]
after = "custom.other"       # only when that one is over, and
result = "won"               # "seen", "won", "lost", "answer 1" to "answer 5" (to its first question)
not = true                   # or the other way round: not won, not that answer

[[step]]                     # the steps, one after the other; up to 400
kind = "say"
who = "custom.kai"
side = "left"                # or "right", where he stands when there are two
face = 2                     # expression, 1 to 19; each figure has some of them
say = "Hey, {player}!"       # up to 200 characters

[[step]]
kind = "ask"                 # the question is the step before
answers = ["Yes", "No"]      # 2 to 5
goes = ["yes", "no"]         # the block of each one; afterwards the scene goes on here

[[step]]
block = "yes"                # belongs to that answer
kind = "duel"
who = "custom.kai"
deck = "custom.storm"        # a deck of a patch, or of the game, 1 to 350; without it the one of that day
won = "won"                  # the block after the duel; draw = without it as lost
lost = "lost"

[[step]]
block = "won"
kind = "card"                # number = 4007, or id = "custom.card"; count = 1 to 3
number = 4007
```

Others: `tell` (`say`, a text without a speaker), `money` (`amount` DP), `friendship` (`who`, `points`; both can be less than 0), `leave` (the figures go).

- A duel ends its block: what comes after it is in `won`, `lost` and `draw`. Up to 10 duels.
- An event happens once in a part of the story. The part that follows begins without what was done in the one before, as with the talks of the game.
- When more than one fits, the first of the patches begins; the next one comes right after it.
- Somebody who speaks is known by name from then on.
- A deck with `parts = []` is played only in events.
- A morning with a scene of the game's own comes first, and so do its chapters and days off.
- Not here yet: Tag Duels, videos, the people of the map moving, music.

## How

- `platform/web/ui/lib/events.js` writes each scene in the **instructions of the game's own scripts** (`src/libstory/s_vm.c`, 10 bytes each) into `events.bin`. `platform/pc/events.c` reads it; its first comment is the format. It allows only the instructions
  that the page writes and follows every block to its end before an event can begin.
- `st_event_start` (`s_ev.c`) begins one in place of a talk, `st_field_walk` (`s_mode.c`) by itself. Texts come from the file through `vm_text`; while a scene of the player runs, numbers mean the characters themselves (`host_speaker`).
- After a duel the game keeps one of three numbers and begins the script it names. Those from 60000 on are of events: 32 for each.
- One instruction is new: `0xC3F6` gives the opponent a deck (`host_duel_deck`).
- **The save** does not change: each of the 150 characters has three bytes there that the game never uses (`StoryChrSave.pad8d`). The first one of number n is that of event n: seen, won, lost, and the first answer. An event keeps its number; it is given to another only when all 150 are taken.
- The expressions are a table in `libfield.prx` (`field_anim_frames`); `TFDisc.readPoses` finds it by the names of the files behind it.

## Tests

`python3 -m unittest discover -s tests/game-events`: what a patch may say, and the game's own code with a file the page makes. `tests/deck-builder/page_check.py` makes and plays events in the editor, `tests/game-characters/page_check.py` installs one.
