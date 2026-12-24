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
