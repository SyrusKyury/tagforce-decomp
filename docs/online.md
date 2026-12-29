# Duels with another player

The wireless mode of the game (Free Duel, ad hoc, two players) works over the internet in the browser port.

## Use

1. Both start the game, and open *Tools*, *Play online*; the wireless mode of Free Duel opens the same window when it looks for somebody.
2. One creates a room and tells the other the code of five letters. Without the service that passes the code on: *Without a code*, two texts that the players send each other.
3. In the game's wireless mode one is the host and the other joins, as on two consoles.

Both need the same build of the game and the same custom cards, or none: the pages compare them before they connect. The pictures are not compared, each computer draws them a little differently. When the cards differ the message names them; an older page on one side has a message of its own.
The cards need the same numbers too, and each browser gives its own (docs/game-cards.md): one player's *Download my saves* and the other one's *Restore saves* make them alike. Two new browsers with the same .zip have them alike from the start. The page has to stay in sight: a browser stops a game that is hidden.
Each of the two can find out the internet address of the other.

## How it works

| | |
|---|---|
| `src/BOOT/net_*.c`, `netsync.c`, `src/libduel_eng/duel_net.c`, `msg.c` | the game's own code, unchanged but for one call: who leads sends each operation of the duel, the other carries it out too |
| `platform/pc/adhoc.c` | `sceNetAdhoc*` and the network dialog for one other player, on a link that passes whole messages in their order (`include/host_link.h`) |
| `platform/web/web_link.c`, `platform/web/ui/lib/link.js` | that link: a WebRTC data channel. `TFLink.SERVER` is a public PeerJS server; it passes one offer and one answer, then nothing more |
| `platform/web/ui/features/44-online.js` | the window |

On a console a frame is never long enough to miss a record of the other. A window can stand still, so `adhoc.c` keeps each message of a duel until `duel_net_recv` has looked at it.
The game sends one message of a duel in five frames, and loses those of an effect that makes more than 32 at once. The port has its own queue (`netsync.c`): 1024 messages, one in each frame.
The blocks that both sides exchange before a duel go piece by piece, and nobody waits until the other one has seen the last: the port shows each step for a frame (`of_transfer` in `adhoc.c`). Before that a duel on a slow line did not begin once in about 16 times.

## When something stops

| | |
|---|---|
| the service closes a line while they meet | both take it up again under the same name, up to 6 times, and say once more what was not answered; the code of the room stays. The console says why it was closed |
| the time to answer is over | the game's own rule: that player loses |
| the line breaks | both pages look for each other again for 90 seconds, by the same service. Every message has a number and is kept until the other page has it, so the duel goes on where it stopped; the game sees only a pause |
| the other one's game does not run (a hidden window) | a notice after 3 seconds; after a minute the player can leave the duel. The title of the hidden page says that somebody waits |
| nobody is asked anything for a minute though both games run | the duel stands still: the same choice |
| the other one leaves or closes the page | at once |

## Tests

- `tests/game-duel/online/test_online.py`: two processes with the wireless code and the duel engine meet, exchange their blocks and play whole duels; the state is compared at every turn. With delays, with windows that stand still, with computer players and with a robot that answers as a person.
- `tests/pointer/web/online_test.py`: two pages in Chromium meet, with a small server that speaks as PeerJS.

## Known limits

- No relay (TURN): some networks, often those of phones, do not let two browsers connect directly.
