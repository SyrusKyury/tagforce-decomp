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
start = "auto"               # by itself, while the player walks around; or "talk", in place of what `who` would say; or "partner", when the player asks `who`, a character of a patch, to be his partner
who = 2                      # with "talk": number of a character, 2 to 151, or the id of one of a patch
parts = [1]                  # of the story; without it all
from = "06-15"               # first and last day: after it the event is lost
to = "06-20"
at = "08:00"                 # quarters of an hour; without them all day
until = "12:00"
happens = "once"             # or "again", "must": see below
days = "week"                # Monday to Saturday; "sunday"; "all"
room = 9                     # only in this room
area = [12, 7, 15, 9]        # and, when it begins by itself, only where the player steps: first x and z, last x and z of its cells
calendar = false             # not in the calendar of the game (the PDA); without this it is
any = true                   # one of the conditions is enough; without this all have to hold

[[condition]]                # without `step`: the event needs it to begin
is = "friendship"            # see below
who = 2
least = 3                    # a level for each 1000 points, 1 to 9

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
second = 9                   # a Tag Duel: the second opponent, with second_deck
partner = 3                  # who duels beside the player, with partner_deck; without it the partner he has in the story, and with none he duels alone
again = true                 # it has to be won: after a lost or a drawn one comes the block lost, and the same duel again
lost = "lost"

