# Cards of your own in the game

The browser and desktop port of the original game can add cards made with the [card editor](duel-engine/CARD-AUTHORING.md). Status: the
code is tested with the game's own sources on a synthetic disc. The maintainer has tried a couple of cards in the game and they work; which kinds and effects was not
recorded. **Booster packs and passwords have not been seen running in the game yet.**

## Use

**TF-Patch Creator** is the name of the card editor. Its sections are *Cards*, *Decks*, *Booster Packs*, *Characters* and *Events*; at the right are *Patches* (what goes into the game: import, download, rename, your disc) and
*Test duels*. The cards can be searched, filtered and put in another order; one that is not ready is grey and says why under the pointer. Every list can be searched by writing in it.
A card open in the editor has its parts at the left, as the folders of a disk: *General*, *Summon*, *Rules* (with the counters), *Effects* with each effect below it, *Videos*, *Deck editor filters*, *Advanced*. One is open at a time, and the one with a mistake is red.

1. Build the game's page again (`python3 tools/wasm_link.py`, then `make wasm-serve`) and open it.
2. Start the game and take a copy of the saves: menu *Game*, *Download my saves*. *Restore saves* puts it back.
3. Menu *Cards*, *Install card patch*: choose the `.zip` downloaded from the editor. The console says which cards enter and why others do not.
4. Reload the page and open the disc again. The cards are in the deck editor, three copies each, before the others in the order by name. Those that
   have to be found are not there yet: see [Booster packs and passwords](#booster-packs-and-passwords).

Take the cards out of the decks before removing a patch. A deck with a card that is no longer there is not valid until it is edited.

## What works

| | |
|---|---|
| Deck editor filters | the card is found under the filters ticked in the editor |
| Monsters | yes, of the main deck, Fusion and Ritual: name, text, type, attribute, level, ATK, DEF, picture |
| Small pictures | the frame has the usual color of the kind of card: Normal, Effect, Fusion, Ritual, Spell, Trap. In it are the name, the attribute, the stars or the kind, the text, ATK and DEF, as on the game's own. A monster with a rule about its own Summon is an Effect Monster. In the lists, 22x30, they are drawn like the game's own: a larger illustration, a low name bar and duller colors |
| Ways to Summon them | all those of the editor, see *Summons* |
| Spells and Traps | with an effect from the editor's choices: Normal, Quick-Play, Ritual, Continuous, Field and Equip Spells, Normal and Counter Traps |
| Effects | those made from the editor's choices in the next table, at most 8 per card, the ways of its own to be Summoned included. The console names the others; the card enters without them. Or the effect of a card of the game, see *Borrowing* |
| Refused, with the reason | a Spell or Trap without an effect that can run; a Fusion Monster without materials; a monster that could never be Summoned |
| How many | 1600, counting every card ever installed in that browser (in one file also: 32 archetypes of your own, 128 different Tokens) |
| Shop, password machine | yes, in your own packs and with a password: see [Booster packs and passwords](#booster-packs-and-passwords) |
| Trades, card album, opponents' decks | the cards do not appear there |
| Name and text | cut at 40 and 500 characters |
| 3D background of a Field Spell | the usual field: the disc has a background only for the game's own Field Spells |

### Summons

The rules are those of the [authoring guide](duel-engine/CARD-AUTHORING.md#how-a-monster-is-summoned).

| | In the game |
|---|---|
| Normal Summon, Set, Flip Summon, Tributes | the game's own; not offered for a card with `normal = false` |
| Special Summon by an effect | the game's own; a `restricted` monster only comes back after one proper Summon (its own way, Fusion, Ritual) |
| Its own way, from the hand | *Special Summon* on the card in the hand, any number of times in your Main Phase, without a chain. It costs what an effect can cost, with *and* and *or* between more costs: life points, discards, and *Move cards*: any cards, yours or your opponent's, from any place to the Graveyard, the hand, the Deck, banished, or monsters as Tributes. *Only if* takes the conditions of effects. It can come to your opponent's field, and rule out a Normal Summon in that turn (Lava Golem). With a full field one of the cards of the cost has to leave a free zone. A card made before with a list of materials works as it did; a button turns the list into costs |
| Fusion | with your Fusion Spell or the game's Polymerization (this one follows from its code, no test plays it), which know the materials of your monsters. *One named material can be replaced*: a monster of the game that stands for a Fusion Material, as King of the Swamp, takes the place of one material that names a monster; the others have to be the right ones. Without the tick only the materials themselves. With the tick the three *Hex-Sealed Fusion* monsters bring your monster with their own effect too, when it has their attribute |
| *Can only be Fusion Summoned* | a choice for a Fusion Monster, as Elemental Hero Flame Wingman has it: no effect can Special Summon it, not even after a Fusion Summon. Its contact fusion still works, and so do effects with *Ignore the Summoning conditions*. Tested with the game's duel code, not seen in the game yet |
| Contact fusion | from the extra deck in your Main Phase, when the materials are on your field |
| Ritual | with your Ritual Spell: any Ritual Monster in the hand, Tributes of at least its level. The game's Ritual Spells bring the monster they name, not yours |

A material can also be a card of the game, by its number: menu *Cards*, *Save the list of card numbers* writes the numbers and names of your
disc into a text file once the game is running. A material named by its card has to be among the installed cards. The computer player Summons in these ways only if his deck has the
cards, and the decks of the game do not.

### Effects

An effect is chosen in the editor in the same way for every card: when it happens, a condition, a cost, luck, and up to 5 actions, one after the
other. Every place that names cards uses the same filter.

| | |
|---|---|
| **When: monsters** | Normal Summoned; Summoned in any way; flipped face-up; attacks; destroyed (by battle or by an effect), only by battle, only by an effect; sent to the Graveyard; discarded; sent from the deck to the Graveyard; leaves the field; banished; inflicts battle damage to the opponent; destroys a monster by battle; another monster is Summoned; a Spell resolves; chosen by an effect; drawn; in the Standby or End Phase of either player; once per turn in your Main Phase, or in both players' turns, from the field or from the hand; from the Graveyard in your Main Phase; as long as it is face-up |
| **When: Spells and Traps** | activated; the opponent attacks, Summons, would Summon, activates a card (Traps). Cards that stay on the field: the phases, Summons, Spells, once per turn by hand; from the Graveyard, by hand; as long as it is on the field (Continuous and Field Spells); for the monster it is equipped to |
| **Equip Spells** | *When you activate it* says who can have the card: *Equip this card to a monster*, with a filter and whose monsters, a condition, a cost, and more actions afterwards. Or a monster of the Graveyard, which is Special Summoned and gets the card. Without this effect it goes on any face-up monster. Other moments: sent to the Graveyard, destroyed, leaves the field, Standby and End Phase, by hand once per turn, from the Graveyard by hand; the equipped monster attacks, inflicts battle damage, destroys a monster. *The equipped monster* can be what an action takes, also when the card has just left. *To the monster it is equipped to* can also take control of it. If the monster is gone when the card resolves, the card goes to the Graveyard and nothing else happens |
| **Battles** | Moments: *When it battles a monster, before the damage* and *When it has battled a monster, after the damage*, also only when it attacks or is attacked, with a filter for the other monster; after the damage it works from the Graveyard too. An Equip Spell has the second for its monster. For what holds as long as the card is there: *Only if the monster it battles is…* gives ATK, DEF, rules or a change of the damage **only while the damage of that battle is calculated**, for this card, all your monsters or the equipped one; the other monster can be compared with it (a higher ATK). *Change its battle damage*: none, half, double or taken by the other player, of what the monster inflicts or of what its player takes. *Attacks at a cost*: life points or another monster. *Make it attack another monster* and *Make it a direct attack* answer an attack. The rule *Negates the effects of monsters it destroys by battle* |
| **Answers** | *In answer, when your opponent activates a card*, for a monster on the field or from the hand: it can negate the activation, as often as it can pay. For this and for *When your opponent activates a card* of a Trap or Quick-Play Spell: which card, who activates it, and only one that targets this card, or a card you control that fits a filter. A normal Trap or a Quick-Play Spell can also be activated when a card is destroyed, sent to the Graveyard, banished or returned to the hand, and when a player draws, gains life points or takes damage; for an attack or a Summon also your own. A used Spell or Trap that goes to the Graveyard is not such a moment. *When it is destroyed while it is Set* is for every Spell and Trap. The prohibition of Spells and Traps also exists for one of the two. The computer player uses these answers when it can, but not against itself |
| **Phases** | *In the Standby Phase*, *In the End Phase* and *At the end of the Battle Phase*, of your turn, the opponent's or every turn; also while the card is in the Graveyard, and a monster in the hand. *Instead of your normal draw*: the game asks, and with a yes you do not draw in that Draw Phase; one effect takes the place of the draw |
| **To stay on the field** | *As long as it is there*, with a condition: *This card is destroyed* as soon as the condition is met, without a chain. Of two cards that cannot be there together the one that came last goes. *Pay life points* and *Reveal cards of a hand* are actions, so *The player chooses one of the actions* can be "pay 500 or destroy this card" |
| **Normal Summon and Tributes** | For what holds as long as a card is there. *Normal Summon with other Tributes*: 0 to 3 or so many fewer, only some monsters as Tributes, with a condition; for the card itself while it is in the hand, or for the monsters of a hand that fit a filter; also as the only way, or not to Set it. With more than one way the game asks which. *Counts as 2 Tributes for some monsters*. *What it can be Tributed or used for*: Tribute Summons, costs and effects, Ritual Summons, Fusion Summons; only for the cards that fit a filter, or not for them, and also for nothing else. For the card itself, for monsters of the field that fit a filter, or for the monster it is equipped to; a face-down monster has no such limit. With *Soul Exchange* the chosen monster of the opponent pays the Tributes of a custom card too. *Can be Summoned only if the condition is met*: Normal Summon, Special Summon or both. *More Normal Summons* can be only for some monsters |
| **The cards used for its Summon** | The Tributes, the Fusion Materials, what a Summon of its own took: how many (a condition, or a number an amount is multiplied by), their ATK, DEF or Levels as they were (an amount), and *The cards used for its Summon* as what an action returns, banishes or Special Summons. Each time also only those that fit a filter |
| **Linked cards** | *Link them to this card*, an option of an action that takes cards: *When this card leaves the field* they are destroyed, banished, returned, or control of them goes back. The filter *Is linked to this card* finds them for the other effects of the card. Call of the Haunted is three choices: at the activation Special Summon a monster of the Graveyard, linked, destroyed with it; as long as it is there, *This card destroys itself* if there is at most 0 monster linked to it (true only after there was one). A Spellbinding Circle links the monster and has *cannot attack* for all monsters linked to it. The link ends when one of the two leaves its place |
| **Trap Monsters** | *This card becomes a monster*, for a Continuous Trap: with a type, attribute, Level, ATK and DEF. It is still a Trap, and an Effect Monster for the filters. Destroyed cards go to the Graveyard as Traps |
| **Declaring** | *Declare a Type, an attribute, a name...*, by you or by your opponent. The filter *Compared with: What was declared* finds the cards that are it, for the other actions of the effect, and for the other effects of the card as long as it is on the field. *Change the type* and *Change the attribute* can give *The declared one* |
| **Revealed cards** | *Reveal cards from the top of a Deck*, a number or until cards that fit are found, and *Reveal cards* of a hand, a Deck, or Set ones. The filter *Compared with: The cards this effect has revealed* finds them: "reveal 3, add 1 of them to the hand, put the others on the bottom" is three actions. For "draw 1 card and show it; if it is a monster..." reveal the top card, then draw. *A hand stays revealed* is for as long as the card is there |
| **Attacks and chains** | *When the opponent attacks* and *When another monster attacks* can be only for attacks on some monsters, or only for direct ones; *The monster that is attacked* is a card an action can take. *When a monster battles, during damage calculation* works on the field, from the hand and the Graveyard, and for Traps. An answer to an activation can be only for one that destroys a monster, a Spell or Trap, inflicts damage, makes you discard, Special Summons, draws or uses a Graveyard; for the cards of the game the game's lists say so. Conditions: *A monster battles now* (with *As long as it is there*: while it attacks), *Its place in the chain*; an amount can be multiplied by that place. *After a chain of 2 or more* begins when all links have resolved |
| **ATK and DEF ?** | A monster can have ? as ATK or DEF: write it, or press *ATK ?*. On the field a ? is worth 0 and an effect that holds says how much more: *Add a rule for it* begins with 1000 for each card in your hand, and every amount can take its place |
| **Numbers** | An amount can be the life points one player has more than the other, the damage or points an event is about, or the ATK, DEF or Levels of several cards together. *Change the Level* can take the Level of another card. An action can take *as many as other cards*: those discarded to pay, the monsters you control, the result of the die. *Draw until the hand has so many* |
| **When: other cards and players** | another card is destroyed, sent to the Graveyard or banished; another monster attacks; a player draws, gains life points or takes damage. For cards that are face-up on the field, at most 12 times in a turn each |
| **Caused by** | where the event comes from: your card or one of the opponent, which card (a filter), why (an effect, a cost, a Tribute, a Fusion Material, a battle), from which zone, how a monster was Summoned. *The card that did it* can be what an action takes. Moments about another card (a Summon, an activation, an attack) say which with a filter |
| **It happens** | *Now*, *In the End Phase* or *In your next Standby Phase*: for this card, the card it is about, the cards chosen before, or a player. It happens by itself then, without a chain |
| **From zone to zone** | one action, *Move cards from a zone to another*: *From* says where they are (one zone or more), *To* where they go: the hand, the Deck (shuffled, top or bottom), the Graveyard, the banished cards, the Monster Zone (a Special Summon), the Spell and Trap Zone (Set, or face-up when it stays there) or another zone of the same field. In Lua: `Action.move`. *Discard cards* is part of the effect, *Cost* is what it asks for first; the owner of the hand chooses, or you |
| **Condition** | at least or at most N cards that fit a filter, in any zones of a side; the life points of a side; the counters on the card, on the field or on one side; something has happened (this card attacked, destroyed a monster by battle, was Summoned..., a card of a player did, a player took damage, paid, gained), in this turn, the last one, since it was Summoned or in the duel; more or fewer cards or life points than the opponent; a phase and whose turn. Up to 5, joined by *and* or *or*: *and* binds more |
| **Cost** | life points (never the last ones); discard, Tribute, banish from your Graveyard or send from your field cards that fit a filter; the card itself (Tributed, discarded from the hand, banished from the Graveyard); counters on it or on the cards of the field; cards returned from your field to the hand or from your hand to the deck; cards banished from your hand or field; cards of the Deck, of its top, or from the Graveyard back to it; the card itself sent, banished or returned from the field; cards of the hand that are revealed. Up to 5, joined by *and* (all are paid) or *or* (the player chooses a way to pay). With cards the player can also pay *as many as he wants*. A card never pays twice, and a way that cannot be paid whole is not offered |
| **Luck** | a coin (it happens on heads), or a die (on a chosen result or higher). The game shows the throw |
| **Actions on a player** | damage, gain life points, draw, send cards from the top of the deck to the Graveyard. The amount can be multiplied by the number of cards that fit a filter |
| **Actions on cards** | destroy, banish, send to the Graveyard, return or add to the hand, return to the deck, Special Summon, change the battle position, turn face-down or face-up, take control, exchange control, swap ATK and DEF (also as long as the card is there), gain ATK equal to DEF or the other way round, negate their effects, put or remove counters (Spell Counters, A-Counters, and 19 other names), or all of them, equip a monster to this one, change Level, attribute or type |
| **Actions on ATK and DEF** | add or take points, become a value, double, halve; until the end of the turn, of the Damage Step (the next battle, at the latest the end of the turn), of the next turn, or while the monster stays on the field |
| **Rules** | any rule of the table below, for as long as the card is face-up or given to monsters until the end of the turn, of the next turn, or while they stay on the field |
| **Only a cost** | the action *Nothing else: only the cost*: for example discard 1 card in each of your End Phases. Without cards to pay nothing happens. For "or destroy this card" use two actions instead, send 1 card from your hand and destroy this card, with *The player chooses one of the actions*; when only one is possible it happens by itself |
| **The duel** | Tokens, end the Battle Phase, prohibitions for a player (as long as a card is there also: Summons only of some monsters, or of all but some; cards from the Deck to the hand without drawing them; banish cards), look at a hand or the top of a deck, put the top of a deck in order |
| **Only Spells and Traps** | negate the attack, the Summon, or the activation (the card is destroyed too, if you want) |
| **Which cards** | you choose 1 to 5 or *up to* 2 to 5 (after each one the game asks for another), all that fit, 1 to 5 at random, this card, the attacking or Summoned monster, the equipped monster |
| **Filter** | Monster, Spell or Trap; Normal, Effect, Fusion, Ritual; icon of a Spell or Trap; attribute; type; level range; ATK and DEF ranges; archetype; one card (write its name or number: yours, then those of the game); face-up or face-down; Attack or Defense Position; not this card; went to the Graveyard, or was banished, as a Fusion Material. *Something has happened to it*: destroyed by battle or by an effect, Special Summoned, attacked, sent to the Graveyard and others, also only this turn or only by this card; it has an Equip Card, or counters (of which kind, at least how many). For the cards an action takes also *Only the highest or the lowest* ATK, DEF or Level (the player chooses between equal ones) and *With different names*, which counted cards have too. Several archetypes, attributes, types or cards (at most 8): one of them is enough, so *Ojama, Armed Dragon* counts, or takes as a cost, any mix of the two. Different filters still have to fit all. A material of a Summon takes several archetypes, attributes and types too |
| **Targeting** | the cards that the first action chooses on the field, in a Graveyard or among the banished ones are targets: chosen at the activation, so that the other player can answer; an exact number needs that many of them. One that has left its place by then is not replaced. *It does not target* asks when the effect resolves instead. To target a card without doing anything to it yet, begin with *Choose cards for the next actions*. Cards of a hand or a Deck are never targets, nor what a later action chooses. **First the cost is paid, then the targets are chosen**: a card that was Tributed can no longer be one, and the cost offers only cards that leave enough targets |
| **Timing** | an effect that has to happen never misses its timing. With *The player may choose not to* it is "when ... you can": when something else has happened since, for example another action of the same effect, or because this card was a cost, the chance is gone, as in the game. *Never misses the timing* makes it "if ... you can" |
| **Choosing** | on the field and in the hand with the game's own cursor; in the Deck, the Graveyard, the banished cards and the Extra Deck from its list. When both are possible and the opponent has a face-down card there, the game first asks whether to choose on the field: the list would show what that card is |
| **The cards chosen before** | the next actions can use the same cards, wherever they are by then. *Choose cards for the next actions* only chooses |
| **How much** | a number, or a percentage of ATK, DEF, original ATK or DEF, or points for each Level or each counter: of this card, the monster that changes, the chosen cards, the one it is about; or of the life points of a player. What holds as long as the card is face-up can only ask for original values, Level and life points |
| **Counters** | Spell Counters only on cards that can hold them; A-Counters and the others on every face-up card. A card has at most 40 A-Counters. The game shows its own two on the card; the number of the others is added to the A-Counters in the details of the card. A cost takes them first from the card that has most. A card that leaves the field remembers its number until it comes back, so *when a monster that had counters is destroyed* and *for each counter it had* work. *Draw a card for each counter* is 1 to 5 cards for each |
| **Equip this card to a monster** | for monsters, Traps and Continuous Spells, from wherever the card is: the field, the hand, the Graveyard, right after it was destroyed. It stays there as an Equip Card and leaves with the monster. What it gives is a second effect with the moment *To the monster it is equipped to*. The moments *When the equipped monster...* are only for Spells and Traps. A monster comes back with *Special Summon* of this card |
| **Monsters as Continuous Spells** | *Put monsters in your Spell & Trap Zone*: of the field, the hand, the Deck, the Graveyard, the banished ones, or this card. There they have no effects. *Special Summon* takes monsters from there too |
| **Equip a monster** | to this one, or to the monster an earlier action has chosen; also from the Deck and the banished cards |
| **Coin or die, with a result for each action** | under *Luck*, *Each action says when it happens*: 1 to 3 coins, or a die. Each action has the results it happens on, such as *2 heads* or *2, 3, 4, 5*; one without them always happens. The effect can be used when one of them is possible. The target is chosen before the throw only by an action that always happens: *Choose cards for the next actions* first, then *the cards chosen before* |
| **Names** | *Give the name of another card*: to monsters, until the end of the turn or as long as they are on the field; the name of a card you write, or of the card chosen before. With *As long as it is face-up* the card says it of itself, on the field, in the Graveyard or both. The name replaces its own, with the archetypes of that card; the effects stay. Filters, conditions, Fusion Materials and most cards of the game that look for a name on the field ask for it |
| **Gemini** | a kind of monster, like Toon, Spirit and Union. Face-up on the field and in the Graveyard it is a Normal Monster for the filters of custom cards, and has no effects. The editor adds the effect *Normal Summon this card again*, which uses the Normal Summon of the turn; it is one of the 4 effects, and other cards can answer it as an effect. Then its effects work until it leaves the field or is turned face-down. *Make a Gemini monster an Effect Monster* does it from another card. Cards of the game see an Effect Monster |
| **Frame** | *Frame* under *General* gives a monster a red, blue or yellow one, as those of the Egyptian Gods; `frame` in `card.toml`. Only the look changes. The large card uses the frame of a Normal Monster of the disc with other colors (`platform/pc/frames.c`) |
| **Divine-Beast** | the type 21, which no card of the game has: the game draws its icon, the port gives the name. The filters by type of the game's deck editor do not list it |
| **Flip** | a monster with an effect for the moment *FLIP: when it is flipped face-up*. *Flip* under *Ability* adds that effect. In a filter *Normal, Effect, Fusion, Ritual or Flip* has *Flip*: custom monsters with such an effect, and those the game itself lists as Flip monsters. What a face-down card of the opponent is cannot be asked |
| **Zones** | *Close free zones, as long as this card is there*: 1 to 5 Monster Zones or Spell & Trap Zones of a player, first the outer ones; nobody chooses them. Only while the card is face-up and its effects are not negated. In a filter *Compared with another card* has *The column this card is in*: the cards in front of it and behind it, on both sides, also Set ones |
| **What a player cannot do** | *A player cannot...*, as long as the card is there, can be about some cards only, or about all but some: Summons (also only Tribute Summons, then a monster can still be Set), or Spells, Traps and the effects of monsters that are activated. For *not more than 2 Summons in a turn* add the condition *Something has happened*: that player has Summoned 2 in this turn. For *when this card attacks* add the condition that it battles as the attacker |
| **Only monsters of 1 type or attribute** | with *As long as it is face-up*, for one player or both. The kind stays that the player has most of, then that of the highest ATK; nobody is asked. Set monsters do not count, and others can still be Set |
| **The opponent chooses** | with *The player chooses one of the actions*: the opponent can be the one who chooses, at the activation. The computer takes the one that is worst for you |
| **Copy another monster** | *This card takes the name and effects of another monster*: one on the field, in a Graveyard or banished, or the one chosen before, until the end of the turn, of the next turn, or as long as it is on the field. Its own effects are gone meanwhile. ATK, DEF, Level, Type and picture stay; give it the ATK with *Change the ATK*, *Becomes a value*, *Original ATK of the cards chosen before*. When it leaves the field or is turned face-down it is itself again, also for what happens to it then. The monster can be one of the game or of yours. The details of the card show the name of the other |
| **A throw the card remembers** | the condition *The last throw of this card*: heads counts as 1 and tails as 0, a die as its number. It holds from the throw until the card leaves the field. An Arcana Force is three effects: *When it is Summoned*, *Nothing else: only the throw*; then two that hold as long as it is face-up, one at least 1 (heads) and one at most 0 (tails) |
| **Set this card again** | for Normal and Quick-Play Spells, Normal and Counter Traps: after its effect it is Set in its zone instead of going to the Graveyard. It cannot be activated again in that turn |
| **Damage and gains** | *Change the damage a player takes* can be about the *Life points they gain*: none, half, double, for the other player, or damage instead. Damage can be gained as life points. Points are turned round only once |
| **Give an effect to a monster** | two effects of the card. One gives: *Give monsters the effects below that are for them*, for example to *The cards chosen before* after a Special Summon, until the end of the turn, of the next turn, or as long as the monster is on the field. The other one is what it gets: tick *For the monsters this card gives it to*, then choose the moment, the condition and the actions as for a monster; *This card* is the monster that has it. So a Normal Spell can leave "when it destroys a monster by battle, draw 1 card", or "as long as your life points are 2000 or less: 500 ATK". It works on monsters of the game too, and after the Spell has gone to the Graveyard. A monster keeps the effects of the last 2 cards |
| **Ignore the Summoning conditions** | an option of *Special Summon*: any monster can come, also a Fusion or Ritual Monster or one with only a Summon of its own. It is not properly Summoned: other effects cannot bring it back later |
| **Fusion Summon** | by a Spell, a Trap or a monster. The materials come from the hand, the field, the deck or the Graveyard; they go to the Graveyard (those that are there are banished), are banished, or go back to the deck. A filter says which Fusion Monsters it can bring. A tick adds the nine of the game that no Spell can bring (XY-, XZ-, YZ- and XYZ-Dragon Cannon and the others of Chazz, and the Neos ones), with their usual materials. The next actions can use *the cards chosen before* for the new monster: a bonus, a rule, another change. *Which materials* is a filter for all of them. Under *Add*: face-up monsters of the opponent can be materials too, and a monster can ask to be one of them itself |
| **Ritual Summon** | a Ritual Spell without other choices is the game's own. Any other card, and a Ritual Spell with choices of its own, can say where the Ritual Monster is (hand, Deck, Graveyard, banished), which ones it can bring, where the materials come from and which, whether they are Tributed, banished or shuffled into the Deck, and whether their Levels are *its Level or more* or *exactly its Level*. Nobody can give a card more than needed. The next actions can use the new monster |
| **Worth more for a Ritual Summon** | with *As long as it is face-up*, but wherever the card is: it is enough alone, or it can be banished from the Graveyard as one of the materials. The first works with the game's Ritual Spells too, the second only with those of custom cards |
| **Life points** | gained, lost by damage, doubled, halved (rounded up), set |
| **Only if** | an action can ask what the chosen card, this card, or the attacking or Summoned monster is, or is not. Two actions with the same question, one with *is not*, are "if ... otherwise". A card that has left is judged by what it was. The effect itself asks under *More options* |
| **Union, Toon, Spirit** | *Ability* of a Main Deck monster. A Union gets the effect that equips it or brings it back; what it gives is an effect with the moment *To the monster it is equipped to*. A Toon needs the game's Toon World. A Spirit returns to the hand |
| **Unaffected** | by the effects of the cards a filter describes, of one side or both |
| **Instead of being destroyed** | a moment, for this monster or for others that fit a filter: the monster stays and the actions happen, once per turn, only if they can |
| **Rules of a player** | damage none, half, double or given back; more Normal Summons; hand limit; more draws. With *As long as it is face-up*, the first two also until the end of the turn |
| **How often** | under *More options*: once per turn or once per duel for all copies of the card |
| **Between actions** | one after the other; "and if you do"; or the player chooses one of them. An effect with several actions can be used only when all of them are possible, each with cards of its own: "add this card, then that one" needs both in the Deck. It does not wait for an action that depends on the one before or on a condition, that takes all that fit, or whose cards an action before it can bring; nor for one with *Only if it is possible* |
| **You can** | the game asks the person; the computer player does it when it gains something by it |

An effect for both players' turns can start in your Main Phase and answer what the opponent does: an attack, a Summon, a card. The game asks
by itself at those moments; at the others (a phase begins, your own card is activated) it asks only while you hold the confirm button, as
it does for its own cards. It does not work while damage is calculated.

The card editor plays them, see [Test duels](#test-duels).

A script written by hand in Lua works too, see [its limits](custom-card-primitives.md#scripts-written-by-hand-p22). The complete list of what an effect can do is in [custom-card-primitives.md](custom-card-primitives.md).

### Test duels

*Try* on a card, or *Run the duels*, plays whole duels in the editor's page with the duel engine of the original game: the same code (`src/libduel_eng`,
`platform/pc/cards.c`, `platform/pc/card_script.c`) as a wasm module, without a disc. Two robots do what the rules allow, by chance. The page says in how many duels a
card reached the field and was activated, reports the scripts that fail with file and line, and shows a duel in words.

- There are only your cards, the training cards that complete the deck and the Tokens of the game. What needs another card of the game cannot be tried: a borrowed effect,
  a Fusion Material by number.
- Nothing is drawn: a duel that works here can still have a wrong picture or text in the game. The computer player is not the game's either.
- The same number is the same duel, for the same cards.

`platform/lab` is the program, `tools/lab_build.py` builds it. `tests/game-duel/test_random_duels.py` plays duels with cards made by chance from everything the form
offers: every card stays in one place, the wasm module and an i386 program play the same duel, and so do the choices of the form and their Lua.
`RANDOM_DUELS=300` tries 300 sets of 60 cards.

### Tokens

A Token can be a card of yours, with its own name, picture, text, type, Level, ATK, DEF and archetypes, and with rules and effects that work on the field.

1. In the card editor make a new card and choose *Monster*, kind *Token* (`token = true` in `card.toml`). Save it.
2. On the card that brings it, add the action *Special Summon Tokens* and pick it under *Which Token*. Choose how many, on whose field and in which position.

The Token uses one of the 1600 places for cards. It is not in the collection, so it cannot be put in a deck, and it is gone when it leaves the field.
*Which Token* also has the 19 Tokens of the game, such as the Sheep of Scapegoat or the Ojama Tokens: with the game's picture, values and rules (an Ojama Token still does
300 damage when it is destroyed, the Metal Fiend Token still asks for life points). Tokens with more pictures come one of each. Those that copy another
monster are missing, because without it they have no values. Without a Token card the action takes type, attribute, Level, ATK and DEF, and the Token looks like the game's. An effect whose Token card is not installed cannot start; the
page says so when the patch is added.

### Rules and rarity

*Rules* are what a monster can and cannot do as long as it is face-up; an Equip Spell gives them to its monster. They have a place of their own and do not
use up the 4 effects.

| Rule | Where the game asks (`HOST_RULE_*`) |
|---|---|
| attacks twice, attacks directly, piercing, no damage from its battles, not destroyed by battle, cannot attack | the calculation and the checks of a battle |
| battle position cannot be changed | the player's change of position. An effect still turns it |
| not Tributed for a Tribute Summon; not Tributed at all | the two checks for Tributes: Summons, and costs too |
| not targeted, not destroyed by effects, not banished, control cannot change | the checks before an effect chooses or moves a monster |
| unaffected by Spells, by Traps | the immunity of the game's own cards, such as Horus LV6: what these have, no more. An Equip Spell cannot give the first |
| once per turn not destroyed by battle, by effects, or by either | where the game decides that a monster is destroyed (`host_saved`). The battle damage is still taken. The turn is counted for the monster, and starts again when it leaves the field |
| loses 1 counter instead of being destroyed | the same place, as long as it has counters |
| counts as 2 Tributes; attacks every monster; attacks in Defense Position; has to attack | the count of the Tributes, the checks of an attack and of the end of the Battle Phase |
| unaffected by other monsters, by the opponent | effects that are activated, and those that hold as long as a card is there (`host_out_of_reach`): a change of ATK, a rule, "negate their effects"; the opponent's Spells and Traps as with the two rules above |
| negates the effects of monsters it destroys by battle | the mark the game gives them for Dark Balter and others |
| nobody can answer or negate its Summon | no window opens after it, no other effect starts because of it and nothing negates it. With a condition (*Was Normal Summoned*) only for that kind of Summon |
| a Trap or Quick-Play Spell from the hand, or in the turn it is Set | the check of an activation. They are the only rules of these cards |
| cannot be attacked; the opponent can only attack this monster | the choice of the attack target. When nothing can be attacked the opponent attacks directly |

A rule given by an effect holds until the end of the turn.

The *Deck editor filters* show the icons of the game when `duel/release/browser-solo/filter_icons.png` is there. `python3 tools/filter_icons.py` makes it from your
extracted disc; without the file they have similar ones.

The rarity is one of the game's four, or Ultimate, Secret or Ghost. The card you start with looks common; its rarity you find in a pack ([rarities](skins.md)). How rare the card is in a pack is chosen in the pack.

`copies` (0 to 3) is the limit of the card in a deck. The game asks for it where it asks for its own (`inv_get_limit`, `card_limit_default`), so its deck editor and
the check before a duel use it. It is the card's own: a limit list chosen in the game does not change it.

`counters_max` (1 to 99), *Most counters on it* in the editor, is how many counters of each kind the card can have. No effect puts more on it, whichever card it is of: what does not fit is not put,
and a card that is full cannot be chosen for one more. Without it there is no limit.

### Groups of effects

Effects can be one choice of the player: *New group* in *Effects*, or *+ Group* in an effect. The game shows them in one menu, and one that cannot be paid for is grey.

- **Only one of them**: when one has been used, all of them have, for this turn or for the limit of the group.
- **One or more of them**: after the first the menu asks for another one. Each is paid for and has its targets when the card is activated; they happen one after the other, in the order in which they were chosen, as one link of the chain.

Each effect keeps its own cost, conditions and targets. In *The player chooses one of the actions*, inside one effect, the actions share them. Only effects with the same moment are offered
together. A card that answers an activation because of its targets sees those of the first effect only.

A monster can also have several ways of its own to be Summoned: *Summon*, *Add another way to Summon it*. The game asks which one, among those that are open.

### Booster packs and passwords

By default you own 3 copies of each card of yours. *In the collection: Has to be found* in the card editor changes that: you start with none, and get it from a pack or with a
password. A deck that already has such a card is not valid until the card is found or the deck is edited.

**Making a pack.** *New booster pack* in the card editor: a row for each rarity, the best on top. *Add as* chooses the row the search puts cards into: *As in the game* takes the rarity a card has there, and *Rarities of the game* gives it to all that are in the pack; drag a card from row to row, press 1 to 4,
or use the buttons below the card in front. Each row has its odds and says how often its cards come. *Open a pack* draws one as the shop does. Price, message and picture are behind the button beside the name.

| Field | |
|---|---|
| Name, price | up to 40 characters; 0 to 65535 duel points |
| Cards in a pack | 1 to 10 |
| *What the clerk says* | a line about the pack, up to 120 characters |
| *Looks like the pack of the game in* | the pack of the game whose box, icon and wrapping are used, by its place on the shelf. *Choose a picture* puts one of your own on it instead: upright, twice as high as wide. It is the pack; the box takes its lower half and a strip of it, and the shelf shows it small |
| *Cards* | cards of yours and of the game, found by name or number, each with its rarity in this pack |
| *Odds of the best card* | one card of every pack is drawn with these odds, the others are Common. The game's own packs have 14 Rare, 4 Super Rare and 2 Ultra Rare |

The badge says *Ready* or *Not in the shop*, with the reason: fewer different cards than *Cards in a pack*, no Common card in a pack of more than one card, a rarity with
odds but no card, or the other way round. The pack is part of the `.zip`: install it from the *Cards* menu as a patch of cards. When a pack and its cards are in different patches, install
both. The menu lists what is *In the shop* and what is not.

**Buying it.** In the shop **L** or **R**, or a click on the mark *L 1/2 R* at the top left, turns the shelf to its second page. There is room for 48 packs. Buying and opening are the
game's own. A copy of each card that comes out goes to the collection.

- Without packs of your own there is no second page.
- **The game's own 48 packs.** *Edit existing pack* lists them with your disc: pictures, price, and how many cards of each rarity; the search finds them by name or by a card in them. One that is opened shows all its cards, the odds and how often each comes, and *Open a pack* tries it.
  Saved, it is a pack of your patch with `replaces = 1` to `48` in its `pack.toml` and stands in the place of that one: cards, rarities, odds, name, price, cards in a pack, message and picture are yours; when it is unlocked, and its stock in the save, stay those of the game. With two changes to one pack the last one counts.
  The game draws the best card from a cycle of 20 that the save keeps; a changed pack draws each time anew by its odds. Three packs (*Lucky Economy Pack*, *Symbol 50*, *Checkered Flag*) favour cards you do not have; changed, they no longer do.
- The stock of your packs is full again at every visit: the save has no place for it.
- A card that is no longer installed leaves the pack. If the pack is then not valid it leaves the shop, and the console says why. The copies you found stay in the save and are
  there again when the patch is.

**Passwords.** Every card gets one by itself, 8 digits that none of your cards has, nor any card of the game as far as the card database can be reached; a card that has one keeps it. Typed in the password machine it gives one copy of the card each time, up to as many as a
deck can have, and also marks the card as one that can be rented, as the game does with its own. The editor refuses a password that another card of yours has. One that belongs to a
card of the game does not work: only the disc knows them, so the console says it when the game starts.

**Unknown, not seen in the game:** how the second page, the opening and the password scene look with these cards, and whether a card of yours shows up in the rental list.

### Archetypes

The editor suggests archetypes while you type; any other name makes a new one.

- Your cards belong to those in their *Archetypes* field, whatever their name is.
- 25 archetypes are the game's own: it has a list of the cards of each (`src/BOOT/card_groups.c`, `card_db.c`), for example *Elemental Hero*, *Toon*, *Archfiend*,
  *LV*. Your effects and materials use that list. It works the other way too: the game takes a card of yours with that archetype for
  one of the family, so its own cards that look for an Elemental Hero can find yours.
- For other known families (*Monarch*, *Blue-Eyes*...) the game has no list: its cards count when their English name has these words, and
  its own effects do not know the archetype. `duel/content/patch-js/card_writer.js` has both lists.
- An archetype of your own never includes a card of the game. A single one can be a material, by its number.

A card can have more effects for the same moment: triggers follow each other, for the others one menu shows them all, as the game does for its own cards; what cannot be used now is grey (`include/host_choices.h`). The same menu asks for one of the
actions, for one of the ways to pay and for the ways to Summon the card. Only *Summoned in any way*
and *flipped* do not go together. A card with an effect for being flipped is a Flip monster for the game's other cards.

### The attacks of the computer player

The game compares ATK and DEF for one attack at a time. `include/host_battle.h` adds what it does not think of:

- **All attacks together.** When those of this turn can win the duel it makes them all, in the order that does it, and its monsters turn to attack position for it.
- **Monsters that are better left alone.** Sanga of the Thunder, Kazejin and Suijin make the ATK of an attacker 0 once: with one stronger monster it does not attack, with two the
  less valuable goes first. It does not when that damage would lose the duel; with a face-down Spell or Trap it wants 2000 life points more, with two of them a third monster.
  D.D. Warrior Lady, Newdoria and the like take the attacker with them: only a monster that is not worth more attacks them. The effects of your cards for *When it is
  attacked*, *When it battles* and *When it is destroyed by battle* count too, when they take the attacker or change ATK.
- **None of this when the effect does nothing**: used up, negated on that monster or by a card for the whole field (Skill Drain), or without a possible target. Then the
  monster is one like all others. The game's own checks decide (`duel_0886C448`).
- **Removal for what a battle cannot remove.** An effect of your cards takes Sanga before a stronger monster that can be beaten, and negates it if that is what it does.
- **Face-down monsters**: not with a weak attacker and few life points left.

`tests/game-duel` part `x` has the scenarios; `arena.c` lets two computers play whole duels, one with and one without.

- **Weak monsters stay out of the way.** One that the opponent's strongest monster (with the 3000 of Injection Fairy Lily and of your cards like it), or a common one from his
  hand, would only run over is Set instead of Summoned, unless the computer wins now or the monster comes for its effect.

### The Fusion Monsters of the computer player

`include/host_plan.h`. The game's own check of the materials says what can be fused, so your cards count.

- A Fusion Summon costs three cards for one. In its trials the computer also plays the turn without its Fusion Spells, and fuses only when that is clearly worse: to win, to get rid
  of something, not to lose.
- Cards that search (E - Emergency Call, Reinforcement of the Army, your own Spells) are used before anything else is decided. They bring the card that completes a Fusion Monster,
  or the one that is nearest to it with what is still in the deck.
- King of the Swamp gives itself up only when there is no Polymerization yet and what is left can be fused, or the deck still has several ways to it. With a second Fusion Spell in the hand it does
  not wait: the game's own computer decides.
- A monster that gives its player something when it is destroyed (Giant Rat, Sangan, your own cards) is attacked only for 1000 damage or more, or to win; another one is attacked instead.
- Before it answers with a Trap it plays the rest of the turn with it and without it. One that takes several monsters has to win at least one card, unless it would lose the duel.
- Monsters that do something when they are flipped are Set. That, and which monsters come for their effect, is what the game itself knows about its cards. Wroughtweiler brings back a monster for the hand.

All of this is the *Experimental computer player* of the menu *Duel*. Without it, which is how the page begins, the game's own computer plays: lists of cards, each with its condition,
in an order. For your own cards the condition is worked out from what the effect does. It also has a few things that its lists lack: a Trap of yours with *When you activate it* is
used when the opponent attacks, Set monsters with a flip effect are flipped when that is worth something, Torrential Tribute and cards like it have to win a card, and monsters that
give something when they are gone are left alone, as above.

`tests/game-duel/turn_test.c` plays one turn from positions like these; add one when the computer has played badly. *Duel > Save duel log* on the page of the game gives the last duel in words, with both hands and what the computer thought of each move (`platform/pc/duel_log.c`): the way to find such a position. *Tools > Show the opponents' hands* shows
what it had to choose from.

### Editing a card of the game

*Edit existing card*, beside *New card*, shows the cards of the game. The chosen one opens in the editor with its name, values, text and picture (the illustration, cut out of the picture of the whole
card). What is saved is a card with `replaces = NUMBER` in its `card.toml`:

- it takes the place of that card in the collection, in every deck (also those of the other duelists), in packs and in banlists. How many the player has, its limit and its password stay those of the game;
- *Keep its original effect* is ticked at first. Without it the card does only what the editor's effects say. With it (`original-effect.txt` with the same number) and no effect of yours it does what it did, whatever kind of card it is;
- the effects of other cards that name it still find it, and it stays in the archetypes the game puts it in;
- a Fusion Monster stays one, because the decks that have it keep it in the extra deck. Without its original effect it needs the materials you choose;
- when two installed patches edit the same card, the one installed last counts.

How: the card has a slot and a free number like any card of the player. The row of the game's card takes its name, values and pictures (`edit_row` in `platform/pc/cards.c`). When a deck enters a duel its
number becomes the free one (`host_card_in_duel`, called in `deck_setup.c`), so that no rule of the game about the old number runs, and `card_same_name` takes the two for the same card. A card that keeps
its effect keeps its number too. Not done: cards that a duel puts there without a deck have the old number and so the old effect.

### Borrowing the effect of a card of the game

In the card editor, *More* has the field *Use the effect of a card of the game*; it writes the file below for you. Or put a file `original-effect.txt` in the card's folder with one number from 4000 to 6957, the number of the game's card whose effect should run
(the card numbers of the game's own tables; the effect tables of the duel are sorted by them). The text of the card is yours; the duel
resolves its effect with the functions of that card.

- Without the file nothing changes. A number outside 4000..6957, or anything else in the file, is reported in the console and the card enters
  without an effect.
- `src/libduel_eng/card_desc.c` (`duel_card_desc`) asks `host_card_effect_donor(id)` (`platform/pc/cards.c`), looks up that number instead
  of the card's own **and writes it into the action** (`a->id`): the game's handlers tell cards by that number (a shared handler such as
  `duel_0887F8E4` is a `switch` on it, `0x11C2` = 4546 draws one card), so only the search would not be enough. The other cards, and every
  card without a donor, get their own number back. The lines are under `#ifndef __MWERKS__`.
- **Only effects that the person activates by hand can start** (tested with a stand-in effect). What happens when a card is Summoned, attacks,
  is destroyed, or as long as it is on the field is a `switch` on the card's own number in the summon, battle and `field_stats.c` code, which
  never asks for the donor: borrowing such an effect does nothing. Use the editor's choices for those.
- A borrowed effect takes one of the four places. An effect from the editor for the same moment comes first.
- Side effect: from that call on, the action of the card carries the donor's number, so something that shows or looks up the card by
  `a->id` afterwards sees the donor (its name in a message, for instance) and not the card of the player.
- **Unknown, not tested in a duel:** some of the game's effect handlers read the card's number or compare it with lists of the game's cards,
  and may answer differently for a card of yours. Try a simple donor first (a monster with an effect "once per turn") and send the
  *Save report* if the duel misbehaves.

## How

- `platform/web/ui/lib/game_cards.js` reads the patches with the editor's code, draws the pictures in the game's formats and writes one
  file, `cards.bin`; its first comment is the format. `platform/web/pre.js` gives it to the game as `TAGFORCE_CARDS`.
- `platform/pc/cards.c` checks the file and extends the card tables when the game has loaded them (`card_db_load`). The pictures, the
  collection and the lists ask it through `include/host_cards.h`. All of it is outside of what the original compiler sees.
- The same page code writes the packs into `packs.bin` (`TAGFORCE_PACKS`). `platform/pc/packs.c` checks it again and answers for the shop (`include/host_packs.h`); in
  `src/libshop` the packs of the player are the kinds 48 to 95. The format is in [features/F434](features/F434/FEATURE.md), section 5.
- `include/host_effects.h` runs the effects: one set of handlers for the engine's card tables (`src/libduel_eng/card_desc.c`), reading the
  words the page wrote, and the Summons of a card's own way. The game's own Fusion and Ritual code asks it for the materials
  (`effects_088A6464.c`) and gets a longer table of rituals (`host_rituals`). The places where the engine names its own cards one by one (summon, attack, battle, Graveyard, Standby Phase, ATK and
  DEF, rules of a monster) ask `host_card_effect` or `host_slot_rule` too. Asking, choosing, paying and protections are the game's own functions.
- `platform/pc/card_script.c` runs the scripts written by hand, with Lua inside the game. `include/host_script.h` is what the two have in common.
- A card gets a number the disc does not use and no rule mentions (`platform/pc/card_ids.h`). **The order of that table is part of the save
  format**; `python3 tools/free_card_ids.py` checks it when new code is decompiled.
- The browser remembers the place of each card by its `id`, so a save finds the same card after patches come and go. Clearing the site's
  data loses this list together with the saves. Another browser gives places in its own order, so *Download my saves* puts the list into the copy (`tagforce-numbers.json`: cards, characters,
  events and decks) and *Restore saves* takes it over before the saves. A copy made before 29 December 2026 has no list; the page says so.

**Numbers and saves.** A card has a number of 13 bits. Below 4000 the game says "not a card", 6958 and 6959 are named by its rules and 8191 is its mark for no card, so the
free numbers are the holes of the disc and 6960 to 8190; 1600 are used. The game's save has records of copies for 2600 cards, 120 more than the disc's. The records of the others
(`inv_more` in `src/BOOT/inv.c`) are appended to the file of the save (`platform/pc/utility.c`), after the bytes of the game and with their own checksum, only when one of them is
in use: a save without them is the same file as before. An older version of the port reads such a save without the added records, and loses them when it saves. **The two players of
an online duel need the same version.**

**Rented cards.** The laboratory gives up to 50 at once instead of 3. The save has room for three; the others are in a byte of the inventory records that the game never uses
(`src/BOOT/inv.c`), so an older version of the port still reads the first three. A duel knows of three, as before.

**Movies of the game's cards** (Flame Wingman, Cyber End Dragon...) are shown whoever has the card, the player too: `host_game_movie` in `src/libduel_mgr/dmgr_event.c`.

## The computer player

The game has lists of its own cards with a condition for each, and no card of a player is in them. So an effect of a custom card is weighed instead
(`include/host_computer.h`): what its actions gain, less what they cost, in about points of ATK or of life.

- In its Main Phases the computer uses the effect by hand, or the Spell of the hand, that gains most, and weighs all of them again after each.
- What wins the duel comes before everything else; what would lose it is never done.
- It chooses the best target, the cheapest cards to pay with, and the better of two actions. *You can* is done when it gains something.
- An answer (a Trap, a Quick-Play Spell, an effect in the opponent's turn) is kept until it is worth it.
- It does not know what is face-down or in your hand: a face-down monster counts as one of 1300.
- It uses the same card at most 4 times in a turn and 24 effects in all, so that effects that bring each other back come to an end.

**It tries its moves** (`include/host_think.h`). Before each move of its Main Phases the duel is copied, a move is made, the rest of the turn and the opponent's next turn
are played by the game's own code, what came of it is judged, and the duel is put back. The best move is made: which monster is Summoned, in attack position or
Set, which effect is used and on what. So a monster with low ATK is Summoned for its effect. This works for the cards of the game too, because their own code runs.

- A trial does not know what the computer does not know: the decks are shuffled, the opponent does not answer, his hand and his face-down Spells and Traps are not
  in his turn, and his face-down monsters are common ones. The card he draws comes from his real deck.
- A move takes at most about 0.7 seconds, then the best one so far is made. Not in duels over the network.
- The numbers of the judgement (`ht_w`) hardly matter: eleven other sets won the same within chance. Judging after the opponent's turn does: 316 of 400 duels
  instead of 272 against the computer of before, with a deck of weak monsters with strong effects; 226 instead of 216 with an ordinary one, which can be chance.

Its attacks and its answers in the opponent's turn are the game's own.
`tests/game-duel/arena.c` plays whole duels between two computers with the same deck.

## Tests

`python3 -m unittest discover -s tests/game-cards` compiles the game's card code for wasm32 and runs it, `card_desc.c` with synthetic effect
tables too, to check the borrowed number (needs clang, wasm-ld, node).
`python3 -m unittest discover -s tests/game-packs` plays the booster packs from the `.zip` to the shop's own code (needs gcc for i386, node).
`python3 -m unittest discover -s tests/game-duel` links the game's whole duel engine for i386 Linux and plays the Summons, Spells, Traps and effects, the person's and
the computer's, with whole battles (needs gcc and ld for i386, node). Its tables of card effects are zeros, so how these effects mix with the game's own cards is
not tested. `python3 tests/game-cards/page_check.py` uses the menu in Chromium. All run in the workflow *Browser pages*.
