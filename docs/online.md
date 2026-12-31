# Duels with another player

The wireless mode of the game (Free Duel, ad hoc, two players) works over the internet in the browser port.

## Use

1. Both start the game, and open *Online*, *Play online*; the wireless mode of Free Duel opens the same window when it looks for somebody.
2. One creates a room and tells the other the code of five letters. Without the service that passes the code on: *Without a code*, two texts that the players send each other.
3. In the game's wireless mode one is the host and the other joins, as on two consoles.

Both need the same build of the game and the same custom cards, or none: the pages compare them before they connect. The pictures are not compared, each computer draws them a little differently. When the cards differ the message names them; an older page on one side has a message of its own.
The cards need the same numbers too, and each browser gives its own (docs/game-cards.md): one player's *Download my saves* and the other one's *Restore saves* make them alike. Two new browsers with the same .zip have them alike from the start. The page has to stay in sight: a browser stops a game that is hidden.
Each of the two can find out the internet address of the other.

Two computers on one network: one runs `TAGFORCE_BIND=0.0.0.0 make wasm-serve` and both open the page from it. That server then passes the messages on itself (`tools/meet.py`): neither the service nor a direct way between the two browsers is needed, and the console says *the server of this page passes the messages on*.

## How it works

| | |
|---|---|
| `src/BOOT/net_*.c`, `netsync.c`, `src/libduel_eng/duel_net.c`, `msg.c` | the game's own code, unchanged but for one call: who leads sends each operation of the duel, the other carries it out too |
| `platform/pc/adhoc.c` | `sceNetAdhoc*` and the network dialog for one other player, on a link that passes whole messages in their order (`include/host_link.h`) |
| `platform/web/web_link.c`, `platform/web/ui/lib/link.js` | that link: a WebRTC data channel. `TFLink.SERVER` is a public PeerJS server; it passes one offer and one answer, then nothing more |
| `tools/meet.py` | the same link through the server of `make wasm-serve`, when both pages come from it; the page tries that first |
| `platform/web/ui/features/44-online.js` | the window |

The game puts one message of a duel into its record for five frames, trusts that no frame of the other side is long enough to miss it, and loses those of an effect that makes more than 32 at once.
In the port the messages of a duel have a queue of their own (`host_duel_send`, `host_duel_next` in `adhoc.c`): each has a number, is taken only in its turn, and is said again when the other side does not have it. The records only carry the clocks.
The engine goes on within a frame while it only talks to the other side (`duel_0884D874`): otherwise each command costs the slower computer a frame more.
The blocks that both sides exchange before a duel go piece by piece, and nobody waits until the other one has seen the last: the port shows each step for a frame (`of_step` in `adhoc.c`). Before that a duel on a slow line did not begin once in about 16 times.
Two consoles run at the same speed, two computers do not. The game's screens before a duel wait for a state of the other side at one moment, which the quicker computer had already left: the slower one waited for ever. In the port it is enough that both were there once (`dmgr_janken.c`), and every step of these screens stays for a frame.

## When something stops

| | |
|---|---|
| the service closes a line while they meet | both take it up again under the same name, up to 6 times, and say once more what was not answered; the code of the room stays. The console says why it was closed |
| the time to answer is over | the game's own rule: that player loses |
| the line breaks | both pages look for each other again for 90 seconds, by the same service. Every message has a number and is kept until the other page has it, so the duel goes on where it stopped; the game sees only a pause |
| the other one's game does not run (a hidden window) | a notice after 3 seconds; after a minute the player can leave the duel. The title of the hidden page says that somebody waits |
| nobody is asked anything for a minute though both games run | the duel stands still: the same choice |
| the other one leaves or closes the page | at once |

The console says more, for a report: at each turn how long it took and with what (scenes here, waiting for the other side, choosing), and, when nothing moves for 15 seconds, the state of the duel and its last messages (`platform/pc/online_watch.c`). A report needs the console of both players.

## Tests

- `tests/game-duel/online/test_online.py`: two processes with the wireless code and the duel engine meet, exchange their blocks and play whole duels; the state is compared at every turn. With delays, with windows that stand still, with computer players and with a robot that answers as a person.
- `tests/game-duel/online/start_test.c`: the game's screens from rock-paper-scissors to the duel, on two computers of which one is up to ten times slower, with a slow line, other loading times and frames that hang.
- `tests/pointer/web/online_test.py`: two pages in Chromium meet, with a small server that speaks as PeerJS.

## Known limits

- No relay (TURN): some networks, often those of phones, do not let two browsers connect directly.