[[step]]
block = "won"
kind = "card"                # number = 4007, or id = "custom.card"; count = 1 to 3
number = 4007
```

## Conditions

Of the event itself, or of a step: `kind = "if"`, `when = "gate"`, `yes` and `no` the blocks (both can be left out), `any = true` when one is enough. Its conditions have `step = "gate"`. Afterwards the scene goes on, as after a question.

| `is` | |
|---|---|
| `friendship` | `who`, `least`, `most`: 1 to 9 |
| `story` | `who`, `least`, `most`: his level in the game, 1 + how many scenes of his own the player has been through |
| `event` | `event` = the id of another one, `result` = "seen", "won", "lost", "answer 1" to "answer 5" (to its first question); without it "seen" |
| `won`, `lost` | `who`, `least`, `most`: duels won or lost against him |
| `rank-won` | `rank` = "red", "yellow", "blue" or "teacher", `least`, `most`: duels won against all of them together |
| `style`, `worn` | `style` = the id of something the player can wear (docs/styles.md): it is unlocked; he wears it |
| `partner`, `known` | `who`: he goes around with the player; the player knows his name |
| `sandwich` | `sandwich` = 1 to 50, `least`, `most`: how many of it he has |
| `money`, `medals`, `card` | `least`, `most`: DP, the medals of the second part of the story; the card has `number` or `id` |
| `date`, `time` | `from` and `to`; `at`, `until`, or both |
| `chance` | `percent`, 1 to 99; only in a step |

`not = true` turns each of them round. The main story of the game goes by days, so what has happened in it is a `date`. Older files have `friend`, `friendship`, `after`, `result` and `not` at the top; they still count, and the editor writes them as conditions.

## How often

| `happens` | |
|---|---|
| `once` (One shot), also without it | After it the day goes on as if it had never been there |
| `again` (Continuous) | As long as its days and hours last: each time the player comes into the room, steps into the area again or talks to him |
| `must` (Mandatory) | Until it has happened the clock stands still and the next day does not come. It waits for its first hour: who goes to bed or waits for a later hour comes to that hour instead, and is told which event comes first |

One that has to happen holds nothing while its conditions do not hold, when its room is closed that day, or when the one to talk to is nowhere. The scenes of the game's own story come before it.

## The map of the island

An exclamation mark stands on the arrow of each place where an event waits that has not happened yet, and beside the room in the list of the academy. Nobody has one over his head. `mark = false` leaves it out. One that begins anywhere has none there.

## Listening in the editor

*Listen* at a music step plays a file of the author, or a track of the game when the author has given his disc with *Add your disc* (a disc given before this was there has to be given once more). The scene that is played on the page has its music too. The tracks are in `snd/psp_snddat.bin`; `TFDisc.readTracks` finds them by the list of sounds in the program. They are ATRAC3+, which no browser plays, so `tools/at3_build.py` builds the decoder of FFmpeg as a module of 140 KB when the site is made; FFmpeg's sources and the module are not in this repository. Its output was compared with FFmpeg's own on two files of the PPSSPP project: the same to 4 parts in 10 million.

## Music of the author

`file` names an MP3, OGG, M4A, WAV or FLAC in the folder `music` beside `event.toml`: small letters, digits and `-`, 8 MB at most; the first six minutes play, again and again. The page turns it into `music.bin` when the patch is installed (`platform/web/ui/lib/music.js`), `platform/pc/music.c` plays it at the volume of the music in the options.

## Where people are

While an event with a `room` waits (its days, hours and conditions hold and it has not happened) those with a `place` in it stand there, in the first cell it gives them, and nowhere else; the map of the island shows them there too. Those who only speak in it are in no room. Who has to be talked to stays where he is unless he has a `place`.

While a scene of an event runs nobody has a bubble over his head (`fld_fx_draw`).

## The calendar

The day is marked in the calendar of the PDA and the name of the event stands below it: on each day when it lasts up to a week, else on the first one. Where the game has an event of its own both names are seen, one after the other. That calendar has May to August.

When such a day begins the name stands under the date on the black screen too, up to three names, and the date stays one second longer (`host_date_events`, `src/libfield/f_date.c`).

## Steps

Others: `music` (`track` = 1 to 23, one of the game, `file` = "battle.mp3", a file of the folder `music` beside event.toml, or `to` = "silence" or "room"; it goes on after a duel, and at the end the room has its own again), `tell` (`say`, a text without a speaker), `style` (`style` = the id of something to wear, docs/styles.md; it is his from then on, `wear = true`: he puts it on at once), `money` (`amount` DP), `friendship` (`who`, `points`; both can be less than 0), `leave` (the figures go).
| `take` | `number` or `id` of a card, or `sandwich` = 1 to 50, and `count`: the player loses them. Ask with `if` whether he has them |
| `join` | `who` goes around with the player from now on; nothing happens when somebody does already |

People on the map, in an event with a `room`. The player is the character 0; x and z are cells:

| `kind` | |
|---|---|
| `place` | `who`, `x`, `z`, `dir`: he stands there. He comes when he is not in the room, and goes away at the end of the scene |
| `walk` | `who`, `x`, `z`: he walks there, around walls and people. `run = true`; `meanwhile = true`: the scene goes on while he walks |
| `turn` | `who`, and `dir` or `to` = another character |
| `gone` | `who` goes away |
| `wait` | `seconds`, 0.1 to 20; without them until everybody has arrived |
| `fade` | `to` = "dark" or "light", `seconds`. It gets light again by itself at the end |
| `shake` | `seconds`, `strength` 1 to 4 |
| `room` | `room` = number: the scene goes on in another room. The steps `place`, `turn`, `gone` and `music` right after it happen before it is seen. Or `to` = "map": the scene ends and the player is on the map of the island; the last step of its block |
| `picture` | `file` = "sea.jpg", a PNG or JPG in the folder `pictures` beside event.toml, over the whole screen and behind those who speak; or `to` = "none". It goes by itself before a duel, in another room and at the end. 480 x 272 are seen, what is too wide or too high is cut off; 60 pictures at most |

`dir` is 1 down left, 3 up left, 5 up right, 7 down right on the screen: people of the map have no pictures for the others. After a duel the room is loaded again, and who was on the map is put back where he was.

With the disc the people are drawn as the game draws them on the map (`TFDisc.sprite`): one sheet for each of the main characters, a head and a body in some colours for the students of page 3; a character of the player looks like the one he is `like`. Without it they are small figures that show where they look.
The line of a walk goes around walls, furniture and people, as in the game; it is red when there is no way: then he goes straight through.

At the left of the editor *The scene in short* has a row for each step: a click goes to it, and it can be dragged to another place, also into an answer. The plus between two steps puts one there.

In the editor, *The map* shows the room (with the author's disc; without it a floor of cells) and the people as they stand after the chosen step. Drag somebody from the list onto it, drag him on it to move him, or to make him walk when *A drag on the map* says so, press *Turn*, or drag the cells where the event begins.
Each of these is a step of the scene, which can be changed, copied and dragged to another place.

- A duel ends its block: what comes after it is in `won`, `lost` and `draw`. Up to 10 duels.
- An event happens once in a part of the story, if `happens` does not say otherwise. The part that follows begins without what was done in the one before, as with the talks of the game.
- When more than one fits, the first of the patches begins; the next one comes right after it.
- Somebody who speaks is known by name from then on.
- A deck with `parts = []` is played only in events.
- A morning with a scene of the game's own comes first, and so do its chapters and days off.
- Not here yet: videos.

## How

- `platform/web/ui/lib/events.js` writes each scene in the **instructions of the game's own scripts** (`src/libstory/s_vm.c`, 10 bytes each) into `events.bin`. `platform/pc/events.c` reads it; its first comment is the format. It allows only the instructions
  that the page writes and follows every block to its end before an event can begin.
- `st_event_start` (`s_ev.c`) begins one in place of a talk, `st_field_walk` (`s_mode.c`) by itself. Texts come from the file through `vm_text`; while a scene of the player runs, numbers mean the characters themselves (`host_speaker`).
- New instructions `0xC3FC` to `0xC3FE` are the condition of a step (`host_event_branch`); `host_event_value` (`s_ev.c`) says what a condition looks at. `host_event_on_day` is asked by `src/libfield/f_pdapage.c`.
- `host_event_clock` (`s_ev.c`) is asked by `st_fld_setup`, through which all time goes, and gives the hour at which the clock has to stop; `st_after_free` does not send the player to bed then. `HOST_OP_ROOM` is `host_scene_room` in `s_mode.c`. Pictures: `platform/web/ui/lib/pictures.js` makes `pictures.bin`, `platform/pc/pictures.c` reads one when it is shown, and `src/libfield/f_pict.c`, which shows those of the game, draws it.
- After a duel the game keeps one of three numbers and begins the script it names. Those from 60000 on are of events: 32 for each.
- New instructions: `0xC3F6` gives the opponent a deck (`host_duel_deck`); `0xC3F7` to `0xC3FB` move people (`include/host_events.h`). `host_stage_op` (`src/libstory/s_fldset.c`) asks the map for it with a command of its own, and `include/host_stage_field.h`, a part of
  `src/libfield/f_npc.c`, does it: a walk is a path found by `host_path_find`, the code of the click to walk.
- An `area` is asked while the player walks (`host_event_step`, from `fld_scene_input`); the walk then ends with the kind `HOST_WALK_EVENT`.
- **The save** does not change: each of the 150 characters has three bytes there that the game never uses (`StoryChrSave.pad8d`). The first one of number n is that of event n: seen, won, lost, and the first answer. An event keeps its number; it is given to another only when all 150 are taken.
- The expressions are a table in `libfield.prx` (`field_anim_frames`); `TFDisc.readPoses` finds it by the names of the files behind it.

## Tests

`python3 -m unittest discover -s tests/game-events`: what a patch may say, and the game's own code with a file the page makes. `tests/deck-builder/page_check.py` makes and plays events in the editor, `tests/game-characters/page_check.py` installs one.
