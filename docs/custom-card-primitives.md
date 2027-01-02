# Primitives for custom cards

What an effect made in the [card editor](duel-engine/CARD-AUTHORING.md) can do in the game, compared with the script functions of
[EDOPro](https://projectignis.github.io/scrapi-book/api/namespaces/Duel.html), and how each part is done. The list started from what the
editor could not express on 23 December 2026.

*Done* means: in the editor, in the card file, carried out by the game's own duel engine, with a scenario in `tests/game-duel` whose name
starts with the number. No row has been tried in the finished game with a disc yet.

The column *In the game* names the function the game uses for its own cards, or the place where it asks about a card of the player. The numbers in it are cards of the game
that do the same.

| | Primitive | EDOPro | In the game | State |
|---|---|---|---|---|
| P01 | Negate an attack | `Duel.NegateAttack` | command `0x20`, as `0x1404` | done |
| P02 | End the Battle Phase | `Duel.SkipPhase(PHASE_BATTLE)` | command `0x1C`, `duel_08886E3C` | done |
| P03 | Negate a Summon | `Duel.NegateSummon` | events `0x1F`-`0x21`, `duel_08886C04`; also a monster's own way from the hand | done |
| P04 | Negate an activation and leave the card | `Duel.NegateActivation` | flags of the chain link, `duel_088CBAA4` | done |
| P05 | Negate the effects of face-up cards | `EFFECT_DISABLE` | `duel_0886BCDC` asks `host_slot_change` | done |
| P06 | Change Level, attribute, type | `EFFECT_UPDATE_LEVEL`, `EFFECT_CHANGE_ATTRIBUTE`, `EFFECT_CHANGE_RACE` | `field_props.c` | done |
| P07 | Tokens with any attribute, type, Level, ATK, DEF | `Duel.CreateToken` | `duel_0882619C`, as `0x12D2`. Without a card of their own they have the name and picture of the game's Token `0x14F9` | done |
| P08 | Counters: put, remove, pay, count, as a condition | `Card.AddCounter`, `Duel.RemoveCounter` | `duel_088CC284`, `card_get_group_value_1983`. One kind of counter | done |
| P09 | Moments of the other player's turn; triggers and an effect by hand for Continuous and Field Spells and Traps | `EVENT_PHASE`, `EFFECT_TYPE_FIELD` | the step machines of the two phases, `host_watch` | done |
| P10 | What a player cannot do: attack, enter the Battle Phase, activate Spells and Traps, Special Summon, Normal Summon, draw, take battle damage | `EFFECT_CANNOT_*` with a player | a note on the player, asked by `host_forbidden` | done, for this turn or the next one too |
| P11 | Look at a hand, or at the top of a deck | `Duel.ConfirmCards`, `Duel.ConfirmDecktop` | `duel_088C7810`, the list of cards | done |
| P12 | Put the top cards in order; act only on the first cards; put a card on top or at the bottom | `Duel.SortDecktop`, `Duel.GetDecktopGroup`, `Duel.MoveToDeckTop` | command `0x57` | done |
| P13 | More moments: leaves the field, banished, inflicts battle damage, destroys by battle, another monster is Summoned, a Spell resolves, chosen by an effect, drawn | `EVENT_LEAVE_FIELD`, `EVENT_REMOVE`, `EVENT_BATTLE_DAMAGE`, `EVENT_BATTLE_DESTROYING`, `EVENT_SUMMON_SUCCESS`, `EVENT_CHAIN_SOLVED`, `EVENT_BECOME_TARGET`, `EVENT_DRAW` | `leave_field.c`, `duel_draws.c`, `chain_resolve.c`, `ai_08820618.c` | done |
| P14 | One of several actions, chosen by the player | `Duel.SelectOption` | the game's question with yes and no, one action after the other | done |
| P15 | "And if you do" | result of the action before | `host_run.did` | done |
| P16 | More effects for the same moment on one card | several `Effect` | triggers follow each other, for the others the player is asked | done. Not for Summoned in any way together with flipped |
| P17 | Equip a monster to a monster | `Duel.Equip` | `duel_088CA184`, `duel_088C8B70` | done, with an amount of ATK |
| P18 | Control for good; two monsters change sides | `Duel.GetControl`, `Duel.SwapControl` | `duel_field_controller`, `duel_088CA270` | done |
| P19 | The extra deck as a place | `LOCATION_EXTRA` | pile `0xC` | done |
| P20 | Special Summon to the other field, in Defense, face-down | parameters of `Duel.SpecialSummon` | `duel_0882619C` | done |
| P21 | The opponent chooses | the player of `Duel.SelectMatchingCard` | the list opens for the other player | done |
| P22 | Scripts written by hand | the whole card script | `platform/pc/card_script.c`: Lua and the language of the page inside the game, see below | done |
| P23 | An effect by hand while the card is in the hand, also as an answer in the other player's turn | `EFFECT_TYPE_IGNITION`, `EFFECT_TYPE_QUICK_O` with `LOCATION_HAND` | the list of such monsters (`card_is_in_group_1a60`), `duel_08834614` | done |
| P24 | An effect by hand of a card in the Graveyard | `EFFECT_TYPE_IGNITION` with `LOCATION_GRAVE` | the list of the pile, as for `0x1A04` (`duel_08836370`) | done |
| P25 | A Token as a card of its own: name, picture, text, archetypes, rules and effects | a Token card in the database | card category 9, the game's own mark for Tokens (`card_is_attribute9`) | done |
| P26 | An effect that is only its cost, such as "in the End Phase: discard 1 card"; with "or destroy this card" it is a choice between two actions | maintenance costs (`EFFECT_TYPE_FIELD` on a phase) | the cost of a trigger | done |
| P27 | The Tokens of the game (`GAME_TOKENS` in `card_writer.js`) | the code of a Token card | their numbers in the effects that bring them | done |
| P28 | Rules that are used up: once per turn not destroyed by battle, by effects, or by either; a counter instead. Rules of the attack target: cannot be attacked, must be attacked | `EFFECT_INDESTRUCTABLE_COUNT`, `EFFECT_DESTROY_REPLACE` (counters only), `EFFECT_CANNOT_BE_BATTLE_TARGET`, `EFFECT_MUST_ATTACK_MONSTER` | `host_saved`, `duel_can_attack_target` | done |
| P29 | An effect that does not target; an action that only chooses cards; "the chosen cards" in the actions after it | effects without `EFFECT_FLAG_CARD_TARGET`, `Duel.GetFirstTarget` | the target of the activation, or the list when it resolves; `host_notes` | done |
| P30 | An amount that is a part of, or a multiple of, ATK, DEF, original ATK or DEF, Level or life points, of this card, the chosen ones, the one it is about, or the monster that changes | `Card.GetAttack`, `GetBaseAttack`, `Duel.GetLP` in an operation | `duel_field_stats`, `host_step_amount` | done |
| P31 | Life points doubled, halved or set; half of them as a cost | `Duel.SetLP`, `Duel.PayLPCost` | `duel_088C452C` | done |
| P32 | Only if: an action after the first asks what the chosen card, this card or the one it is about is, or is not; the whole effect can ask about the last two | a test in `operation`, `Card.IsAttribute`... | `host_step_wanted`, `HOST_IF_CARD` | done |
| P33 | Instead of being destroyed: any actions, once per turn, in battle, by effects or both. The monster is saved first, the actions follow as an effect of its own | `EFFECT_DESTROY_REPLACE` | `host_instead_ready`, from `host_saved` | done |
| P34 | The damage a player takes: none, half, double, given back; battle, effects or both; as long as a card is there or in this turn | `EFFECT_CHANGE_DAMAGE`, `EFFECT_REFLECT_DAMAGE` | `host_damage` in `duel_088C4730` and the battle calculation | done |
| P35 | More Normal Summons; the hand limit; more cards in the Draw Phase | `EFFECT_EXTRA_SUMMON_COUNT`, `EFFECT_HAND_LIMIT`, `EFFECT_DRAW_COUNT` | the flag of the Normal Summon, `duel_08842038`, `duel_0883F3A0` | done |
| P36 | A player wins; skips the next turn; cannot activate the effects of monsters | `Duel.Win`, `EFFECT_SKIP_TURN`, `EFFECT_CANNOT_ACTIVATE` | `unk20[2]`, the turn without phases of `0x1356`, `duel_0886AAB4` | done |
| P37 | Rules: two Tributes in one, attacks every monster, attacks in Defense Position, has to attack; a Trap or Quick-Play Spell from the hand or in the turn it is Set | `EFFECT_DOUBLE_TRIBUTE`, `EFFECT_ATTACK_ALL`, `EFFECT_DEFENSE_ATTACK`, `EFFECT_MUST_ATTACK`, `EFFECT_TRAP_ACT_IN_HAND`, `EFFECT_TRAP_ACT_IN_SET_TURN` | as `0x1521`, `0x1505`, `0x12B4`, `0x16BF`, `0x14A5`, `0x146F` | done |
| P38 | Once per turn or once per duel for all copies of the card; unaffected by monsters, by the opponent | `EFFECT_COUNT_CODE_OATH`, `EFFECT_COUNT_CODE_DUEL`, `EFFECT_IMMUNE_EFFECT` | notes on the player, `duel_act_immune` | done |
| P39 | Only if, for the first action, for each one of a choice, and for what holds as long as the card is face-up | `Effect.SetCondition` | `host_only_now`, `host_holds` | done |
| P40 | Union monsters: equip themselves, come back, are destroyed in battle instead | `aux.AddUnionProcedure` | link 11 of the game's own Unions, `host_unites` | done |
| P41 | Spirit monsters: no Special Summon, back to the hand in the End Phase | `aux.EnableSpiritReturn` | the attribute of the card, `host_spirit_home` | done |
| P42 | Toon monsters: need Toon World, attack directly with it, not in the turn they are Summoned | the scripts of the Toon cards | `duel_attack_check`, `duel_direct_attack_kind`, `HOST_WAY_TOON_WORLD` | done |
| P43 | Instead of another monster being destroyed | `EFFECT_DESTROY_REPLACE` with a target range | `host_instead_any` | done |
| P44 | Unaffected by the cards a filter describes | `EFFECT_IMMUNE_EFFECT` with a value | `host_immune`, from `duel_act_can_affect` | done |
| P45 | Skips the Standby Phase, Main Phase 1 or 2 | `EFFECT_SKIP_SP`, `EFFECT_SKIP_M1`, `EFFECT_SKIP_M2` | `host_forbidden` in the phases | done |
| P46 | A Special Summon that ignores the Summoning conditions; the monster is not properly Summoned (bit 14 of the card stays 0) | `Duel.SpecialSummon` with `nocheck` | `HOST_VERB_SUMMON_ANY` | done |
| P47 | Only cards that were used as Fusion Material: the game marks them (bits 15 and 16 of a card in the Graveyard or banished); a contact fusion marks its own too | `Card.IsReason(REASON_FUSION)` | `HOST_FILTER_MATERIAL` | done |
| P48 | A Fusion Summon with other places for the materials, another end for them, only for some monsters, and followed by actions on the new monster | `Fusion.CreateSummonEff` | `host_fuse_do`, with the game's own questions about materials | done |
| P49 | Where an event comes from: whose card did it, which one, why (effect, cost, Tribute, Fusion Material, battle), from which zone, how a monster was Summoned; the card that did it can be what an action takes | `Card.GetReason`, `GetReasonCard`, `GetReasonPlayer`, `GetPreviousLocation`, `GetSummonType` | `include/host_causes.h`: written down by instance in `duel_cmd`, `duel_088CC8EC` and `duel_atk_begin` | done |
| P50 | The other card of an event is described: what was activated, Summoned, attacks, was destroyed in battle | `Card.IsType`... in the condition of `EVENT_CHAINING` and others | `host_cause_ok`, filter at byte 66 | done |
| P51 | Another card is destroyed, sent to the Graveyard, banished or attacks; a player draws, gains life points, takes damage. At most 12 times in a turn for each card | `EVENT_DESTROYED`, `EVENT_TO_GRAVE`, `EVENT_REMOVE`, `EVENT_ATTACK_ANNOUNCE`, `EVENT_DRAW`, `EVENT_RECOVER`, `EVENT_DAMAGE` on the field | `host_tell`, kinds `0x30` to `0x32` | done |
| P52 | An action that waits for the next End Phase or the next Standby Phase of its player, without a chain | `EVENT_PHASE` effects registered in an operation | `host_later_step` | done |
| P53 | Banished when it leaves the field; the cards of a player are banished instead of going to the Graveyard | `EFFECT_LEAVE_FIELD_REDIRECT`, `EFFECT_TO_GRAVE_REDIRECT` | `host_banished_when_leaves`, a bit of `duel_dfc10` | done |
| P54 | Costs: return cards of the field to the hand or of the hand to the Deck; banish from the hand or the field | `Duel.SendtoHand`, `Duel.SendtoDeck`, `Duel.Remove` in a cost | `host_effect_use` | done |
| P55 | Discard when the effect resolves; from banished to the Graveyard; put a Spell or Trap on the field; to another zone of the field | `Duel.DiscardHand`, `Duel.SSet`, `Duel.MoveToField`, `Duel.MoveSequence` | `HOST_VERB_DISCARD`, `HOST_VERB_PLACE`, `HOST_VERB_MOVE` | done |
| P56 | Up to N cards; several targets; choosing on the field and in the hand without a list | `Duel.SelectTarget(..., min, max)`, `Duel.SelectMatchingCard` | `host_aim`, `host_pick_open`, byte 89 of an action | done |
| P57 | Cards that name others in their text; level up and level down are made of this and P63 | code lists in each script | `host_names`, `host_card_names`; [related cards](related-cards.md) | done |
| P58 | Only if something has happened: this card, a card of a player or a player did it, in this turn, the last one, since it was Summoned or in the duel, a number of times. Also: a phase, whose turn, more or fewer cards or life points than the opponent; several conditions with and / or | `Duel.AddCustomActivityCounter`, `Card.GetAttackedCount`, flags | `include/host_history.h`, `host_condition` | done |
| P59 | Several costs together, or a choice between ways to pay; as many cards as the player wants; the top of the Deck, cards of the Deck, Graveyard to Deck, the card itself. Amounts from what paid, from the cards an action took, from a die | `Effect.SetCost` with any function, `SetLabel` | `host_pay_costs`; a card never pays twice (`host_match_all`) | done |
| P60 | An effect that waits in the hand, in the Graveyard or banished for something to happen | `EFFECT_TYPE_FIELD` with `SetRange(LOCATION_HAND)` | `host_tell_piles` | done |
| P61 | When it is attacked; attack once more; exchange ATK and DEF | `EVENT_BE_BATTLE_TARGET`, `Duel.ChainAttack`, `EFFECT_SWAP_AD` | `HOST_MOMENT_ATTACKED`, the attack flags of the zone | done |
| P62 | As long as it is face-up: prohibitions for players, effects negated, Level, attribute and type changed | `EFFECT_CANNOT_*`, `EFFECT_DISABLE`, `EFFECT_CHANGE_*` with a range | `host_forbidden`, `host_held` | done |
| P63 | Cards compared with another one: this card, the chosen ones, those that paid, the one the effect is about. Named by it or naming it; a higher, lower or equal Level, ATK, DEF; the same type, attribute, archetype, name | a function in each filter | `host_like_fits`; [related cards](related-cards.md#your-own-cards) | done |
| P64 | Where an event came from, at the moment and later ("if this card was Special Summoned by the effect of X"): which card, whose or this very one, why, from where, to where, which kind of Summon, with which monsters | `GetReasonEffect`, `GetReasonCard`, `GetMaterial` | `include/host_causes.h`, `host_cause_fits`; the record in `include/host_history.h` has the cause of each thing | done |
| P65 | When it is added or returned to the hand, returned to the Deck, taken by the other player, its battle position changes, it is negated; when another card returns to the hand or the Deck. The cause of draws, damage, life points and flips | `EVENT_TO_HAND`, `EVENT_TO_DECK`, `EVENT_CONTROL_CHANGED`, `EVENT_CHANGE_POS`, `EVENT_CHAIN_NEGATED` | `host_tell_self`, `host_turned`, `host_link_negated` | done |
| P66 | An Equip Spell: who can have it, condition, cost and more actions at the activation; a monster of the Graveyard that comes back with it; moments of the card and of its monster; its monster as what an action takes, also after the card has left; control as long as it is there | `aux.AddEquipProcedure`, `EFFECT_SET_CONTROL`, `Card.GetEquipTarget`, `GetPreviousEquipTarget` | `HOST_VERB_ATTACH`, `host_wearer`, `host_post_equips`, `duel_field_controller` as for `0x1322` | done |
| P67 | Before and after the damage of a battle, with the other monster, as attacker or target | `EVENT_BATTLE_START`, `EVENT_DAMAGE_STEP_END`, `Card.GetBattleTarget` | `host_battle_begins`, `host_battled` in the damage step | done |
| P68 | ATK, DEF, rules and damage only while the damage is calculated, depending on the other monster. Its ATK is the one before such changes | `EFFECT_UPDATE_ATTACK` with `PHASE_DAMAGE_CAL` | `host_calculated`, `host_foe_fits` | done |
| P69 | The battle damage of one monster: none, half, double, for the other player | `EFFECT_CHANGE_BATTLE_DAMAGE`, `EFFECT_REFLECT_BATTLE_DAMAGE` | `host_monster_damage` in the battle calculation | done |
| P70 | A cost to attack: life points or a Tribute | `EFFECT_ATTACK_COST` | as `0x11CD` and `0x128F`: `host_attack_cost` | done |
| P71 | An attack gets another target, or becomes direct | `Duel.ChangeAttackTarget` | commands `0x19` and `0x1A` | done |
| P72 | The effects of monsters it destroys by battle are negated | `EFFECT_DISABLE` on the destroyed card | the mark of `0x14B6` | done |
| P73 | A monster, also in the hand, answers an activation and negates it | `EVENT_CHAINING`, `Duel.NegateActivation` with `EFFECT_TYPE_QUICK_O` | an effect by hand for both turns that waits for one thing (byte 15) | done |
| P74 | An activation that targets this card, or a card of yours | `Duel.GetChainInfo` with `CHAININFO_TARGET_CARDS` | the targets of the link before: `host_aims_fit` | done |
| P75 | A Trap or Quick-Play Spell activated when something happens to a card or a player | `EVENT_DESTROYED`, `EVENT_DAMAGE`, `EVENT_DRAW` for `EFFECT_TYPE_ACTIVATE` | the event opens the game's window for answers: `host_window` | done |
| P76 | A Set card that is destroyed | `Card.IsPreviousPosition(POS_FACEDOWN)` | the event of the game says if it was face-up | done |
| P77 | No Spells, or no Traps, can be activated | `EFFECT_CANNOT_ACTIVATE` | `host_forbids_card` | done |
| P78 | The Standby and End Phase from the Graveyard or the hand, and the end of the Battle Phase | `EVENT_PHASE` with a range | told once per phase: `host_phase` | done |
| P79 | An effect instead of the normal draw | `EVENT_PREDRAW` | the draw is left out: `host_no_draw` | done |
| P80 | Changes and rules until the end of the next turn; rules while the monster stays | `RESET_PHASE` with a count | the high half of the kind of an entry: `duel_effects_tick` | done |
| P81 | A card is destroyed when its condition says so | `EFFECT_SELF_DESTROY` | with the checks of the game between two steps: `host_perishes` | done |
| P82 | Pay life points, or reveal cards of the hand, as an action; reveal as a cost | `Duel.PayLPCost`, `Duel.ConfirmCards` | verbs and a cost | done |
| P83 | No Summon of some monsters, or of all but some | `EFFECT_CANNOT_SPECIAL_SUMMON`, `EFFECT_CANNOT_SUMMON` with a target | `host_forbids_summon` | done |
| P84 | No cards from the Deck to the hand; no card is banished | `EFFECT_CANNOT_TO_HAND`, `EFFECT_CANNOT_REMOVE` | two prohibitions as long as a card is there | done |
| P85 | A Normal Summon with other Tributes, fewer or none | `EFFECT_SUMMON_PROC`, `EFFECT_DECREASE_TRIBUTE` | the ways are counted and asked before those of the game: `host_tribute_ways`, `host_tribute_step` | done |
| P86 | Two Tributes only for some monsters | `EFFECT_DOUBLE_TRIBUTE` with a value | `host_two_tributes` | done |
| P87 | A card that can be Summoned only under a condition | `EFFECT_CANNOT_SUMMON` on itself with a condition | `host_summon_if` | done |
| P88 | A Normal Summon more only for some monsters | `EFFECT_EXTRA_SUMMON_COUNT` with a target | `host_summon_refused`, `host_summon_used` | done |
| P89 | The cards used for the Summon: how many, their numbers, the cards | `Card.GetMaterial`, `GetMaterialCount` | what was used is kept with its numbers: `host_used_sum`, `host_used_uids` | done |
| P90 | The highest or lowest ATK, DEF or Level | `Group.GetMaxGroup` | of the cards an action can take: `host_keep` | done |
| P91 | A card something has happened to, this turn, or by this card | `Card.IsReason`, `IsSummonType`, flags | the record of the duel: `host_was` | done |
| P92 | Different names | `Group.GetClassCount(Card.GetCode)` | `host_collect` counts, `host_keep` chooses | done |
| P93 | As many cards as others | a number from the operation | `host_step_count` | done |
| P94 | Differences of life points, the points of an event, sums over cards; draw until | `Duel.GetLP`, `ev`, `Group.GetSum` | `host_step_amount`, `host_event_points` | done |
| P95 | ATK or DEF ? | `atk = -2` with `EFFECT_SET_BASE_ATTACK` | the game shows ? and counts 0; an effect that holds adds | done |
| P96 | No answer to a Summon, and no negation | `EFFECT_CANNOT_DISABLE_SUMMON`, `Duel.SetChainLimitTillChainEnd` | the windows of the Summon do not open: `host_summon_quiet`, `host_quiet` | done |
| P97 | Answers by what an activation does: destroys, damages, Special Summons, draws, discards, uses the Graveyard | `Duel.GetOperationInfo` | the lists of the game and two more for its cards, the program for the others: `host_does`; the game's cards see it too (`host_act_does`) | done |
| P98 | Attacks on some monsters, or direct ones; the monster that is attacked | `Duel.GetAttackTarget` | `host_target_fits`, `host_other` | done |
| P99 | Damage calculation, from the hand, the Graveyard and with Traps | `EVENT_PRE_DAMAGE_CALCULATE` | `host_battle_counts` tells both monsters | done |
| P100 | The number in the chain, and the end of a chain | `Duel.GetCurrentChain`, `EVENT_CHAIN_END` | `host_link_number`, `host_chain_over` | done |
| P101 | While a monster battles | `EFFECT_CANNOT_ACTIVATE` with a condition | a condition that holds from the attack to the end of the damage step: `host_battle_is` | done |
| P102 | A cost that moves any cards, of either player, from any zone to another; Tributes of the opponent's monsters | the cost function with `Duel.SendtoGrave`, `Remove`, `SendtoHand`, `SendtoDeck`, `Release` | `HOST_COST_MOVE`: `host_cost_cards`, `host_cost_goes`, `host_cost_go` | done |
| P103 | A Summon of its own with the costs and conditions of effects, to either field | `EFFECT_SPSUMMON_PROC`, `EFFECT_SPSUMMON_PROC_G`, `SetTargetRange(POS_FACEUP, 1)` | a program without a moment: `host_own_ready`, `host_own_step`; one card of the cost makes room when the field is full (`host_room`) | done |
| P104 | Cards linked to a card: what holds for them, and what happens to them when it leaves | `Card.SetCardTarget`, `IsHasCardTarget`, `EVENT_LEAVE_FIELD` | `include/host_links.h`: an action writes the links, a filter asks for them, `host_link_ends` does what follows without a chain | done |
| P105 | Continuous Spells and Traps with an effect at their activation, and Spells and Traps that are sent to the Graveyard | `EVENT_FREE_CHAIN` on `TYPE_CONTINUOUS`, `EVENT_TO_GRAVE` | the moments the game's code had already; the page offered them only for others | done |
| P106 | Trap Monsters | `Duel.SpecialSummonStep` with `AddMonsterAttribute` | the game's own mark for them, with the values of the action: `host_trap_monster` | done |
| P107 | A player declares a Type, an attribute, a Level, a kind of card or a name; filters and changes ask for it | `Duel.AnnounceRace`, `AnnounceAttribute`, `AnnounceLevel`, `AnnounceType`, `AnnounceCard` | `include/host_show.h`: the game's own questions, the answer is kept for the card; bits 1 to 3 of byte 18 of a filter ask for it | done |
| P108 | Cards of a Deck are revealed, a number of them or until some fit, and then taken or put back; cards of a hand, Set cards | `Duel.ConfirmDecktop`, `ConfirmCards`, `SelectMatchingCard` in `LOCATION_DECK` | a bit for each card the effect has shown (`host_shown`), and a filter that asks for it | done |
| P109 | A hand stays revealed | `EFFECT_PUBLIC` | `duel_hand_revealed` | done |
| P110 | Counters with a name on a card, put, removed, all removed | `Card.AddCounter`, `RemoveCounter`, `Duel.IsCanRemoveCounter` | `include/host_counters.h`: Spell Counters and A-Counters are the game's own, the others a table of the port | done |
| P111 | Counters of a side or of the field as a cost or a condition | `Duel.RemoveCounter`, `GetCounter` | `host_counters_side`: first from the card that has most | done |
| P112 | An amount for each counter on a card, also one that left; a filter for cards with N of a kind | `Card.GetCounter`, `EFFECT_COUNTER_PERMIT` | the kind is in the high bits of the stat; what a card had is kept when it leaves | done |
| P113 | A Ritual Summon by any card, with a place and a filter for the monster and for the materials, exact Levels | `Ritual.AddProcGreater`, `AddProcEqual`, `Duel.SetRitualMaterial` | `include/host_rites.h`: a material can be chosen only when others can complete the total | done |
| P114 | A card that is the whole requirement of a Ritual Summon, or that is banished from the Graveyard for it | `EFFECT_RITUAL_LEVEL`, `EFFECT_EXTRA_RITUAL_MATERIAL` | `host_rite_says`; the game's own Ritual code asks for the first | done, the second not with Ritual Spells of the game |
| P115 | Fusion Materials of both fields, banished ones, only those that fit, or with the card itself | `Fusion.SummonEffTG` with `extrafil`, `gc` | bits of byte 13 and the filter at 36 of the action | done |
| P116 | A monster, a Trap or a Continuous Spell becomes an Equip Card of a monster, from anywhere | `Duel.Equip` with the card itself, `EFFECT_EQUIP_LIMIT` | `host_wear_it`: the game's own link between the two; `duel_0884FBB0` leaves such a Trap on the field | done |
| P117 | Monsters in the Spell and Trap Zone as Continuous Spells, and Summoned from there | `Duel.MoveToField` in `LOCATION_SZONE` with `EFFECT_CHANGE_TYPE` | `host_lay`; the game has the card there without a link, and it has no effects | done |
| P118 | A monster is equipped to another monster than the card, also from the Deck | `Duel.Equip` | byte 12 of the action | done |
| P119 | Up to 3 coins, or a die, with an action for each result | `Duel.TossCoin`, `TossDice` | byte 14 of the program and the high bits of byte 85 of the action | done |
| P120 | A card has the name of another one: always in some places, or for a time | `EFFECT_CHANGE_CODE` | `include/host_names.h`; the game's `duel_field_same_name` and `duel_grave_find_name` ask it, and so do its Tributes and equipment for a certain monster | done; a card of the game that looks for itself compares the number |
| P121 | Gemini monsters | `aux.EnableDualAttribute`, `EFFECT_DUAL_STATUS` | `include/host_gemini.h`: until it is awake its effects are negated as by an effect of the port | done; it is Summoned again by an effect, not by the menu for Summons |
| P122 | Free zones that cannot be used | `EFFECT_DISABLE_FIELD` | `include/host_zones.h`, asked by the game's `duel_zone_usable` | done; the outer zones, without a choice |
| P123 | The cards in the column of a card | `Card.GetColumnGroup` | bit 5 of byte 18 of a filter, with the number of *revealed cards* | done |
| P124 | Prohibitions for some Spells, Traps or effects only; Tribute Summons | `EFFECT_CANNOT_ACTIVATE`, `EFFECT_CANNOT_SUMMON` with a value | the filter of action 30, bit 16 of its mask | done; as long as a card is there |
| P125 | One type or attribute for each player | `Rivalry of Warlords` | action 75 | done; the player is not asked which one stays |
| P126 | The opponent chooses one of the actions | `Duel.SelectOption(1-tp)` | byte 61 of a program: 2 | done, at the activation |
| P127 | The name and effects of another monster | `Card.CopyEffect` | `include/host_copies.h`, through the game's `field_get_card` | done; effects of the game's own cards not seen running: they need the disc |
| P128 | An effect that stays tied to a throw | the flag effects of `Arcana Force` | condition 11, action 78 | done |
| P129 | A Spell or Trap that is Set again | `Card.CancelToGrave`, `Duel.ChangePosition` | action 77 | done |
| P130 | Damage as a gain, a gain as damage | `EFFECT_REVERSE_DAMAGE`, `EFFECT_REVERSE_RECOVER` | `host_damage`, `host_gain` | done |
| P131 | An effect given to another card | `Card.RegisterEffect` on a card that is not the source | `include/host_given.h`, byte 94 of a program: 2 | done for monsters of the field, not for effects by hand |
| P132 | What a monster can be Tributed or used for | `EFFECT_UNRELEASABLE_SUM`, `EFFECT_UNRELEASABLE_NONSUM`, `EFFECT_CANNOT_BE_FUSION_MATERIAL` with a value | `host_use_ok`, asked in `duel_can_tribute`, `duel_tributable`, the Ritual and Fusion materials | done; not for Synchro Summons |
| P133 | The game's substitutes for a Fusion Material, for one named material of a Fusion Monster | `EFFECT_FUSION_SUBSTITUTE` with `Fusion.AddProcMix(c, true, …)` | bit 16 of the limits; `host_picks_good` tries one of the cards as a substitute | done; a card of yours cannot be a substitute |

## Scripts written by hand (P22)

The game reads the same Lua as the [reference](duel-engine/LUA-REFERENCE.md). `tests/game-cards/script_test.py` gives all its effect examples to
the Lua of the game, and one of them is refused: `Effect.replacement`. The limits:

- A script that the game cannot run leaves the card without that effect, and a script that fails while it resolves does nothing at all. In both
  cases the console says the file, the line and why. A script that never ends is stopped.
- `phase_start` is for the Standby and the End Phase. `observe = "any"` is for Summons only and takes one more of the card's 4 effects when the card itself counts too.
- The cost can be life points and one other thing. `Cost.this_card` is for effects by hand.
- Targets on the field are chosen when the effect is activated, as in the game. Cards elsewhere are chosen when it resolves.
- From the hand only monsters, from the Graveyard only in your own Main Phase.
- An archetype or a card has to be written in the script between quotes, `archetype = "sky"`; a name that the script puts together is not found.
- The functions of `ctx` cannot Summon Tokens, put counters and so on: `Effect.game` can, it is what the editor writes for every row of the list, and it can be
  changed by hand. `script_test.py` compares 27,000 of them with the programs the page makes, and `tests/game-duel` plays all its scenarios with both.
- `summon-*.lua` files are still read only when they come from the editor's choices.

## Outside of the list

These are in EDOPro and not here. They need rules this game does not have, or were left out on purpose.

- Synchro, Xyz, Pendulum and Link Summons, their materials and zones: the game is from 2006.
- Changing ATK and DEF while the damage is calculated by an effect that is activated then; more than two attacks on the same monster.
- Copying the name or the effects of another card.
- Extra turns.
- Gemini monsters: the game has none.
- Counters with different names on the same card.
- Effects of cards in the banished pile, the Deck or the Extra Deck; an effect by hand of the Graveyard in the other player's turn.
- More than one coin; the start of the Battle Phase and of the Main Phases as moments.
- Naming a card or a type in the duel.

## How a row is added

1. A verb, a moment or a field in `duel/content/patch-js/card_writer.js` (choices, limits, the sentence), and the form in
   `duel/release/browser-solo/editor.js`.
   The Lua for it is in `programLua` there and in `duel/lua/effects/lua_game_effect.inc`, its description in `duel/lua/api/lua_api.json`.
2. Its number in `platform/web/ui/lib/game_cards.js` and `include/host_cards.h`; `platform/pc/cards.c` refuses what is out of range.
3. What it does in `include/host_effects.h`. A question of the game about its own cards gets one line under `#ifndef __MWERKS__`.
4. A card in `tests/game-duel/cards.js` and a scenario in `duel_test.c`. `write_all.js` tries the choice with every kind of card.
