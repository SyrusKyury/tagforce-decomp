# Roadmap

What is planned beyond the work in progress. Items here are **planned, not started**, unless they say otherwise: no date, no
owner, no promise.
To work on one, open a claim issue as described in [COLLABORATION.md](COLLABORATION.md). The state of the current phase
(the custom card engine) is on the progress page, built from [duel-engine/BACKLOG.csv](duel-engine/BACKLOG.csv).

The same list feeds the progress page ([site/roadmap.json](../site/roadmap.json)).

## Next

### Mouse support
**Done.** Menus, the field map, duels, the deck editor and the lessons can be played with the mouse, in the browser, the
desktop app and the native Linux build. The keyboard and gamepad bindings stay as they are. What each button does is in the
[README](../README.md#mouse); the design, the tasks and their reports are in [features/F335](features/F335/FEATURE.md). It was
played in the browser; the desktop app, native Linux and macOS have no report yet. Multiplayer over ad hoc is not part of it.

### Drag and drop in the deck editor
**Done**, with the mouse support: cards are dragged between the collection, the main deck, the side deck and the extra deck, onto a list
or its tab. The same works in the card selection and in the side deck between duels.

### Booster packs and passwords for your own cards
**Built, not yet played in the game.** Packs made in the card editor are sold on a second page of the shop, cards can have a password, and a card can be one that has to be found.
How to use them is in [game-cards.md](game-cards.md#booster-packs-and-passwords); the design and the reports are in [features/F434](features/F434/FEATURE.md). A picture of your own on
the pack is still missing.

### Card editor: effects that never miss the timing
**Built, not yet played in the game.** An effect the player may refuse can miss its timing, as in the original game: when something else happens after the event, the game says so and the effect is gone.
One that has to happen never does. Missing is the third kind, "If ... you can": a box *Never misses the timing* beside *The player may choose not to*, with "If" in place of
"When" in the card's text, and a line in the editor that says what each choice means.

### Card editor: until the end of the damage step
**Built, not yet played in the game.** A duration beside *until the end of the turn* and *until the end of the next turn*, for example to negate the effects of Spells and Traps only for one battle. What an opponent
cannot *activate* during a battle can already be made with *As long as it is face-up* and the condition *A monster battles now*.

### The window of the game as a desktop application
**Being designed**, no work before the design is agreed. A menu bar that is always there and never covers the game, with menus that open downwards and show every entry, check marks and
keys, and a status line. No title bar with window buttons. With it:
- the speeds are called *Normal*, *Fast*, *Faster* and *Extreme*;
- *Unlock all cards*, after a warning that the save changes for good and an offer to download a copy first;
- buttons on the screen (directions, the four symbols, L, R, Start, Select), for touch and mouse.

### Resolution changing
The game can be rendered at a resolution of your choice, up to 1080p (1920×1088 internal), instead of the PSP's 480×272.
Plan: [resolution.md](resolution.md).
The native build already has `TAGFORCE_RENDER_SCALE` (see the README); this item makes it available from the page and
the desktop app, and covers what breaks above the original size (UI scaling, texture packs made for higher resolutions,
frame cost in the browser).

### Multiple languages
Support for any number of languages, with the language picked automatically from the browser (`navigator.languages`) and
changeable from the page. It starts with the page and the desktop app (menus, options, messages), with each language in
its own data file so adding one needs no code. Translating the game's own text is a separate question: it comes from the
user's disc, so it would work as a patch applied locally, like the texture packs, and nothing translated is shipped here.
