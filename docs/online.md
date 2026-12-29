# Duels with another player

The wireless mode of the game (Free Duel, ad hoc, two players) works over the internet in the browser port.

## Use

1. Both start the game, and open *Tools*, *Play online*; the wireless mode of Free Duel opens the same window when it looks for somebody.
2. One creates a room and tells the other the code of five letters. Without the service that passes the code on: *Without a code*, two texts that the players send each other.
3. In the game's wireless mode one is the host and the other joins, as on two consoles.

Both need the same build of the game and the same custom cards, or none: the pages compare them before they connect. The page has to stay in sight: a browser stops a game that is hidden.
Each of the two can find out the internet address of the other.

## How it works

| | |
|---|---|
| `src/BOOT/net_*.c`, `netsync.c`, `src/libduel_eng/duel_net.c`, `msg.c` | the game's own code, unchanged but for one call: who leads sends each operation of the duel, the other carries it out too |
| `platform/pc/adhoc.c` | `sceNetAdhoc*` and the network dialog for one other player, on a link that passes whole messages in their order (`include/host_link.h`) |
| `platform/web/web_link.c`, `platform/web/ui/lib/link.js` | that link: a WebRTC data channel. `TFLink.SERVER` is a public PeerJS server; it passes one offer and one answer, then nothing more |
| `platform/web/ui/features/44-online.js` | the window |

On a console a frame is never long enough to miss a record of the other. A window can stand still, so `adhoc.c` keeps each message of a duel until `duel_net_recv` has looked at it.

## Tests

- `tests/game-duel/online/test_online.py`: two processes with the wireless code and the duel engine meet, exchange their blocks and play whole duels; the state is compared at every turn. With delays, with windows that stand still, with computer players and with a robot that answers as a person.
- `tests/pointer/web/online_test.py`: two pages in Chromium meet, with a small server that speaks as PeerJS.

## Known limits

- A duel can stand still when an effect of a custom card makes the other player Summon in the Battle Phase: one of about 120 duels with cards made by chance (`random_cards.js` 155, duel 157, `person`).
- No relay (TURN): some networks, often those of phones, do not let two browsers connect directly.
