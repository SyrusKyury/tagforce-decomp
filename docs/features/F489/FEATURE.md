# F489: Save and Next day in the menu while walking around

The menu that opens while walking around (the PDA) gets two rows: *Save* and *Next day*.

- Request: [#489](https://github.com/SyrusKyury/tagforce-decomp/issues/489). Design issue: [#490](https://github.com/SyrusKyury/tagforce-decomp/issues/490). Design lead: SyrusKyury, with an LLM.
- Tested revision: `00c0835`. The source was read. **The game was not run** for this design.
- Work packages: [WORKPACKAGES.csv](WORKPACKAGES.csv).

**Revision of 2026-12-25.** After the first version the maintainer asked for the rows in the other menu: the one that opens on the map with the accept button (talk, bag, PDA...), not the PDA. The PDA is again as in the game. *Save* and *Next day* stand before the last row of that menu. *Next day* asks with the question window of the bed, and is dim where R06 says so. In the sections below, "the menu" is now that one, `fld_sctab_*` in `src/libfield/f_hud.c`; what is said about the rows of the PDA (section 3, the room and the pictures in section 4, `fpda_ask` and the results of `fcal_update` in section 6) belongs to the first version. The save in the story (S03, S04) did not change. S01 and S02 are `tests/pointer/map-menu/`.

Claims about existing behavior are marked **[O]** observed in the source at the tested revision, **[I]** inferred from it, or **[U]** unknown.

## 1. Product intent

**Save.** In any room the player opens the menu and picks *Save*. The game's own save screen opens. Afterwards the player is in the same room at the same place. A game loaded from that save starts there.

**Next day.** The player picks *Next day*, answers the question of the bed with yes, and it is the next morning in the player's room.

**Goals:** no walk to the map or to the bed; nothing new in the save.

**Non-goals:** saving in a duel or in a conversation, a quick save without the screen of the game.

## 2. Requirements

| ID | Requirement | Observable acceptance |
|---|---|---|
| R01 | Rows | The menu has eight rows. *Save* and *Next day* are the sixth and the seventh; the others keep their order, texts and actions. Pad and mouse reach all of them |
| R02 | Save | It opens the save of the game (`msd_open`, operation 5) with the room, the place of the player and of the characters of this moment |
| R03 | After saving | Saved, cancelled or failed: the player is back in the room, at the same place, day and time |
| R04 | Loading | A game loaded from that save starts in that room and place |
| R05 | Next day | After the question, the same change as the bed. With no, the menu stays open and nothing changes |
| R06 | When there is no next day | Outside of the first story mode, and in the special chapters, the row is dim, and picking it plays the sound of a refusal |
| R07 | Nothing else changes | The save of the map and the bed work as before. The format of the save and the byte match of every module do not change |

## 3. Existing system and evidence

- **[O]** `fcal_draw_tabs` draws six rows of 32 pixels. Below them, at 209 pixels, is the box with the explanation. The rows unfold in 12 pictures.
- **[O]** `pda_input_menu` moves between the rows and opens a page. The last row asks and ends the walk with result 5 of `fcal_update`.
- **[O]** `fld_scene_update` turns the results of the menu into a reason, and `st_field_walk_poll` stores the places of the player and the characters and carries it out. Reason 11 is the bed: `st_fld_setup(7, 0)`, then `st_field_open`.
- **[O]** The bed opens only in the first story mode (`fld_day_part() < 2`). In a special chapter (`st_sv_alt`) the room is given by the chapter.
- **[O]** The deck editor of this menu leaves the story and comes back through `story_init`, which takes everything from the block of the save. The branch for reason 0 opens the room at the stored place.
- **[I]** So a save made at that moment, with reason 0, holds all that is needed to go on.
- **[O]** The save on the map runs while the field is loaded and starts again on the map (reason 9). The save after the ending runs with every module put away.
- **[U]** The size of `msd.ehp`, which is on the disc. The memory for the save is therefore taken with room to spare.

## 4. Strategy and architectural decisions

| Question | Rejected | Chosen |
|---|---|---|
| Room for eight rows | A second page or a list that moves: one more step for the oldest actions | Rows of 24 pixels: eight fill the place of six |
| Who saves | The field, as on the map: its memory also holds the characters | The story: it puts the field away, saves, and opens the room again, as after the deck editor |
| Memory | The heap of the story, which holds the texts | A block of its own of 1 MB, only in the port |
| Where a loaded game starts | On the map, as with the save of the map | In the room |
| Next day where there is no bed | Always allowed: a special chapter would lose its place | Dim, with a refusal |
| Pictures of the two rows | Pictures of the game that mean something else | Drawn with plain rectangles, made for this |

## 5. Data model and compatibility

Nothing new is stored. A save made here also loads in an unmodified game: reason 0 is one of its own. **[I]**

## 6. Function and interface contracts

All under `#ifndef __MWERKS__`.

| Function | Contract | Tests |
|---|---|---|
| `include/host_menu.h` | The numbers of the rows, the results 6 *Save* and 7 *Next day* of `fcal_update`, reason 23 *Save* of the walk, and the English names and explanations | S01 |
| `fpda_ask(text)` | The question of the last row with another text | S01, S02 |
| `host_next_day_allowed(void)` | 1 in the first story mode outside of a special chapter | S02 |
| `host_story_save_begin/_poll` | States 0x35 and 0x36 of the story: field away, reason 0, save screen, room again | S03, S04 |

## 7. Error handling and logging

- No memory for the save: the room opens again. The save on the storage is not touched.
- The messages of a failed save are those of the game.

## 8. Test and acceptance plan

| ID | Test | Wrong versions it must reject |
|---|---|---|
| S01 | The menu with pad and mouse: eight rows, each with its action; explanation and unfolding | the last row opens another page; seven rows |
| S02 | *Next day*: question, yes, no; dim in the other modes and in a special chapter | no question; allowed everywhere |
| S03 | *Save* in the story: order of field away, reason, save, room; each result of the save | another reason; the save before the places are stored |
| S04 | The save cannot open | the story stops |

Existing suites: `python3 tests/pointer/run.py --all --require`, with the tests that look at six rows brought up to date.

**With the game (W02-A):** save in a room, load, look at place and characters; next day in the morning and in the evening; both once in each story mode.

## 9. Work packages

One task for the code, then the record.

## 10. Delivery and rollback

The project reverts W01-A. Saves need nothing. The maintainer accepts the feature with the record of W02-A.
