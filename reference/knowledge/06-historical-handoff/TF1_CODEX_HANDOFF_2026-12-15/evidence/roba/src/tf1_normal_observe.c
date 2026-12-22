/* Native summon and battle observers. Original Group-1 admission remains
 * authoritative. The callsite hooks preserve their original collector,
 * publisher and queue calls.
 *
 * NORMAL +0x1E45C -> collector +0xB97F4, FLIP +0x1ED68 -> SAME collector.
 * SPECIAL +0x200A0 -> queue +0x49E40 is one verified code-8 producer,
 * ATTACK +0x34870 and DAMAGE STEP +0x35800 -> publisher +0xA9E94.
 */
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include "tf1_chain.h"
#include "constants.h"
#include "tf1_normal_observe.h"
#include "tf1_multi_trigger_probe.h"
#include "tf1_relations.h"
#include "tf1_api.h"
#include "tf1_deck_tools.h"
#include "tf1_engine.h"
#ifndef TF1_HOST_TEST
#include <pspkernel.h>
#endif
#define TF1_ONP_NORMAL_SITE 0x0001E45Cu
#define TF1_ONP_FLIP_SITE 0x0001ED68u
#define TF1_ONP_SPECIAL_SITE 0x000200A0u
#define TF1_ONP_COLLECTOR 0x000B97F4u
#define TF1_ONP_QUEUE 0x00049E40u
#define TF1_ONP_COLLECTOR_DELAY UINT32_C(0x00022F02)
#define TF1_ONP_SPECIAL_DELAY UINT32_C(0x304501FF)
#ifdef TF1_NATIVE_BATTLE_SUBSCRIPTIONS
#define TF1_ONP_ATTACK_SITE 0x00034870u
#define TF1_ONP_DAMAGE_SITE 0x00035800u
#define TF1_ONP_DAMAGE_DELAY UINT32_C(0x24040014)
#define TF1_ONP_PUBLISHER 0x000A9E94u
#define TF1_ONP_ATTACK_DELAY UINT32_C(0x38450001)
#define TF1_ONP_ATTACK_INDEX 3u
#define TF1_ONP_DAMAGE_INDEX 4u
#define TF1_ONP_DESTROY_INDEX 5u
#define TF1_ONP_DESTROY_SITE 0x000CABA0u
#define TF1_ONP_DESTROY_DELAY UINT32_C(0x24040016)
#define TF1_ONP_DEPARTURE_INDEX 6u
#define TF1_ONP_DEPARTURE_SITE 0x000C9D1Cu
#define TF1_ONP_DEPARTURE_DELAY UINT32_C(0x2404001B)
#define TF1_ONP_GY_INDEX 7u
#define TF1_ONP_GY_SITE 0x000E0878u
#define TF1_ONP_PLACE 0x000E8EFCu
#define TF1_ONP_GY_DELAY UINT32_C(0x02002021)
#define TF1_ONP_DRAW_INDEX 8u
#define TF1_ONP_DRAW_SITE 0x000D4E1Cu
#define TF1_ONP_DRAW_MOVE 0x000DFAD0u
#define TF1_ONP_DRAW_DELAY UINT32_C(0x02202021)
#define TF1_ONP_POSITION_INDEX 9u
#define TF1_ONP_POSITION_SITE 0x000CDC3Cu
#define TF1_ONP_POSITION_CONSUMER 0x000D0E88u
#define TF1_ONP_ACTIVE_COMMAND 0x0010D0C0u
#define TF1_ONP_ACTIVE_PHASE 0x0010D8D0u
#define TF1_ONP_POSITION_DELAY UINT32_C(0)
#define TF1_ONP_REVEAL_INDEX 10u
#define TF1_ONP_REVEAL_SITE 0x000D14C8u
#define TF1_ONP_REVEAL_UPDATE 0x000D8044u
#define TF1_ONP_REVEAL_DELAY UINT32_C(0x24060013)
#define TF1_ONP_BATTLE_DAMAGE_INDEX 11u
#define TF1_ONP_BATTLE_DAMAGE_SITE 0x000CDB4Cu
#define TF1_ONP_BATTLE_DAMAGE_CONSUMER 0x000CD508u
#define TF1_ONP_EFFECT_DAMAGE_INDEX 12u
#define TF1_ONP_LP_GAIN_INDEX 13u
#define TF1_ONP_LP_GAIN_SITE 0x000CDB3Cu
#define TF1_ONP_LP_GAIN_CONSUMER 0x000CD500u
#define TF1_ONP_BATTLE_END_INDEX 14u
#define TF1_ONP_BATTLE_END_SITE 0x00039C4Cu
#define TF1_ONP_TURN_SIDE 0x00111C60u
#define TF1_ONP_SET_INDEX 15u
#define TF1_ONP_SET_DIRECT_INDEX 16u
#define TF1_ONP_SET_SITE 0x000E08E4u
#define TF1_ONP_SET_DIRECT_SITE 0x000D748Cu
#define TF1_ONP_SET_PLACE 0x000DE84Cu
#define TF1_ONP_HAND_INDEX 17u
#define TF1_ONP_HAND_SITE 0x000E089Cu
#define TF1_ONP_HAND_APPEND 0x000E9E0Cu
#define TF1_ONP_DISCARD_INDEX 18u
#define TF1_ONP_DISCARD_SITE 0x000C36D4u
#define TF1_ONP_BANISH_INDEX 19u
#define TF1_ONP_BANISH_SITE 0x000E088Cu
#define TF1_ONP_BANISH_APPEND 0x000E8FA0u
#define TF1_ONP_ZONE_VISIBILITY 0x000D7C70u
#define TF1_ONP_BANISHED_SIDECAR 0x0DF0u
#define TF1_ONP_RELATION_INDEX 20u
#define TF1_ONP_RELATION_SITE 0x000CDD1Cu
#define TF1_ONP_RELATION_CONSUMER 0x000D4534u
#define TF1_ONP_ACTIVE_PRESENT 0x0010D8CCu
#define TF1_ONP_BATTLE_STEP_INDEX 21u
#define TF1_ONP_BATTLE_STEP_SITE 0x000348C4u
#define TF1_ONP_CALC_INDEX 22u
#define TF1_ONP_CALC_SITE 0x00035FB0u
#define TF1_ONP_PENDING_DAMAGE_INDEX 23u
#define TF1_ONP_PENDING_DAMAGE_SITE 0x00036610u
#define TF1_ONP_SHUFFLE_INDEX 24u
#define TF1_ONP_SHUFFLE_SITE 0x000CDE3Cu
#define TF1_ONP_SHUFFLE_CONSUMER 0x000D5568u
#define TF1_ONP_ATTEMPT_INDEX 25u
#define TF1_ONP_ATTEMPT_SITE 0x0001D8D0u
#define TF1_ONP_CHAIN_LINK_INDEX 28u
#define TF1_ONP_CHAIN_LINK_SITE 0x0004E0B8u
#define TF1_ONP_SELECTOR 0x0004AC60u
#define TF1_ONP_SELECTOR_CURSOR 0x0010CE64u
#define TF1_ONP_SELECTOR_STAGE 0x0010CF7Cu
#define TF1_ONP_CHAIN_NEGATION_INDEX 29u
#define TF1_ONP_CHAIN_RESOLUTION_SITE 0x0004D200u
#define TF1_ONP_RESOLVER 0x00049744u
#define TF1_ONP_CHAIN_RESOLUTION_INDEX 30u
#define TF1_ONP_CHAIN_WINDOW_INDEX 31u
#define TF1_ONP_CHAIN_WINDOW_SITE 0x0004E230u
#define TF1_ONP_MAIN_END_INDEX 32u
#define TF1_ONP_MAIN_END_SITE 0x0003E634u
#define TF1_ONP_MAIN_FINAL_INDEX 33u
#define TF1_ONP_MAIN_FINAL_SITE 0x0003E79Cu
#define TF1_ONP_DRAW_PHASE_INDEX 34u
#define TF1_ONP_DRAW_PHASE_SITE 0x0003AFC8u
#define TF1_ONP_TURNED_DOWN_INDEX 35u
#define TF1_ONP_MONSTER_SET_INDEX 36u
#define TF1_ONP_MONSTER_SET_SITE 0x000211E8u
#define TF1_ONP_BATTLE_REVEAL_INDEX 37u
#define TF1_ONP_FORCED_INDEX 40u
#define TF1_ONP_FORCED_SITE 0x0008BB20u
#define TF1_ONP_FORCED_QUEUE 0x0004A418u
#define TF1_ONP_PROXY_INDEX 41u
#define TF1_ONP_PROXY_SITE 0x000318B8u
#define TF1_ONP_CONTROL_INDEX 42u
#define TF1_ONP_CONTROL_SITE 0x000CDCCCu
#define TF1_ONP_CONTROL_CONSUMER 0x000D05ECu
#define TF1_ONP_EXCHANGE_INDEX 43u
#define TF1_ONP_EXCHANGE_SITE 0x000CDCDCu
#define TF1_ONP_EXCHANGE_CONSUMER 0x000D09D8u
#define TF1_ONP_MILL_INDEX 44u
#define TF1_ONP_SPELL_TRAP_REQUEST_INDEX 45u
#define TF1_ONP_SPELL_TRAP_REQUEST_SITE 0x0002FB60u
#define TF1_ONP_SPELL_TRAP_MATCHER 0x00049ECCu
#define TF1_ONP_PENDING_BASE 0x0010C9E0u
#define TF1_ONP_PENDING_COUNT 0x0010CE70u
#define TF1_ONP_PAIRED_SPELL_TRAP_INDEX 46u
#define TF1_ONP_PAIRED_SPELL_TRAP_SITE 0x0002FAF8u
#define TF1_ONP_PAIRED_SPELL_TRAP_MATCHER 0x0004A16Cu
#define TF1_ONP_ALT_SPELL_TRAP_INDEX 47u
#define TF1_ONP_ALT_SPELL_TRAP_SITE 0x0002FDB8u
#define TF1_ONP_ALT_PAIRED_SPELL_TRAP_INDEX 48u
#define TF1_ONP_ALT_PAIRED_SPELL_TRAP_SITE 0x0002FD70u
#define TF1_ONP_HAND_EFFECT_INDEX 49u
#define TF1_ONP_PAIRED_HAND_EFFECT_INDEX 50u
#define TF1_ONP_BATTLE_RETURN_INDEX 51u
#define TF1_ONP_BATTLE_RETURN_SITE 0x000CDBCCu
#define TF1_ONP_BATTLE_RETURN_CONSUMER 0x000CC428u
#define TF1_ONP_BATTLE_BUFFER_INDEX 52u
#define TF1_ONP_BATTLE_BUFFER_SITE 0x000CDB0Cu
#define TF1_ONP_BATTLE_BUFFER_CONSUMER 0x000CEF30u
#define TF1_ONP_MAIN_END_ALT_INDEX 53u
#define TF1_ONP_MAIN_END_ALT_SITE 0x0000117Cu
#define TF1_ONP_BANISH_DIRECT_INDEX 54u
#define TF1_ONP_BANISH_DIRECT_SITE 0x000D4C78u
#define TF1_ONP_DECK_FRONT_INDEX 55u
#define TF1_ONP_DECK_BACK_INDEX 56u
#define TF1_ONP_FUSION_DECK_INDEX 57u
#define TF1_ONP_DECK_CREATE_INDEX 58u
#define TF1_ONP_FUSION_CREATE_INDEX 59u
#define TF1_ONP_FUSION_REDIRECT_INDEX 60u
#define TF1_ONP_DECK_REORDER_FRONT_INDEX 61u
#define TF1_ONP_DECK_REORDER_BACK_INDEX 62u
#define TF1_ONP_HAND_SHUFFLE_INDEX 63u
#define TF1_ONP_HAND_SHUFFLE_SITE 0x000D6B5Cu
#define TF1_ONP_HAND_SHUFFLE_CONSUMER 0x000EA5B0u
#define TF1_ONP_TURN_CHANGE_INDEX 64u
#define TF1_ONP_TURN_CHANGE_SITE 0x000CD93Cu
#define TF1_ONP_TURN_CHANGE_CONSUMER 0x000D5974u
#define TF1_ONP_TURN_COUNT 0x00111C64u
#define TF1_ONP_BATTLE_START_INDEX 65u
#define TF1_ONP_BATTLE_START_SITE 0x000CD9ECu
#define TF1_ONP_BATTLE_START_CONSUMER 0x000D5B04u
#define TF1_ONP_DUEL_PHASE 0x00111C6Cu
#define TF1_ONP_MAIN1_START_INDEX 66u
#define TF1_ONP_MAIN2_START_INDEX 67u
#define TF1_ONP_END_START_INDEX 68u
#define TF1_ONP_DRAW_START_INDEX 69u
#define TF1_ONP_STANDBY_START_INDEX 70u
#define TF1_ONP_PHASE_SCHEDULER 0x00111C8Cu
#define TF1_ONP_PHASE_SUBSTAGE 0x00111C90u
#define TF1_ONP_BATTLE_SKIP_INDEX 71u
#define TF1_ONP_BATTLE_STAGE 0x00111C9Cu
#define TF1_ONP_BATTLE_SKIP_FLAG 0x00111CA4u
#define TF1_ONP_BATTLE_SKIP_ALT_INDEX 72u
#define TF1_ONP_BATTLE_SKIP_STAGE_INDEX 73u
#define TF1_ONP_ATTACK_NEGATED_INDEX 74u
#define TF1_ONP_ATTACK_NEGATED_SITE 0xCDAFCu
#define TF1_ONP_ATTACK_NEGATED_CONSUMER 0xCEE7Cu
#define TF1_ONP_CHAIN_RECEIVE_INDEX 75u
#define TF1_ONP_CHAIN_READ_INDEX 76u
#define TF1_ONP_CHAIN_RECEIVE_SITE 0x48400u
#define TF1_ONP_CHAIN_RECEIVE 0xEFB1Cu
#define TF1_ONP_CHAIN_READ_SITE 0xEFB4Cu
#define TF1_ONP_CHAIN_READ 0xF69F8u
#define TF1_ONP_CHAIN_READ_DELAY 0x2484C6D0u
#define TF1_ONP_CHAIN_BUFFER 0x10C6D0u
#define TF1_ONP_CHAIN_REPLAY_INDEX 77u
#define TF1_ONP_CHAIN_REPLAY_SITE 0x2F84Cu
#define TF1_ONP_CHAIN_REPLAY_DELAY 0xAC44CE6Cu
#define TF1_ONP_DESTRUCTION_REQUEST_INDEX 78u
#define TF1_ONP_ACTIVATION_INDEX 79u
#define TF1_ONP_EFFECT_ACTIVATION_INDEX 80u
#define TF1_ONP_SPECIAL_RESULT_ROUTE_INDEX 81u
#define TF1_ONP_SPECIAL_RESULT_ROUTE_SITE 0x20680u
#define TF1_ONP_SPECIAL_NATIVE_STEP 0x1F324u
#define TF1_ONP_SUMMON_ACTION 0x10D0A4u
#define TF1_ONP_NORMAL_TRIBUTE_COUNTS 0x10D0ACu
#define TF1_ONP_SUMMON_ACTION_MODE 0x10D0BBu
#define TF1_ONP_SPECIAL_ALT_ROUTE_INDEX 82u
#define TF1_ONP_SPECIAL_ALT_ROUTE_SITE 0x20698u
#define TF1_ONP_SPECIAL_ALT_NATIVE_STEP 0x200D0u
#define TF1_ONP_HAND_VISIBILITY_INDEX 83u
#define TF1_ONP_HAND_VISIBILITY_SITE 0xCDE1Cu
#define TF1_ONP_HAND_VISIBILITY_CONSUMER 0xD6D74u
#define TF1_ONP_PLAYER_STATUS_OFFSET 0x11Cu
#define TF1_ONP_CONTROL_EXCHANGED_INDEX 84u
#define TF1_ONP_DECK_GRAVEYARD_INDEX 85u
#define TF1_ONP_DECK_GRAVEYARD_SITE 0xCDEACu
#define TF1_ONP_DECK_GRAVEYARD_CONSUMER 0xD6A40u
#define TF1_ONP_LP_PAID_INDEX 86u
#define TF1_ONP_LP_DEDUCTED_INDEX 87u
#define TF1_ONP_CARD_REVEAL_INDEX 88u
#define TF1_ONP_CARD_REVEAL_SITE 0xCDBACu
#define TF1_ONP_CARD_REVEAL_CONSUMER 0xD6580u
#define TF1_ONP_ATTACK_TARGET_INDEX 89u
#define TF1_ONP_DIRECT_ATTACK_INDEX 90u
#define TF1_ONP_ATTACK_REDECLARED_INDEX 91u
#define TF1_ONP_DRAW_SKIP_INDEX 92u
#define TF1_ONP_DRAW_SKIP_SITE 0x3AAD4u
#define TF1_ONP_DRAW_SKIP_CLEAR 0xC0AF4u
#define TF1_ONP_STANDBY_SKIP_INDEX 93u
#define TF1_ONP_STANDBY_DISPATCH_SLOT 0x10AC88u
#define TF1_ONP_STANDBY_DISPATCH_TARGET 0x405C4u
#define TF1_ONP_MAIN1_SKIP_INDEX 94u
#define TF1_ONP_MAIN1_DISPATCH_SLOT 0x10AC8Cu
#define TF1_ONP_MAIN1_DISPATCH_TARGET 0x3E208u
#define TF1_ONP_END_SKIP_INDEX 95u
#define TF1_ONP_END_DISPATCH_SLOT 0x10AC90u
#define TF1_ONP_END_DISPATCH_TARGET 0x3D594u
#define TF1_ONP_TURN_SKIP_INDEX 96u
#define TF1_ONP_TURN_SKIP_SITE 0xCDB1Cu
#define TF1_ONP_TURN_SKIP_CONSUMER 0xD5D50u
#define TF1_ONP_TURN_SKIP_CLEAR_INDEX 97u
#define TF1_ONP_TURN_SKIP_CLEAR_SITE 0xCD92Cu
#define TF1_ONP_TURN_SKIP_CLEAR_CONSUMER 0xD5B54u
#define TF1_ONP_STANDBY_END_INDEX 98u
#define TF1_ONP_DRAW_END_INDEX 99u
#define TF1_ONP_DRAW_DISPATCH_SLOT 0x10AC84u
#define TF1_ONP_DRAW_DISPATCH_TARGET 0x3A98Cu
#define TF1_ONP_END_PHASE_END_INDEX 100u
#define TF1_ONP_MAIN_SEQUENCE_END_INDEX 101u
#define TF1_ONP_BATTLE_PROTECTION_INDEX 102u
#define TF1_ONP_ROCKET_PENALTY_INDEX 103u
#define TF1_ONP_ROCKET_PENALTY_SITE 0xCDC5Cu
#define TF1_ONP_ROCKET_PENALTY_CONSUMER 0xD1568u
#define TF1_ONP_FIELD_RECORD_HEAD 0x3Au
#define TF1_ONP_FIELD_RECORD_POOL 0x276Cu
#define TF1_ONP_FIELD_RECORD_COUNT 512u
#define TF1_ONP_AMAZONESS_PENALTY_INDEX 104u
#define TF1_ONP_EXARION_PENALTY_INDEX 105u
#define TF1_ONP_BATTLE_ATK_PENALTY_INDEX 106u
#define TF1_ONP_TOKEN_PLACED_INDEX 107u
#define TF1_ONP_TOKEN_PLACED_SITE 0xCCB7Cu
#define TF1_ONP_TOKEN_NOTIFY 0xF7588u
#define TF1_ONP_TOKEN_CLASSIFIER 0xFC160u
#define TF1_ONP_TOKEN_REMOVED_INDEX 108u
#define TF1_ONP_TOKEN_REMOVED_SITE 0xCDC0Cu
#define TF1_ONP_TOKEN_REMOVED_CONSUMER 0xD203Cu
#define TF1_ONP_GRAVEYARD_DEPARTURE_INDEX 109u
#define TF1_ONP_GRAVEYARD_DEPARTURE_SITE 0xE06E0u
#define TF1_ONP_GRAVEYARD_REMOVE 0xE9118u
#define TF1_ONP_DECK_DEPARTURE_INDEX 110u
#define TF1_ONP_HAND_DEPARTURE_INDEX 111u
#define TF1_ONP_DECK_REMOVE_SITE 0xE06D0u
#define TF1_ONP_DECK_REMOVE 0xDF9F4u
#define TF1_ONP_HAND_REMOVE_SITE 0xE0710u
#define TF1_ONP_HAND_REMOVE 0xE9ED8u
#define TF1_ONP_FUSION_DECK_DEPARTURE_INDEX 112u
#define TF1_ONP_FUSION_DECK_REMOVE_SITE 0xE06C0u
#define TF1_ONP_FUSION_DECK_REMOVE 0xDFB10u
#define TF1_ONP_BANISHED_DEPARTURE_INDEX 113u
#define TF1_ONP_BANISHED_REMOVE_SITE 0xE97D0u
#define TF1_ONP_BANISHED_REMOVE 0xE96C0u
#define TF1_ONP_FIELD_DEPARTURE_COMMIT_INDEX 114u
#define TF1_ONP_FIELD_CLEAR_SITE 0xE07A8u
#define TF1_ONP_FIELD_CLEAR 0xE0620u
#define TF1_ONP_DRAW_SHORTFALL_INDEX 115u
#define TF1_ONP_DRAW_SHORTFALL_SITE 0xCDE4Cu
#define TF1_ONP_DRAW_CONSUMER 0xD4CBCu
#define TF1_ONP_DRAW_REQUEST_INDEX 116u
#define TF1_ONP_DRAW_REQUEST_SITE 0xBE454u
#define TF1_ONP_COMMAND_INSERT 0xCD700u
#define TF1_ONP_COMMAND_COUNT 0x10D8C8u
#define TF1_ONP_COMMAND_CAPACITY 256u
#define TF1_ONP_DRAW_OPENING_FIRST_INDEX 117u
#define TF1_ONP_DRAW_OPENING_SECOND_INDEX 118u
#define TF1_ONP_DRAW_FIXED_FIRST_INDEX 119u
#define TF1_ONP_DRAW_FIXED_SECOND_INDEX 120u
#define TF1_ONP_DRAW_BATCH_COMPLETED_INDEX 121u
#define TF1_ONP_DRAW_DECK_POP_INDEX 122u
#define TF1_ONP_DRAW_DECK_POP_SITE 0xDFAE4u
#define TF1_ONP_DRAW_DECK_POP 0xDF934u
#define TF1_ONP_DRAW_REDIRECTED_INDEX 123u
#define TF1_ONP_COUNTERS_CHANGED_INDEX 124u
#define TF1_ONP_COUNTERS_CHANGED_SITE 0xCDCBCu
#define TF1_ONP_COUNTER_CONSUMER 0xD1914u
#define TF1_ONP_COUNTERS_CLEARED_INDEX 125u
#define TF1_ONP_COUNTERS_CLEARED_ALT_INDEX 126u
#define TF1_ONP_FACE_DOWN_CLEANUP 0xD9730u
#define TF1_ONP_SPELL_TRAP_FACE_INDEX 127u
#define TF1_ONP_RELATION_REMOVED_INDEX 128u
#define TF1_ONP_TRIBUTE_REQUEST_INDEX 129u
#define TF1_ONP_TRIBUTE_COMMIT_INDEX 130u
#define TF1_ONP_TRIBUTE_CLEAR_INDEX 131u
#define TF1_ONP_HAND_TRIBUTE_REQUEST_INDEX 132u
#define TF1_ONP_TRIBUTE_NORMAL_ORIGIN_INDEX 133u
#define TF1_ONP_RITUAL_FIELD_INDEX 134u
#define TF1_ONP_RITUAL_HAND_INDEX 135u
#define TF1_ONP_VALKYRION_FIELD_INDEX 136u
#define TF1_ONP_VALKYRION_HAND_INDEX 137u
#define TF1_ONP_VALKYRION_SUMMON_INDEX 138u
#define TF1_ONP_RITUAL_SUMMON_INDEX 139u
#define TF1_ONP_SPECIAL_SUBMIT_INDEX 140u
#define TF1_ONP_FUSION_SUMMON_INDEX 141u
#define TF1_ONP_REVIVAL_SUMMON_INDEX 142u
#define TF1_ONP_DECK_SUMMON_INDEX 143u
#define TF1_ONP_DECK_SUMMON_ALT_INDEX 144u
#define TF1_ONP_FUTURE_FUSION_SUMMON_INDEX 145u
#define TF1_ONP_COPIED_SPELL_INDEX 146u
#define TF1_ONP_FUSION_MATERIALS_INDEX 147u
#define TF1_ONP_DEFUSION_SUMMON_INDEX 148u
#define TF1_ONP_BATTLE_CLEANUP_INDEX 149u
#define TF1_ONP_BATTLE_CLEANUP_ENTRY 0x10AB68u
#define TF1_ONP_BATTLE_CLEANUP_TARGET 0x38D6Cu
#define TF1_ONP_BATTLE_CLEANUP_SUBSTAGE 0x111CA0u
#define TF1_ONP_OFF_FIELD_EFFECT_INDEX 150u
#define TF1_ONP_OFF_FIELD_EFFECT_DISPATCH 0x31D18u
#define TF1_ONP_DAMAGE_CANCEL_INDEX 151u
#define TF1_ONP_DAMAGE_CANCEL_SITE 0xCDB6Cu
#define TF1_ONP_DAMAGE_CANCEL_CONSUMER 0xCD678u
#define TF1_ONP_PENDING_DAMAGE_RECORDS 0x10C63Cu
#define TF1_ONP_LP_ASSIGNED_INDEX 152u
#define TF1_ONP_LP_ASSIGNED_SITE 0xCDB5Cu
#define TF1_ONP_LP_ASSIGNED_CONSUMER 0xCD510u
#define TF1_ONP_FIELD_SHUFFLE_INDEX 153u
#define TF1_ONP_FIELD_SHUFFLE_SITE 0xCC164u
#define TF1_ONP_FIELD_SHUFFLE_NOTIFY 0xF7588u
#define TF1_ONP_SOURCE_REORDER_28_INDEX 154u
#define TF1_ONP_SOURCE_REORDER_29_INDEX 155u
#define TF1_ONP_DECKS_REVERSED_INDEX 156u
#define TF1_ONP_DECKS_REVERSED_SITE 0xCDE8Cu
#define TF1_ONP_DECKS_REVERSED_CONSUMER 0xD5670u
#define TF1_ONP_DECK_REVERSE_FLAGS 0x110444u
#define TF1_ONP_COIN_RESULT_INDEX 157u
#define TF1_ONP_DIE_RESULT_INDEX 158u
#define TF1_ONP_HAND_CARD_REVEAL_INDEX 159u
#define TF1_ONP_HAND_CARD_REVEAL_SITE 0xD6D04u
#define TF1_ONP_HAND_CARD_REVEAL_NOTIFY 0xF7588u
#define TF1_ONP_FIELD_CARD_ID_INDEX 160u
#define TF1_ONP_FIELD_CARD_ID_SITE 0xCDD3Cu
#define TF1_ONP_FIELD_CARD_ID_CONSUMER 0xD487Cu
#define TF1_ONP_DESCRIPTOR_KEY_MAP 0x110458u
#define TF1_ONP_OFF_FIELD_CARD_ID_INDEX 161u
#define TF1_ONP_BATTLE_BUFFER_CARD_ID_INDEX 162u
#define TF1_ONP_DESCRIPTOR_ID_CLEARED_INDEX 163u
#define TF1_ONP_BATTLE_STATE_FLAG_INDEX 164u
#define TF1_ONP_BATTLE_STATE_FLAG_LOCAL_INDEX 165u
#define TF1_ONP_BATTLE_STATE_FLAGS 0x110444u
#define TF1_ONP_BATTLE_STATE_FLAG_TARGETED_INDEX 166u
#define TF1_ONP_BATTLE_STATE_FLAG_DIRECT_INDEX 167u
#define TF1_ONP_BATTLE_STATE_FLAG_1C_INDEX 168u
#define TF1_ONP_BATTLE_STATE_FLAG_1D_INDEX 169u
#define TF1_ONP_BATTLE_STATE_FLAG_1E_INDEX 170u
#define TF1_ONP_FIELD_ENVIRONMENT_INDEX 171u
#define TF1_ONP_FIELD_ENVIRONMENT 0x110450u
#define TF1_ONP_EVENTS 172u
#else
#define TF1_ONP_EVENTS 3u
#endif
/* A native path must never become an implicit parallel global event bus.
 * Each dispatch is tied to an original JAL and calls that original exactly
 * once, with existing arguments and its original return semantics. */
static const unsigned s_event_codes[TF1_ONP_EVENTS] = {
    TF1_NATIVE_EVENT_NORMAL_SUMMON,TF1_NATIVE_EVENT_FLIP_SUMMON,TF1_NATIVE_EVENT_SPECIAL_SUMMON
#ifdef TF1_NATIVE_BATTLE_SUBSCRIPTIONS
    ,TF1_NATIVE_EVENT_ATTACK_DECLARED,TF1_NATIVE_EVENT_DAMAGE_STEP_STARTED,TF1_NATIVE_EVENT_BATTLE_DESTROYED,TF1_NATIVE_EVENT_FIELD_DEPARTURE,TF1_NATIVE_EVENT_SENT_TO_GRAVEYARD,TF1_NATIVE_EVENT_DRAW,TF1_NATIVE_EVENT_POSITION_CHANGED,TF1_NATIVE_EVENT_MONSTER_REVEALED,TF1_NATIVE_EVENT_BATTLE_DAMAGE,TF1_NATIVE_EVENT_EFFECT_DAMAGE,TF1_NATIVE_EVENT_LP_GAINED,TF1_NATIVE_EVENT_BATTLE_PHASE_END,TF1_NATIVE_EVENT_SPELL_TRAP_SET,TF1_NATIVE_EVENT_SPELL_TRAP_SET,TF1_NATIVE_EVENT_ADDED_TO_HAND,TF1_NATIVE_EVENT_HAND_DISCARD,TF1_NATIVE_EVENT_CARD_BANISHED,TF1_NATIVE_EVENT_RELATION_ESTABLISHED,TF1_NATIVE_EVENT_BATTLE_STEP,TF1_NATIVE_EVENT_DAMAGE_CALCULATION,TF1_NATIVE_EVENT_BATTLE_DAMAGE_PENDING,TF1_NATIVE_EVENT_DECK_SHUFFLED,TF1_NATIVE_EVENT_NORMAL_SUMMON_ATTEMPT,
    TF1_NATIVE_EVENT_FLIP_SUMMON_ATTEMPT,TF1_NATIVE_EVENT_SPECIAL_SUMMON_ATTEMPT,
    TF1_NATIVE_EVENT_CHAIN_LINK_ACCEPTED,TF1_NATIVE_EVENT_CHAIN_LINK_NEGATED,
    TF1_NATIVE_EVENT_CHAIN_LINK_RESOLUTION_ENDED,TF1_NATIVE_EVENT_CHAIN_LINK_ACCEPTED,
    TF1_NATIVE_EVENT_MAIN_PHASE_END_EARLY,TF1_NATIVE_EVENT_MAIN_PHASE_END_FINAL,TF1_NATIVE_EVENT_DRAW_PHASE,
    TF1_NATIVE_EVENT_MONSTER_TURNED_DOWN,TF1_NATIVE_EVENT_MONSTER_SET,
    TF1_NATIVE_EVENT_BATTLE_REVEAL_REQUESTED,TF1_NATIVE_EVENT_BATTLE_REVEAL_REQUESTED,
    TF1_NATIVE_EVENT_BATTLE_REVEAL_REQUESTED,TF1_NATIVE_EVENT_FORCED_ACTIVATION_REQUESTED,
    TF1_NATIVE_EVENT_DIAMOND_DUDE_PROXY_REQUESTED,TF1_NATIVE_EVENT_CONTROL_CHANGED,
    TF1_NATIVE_EVENT_CONTROL_CHANGED,TF1_NATIVE_EVENT_DECK_MILLED,TF1_NATIVE_EVENT_SPELL_TRAP_REQUEST_ADMITTED,
    TF1_NATIVE_EVENT_SPELL_TRAP_REQUEST_ADMITTED,TF1_NATIVE_EVENT_SPELL_TRAP_REQUEST_ADMITTED,
    TF1_NATIVE_EVENT_SPELL_TRAP_REQUEST_ADMITTED,TF1_NATIVE_EVENT_HAND_EFFECT_REQUEST_ADMITTED,
    TF1_NATIVE_EVENT_HAND_EFFECT_REQUEST_ADMITTED,TF1_NATIVE_EVENT_BATTLE_PARTICIPANT_RETURNED,
    TF1_NATIVE_EVENT_BATTLE_PARTICIPANT_BUFFERED,TF1_NATIVE_EVENT_MAIN_PHASE_END_EARLY,
    TF1_NATIVE_EVENT_CARD_BANISHED,TF1_NATIVE_EVENT_ADDED_TO_DECK,
    TF1_NATIVE_EVENT_ADDED_TO_DECK,TF1_NATIVE_EVENT_ADDED_TO_FUSION_DECK,
    TF1_NATIVE_EVENT_ADDED_TO_DECK,TF1_NATIVE_EVENT_ADDED_TO_FUSION_DECK,
    TF1_NATIVE_EVENT_ADDED_TO_FUSION_DECK,TF1_NATIVE_EVENT_DECK_REORDERED,
    TF1_NATIVE_EVENT_DECK_REORDERED,TF1_NATIVE_EVENT_HAND_SHUFFLED,
    TF1_NATIVE_EVENT_TURN_CHANGED,TF1_NATIVE_EVENT_BATTLE_PHASE_STARTED,
    TF1_NATIVE_EVENT_MAIN_PHASE_1_STARTED,TF1_NATIVE_EVENT_MAIN_PHASE_2_STARTED,
    TF1_NATIVE_EVENT_END_PHASE_STARTED,TF1_NATIVE_EVENT_DRAW_PHASE_STARTED,TF1_NATIVE_EVENT_STANDBY_PHASE_STARTED,
    TF1_NATIVE_EVENT_BATTLE_PHASE_SKIPPED,TF1_NATIVE_EVENT_BATTLE_PHASE_SKIPPED,
    TF1_NATIVE_EVENT_BATTLE_PHASE_SKIPPED,TF1_NATIVE_EVENT_ATTACK_NEGATED,
    TF1_NATIVE_EVENT_CHAIN_LINK_RESOLUTION_ENDED,TF1_NATIVE_EVENT_CHAIN_LINK_RESOLUTION_ENDED,
    TF1_NATIVE_EVENT_CHAIN_LINK_RESOLUTION_ENDED,TF1_NATIVE_EVENT_DESTRUCTION_REQUESTED,TF1_NATIVE_EVENT_SPELL_TRAP_ACTIVATED,
    TF1_NATIVE_EVENT_SPELL_TRAP_EFFECT_ACTIVATED,TF1_NATIVE_EVENT_SPECIAL_SUMMON,
    TF1_NATIVE_EVENT_SPECIAL_SUMMON,TF1_NATIVE_EVENT_HAND_VISIBILITY_CHANGED,TF1_NATIVE_EVENT_CONTROL_EXCHANGED,
    TF1_NATIVE_EVENT_DECK_GRAVEYARD_EXCHANGED,TF1_NATIVE_EVENT_LP_PAID,TF1_NATIVE_EVENT_LP_DEDUCTED,
    TF1_NATIVE_EVENT_CARD_REVEAL_REQUESTED,TF1_NATIVE_EVENT_ATTACK_TARGETED,
    TF1_NATIVE_EVENT_DIRECT_ATTACK_DECLARED,TF1_NATIVE_EVENT_ATTACK_REDECLARED,TF1_NATIVE_EVENT_DRAW_PHASE_SKIPPED,
    TF1_NATIVE_EVENT_STANDBY_PHASE_SKIPPED,TF1_NATIVE_EVENT_MAIN_PHASE_1_SKIPPED,
    TF1_NATIVE_EVENT_END_PHASE_SKIPPED,TF1_NATIVE_EVENT_TURN_SKIP_APPLIED,
    TF1_NATIVE_EVENT_TURN_SKIP_CLEARED,TF1_NATIVE_EVENT_STANDBY_PHASE_ENDED,
    TF1_NATIVE_EVENT_DRAW_PHASE_ENDED,TF1_NATIVE_EVENT_END_PHASE_ENDED,
    TF1_NATIVE_EVENT_MAIN_SEQUENCE_ENDED,TF1_NATIVE_EVENT_BATTLE_PROTECTION_APPLIED,TF1_NATIVE_EVENT_ROCKET_WARRIOR_PENALTY_APPLIED,TF1_NATIVE_EVENT_AMAZONESS_BLOWPIPER_PENALTY_APPLIED,TF1_NATIVE_EVENT_EXARION_UNIVERSE_PENALTY_APPLIED,TF1_NATIVE_EVENT_BATTLE_ATK_PENALTY_APPLIED,TF1_NATIVE_EVENT_TOKEN_PLACED,TF1_NATIVE_EVENT_TOKEN_REMOVED,TF1_NATIVE_EVENT_GRAVEYARD_DEPARTURE,TF1_NATIVE_EVENT_DECK_DEPARTURE,
    TF1_NATIVE_EVENT_HAND_DEPARTURE,TF1_NATIVE_EVENT_FUSION_DECK_DEPARTURE,TF1_NATIVE_EVENT_BANISHED_DEPARTURE,
    TF1_NATIVE_EVENT_FIELD_DEPARTURE_COMMITTED,TF1_NATIVE_EVENT_DRAW_SHORTFALL,
    TF1_NATIVE_EVENT_DRAW_REQUEST_ADMITTED,TF1_NATIVE_EVENT_DRAW_REQUEST_ADMITTED,
    TF1_NATIVE_EVENT_DRAW_REQUEST_ADMITTED,TF1_NATIVE_EVENT_DRAW_REQUEST_ADMITTED,
    TF1_NATIVE_EVENT_DRAW_REQUEST_ADMITTED,TF1_NATIVE_EVENT_DRAW_BATCH_COMPLETED,
    TF1_NATIVE_EVENT_DECK_DEPARTURE,TF1_NATIVE_EVENT_DRAW_REDIRECTED_TO_FUSION_DECK,
    TF1_NATIVE_EVENT_COUNTERS_CHANGED,TF1_NATIVE_EVENT_COUNTERS_CLEARED_ON_SET,
    TF1_NATIVE_EVENT_COUNTERS_CLEARED_ON_SET,TF1_NATIVE_EVENT_SPELL_TRAP_FACE_CHANGED,TF1_NATIVE_EVENT_RELATION_REMOVED,TF1_NATIVE_EVENT_TRIBUTE_REQUEST_ADMITTED,TF1_NATIVE_EVENT_TRIBUTE_COMMITTED,TF1_NATIVE_EVENT_TRIBUTE_COMMITTED,TF1_NATIVE_EVENT_TRIBUTE_REQUEST_ADMITTED,TF1_NATIVE_EVENT_TRIBUTE_REQUEST_ADMITTED,TF1_NATIVE_EVENT_TRIBUTE_REQUEST_ADMITTED,TF1_NATIVE_EVENT_TRIBUTE_REQUEST_ADMITTED,
    TF1_NATIVE_EVENT_TRIBUTE_REQUEST_ADMITTED,TF1_NATIVE_EVENT_TRIBUTE_REQUEST_ADMITTED,
    TF1_NATIVE_EVENT_SPECIAL_SUMMON,TF1_NATIVE_EVENT_SPECIAL_SUMMON,TF1_NATIVE_EVENT_SPECIAL_SUMMON,
    TF1_NATIVE_EVENT_SPECIAL_SUMMON,TF1_NATIVE_EVENT_SPECIAL_SUMMON,TF1_NATIVE_EVENT_SPECIAL_SUMMON,
    TF1_NATIVE_EVENT_SPECIAL_SUMMON,TF1_NATIVE_EVENT_SPECIAL_SUMMON,
    TF1_NATIVE_EVENT_COPIED_SPELL_RESOLUTION_ENDED,TF1_NATIVE_EVENT_FUSION_MATERIALS_RECORDED,
    TF1_NATIVE_EVENT_SPECIAL_SUMMON,TF1_NATIVE_EVENT_BATTLE_CLEANUP_COMPLETED,
    TF1_NATIVE_EVENT_OFF_FIELD_EFFECT_REQUEST_ADMITTED,TF1_NATIVE_EVENT_BATTLE_DAMAGE_CANCELLED,
    TF1_NATIVE_EVENT_LP_ASSIGNED,TF1_NATIVE_EVENT_FIELD_MONSTERS_SHUFFLED,
    TF1_NATIVE_EVENT_SOURCE_ZONE_REORDERED,TF1_NATIVE_EVENT_SOURCE_ZONE_REORDERED,
    TF1_NATIVE_EVENT_DECKS_REVERSED,TF1_NATIVE_EVENT_COINS_TOSSED,TF1_NATIVE_EVENT_DIE_ROLLED,
    TF1_NATIVE_EVENT_HAND_CARD_REVEAL_REQUESTED,
    TF1_NATIVE_EVENT_FIELD_CARD_ID_CHANGED,
    TF1_NATIVE_EVENT_OFF_FIELD_CARD_ID_CHANGED,
    TF1_NATIVE_EVENT_BATTLE_BUFFER_CARD_ID_CHANGED,
    TF1_NATIVE_EVENT_CARD_DESCRIPTOR_ID_CLEARED,
    TF1_NATIVE_EVENT_BATTLE_STATE_FLAG_CHANGED,
    TF1_NATIVE_EVENT_BATTLE_STATE_FLAG_CHANGED,
    TF1_NATIVE_EVENT_BATTLE_STATE_FLAG_CHANGED,
    TF1_NATIVE_EVENT_BATTLE_STATE_FLAG_CHANGED,
    TF1_NATIVE_EVENT_BATTLE_STATE_FLAG_CHANGED,
    TF1_NATIVE_EVENT_BATTLE_STATE_FLAG_CHANGED,
    TF1_NATIVE_EVENT_BATTLE_STATE_FLAG_CHANGED,
    TF1_NATIVE_EVENT_FIELD_ENVIRONMENT_CHANGED
#endif
};
static unsigned s_counts[TF1_ONP_EVENTS],s_installed[TF1_ONP_EVENTS],s_ticks;
static volatile uint32_t s_events[TF1_ONP_EVENTS],s_requests[TF1_ONP_EVENTS];
static volatile uint32_t s_queued[TF1_ONP_EVENTS],s_skipped[TF1_ONP_EVENTS];
static uint32_t s_logged_events[TF1_ONP_EVENTS],s_logged_requests[TF1_ONP_EVENTS];
static uint32_t s_logged_queued[TF1_ONP_EVENTS],s_logged_skipped[TF1_ONP_EVENTS];
static void (*s_collector)(int,int);
static int (*s_queue)(uint32_t,uint32_t,uint32_t);

uint32_t tf1_onp_native_jal(uintptr_t base) {
    return UINT32_C(0x0C000000) |
        (((uint32_t)(base+TF1_ONP_COLLECTOR)>>2)&UINT32_C(0x03FFFFFF));
}
int tf1_onp_native_site_matches(uintptr_t base,uint32_t jal,uint32_t delay) {
    return jal==tf1_onp_native_jal(base) && delay==TF1_ONP_COLLECTOR_DELAY;
}
#ifdef TF1_NATIVE_BATTLE_SUBSCRIPTIONS
static void (*s_banish_append)(const uint32_t *,unsigned);
static int (*s_zone_visible)(unsigned,unsigned,unsigned);
static void (*s_hand_append)(unsigned,const uint32_t *);
static void (*s_set_place)(unsigned,unsigned,const uint32_t *,unsigned);
static void (*s_gain_consumer)(void);
static void (*s_damage_cancel_consumer)(void);
static void (*s_lp_assigned_consumer)(void);
static void (*s_field_shuffle_notify)(unsigned,unsigned,unsigned,unsigned);
static void (*s_damage_consumer)(void);
static void (*s_shuffle_consumer)(void);
static int (*s_selector)(void);
static int (*s_resolver)(Tf1EffectContext *,Tf1EffectContext *);
static void (*s_relation_consumer)(void);
static void (*s_rocket_penalty_consumer)(void);
static void (*s_token_notify)(unsigned,unsigned,unsigned,unsigned);
static int (*s_token_classifier)(unsigned);
static void (*s_token_remove_consumer)(void);
static uint32_t (*s_field_clear)(void *);
static uint32_t (*s_banished_remove)(unsigned,unsigned);
static uint32_t (*s_fusion_deck_remove)(unsigned,const uint32_t *);
static uint32_t (*s_deck_remove)(unsigned,const uint32_t *);
static uint32_t (*s_hand_remove)(unsigned,const uint32_t *);
static uint32_t (*s_graveyard_remove)(unsigned,const uint32_t *);
static void (*s_control_consumer)(void);
static void (*s_battle_return_consumer)(void);
static void (*s_battle_buffer_consumer)(void);
static void (*s_attack_negated_consumer)(void);
static int (*s_special_native_step)(void);
static int (*s_special_alt_native_step)(void);
static unsigned s_special_result_step;
static uint32_t s_valkyrion_action;
static unsigned s_valkyrion_phase;
static uint32_t s_spell_summon_action,s_spell_summon_method,s_spell_summon_constructor;
static unsigned s_spell_summon_phase;
static int (*s_chain_receive)(void);
static int (*s_chain_read)(void *);
typedef struct Tf1ChainRead {
    int length;
    uint16_t command;
} Tf1ChainRead;
/* Only live during the synchronous native receive call. */
static Tf1ChainRead *s_chain_read_capture;
static uint32_t (*s_battle_return_lookup)(unsigned);
static void (*s_exchange_consumer)(void);
static void (*s_position_consumer)(void);
static void (*s_reveal_update)(unsigned,unsigned,unsigned,unsigned);
static int (*s_spell_trap_matcher)(uint32_t,uint32_t);
static int (*s_paired_spell_trap_matcher)(uint32_t,uint32_t,const Tf1EffectContext *);
static int (*s_force_queue)(uint32_t,uint32_t);
static void (*s_publish)(unsigned,uint32_t);
static void (*s_draw)(unsigned);
static void (*s_place)(const uint32_t *);
#endif

#ifdef TF1_NATIVE_BATTLE_SUBSCRIPTIONS
typedef struct Tf1TributeMark {
    uint16_t packet[4];
    uint16_t card_id;
    uint8_t origin;
} Tf1TributeMark;
static Tf1TributeMark s_tribute_pending[TF1_ONP_COMMAND_CAPACITY],s_tribute_active;
static unsigned s_tribute_head,s_tribute_depth;
enum { TRIBUTE_UNKNOWN, TRIBUTE_NORMAL, TRIBUTE_RITUAL, TRIBUTE_VALKYRION };
static uint32_t s_tribute_normal_mask,s_tribute_ritual_mask,s_tribute_valkyrion_mask;
static unsigned s_tribute_hand_key,s_tribute_hand_origin;
static void tf1_onp_clear_tribute_provenance(void) {
    memset(s_tribute_pending,0,sizeof(s_tribute_pending));
    s_tribute_active.card_id=0;
    s_tribute_head=s_tribute_depth=0u;
}
#endif

void tf1_onp_prepare(void) {
    unsigned i,j;
    s_ticks=0u;s_collector=0;s_queue=0;
#ifdef TF1_NATIVE_BATTLE_SUBSCRIPTIONS
    tf1_onp_clear_tribute_provenance();
    s_tribute_normal_mask=s_tribute_ritual_mask=s_tribute_valkyrion_mask=0;
    s_tribute_hand_key=s_tribute_hand_origin=0;
#endif
#ifdef TF1_NATIVE_BATTLE_SUBSCRIPTIONS
    s_publish=0;s_place=0;s_draw=0;s_reveal_update=0;s_position_consumer=0;s_damage_consumer=0;s_gain_consumer=0;s_damage_cancel_consumer=0;s_lp_assigned_consumer=0;s_field_shuffle_notify=0;s_set_place=0;s_hand_append=0;s_zone_visible=0;s_banish_append=0;s_relation_consumer=0;s_rocket_penalty_consumer=0;s_token_notify=0;s_token_classifier=0;s_token_remove_consumer=0;s_field_clear=0;s_banished_remove=0;s_fusion_deck_remove=0;s_deck_remove=0;s_hand_remove=0;s_graveyard_remove=0;s_control_consumer=0;s_battle_return_consumer=0;s_battle_buffer_consumer=0;s_attack_negated_consumer=0;s_special_native_step=0;s_special_alt_native_step=0;s_special_result_step=0;s_valkyrion_action=s_valkyrion_phase=0;s_spell_summon_action=s_spell_summon_phase=s_spell_summon_constructor=s_spell_summon_method=0;s_chain_receive=0;s_chain_read=0;s_chain_read_capture=0;s_battle_return_lookup=0;s_exchange_consumer=0;s_shuffle_consumer=0;s_selector=0;s_resolver=0;s_force_queue=0;s_spell_trap_matcher=0;s_paired_spell_trap_matcher=0;
#endif
    for(j=0;j<TF1_ONP_EVENTS;++j) {
        s_counts[j]=s_installed[j]=0u;
        s_events[j]=s_requests[j]=s_queued[j]=s_skipped[j]=0u;
        s_logged_events[j]=s_logged_requests[j]=s_logged_queued[j]=s_logged_skipped[j]=0u;
    }
    for(i=0;i<tf1_mtp_count();++i) {
        uint16_t id=tf1_mtp_card_at(i);
        const Tf1LuaNativeProgram *p=tf1_lua_native_program_find(id);
        for(j=0;j<TF1_ONP_EVENTS;++j) {
            if(tf1_mtp_has_event(id,s_event_codes[j]) && p &&
               (j>=3u ||
                (tf1_observe_scope(p,s_event_codes[j])&TF1_LUA_OBSERVE_OTHER))) ++s_counts[j];
        }
    }
}
unsigned tf1_onp_count(void) {return s_counts[0];}
unsigned tf1_onp_flip_count(void) {return s_counts[1];}
unsigned tf1_onp_special_count(void) {return s_counts[2];}

static void tf1_onp_scan(int summoned_player,int summoned_position,
                        const Tf1FieldIdentity *subject,unsigned index,uint32_t flags) {
    unsigned owner,slot;
    uint32_t payload=subject ? tf1_observe_pack(subject->card_id,subject->player,subject->serial) : flags;
    unsigned code=s_event_codes[index];
    int summon=index<3u;
    int private_subject=subject && ((code==TF1_NATIVE_EVENT_BATTLE_PARTICIPANT_BUFFERED && !(flags&TF1_OBSERVE_PUBLIC_BATTLE_BUFFER)) || code==TF1_NATIVE_EVENT_SPELL_TRAP_REQUEST_ADMITTED || code==TF1_NATIVE_EVENT_DRAW || code==TF1_NATIVE_EVENT_SPELL_TRAP_SET || code==TF1_NATIVE_EVENT_ADDED_TO_HAND || code==TF1_NATIVE_EVENT_HAND_DISCARD ||
        (code==TF1_NATIVE_EVENT_CARD_BANISHED && !(flags&TF1_OBSERVE_PUBLIC_BANISH)) ||
        ((tf1_lua_native_is_summon_attempt(code) || code==TF1_NATIVE_EVENT_TRIBUTE_REQUEST_ADMITTED || code==TF1_NATIVE_EVENT_POSITION_CHANGED || code==TF1_NATIVE_EVENT_MONSTER_TURNED_DOWN || code==TF1_NATIVE_EVENT_BATTLE_REVEAL_REQUESTED || code==TF1_NATIVE_EVENT_FORCED_ACTIVATION_REQUESTED || code==TF1_NATIVE_EVENT_CONTROL_CHANGED || code==TF1_NATIVE_EVENT_CONTROL_EXCHANGED || code==TF1_NATIVE_EVENT_ATTACK_TARGETED || code==TF1_NATIVE_EVENT_BATTLE_PARTICIPANT_RETURNED || code==TF1_NATIVE_EVENT_MONSTER_SET || code==TF1_NATIVE_EVENT_MONSTER_REVEALED || code==TF1_NATIVE_EVENT_FIELD_DEPARTURE) &&
         get_field_face_state(subject->player,subject->position)!=TF1_FACE_STATE_UP));
    if(!payload){++s_skipped[index];return;}
    if((code==TF1_NATIVE_EVENT_FIELD_DEPARTURE || code==TF1_NATIVE_EVENT_DESTRUCTION_REQUESTED) &&
       tf1_observe_departure_destination(flags)) {
        payload=(payload&UINT32_C(0x00FFFFFF))|(flags&UINT32_C(0xFF000000));
        flags&=UINT32_C(0x00FFFFFF);
    }
    ++s_events[index];
    for(owner=0;owner<2u;++owner) for(slot=0;slot<5u;++slot) {
        Tf1FieldIdentity observer;
        const Tf1LuaNativeProgram *p;
        uint32_t request;
        int self=summon && owner==(unsigned)summoned_player && slot==(unsigned)summoned_position;
        if(self && !(code==TF1_NATIVE_EVENT_SPECIAL_SUMMON && flags==TF1_OBSERVE_VALKYRION_SUMMON)) continue;
        if(get_field_face_state((int)owner,(int)slot)!=TF1_FACE_STATE_UP ||
           tf1_capture_field_identity((int)owner,(int)slot,&observer)!=TF1_STATUS_OK) continue;
        int same=subject && observer.player==subject->player && observer.serial==subject->serial;
        if(summon && ((!self && same) || (self && (!same || observer.card_id!=subject->card_id)))) continue;
        if(!tf1_mtp_has_event(observer.card_id,code)) continue;
        p=tf1_lua_native_program_find(observer.card_id);
        if(!p || (summon && !(tf1_observe_scope(p,code)&(self ? TF1_LUA_OBSERVE_SELF : TF1_LUA_OBSERVE_OTHER)))) continue;
        request=tf1_observe_request_event(code,observer.card_id,owner,slot);
        if(!request) continue;
        ++s_requests[index];
        uint32_t delivery=private_subject && owner!=subject->player
            ? tf1_observe_player_only(subject->player) |
              (code==TF1_NATIVE_EVENT_POSITION_CHANGED ? 0u : flags) : payload|flags;
        if(self) delivery=TF1_OBSERVE_VALKYRION_SELF_TAG|(payload&TF1_OBSERVE_EVENT_DATA);
        if(tf1_observe_spell_summon_tag(code,flags) || tf1_observe_normal_tribute_tag(code,flags))
            delivery=flags|(payload&TF1_OBSERVE_EVENT_DATA);
        if(tf1_observe_hand_source_tag(code,flags))
            delivery=flags|(delivery&TF1_OBSERVE_EVENT_DATA);
        if(code==TF1_NATIVE_EVENT_FIELD_DEPARTURE && private_subject && owner!=subject->player)
            delivery=(delivery&UINT32_C(0x00FFFFFF))|(payload&UINT32_C(0xFF000000));
        if(code==TF1_NATIVE_EVENT_TRIBUTE_REQUEST_ADMITTED && subject)
            delivery=((flags&UINT32_C(0xFF000000)) ? (flags&UINT32_C(0xFF000000)) :
                     TF1_OBSERVE_TRIBUTE_REQUEST_TAG) |
                     (delivery&(TF1_OBSERVE_EVENT_DATA|TF1_OBSERVE_TRIBUTE_NORMAL_ORIGIN));
        if(code==TF1_NATIVE_EVENT_CONTROL_EXCHANGED)
            delivery=TF1_OBSERVE_EXCHANGE_TAG | (delivery&TF1_OBSERVE_EVENT_DATA);
        if(code==TF1_NATIVE_EVENT_ATTACK_TARGETED)
            delivery=TF1_OBSERVE_ATTACK_TARGET_TAG | (delivery&TF1_OBSERVE_EVENT_DATA);
        if(code==TF1_NATIVE_EVENT_DIRECT_ATTACK_DECLARED)
            delivery=TF1_OBSERVE_DIRECT_ATTACK_TAG | (delivery&TF1_OBSERVE_EVENT_DATA);
        if(code==TF1_NATIVE_EVENT_GRAVEYARD_DEPARTURE)
            delivery=TF1_OBSERVE_GRAVEYARD_DEPARTURE_TAG | (delivery&TF1_OBSERVE_EVENT_DATA);
        if(code==TF1_NATIVE_EVENT_TOKEN_REMOVED)
            delivery=TF1_OBSERVE_TOKEN_REMOVED_TAG | (delivery&TF1_OBSERVE_EVENT_DATA);
        if(code==TF1_NATIVE_EVENT_TOKEN_PLACED)
            delivery=TF1_OBSERVE_TOKEN_PLACED_TAG | (delivery&TF1_OBSERVE_EVENT_DATA);
        if(code==TF1_NATIVE_EVENT_BATTLE_ATK_PENALTY_APPLIED)
            delivery=TF1_OBSERVE_BATTLE_ATK_PENALTY_TAG | (delivery&TF1_OBSERVE_EVENT_DATA);
        if(code==TF1_NATIVE_EVENT_EXARION_UNIVERSE_PENALTY_APPLIED)
            delivery=TF1_OBSERVE_EXARION_PENALTY_TAG | (delivery&TF1_OBSERVE_EVENT_DATA);
        if(code==TF1_NATIVE_EVENT_AMAZONESS_BLOWPIPER_PENALTY_APPLIED)
            delivery=TF1_OBSERVE_AMAZONESS_PENALTY_TAG | (delivery&TF1_OBSERVE_EVENT_DATA);
        if(code==TF1_NATIVE_EVENT_ROCKET_WARRIOR_PENALTY_APPLIED)
            delivery=TF1_OBSERVE_ROCKET_PENALTY_TAG | (delivery&TF1_OBSERVE_EVENT_DATA);
        if(code==TF1_NATIVE_EVENT_ATTACK_REDECLARED)
            delivery=TF1_OBSERVE_ATTACK_REDECLARED_TAG | (delivery&TF1_OBSERVE_EVENT_DATA);
        if(s_queue(request,tf1_observe_queue_serial(observer.serial),delivery)) ++s_queued[index];
    }
}
#ifdef TF1_NATIVE_BATTLE_SUBSCRIPTIONS
static int tf1_onp_summon_action_matches(uint32_t action,const Tf1FieldIdentity *subject) {
    return (action&1u)==subject->player && ((action>>1)&15u)==subject->position &&
        ((action>>8)&TF1_CARD_ID_MASK)==subject->card_id && (action>>23)==subject->serial;
}
static unsigned tf1_onp_summon_mode(void) {
    if(!g_tf1_duel_text_addr) return 0u;
    return (*(const volatile uint8_t*)tf1_engine_address(TF1_ONP_SUMMON_ACTION_MODE))&7u;
}
#endif
static void tf1_onp_field_dispatch(int player,int position,unsigned index) {
    Tf1FieldIdentity subject;
    uint32_t tribute_flags=0;
    int valid=player>=0 && player<=1 && position>=0 && position<5 &&
        tf1_capture_field_identity(player,position,&subject)==TF1_STATUS_OK;
    /* Preserve Burattinaio Misterioso and every original collector outcome. */
#ifdef TF1_NATIVE_BATTLE_SUBSCRIPTIONS
    unsigned mode=tf1_onp_summon_mode();
    int defer_flip=index==1u && s_installed[TF1_ONP_MONSTER_SET_INDEX] && mode==2u;
    if(valid && mode==index+1u) {
        uint32_t action=*(const volatile uint32_t*)tf1_engine_address(TF1_ONP_SUMMON_ACTION);
        valid=tf1_onp_summon_action_matches(action,&subject);
        if(valid && index==0u && (action&0x20u)) {
            const volatile uint8_t *counts=(const volatile uint8_t*)
                tf1_engine_address(TF1_ONP_NORMAL_TRIBUTE_COUNTS);
            unsigned count=counts[1];
            if(count<=3u && count<=counts[0])
                tribute_flags=TF1_OBSERVE_NORMAL_TRIBUTE_TAG | (count<<23);
        }
    }
#endif
    if(s_collector) s_collector(player,position);
#ifdef TF1_NATIVE_BATTLE_SUBSCRIPTIONS
    if(defer_flip) return;
#endif
    if(!s_installed[index] || !s_queue || !valid) {++s_skipped[index];return;}
    tf1_onp_scan(player,position,&subject,index,tribute_flags);
}
void tf1_onp_dispatch(int player,int position) { tf1_onp_field_dispatch(player,position,0u); }
void tf1_onp_dispatch_flip(int player,int position) { tf1_onp_field_dispatch(player,position,1u); }

int tf1_onp_dispatch_special(uint32_t request,uint32_t serial,uint32_t native_payload) {
    Tf1FieldIdentity subject;
    unsigned player=(request>>31)&1u,position=(request>>16)&31u,id=request&0x1FFFu;
    int valid= ((request>>25)&63u)==TF1_NATIVE_EVENT_SPECIAL_SUMMON &&
        (request&UINT32_C(0x00200000))!=0 && position<5u && id!=0u && serial<=511u &&
        tf1_capture_field_identity((int)player,(int)position,&subject)==TF1_STATUS_OK &&
        subject.card_id==id && subject.serial==serial;
    /* Do NOT rewrite the original method/flags/payload. Native queue always
     * sees the exact three arguments it would have received before the hook. */
    int outcome=s_queue ? s_queue(request,serial,native_payload) : 0;
    if(!s_installed[2] || !valid || !s_queue) {++s_skipped[2];return outcome;}
#ifdef TF1_NATIVE_BATTLE_SUBSCRIPTIONS
    if(s_special_result_step && s_installed[TF1_ONP_MONSTER_SET_INDEX] &&
       get_field_face_state(player,position)==TF1_FACE_STATE_UP) return outcome;
#endif
    tf1_onp_scan((int)player,(int)position,&subject,2u,0u);
    return outcome;
}

#ifdef TF1_NATIVE_BATTLE_SUBSCRIPTIONS
static void tf1_onp_battle_at(unsigned index,unsigned code,uint32_t native_payload,unsigned player,unsigned position) {
    Tf1FieldIdentity subject;
    unsigned slot_limit=index==TF1_ONP_DEPARTURE_INDEX ? 11u : 5u;
    int valid=code==s_event_codes[index] && player<2u && position<slot_limit &&
        tf1_capture_field_identity((int)player,(int)position,&subject)==TF1_STATUS_OK;
    if(index==TF1_ONP_BATTLE_STEP_INDEX) valid=valid && native_payload==0u;
    if(index==TF1_ONP_DESTROY_INDEX)
        valid=valid && (native_payload & UINT32_C(0x8000)) && subject.serial==(native_payload&511u);
    if(index==TF1_ONP_DEPARTURE_INDEX) valid=valid && subject.serial==(native_payload&511u);
    const volatile uint32_t *repeat_flag=index==TF1_ONP_ATTACK_INDEX && native_payload==0u &&
        s_counts[TF1_ONP_ATTACK_REDECLARED_INDEX]
        ? (const volatile uint32_t*)tf1_engine_address(0x10C5B8u) : NULL;
    int redeclaration=repeat_flag && *repeat_flag==1u;
    if(s_publish) s_publish(code,native_payload);
    if(!s_installed[index] || !s_queue || !valid) {
        ++s_skipped[index];
        return;
    }
    uint32_t flags=0;
    if(index==TF1_ONP_DEPARTURE_INDEX) {
        unsigned destination=(native_payload>>19)&15u;
        if(native_payload&0x8000u) flags=TF1_OBSERVE_DESTRUCTION;
        if(destination==14u) flags|=TF1_OBSERVE_DEPARTURE_GY_TAG;
        if(destination==15u) flags|=TF1_OBSERVE_DEPARTURE_BANISH_TAG;
    }
    tf1_onp_scan((int)player,(int)position,&subject,index,flags);
    if(redeclaration && *repeat_flag==1u &&
       get_field_face_state(player,position)==TF1_FACE_STATE_UP) {
        Tf1FieldIdentity current;
        if(tf1_capture_field_identity(player,position,&current)==TF1_STATUS_OK &&
           current.card_id==subject.card_id && current.serial==subject.serial)
            tf1_onp_scan(player,position,&current,TF1_ONP_ATTACK_REDECLARED_INDEX,0u);
    }
    if(index==TF1_ONP_DEPARTURE_INDEX && s_counts[TF1_ONP_DESTRUCTION_REQUEST_INDEX] &&
       (flags&TF1_OBSERVE_DESTRUCTION) && get_field_face_state(player,position)==TF1_FACE_STATE_UP)
        tf1_onp_scan((int)player,(int)position,&subject,TF1_ONP_DESTRUCTION_REQUEST_INDEX,flags);
}
static void tf1_onp_scan_matching_descriptor(unsigned index,unsigned player,uint32_t original,uint32_t added,uint32_t flags) {
    const uint32_t identity_mask=TF1_CARD_ID_MASK | UINT32_C(0x3FC02000);
    if(!(original&TF1_CARD_ID_MASK) || (added&identity_mask)!=(original&identity_mask)) {
        ++s_skipped[index];
        return;
    }
    Tf1FieldIdentity subject={.card_id=added&TF1_CARD_ID_MASK,
        .serial=(((added>>22)&255u)<<1)|((added>>13)&1u),.player=player};
    tf1_onp_scan((int)player,0,&subject,index,flags);
}
static void tf1_onp_dispatch_discard(unsigned code,uint32_t payload) {
    const unsigned index=TF1_ONP_DISCARD_INDEX;
    const unsigned capacity=(TF1_DUEL_DECK_ARRAY_OFFSET-TF1_DUEL_HAND_ARRAY_OFFSET)/
                            TF1_DUEL_OFFFIELD_CARD_STRIDE;
    unsigned player=(payload>>9)&1u, serial=payload&511u;
    uint32_t original=0;
    if(s_installed[index] && s_queue && code==TF1_NATIVE_EVENT_HAND_DISCARD) {
        const volatile uint32_t *state=(const volatile uint32_t*)tf1_engine_address(
            TF1_DUEL_PLAYER_STATE_OFFSET+player*TF1_DUEL_PLAYER_STATE_STRIDE);
        unsigned count=state[TF1_DUEL_HAND_COUNT_OFFSET/4];
        for(unsigned i=0;count<=capacity && i<count;++i) {
            uint32_t candidate=state[TF1_DUEL_HAND_ARRAY_OFFSET/4+i];
            if(!(candidate&TF1_CARD_ID_MASK) ||
               ((((candidate>>22)&255u)<<1)|((candidate>>13)&1u))!=serial) continue;
            if(original) { original=0; break; }
            original=candidate;
        }
    }
    if(s_publish) s_publish(code,payload);
    if(!original) {
        ++s_skipped[index];
        return;
    }
    Tf1FieldIdentity subject={.card_id=original&TF1_CARD_ID_MASK,.serial=serial,.player=player};
    uint32_t flags=((payload>>12)&15u)==TF1_ZONE_BANISHED ? TF1_OBSERVE_DISCARD_BANISH : 0u;
    tf1_onp_scan((int)player,0,&subject,index,flags);
}
static void tf1_onp_dispatch_hand(unsigned player,const uint32_t *descriptor) {
    const unsigned index=TF1_ONP_HAND_INDEX;
    const unsigned capacity=(TF1_DUEL_DECK_ARRAY_OFFSET-TF1_DUEL_HAND_ARRAY_OFFSET)/
                            TF1_DUEL_OFFFIELD_CARD_STRIDE;
    const volatile uint32_t *state=NULL;
    uint32_t before=0, original=0, provenance=0;
    if(s_installed[index] && s_queue && player<2u && descriptor) {
        state=(const volatile uint32_t*)tf1_engine_address(
            TF1_DUEL_PLAYER_STATE_OFFSET+player*TF1_DUEL_PLAYER_STATE_STRIDE);
        before=state[TF1_DUEL_HAND_COUNT_OFFSET/4];
        original=*descriptor;
        const volatile uint16_t *packet=(const volatile uint16_t*)tf1_engine_address(TF1_ONP_ACTIVE_COMMAND);
        const volatile uint32_t *active=(const volatile uint32_t*)tf1_engine_address(TF1_ONP_ACTIVE_PRESENT);
        const volatile uint32_t *phase=(const volatile uint32_t*)tf1_engine_address(TF1_ONP_ACTIVE_PHASE);
        unsigned command=packet[0]&0x7FFFu;
        unsigned source=packet[1], destination=packet[2];
        unsigned serial=(((original>>22)&255u)<<1)|((original>>13)&1u);
        unsigned source_player, zone;
        if(*active==1u && packet[3]==0u && destination==((TF1_ZONE_HAND<<1)|player) &&
           ((*phase==0u && packet[0]==0x40u) ||
            (*phase==1u && packet[0]==0x41u && (source>>6)==serial))) {
            source_player=source&1u;
            zone=(source>>1)&31u;
            if(command==0x40u && (source>>6) && zone<11u) zone=32u;
        } else if(*active==1u && ((command==0x31u && *phase==2u) ||
                                 (command==0x46u && *phase==3u)) &&
                  packet[0]>>15==player && destination==TF1_ZONE_HAND &&
                  packet[3]==serial) {
            source_player=player;
            zone=source;
            /* CMD 0x31 carries the list index in the high byte for these zones. */
            if(command==0x31u && ((source&255u)==TF1_ZONE_GRAVEYARD ||
                                  (source&255u)==TF1_ZONE_BANISHED))
                zone=source&255u;
        } else {
            source_player=player;
            zone=32u;
            if(*active==1u && command==0x32u && *phase==2u &&
               (packet[0]>>15)==player && destination==TF1_ZONE_HAND &&
               source>=16u && source<32u) {
                const volatile uint32_t *battle=(const volatile uint32_t*)tf1_engine_address(0x10C5A0u);
                const volatile uint32_t *records=(const volatile uint32_t*)tf1_engine_address(0x10C664u);
                unsigned role=battle[0]==player ? 0u : 1u;
                if(battle[role]==player && battle[role^1u]==(player^1u) &&
                   battle[7u+role]==source && !records[5u*role])
                    provenance=TF1_OBSERVE_HAND_FROM_BATTLE_BUFFER_TAG;
            }
        }
        if(zone>=TF1_ZONE_FUSION_DECK && zone<=TF1_ZONE_BANISHED)
            provenance=TF1_OBSERVE_HAND_FROM_OFF_FIELD_TAG |
                       ((zone-TF1_ZONE_FUSION_DECK)<<23);
        else if(zone<11u) {
            Tf1FieldIdentity removed;
            if(tf1_capture_field_identity(source_player,zone,&removed)==TF1_STATUS_TARGET_UNAVAILABLE)
                provenance=zone<TF1_FIELD_MONSTER_POSITION_COUNT ?
                    TF1_OBSERVE_HAND_FROM_MONSTER_TAG : TF1_OBSERVE_HAND_FROM_SPELL_TRAP_TAG;
        }
        if(provenance && source_player!=player) provenance|=TF1_OBSERVE_HAND_CROSS_SIDE;
    }
    if(s_hand_append) s_hand_append(player,descriptor);
    if(!state || before>=capacity || state[TF1_DUEL_HAND_COUNT_OFFSET/4]!=before+1u) {
        ++s_skipped[index];
        return;
    }
    tf1_onp_scan_matching_descriptor(index,player,original,state[TF1_DUEL_HAND_ARRAY_OFFSET/4+before],provenance);
}
static void tf1_onp_banish_at(unsigned index,const uint32_t *descriptor,unsigned aux) {
    const unsigned capacity=(TF1_ONP_BANISHED_SIDECAR-TF1_DUEL_BANISHED_ARRAY_OFFSET)/
                            TF1_DUEL_OFFFIELD_CARD_STRIDE;
    const volatile uint32_t *state=NULL;
    unsigned player=0;
    uint32_t before=0, original=0;
    if(s_installed[index] && s_queue && descriptor) {
        original=*descriptor;
        player=(original>>13)&1u;
        state=(const volatile uint32_t*)tf1_engine_address(
            TF1_DUEL_PLAYER_STATE_OFFSET+player*TF1_DUEL_PLAYER_STATE_STRIDE);
        before=state[TF1_DUEL_BANISHED_COUNT_OFFSET/4];
    }
    if(s_banish_append) s_banish_append(descriptor,aux);
    if(!state || before>=capacity || state[TF1_DUEL_BANISHED_COUNT_OFFSET/4]!=before+1u) {
        ++s_skipped[index];
        return;
    }
    uint32_t flags=s_zone_visible && s_zone_visible(player,TF1_ZONE_BANISHED,before)==1
        ? TF1_OBSERVE_PUBLIC_BANISH : 0u;
    tf1_onp_scan_matching_descriptor(index,player,original,state[TF1_DUEL_BANISHED_ARRAY_OFFSET/4+before],flags);
}
static void tf1_onp_dispatch_banish(const uint32_t *descriptor,unsigned aux) {
    tf1_onp_banish_at(TF1_ONP_BANISH_INDEX,descriptor,aux);
}
static void tf1_onp_dispatch_banish_direct(const uint32_t *descriptor,unsigned aux) {
    tf1_onp_banish_at(TF1_ONP_BANISH_DIRECT_INDEX,descriptor,aux);
}
static void tf1_onp_dispatch_draw(unsigned player) {
    const unsigned index=TF1_ONP_DRAW_INDEX;
    const unsigned capacity=(TF1_DUEL_DECK_ARRAY_OFFSET-TF1_DUEL_HAND_ARRAY_OFFSET)/
                            TF1_DUEL_OFFFIELD_CARD_STRIDE;
    const volatile uint32_t *state=NULL;
    const volatile uint32_t *fusion_state=NULL;
    unsigned destination=0;
    uint32_t before=0, deck_before=0, original=0, fusion_before=0;
    if(s_installed[index] && s_queue && player<2u) {
        state=(const volatile uint32_t *)tf1_engine_address(
            TF1_DUEL_PLAYER_STATE_OFFSET+player*TF1_DUEL_PLAYER_STATE_STRIDE);
        before=state[TF1_DUEL_HAND_COUNT_OFFSET/4];
        deck_before=state[TF1_DUEL_DECK_COUNT_OFFSET/4];
        if(deck_before)
            original=state[TF1_DUEL_DECK_ARRAY_OFFSET/4];
    }
    if((original&TF1_CARD_ID_MASK) && s_counts[TF1_ONP_DRAW_REDIRECTED_INDEX]) {
        destination=(original>>13)&1u;
        fusion_state=(const volatile uint32_t*)tf1_engine_address(
            TF1_DUEL_PLAYER_STATE_OFFSET+destination*TF1_DUEL_PLAYER_STATE_STRIDE);
        fusion_before=fusion_state[TF1_DUEL_FUSION_DECK_COUNT_OFFSET/4u];
    }
    if(s_draw) s_draw(player);
    const unsigned fusion_capacity=(TF1_DUEL_GRAVEYARD_ARRAY_OFFSET-TF1_DUEL_FUSION_DECK_ARRAY_OFFSET)/4u;
    if(fusion_state && fusion_before<fusion_capacity &&
       state[TF1_DUEL_DECK_COUNT_OFFSET/4u]==deck_before-1u &&
       state[TF1_DUEL_HAND_COUNT_OFFSET/4u]==before &&
       fusion_state[TF1_DUEL_FUSION_DECK_COUNT_OFFSET/4u]==fusion_before+1u &&
       fusion_state[TF1_DUEL_FUSION_DECK_ARRAY_OFFSET/4u+fusion_before]==original)
        tf1_onp_scan(0,0,NULL,TF1_ONP_DRAW_REDIRECTED_INDEX,
                     TF1_OBSERVE_DRAW_REDIRECTED_TAG | (player<<9) | destination);
    if(!state || before>=capacity || state[TF1_DUEL_HAND_COUNT_OFFSET/4]!=before+1u) {
        ++s_skipped[index];
        return;
    }
    tf1_onp_scan_matching_descriptor(index,player,original,state[TF1_DUEL_HAND_ARRAY_OFFSET/4+before],0u);
}
static uint32_t tf1_onp_draw_deck_pop_at(uint32_t (*pop)(unsigned,unsigned,uint32_t *),
        unsigned side,unsigned slot,uint32_t *descriptor) {
    const unsigned index=TF1_ONP_DRAW_DECK_POP_INDEX;
    const volatile uint32_t *count=NULL;
    if(side<2u && slot==0u && descriptor && s_queue && s_counts[index])
        count=(const volatile uint32_t*)tf1_engine_address(TF1_DUEL_PLAYER_STATE_OFFSET+
                    side*TF1_DUEL_PLAYER_STATE_STRIDE+TF1_DUEL_DECK_COUNT_OFFSET);
    uint32_t before=count ? *count : 0u;
    uint32_t result=pop(side,slot,descriptor);
    if(result==1u && before && *count==before-1u)
        tf1_onp_scan(0,0,NULL,index,TF1_OBSERVE_DECK_DEPARTURE_TAG | (side<<9));
    return result;
}
static uint32_t tf1_onp_dispatch_draw_deck_pop(unsigned side,unsigned slot,uint32_t *descriptor) {
    return tf1_onp_draw_deck_pop_at(
        (uint32_t(*)(unsigned,unsigned,uint32_t *))tf1_engine_address(TF1_ONP_DRAW_DECK_POP),
        side,slot,descriptor);
}
static void tf1_onp_graveyard_at(unsigned index,const uint32_t *descriptor) {
    const unsigned capacity=(TF1_DUEL_BANISHED_ARRAY_OFFSET-TF1_DUEL_GRAVEYARD_ARRAY_OFFSET)/
                            TF1_DUEL_OFFFIELD_CARD_STRIDE;
    const volatile uint32_t *count=NULL;
    uintptr_t state=0;
    uint32_t before=0, original=0;
    unsigned player=0;
    int mill=0;
    if(s_installed[index] && s_queue && descriptor) {
        original=*descriptor;
        player=(original>>13)&1u;
        state=tf1_engine_address(TF1_DUEL_PLAYER_STATE_OFFSET+player*TF1_DUEL_PLAYER_STATE_STRIDE);
        count=(const volatile uint32_t *)(state+TF1_DUEL_GRAVEYARD_COUNT_OFFSET);
        before=*count;
        if(index==TF1_ONP_GY_INDEX && s_counts[TF1_ONP_MILL_INDEX]) {
            unsigned command=*(const volatile uint16_t*)tf1_engine_address(TF1_ONP_ACTIVE_COMMAND);
            mill=(command&0x7FFFu)==0x56u &&
                *(const volatile uint32_t*)tf1_engine_address(TF1_ONP_ACTIVE_PRESENT);
        }
    }
    if(s_place) s_place(descriptor);
    if(!count || before>=capacity || *count!=before+1u || !(original&TF1_CARD_ID_MASK)) {
        ++s_skipped[index];
        return;
    }
    const volatile uint32_t *entries=(const volatile uint32_t *)(state+TF1_DUEL_GRAVEYARD_ARRAY_OFFSET);
    uint32_t added=entries[before];
    tf1_onp_scan_matching_descriptor(index,player,original,added,0u);
    if(mill) tf1_onp_scan_matching_descriptor(TF1_ONP_MILL_INDEX,player,original,added,0u);
}
static void tf1_onp_dispatch_graveyard(const uint32_t *descriptor) {
    tf1_onp_graveyard_at(TF1_ONP_GY_INDEX,descriptor);
}
static void tf1_onp_set_at(unsigned index,unsigned player,unsigned slot,const uint32_t *descriptor,unsigned face) {
    uint32_t original=0;
    Tf1FieldIdentity previous,subject;
    if(s_installed[index] && s_queue && player<2u && slot>=5u && slot<11u && face==0u && descriptor &&
       tf1_capture_field_identity((int)player,(int)slot,&previous)!=TF1_STATUS_OK)
        original=*descriptor;
    if(s_set_place) s_set_place(player,slot,descriptor,face);
    unsigned serial=(((original>>22)&255u)<<1)|((original>>13)&1u);
    if(!(original&TF1_CARD_ID_MASK) || get_field_face_state((int)player,(int)slot)!=TF1_FACE_STATE_DOWN ||
       tf1_capture_field_identity((int)player,(int)slot,&subject)!=TF1_STATUS_OK ||
       subject.card_id!=(original&TF1_CARD_ID_MASK) || subject.serial!=serial) {
        ++s_skipped[index];
        return;
    }
    uint32_t provenance=0;
    if(index==TF1_ONP_SET_INDEX) {
        const volatile uint16_t *packet=(const volatile uint16_t*)tf1_engine_address(TF1_ONP_ACTIVE_COMMAND);
        const volatile uint32_t *active=(const volatile uint32_t*)tf1_engine_address(TF1_ONP_ACTIVE_PRESENT);
        const volatile uint32_t *phase=(const volatile uint32_t*)tf1_engine_address(TF1_ONP_ACTIVE_PHASE);
        unsigned source=packet[1];
        if(*active==1u && *phase==1u && packet[0]==0x41u && packet[3]==0u &&
           packet[2]==((slot<<1)|player) && (source>>6)==serial &&
           ((source>>1)&31u)==TF1_ZONE_GRAVEYARD) {
            provenance=TF1_OBSERVE_FROM_GRAVEYARD_TAG;
            if((source&1u)!=player) provenance|=TF1_OBSERVE_HAND_CROSS_SIDE;
        }
    }
    tf1_onp_scan((int)player,(int)slot,&subject,index,provenance);
}
static void tf1_onp_dispatch_set(unsigned player,unsigned slot,const uint32_t *descriptor,unsigned face) {
    tf1_onp_set_at(TF1_ONP_SET_INDEX,player,slot,descriptor,face);
}
static void tf1_onp_dispatch_set_direct(unsigned player,unsigned slot,const uint32_t *descriptor,unsigned face) {
    tf1_onp_set_at(TF1_ONP_SET_DIRECT_INDEX,player,slot,descriptor,face);
}
static void tf1_onp_phase_at(unsigned index,unsigned code,uint32_t payload) {
    unsigned player=*(const volatile uint32_t*)tf1_engine_address(TF1_ONP_TURN_SIDE);
    if(s_publish) s_publish(code,payload);
    if(!s_installed[index] || !s_queue || code!=s_event_codes[index] || payload || player>=2u) {
        ++s_skipped[index];
        return;
    }
    tf1_onp_scan(0,0,NULL,index,tf1_observe_player_only(player));
}
static void tf1_onp_dispatch_battle_end(unsigned code,uint32_t payload) {
    tf1_onp_phase_at(TF1_ONP_BATTLE_END_INDEX,code,payload);
}
static void tf1_onp_dispatch_main_end(unsigned code,uint32_t payload) {
    tf1_onp_phase_at(TF1_ONP_MAIN_END_INDEX,code,payload);
}
static void tf1_onp_dispatch_main_end_alt(unsigned code,uint32_t payload) {
    tf1_onp_phase_at(TF1_ONP_MAIN_END_ALT_INDEX,code,payload);
}
static void tf1_onp_dispatch_main_final(unsigned code,uint32_t payload) {
    tf1_onp_phase_at(TF1_ONP_MAIN_FINAL_INDEX,code,payload);
}
static void tf1_onp_deck_at(unsigned index,unsigned player,const uint32_t *descriptor,
                           void (*append)(unsigned,const uint32_t *)) {
    int fusion=s_event_codes[index]==TF1_NATIVE_EVENT_ADDED_TO_FUSION_DECK;
    int front=index==TF1_ONP_DECK_FRONT_INDEX || index==TF1_ONP_DECK_CREATE_INDEX ||
              index==TF1_ONP_DECK_REORDER_FRONT_INDEX;
    unsigned array=fusion ? TF1_DUEL_FUSION_DECK_ARRAY_OFFSET : TF1_DUEL_DECK_ARRAY_OFFSET;
    unsigned end=fusion ? TF1_DUEL_GRAVEYARD_ARRAY_OFFSET : TF1_DUEL_FUSION_DECK_ARRAY_OFFSET;
    const volatile uint32_t *state=NULL,*count=NULL;
    uint32_t before=0,original=0;
    if(s_installed[index] && s_queue && player<2u && descriptor) {
        original=*descriptor;
        state=(const volatile uint32_t*)tf1_engine_address(
            TF1_DUEL_PLAYER_STATE_OFFSET+player*TF1_DUEL_PLAYER_STATE_STRIDE);
        count=state+(fusion ? TF1_DUEL_FUSION_DECK_COUNT_OFFSET : TF1_DUEL_DECK_COUNT_OFFSET)/4u;
        before=*count;
    }
    if(count && s_event_codes[index]==TF1_NATIVE_EVENT_DECK_REORDERED) {
        const volatile uint16_t *packet=(const volatile uint16_t*)tf1_engine_address(TF1_ONP_ACTIVE_COMMAND);
        if((packet[0]&0x7FFFu)!=0x57u || packet[1]!=TF1_ZONE_DECK) count=NULL;
    }
    if(count && s_event_codes[index]==TF1_NATIVE_EVENT_DECK_REORDERED && before<(end-array)/4u) {
        const uint32_t identity_mask=TF1_CARD_ID_MASK|UINT32_C(0x3FC02000);
        for(unsigned i=0;i<before;++i) {
            if((state[array/4u+i]&identity_mask)==(original&identity_mask)) {
                count=NULL;
                break;
            }
        }
    }
    append(player,descriptor);
    if(!count || !(original&TF1_CARD_ID_MASK) || before>=(end-array)/4u ||
       *count!=before+1u || state[array/4u+(front ? 0u : before)]!=original) {
        ++s_skipped[index];
        return;
    }
    tf1_onp_scan(0,0,NULL,index,tf1_observe_player_only(player));
}
static void tf1_onp_dispatch_deck_front(unsigned player,const uint32_t *descriptor) {
    tf1_onp_deck_at(TF1_ONP_DECK_FRONT_INDEX,player,descriptor,
        (void(*)(unsigned,const uint32_t *))tf1_engine_address(0xDF624u));
}
static void tf1_onp_dispatch_deck_back(unsigned player,const uint32_t *descriptor) {
    tf1_onp_deck_at(TF1_ONP_DECK_BACK_INDEX,player,descriptor,
        (void(*)(unsigned,const uint32_t *))tf1_engine_address(0xDF6CCu));
}
static void tf1_onp_dispatch_fusion_deck(unsigned player,const uint32_t *descriptor) {
    tf1_onp_deck_at(TF1_ONP_FUSION_DECK_INDEX,player,descriptor,
        (void(*)(unsigned,const uint32_t *))tf1_engine_address(0xDF730u));
}
static void tf1_onp_dispatch_deck_create(unsigned player,const uint32_t *descriptor) {
    tf1_onp_deck_at(TF1_ONP_DECK_CREATE_INDEX,player,descriptor,
        (void(*)(unsigned,const uint32_t *))tf1_engine_address(0xDF624u));
}
static void tf1_onp_dispatch_fusion_create(unsigned player,const uint32_t *descriptor) {
    tf1_onp_deck_at(TF1_ONP_FUSION_CREATE_INDEX,player,descriptor,
        (void(*)(unsigned,const uint32_t *))tf1_engine_address(0xDF730u));
}
static void tf1_onp_dispatch_fusion_redirect(unsigned player,const uint32_t *descriptor) {
    tf1_onp_deck_at(TF1_ONP_FUSION_REDIRECT_INDEX,player,descriptor,
        (void(*)(unsigned,const uint32_t *))tf1_engine_address(0xDF730u));
}
static void tf1_onp_dispatch_deck_reorder_front(unsigned player,const uint32_t *descriptor) {
    tf1_onp_deck_at(TF1_ONP_DECK_REORDER_FRONT_INDEX,player,descriptor,
        (void(*)(unsigned,const uint32_t *))tf1_engine_address(0xDF624u));
}
static void tf1_onp_dispatch_deck_reorder_back(unsigned player,const uint32_t *descriptor) {
    tf1_onp_deck_at(TF1_ONP_DECK_REORDER_BACK_INDEX,player,descriptor,
        (void(*)(unsigned,const uint32_t *))tf1_engine_address(0xDF6CCu));
}
static void tf1_onp_hand_visibility_at(void (*consume)(void)) {
    const unsigned index=TF1_ONP_HAND_VISIBILITY_INDEX;
    const volatile uint16_t *packet=(const volatile uint16_t*)tf1_engine_address(TF1_ONP_ACTIVE_COMMAND);
    const volatile uint32_t *phase=(const volatile uint32_t*)tf1_engine_address(TF1_ONP_ACTIVE_PHASE);
    const volatile uint32_t *active=(const volatile uint32_t*)tf1_engine_address(TF1_ONP_ACTIVE_PRESENT);
    unsigned command=packet[0],player=command>>15,desired=packet[1];
    const volatile uint32_t *status=(const volatile uint32_t*)tf1_engine_address(
        TF1_DUEL_PLAYER_STATE_OFFSET+player*TF1_DUEL_PLAYER_STATE_STRIDE+TF1_ONP_PLAYER_STATUS_OFFSET);
    int changed=s_installed[index] && s_queue && (command&0x7FFFu)==0x52u &&
        *active && *phase==0u && desired<=1u && ((*status>>1)&1u)!=desired;
    consume();
    if(changed && *phase==1u && ((*status>>1)&1u)==desired)
        tf1_onp_scan(0,0,NULL,index,tf1_observe_player_only(player)|desired);
}
static void tf1_onp_dispatch_hand_visibility(void) {
    tf1_onp_hand_visibility_at((void(*)(void))tf1_engine_address(TF1_ONP_HAND_VISIBILITY_CONSUMER));
}
static void tf1_onp_turn_skip_clear_at(void (*consume)(void)) {
    const unsigned index=TF1_ONP_TURN_SKIP_CLEAR_INDEX;
    const volatile uint16_t *packet=(const volatile uint16_t*)tf1_engine_address(TF1_ONP_ACTIVE_COMMAND);
    const volatile uint32_t *active=(const volatile uint32_t*)tf1_engine_address(TF1_ONP_ACTIVE_PRESENT);
    const volatile uint32_t *turn=(const volatile uint32_t*)tf1_engine_address(TF1_ONP_TURN_SIDE);
    const volatile uint32_t *scheduler=(const volatile uint32_t*)tf1_engine_address(TF1_ONP_PHASE_SCHEDULER);
    const volatile uint32_t *substage=(const volatile uint32_t*)tf1_engine_address(TF1_ONP_PHASE_SUBSTAGE);
    unsigned command=packet[0],player=command>>15;
    const volatile uint32_t *status=(const volatile uint32_t*)tf1_engine_address(
        TF1_DUEL_PLAYER_STATE_OFFSET + player*TF1_DUEL_PLAYER_STATE_STRIDE + TF1_ONP_PLAYER_STATUS_OFFSET);
    const uint32_t skip=UINT32_C(1)<<24;
    int committing=s_installed[index] && s_queue && *active && (command&0x7FFFu)==3u &&
        *turn==player && *scheduler==5u && *substage==1u && (*status&skip);
    consume();
    if(committing && !*active && !(*status&skip))
        tf1_onp_scan(0,0,NULL,index,TF1_OBSERVE_TURN_SKIP_CLEARED_TAG | (player<<9));
}
static void tf1_onp_dispatch_turn_skip_clear(void) {
    tf1_onp_turn_skip_clear_at((void(*)(void))tf1_engine_address(TF1_ONP_TURN_SKIP_CLEAR_CONSUMER));
}
static void tf1_onp_player_rule_at(void (*consume)(void)) {
    const volatile uint16_t *packet=(const volatile uint16_t*)tf1_engine_address(TF1_ONP_ACTIVE_COMMAND);
    const volatile uint32_t *active=(const volatile uint32_t*)tf1_engine_address(TF1_ONP_ACTIVE_PRESENT);
    unsigned command=packet[0],player=command>>15;
    const volatile uint32_t *status=(const volatile uint32_t*)tf1_engine_address(
        TF1_DUEL_PLAYER_STATE_OFFSET + player*TF1_DUEL_PLAYER_STATE_STRIDE + TF1_ONP_PLAYER_STATUS_OFFSET);
    unsigned flag=packet[1];
    unsigned index=flag==23u ? TF1_ONP_BATTLE_PROTECTION_INDEX : TF1_ONP_TURN_SKIP_INDEX;
    uint32_t tag=flag==23u ? TF1_OBSERVE_BATTLE_PROTECTION_TAG : TF1_OBSERVE_TURN_SKIP_TAG;
    uint32_t mask=UINT32_C(1)<<(flag&31u);
    int committing=s_installed[TF1_ONP_TURN_SKIP_INDEX] && s_queue && *active && (command&0x7FFFu)==0x22u &&
        (flag==23u || flag==24u) && packet[2]==1u && !(*status&mask);
    consume();
    if(committing && !*active && (*status&mask))
        tf1_onp_scan(0,0,NULL,index,tag | (player<<9));
}
static void tf1_onp_dispatch_turn_skip(void) {
    tf1_onp_player_rule_at((void(*)(void))tf1_engine_address(TF1_ONP_TURN_SKIP_CONSUMER));
}
static void tf1_onp_card_reveal_at(void (*consume)(void)) {
    const unsigned index=TF1_ONP_CARD_REVEAL_INDEX;
    const volatile uint16_t *packet=(const volatile uint16_t*)tf1_engine_address(TF1_ONP_ACTIVE_COMMAND);
    const volatile uint32_t *active=(const volatile uint32_t*)tf1_engine_address(TF1_ONP_ACTIVE_PRESENT);
    int requested=s_installed[index] && s_queue && packet[0]==0x2Bu && packet[1]<=511u && *active;
    consume();
    if(requested && !*active)
        tf1_onp_scan(0,0,NULL,index,TF1_OBSERVE_CARD_REVEAL_TAG);
}
static void tf1_onp_dispatch_card_reveal(void) {
    tf1_onp_card_reveal_at((void(*)(void))tf1_engine_address(TF1_ONP_CARD_REVEAL_CONSUMER));
}
static void tf1_onp_hand_card_reveal_at(void (*notify)(unsigned,unsigned,unsigned,unsigned),
                                         unsigned request,unsigned side,unsigned position,unsigned extra) {
    const unsigned index=TF1_ONP_HAND_CARD_REVEAL_INDEX;
    const volatile uint16_t *packet=(const volatile uint16_t*)tf1_engine_address(TF1_ONP_ACTIVE_COMMAND);
    const volatile uint32_t *active=(const volatile uint32_t*)tf1_engine_address(TF1_ONP_ACTIVE_PRESENT);
    const volatile uint32_t *phase=(const volatile uint32_t*)tf1_engine_address(TF1_ONP_ACTIVE_PHASE);
    int eligible=s_installed[index] && s_queue && *active && *phase==1u &&
        request==0x11u && side<2u && packet[0]==(0x51u|(side<<15)) && !extra;
    notify(request,side,position,extra);
    if(eligible) tf1_onp_scan(0,0,NULL,index,TF1_OBSERVE_HAND_CARD_REVEAL_TAG|side);
    else ++s_skipped[index];
}
static void tf1_onp_dispatch_hand_card_reveal(unsigned request,unsigned side,unsigned position,unsigned extra) {
    tf1_onp_hand_card_reveal_at(
        (void(*)(unsigned,unsigned,unsigned,unsigned))tf1_engine_address(TF1_ONP_HAND_CARD_REVEAL_NOTIFY),
        request,side,position,extra);
}
static const volatile uint32_t *tf1_onp_rewrite_zone_entry(uintptr_t state,unsigned zone,unsigned position) {
    static const struct { unsigned count,array,end; } zones[]={
        {TF1_DUEL_HAND_COUNT_OFFSET,TF1_DUEL_HAND_ARRAY_OFFSET,TF1_DUEL_DECK_ARRAY_OFFSET},
        {TF1_DUEL_FUSION_DECK_COUNT_OFFSET,TF1_DUEL_FUSION_DECK_ARRAY_OFFSET,TF1_DUEL_GRAVEYARD_ARRAY_OFFSET},
        {TF1_DUEL_DECK_COUNT_OFFSET,TF1_DUEL_DECK_ARRAY_OFFSET,TF1_DUEL_FUSION_DECK_ARRAY_OFFSET},
        {TF1_DUEL_GRAVEYARD_COUNT_OFFSET,TF1_DUEL_GRAVEYARD_ARRAY_OFFSET,TF1_DUEL_BANISHED_ARRAY_OFFSET},
        {TF1_DUEL_BANISHED_COUNT_OFFSET,TF1_DUEL_BANISHED_ARRAY_OFFSET,TF1_DUEL_BANISHED_VISIBILITY_OFFSET},
    };
    unsigned index=zone-TF1_ZONE_HAND;
    if(index>=sizeof(zones)/sizeof(zones[0])) return NULL;
    unsigned count=*(const volatile uint32_t*)(state+zones[index].count);
    unsigned capacity=(zones[index].end-zones[index].array)/TF1_DUEL_OFFFIELD_CARD_STRIDE;
    if(position>=count || count>capacity) return NULL;
    return (const volatile uint32_t*)(state+zones[index].array+position*TF1_DUEL_OFFFIELD_CARD_STRIDE);
}
static void tf1_onp_field_card_id_at(void (*consume)(void)) {
    const unsigned index=TF1_ONP_FIELD_CARD_ID_INDEX;
    const volatile uint16_t *packet=(const volatile uint16_t*)tf1_engine_address(TF1_ONP_ACTIVE_COMMAND);
    const volatile uint32_t *active=(const volatile uint32_t*)tf1_engine_address(TF1_ONP_ACTIVE_PRESENT);
    unsigned command=packet[0],player=command>>15;
    unsigned coord=packet[1],zone=coord&255u,position=coord>>8;
    unsigned slot=zone+position;
    unsigned event_index=index;
    uint32_t payload=0;
    unsigned requested=packet[2]&TF1_CARD_ID_MASK;
    const volatile uint32_t *record=NULL;
    const volatile uint16_t *mapped=NULL;
    unsigned location=0;
    uint32_t before=0;
    if(s_installed[index] && s_queue && *active && (command&0x7FFFu)==0x44u) {
        uintptr_t state=tf1_engine_address(TF1_DUEL_PLAYER_STATE_OFFSET+player*TF1_DUEL_PLAYER_STATE_STRIDE);
        if(slot<11u) {
            record=(const volatile uint32_t*)(state+TF1_DUEL_FIELD_CARD_ARRAY_OFFSET+
                                              slot*TF1_DUEL_FIELD_CARD_STRIDE);
            location=slot;
            payload=TF1_OBSERVE_FIELD_CARD_ID_TAG|(slot<<1)|player;
        } else if(zone<11u) {
            unsigned attacker=*(const volatile uint32_t*)tf1_engine_address(0x10C5A0u);
            unsigned attacker_slot=*(const volatile uint32_t*)tf1_engine_address(0x10C5BCu);
            unsigned defender_buffer=player!=attacker || zone!=attacker_slot;
            record=(const volatile uint32_t*)tf1_engine_address(0x10C664u+
                                                               defender_buffer*TF1_DUEL_FIELD_CARD_STRIDE);
            location=TF1_OBSERVE_DESCRIPTOR_ATTACKER_BUFFER+defender_buffer;
            event_index=TF1_ONP_BATTLE_BUFFER_CARD_ID_INDEX;
            payload=TF1_OBSERVE_BATTLE_BUFFER_CARD_ID_TAG|(defender_buffer<<1)|player;
        } else {
            record=tf1_onp_rewrite_zone_entry(state,zone,position);
            location=zone;
            event_index=TF1_ONP_OFF_FIELD_CARD_ID_INDEX;
            payload=TF1_OBSERVE_OFF_FIELD_CARD_ID_TAG|(zone<<1)|player;
        }
        if(record) {
            before=*record;
            unsigned key=(((before>>22)&255u)<<1)|((before>>13)&1u);
            mapped=(const volatile uint16_t*)tf1_engine_address(TF1_ONP_DESCRIPTOR_KEY_MAP+key*4u);
            if(!requested) {
                if((*mapped&TF1_CARD_ID_MASK)!=(before&TF1_CARD_ID_MASK)) mapped=NULL;
                event_index=TF1_ONP_DESCRIPTOR_ID_CLEARED_INDEX;
                payload=TF1_OBSERVE_DESCRIPTOR_ID_CLEARED_TAG|(location<<1)|player;
            }
        }
    }
    consume();
    if(mapped && (before&TF1_CARD_ID_MASK) && (before&TF1_CARD_ID_MASK)!=requested &&
       *record==((before&~TF1_CARD_ID_MASK)|requested) && (*mapped&TF1_CARD_ID_MASK)==requested) {
        tf1_onp_scan(0,0,NULL,event_index,payload);
        return;
    }
    ++s_skipped[index];
}
static void tf1_onp_dispatch_field_card_id(void) {
    tf1_onp_field_card_id_at((void(*)(void))tf1_engine_address(TF1_ONP_FIELD_CARD_ID_CONSUMER));
}
static void tf1_onp_battle_state_flag_at(void (*consume)(void)) {
    const unsigned index=TF1_ONP_BATTLE_STATE_FLAG_INDEX;
    const volatile uint16_t *packet=(const volatile uint16_t*)tf1_engine_address(TF1_ONP_ACTIVE_COMMAND);
    const volatile uint32_t *active=(const volatile uint32_t*)tf1_engine_address(TF1_ONP_ACTIVE_PRESENT);
    const volatile uint32_t *flags=(const volatile uint32_t*)tf1_engine_address(TF1_ONP_BATTLE_STATE_FLAGS);
    unsigned bit=packet[1],enabled=packet[2];
    int eligible=s_installed[index] && s_queue && *active && packet[0]==9u &&
        bit<2u && enabled<2u && !packet[3];
    unsigned before=*flags;
    consume();
    if(eligible && !*active && ((before>>bit)&1u)!=enabled && ((*flags>>bit)&1u)==enabled)
        tf1_onp_scan(0,0,NULL,index,TF1_OBSERVE_BATTLE_STATE_FLAG_TAG|(bit<<1)|enabled);
}
static void tf1_onp_dispatch_battle_state_flag(void) {
    tf1_onp_battle_state_flag_at((void(*)(void))tf1_engine_address(0xD5CCCu));
}
static void tf1_onp_battle_state_flag_local_at(void (*enqueue)(unsigned,unsigned,unsigned,unsigned),
                                              unsigned command,unsigned bit,unsigned enabled,unsigned extra) {
    const unsigned index=TF1_ONP_BATTLE_STATE_FLAG_LOCAL_INDEX;
    const volatile uint32_t *flags=(const volatile uint32_t*)tf1_engine_address(TF1_ONP_BATTLE_STATE_FLAGS);
    /* C0A94 reaches this enqueue only after changing the local bit. */
    int committed=s_installed[index] && s_queue && command==9u && bit<2u &&
        enabled<2u && !extra && ((*flags>>bit)&1u)==enabled;
    enqueue(command,bit,enabled,extra);
    if(committed) tf1_onp_scan(0,0,NULL,index,TF1_OBSERVE_BATTLE_STATE_FLAG_TAG|(bit<<1)|enabled);
}
static void tf1_onp_dispatch_battle_state_flag_local(unsigned command,unsigned bit,unsigned enabled,unsigned extra) {
    tf1_onp_battle_state_flag_local_at(
        (void(*)(unsigned,unsigned,unsigned,unsigned))tf1_engine_address(0xCD700u),
        command,bit,enabled,extra);
}
static void tf1_onp_battle_state_flag_set_at(void (*set)(unsigned,unsigned),
                                            unsigned index,unsigned bit,unsigned enabled) {
    const volatile uint32_t *flags=(const volatile uint32_t*)tf1_engine_address(TF1_ONP_BATTLE_STATE_FLAGS);
    unsigned before=*flags;
    set(bit,enabled);
    if(s_installed[index] && s_queue && bit==1u && enabled==1u &&
       !(before&2u) && (*flags&2u))
        tf1_onp_scan(0,0,NULL,index,TF1_OBSERVE_BATTLE_STATE_FLAG_TAG|3u);
}
static void tf1_onp_dispatch_battle_state_flag_targeted(unsigned bit,unsigned enabled) {
    tf1_onp_battle_state_flag_set_at((void(*)(unsigned,unsigned))tf1_engine_address(0xD7F84u),
                                     TF1_ONP_BATTLE_STATE_FLAG_TARGETED_INDEX,bit,enabled);
}
static void tf1_onp_dispatch_battle_state_flag_direct(unsigned bit,unsigned enabled) {
    tf1_onp_battle_state_flag_set_at((void(*)(unsigned,unsigned))tf1_engine_address(0xD7F84u),
                                     TF1_ONP_BATTLE_STATE_FLAG_DIRECT_INDEX,bit,enabled);
}
static void tf1_onp_battle_state_flag_command_at(void (*consume)(void),unsigned index,unsigned mask) {
    const volatile uint32_t *flags=(const volatile uint32_t*)tf1_engine_address(TF1_ONP_BATTLE_STATE_FLAGS);
    unsigned before=*flags;
    consume();
    if(s_installed[index] && s_queue) {
        unsigned after=*flags;
        unsigned changed=(before^after)&mask;
        for(unsigned bit=0;bit<2u;++bit)
            if(changed&(1u<<bit))
                tf1_onp_scan(0,0,NULL,index,TF1_OBSERVE_BATTLE_STATE_FLAG_TAG|(bit<<1)|((after>>bit)&1u));
    }
}
static void tf1_onp_dispatch_battle_state_flag_1c(void) {
    tf1_onp_battle_state_flag_command_at((void(*)(void))tf1_engine_address(0xCEC9Cu),
                                        TF1_ONP_BATTLE_STATE_FLAG_1C_INDEX,3u);
}
static void tf1_onp_dispatch_battle_state_flag_1d(void) {
    tf1_onp_battle_state_flag_command_at((void(*)(void))tf1_engine_address(0xCED80u),
                                        TF1_ONP_BATTLE_STATE_FLAG_1D_INDEX,1u);
}
static void tf1_onp_dispatch_battle_state_flag_1e(void) {
    tf1_onp_battle_state_flag_command_at((void(*)(void))tf1_engine_address(0xCEDC8u),
                                        TF1_ONP_BATTLE_STATE_FLAG_1E_INDEX,1u);
}
static void tf1_onp_field_environment_at(void (*consume)(void)) {
    const unsigned index=TF1_ONP_FIELD_ENVIRONMENT_INDEX;
    const volatile uint16_t *packet=(const volatile uint16_t*)tf1_engine_address(TF1_ONP_ACTIVE_COMMAND);
    const volatile uint32_t *active=(const volatile uint32_t*)tf1_engine_address(TF1_ONP_ACTIVE_PRESENT);
    const volatile uint32_t *phase=(const volatile uint32_t*)tf1_engine_address(TF1_ONP_ACTIVE_PHASE);
    const volatile uint32_t *environment=(const volatile uint32_t*)tf1_engine_address(TF1_ONP_FIELD_ENVIRONMENT);
    unsigned requested=packet[1],before=*environment;
    int eligible=s_installed[index] && s_queue && *active && !*phase &&
        packet[0]==0x14u && requested<=TF1_CARD_ID_MASK && before!=requested;
    consume();
    if(eligible && *environment==requested && *phase==1u)
        tf1_onp_scan(0,0,NULL,index,TF1_OBSERVE_FIELD_ENVIRONMENT_TAG|requested);
}
static void tf1_onp_dispatch_field_environment(void) {
    tf1_onp_field_environment_at((void(*)(void))tf1_engine_address(0xD5E68u));
}
static void tf1_onp_random_result_at(void (*consume)(void),unsigned index,unsigned command) {
    const volatile uint16_t *packet=(const volatile uint16_t*)tf1_engine_address(TF1_ONP_ACTIVE_COMMAND);
    const volatile uint32_t *active=(const volatile uint32_t*)tf1_engine_address(TF1_ONP_ACTIVE_PRESENT);
    const volatile uint32_t *phase=(const volatile uint32_t*)tf1_engine_address(TF1_ONP_ACTIVE_PHASE);
    uint32_t payload=0;
    if(s_installed[index] && s_queue && *active && !*phase && (packet[0]&0x7FFFu)==command) {
        unsigned side=packet[0]>>15;
        if(command==0x5Cu) {
            unsigned count=packet[2]&255u,requested=packet[2]>>8,bits=packet[3];
            if(requested<=1u && tf1_observe_valid_coin_result(count,bits))
                payload=TF1_OBSERVE_COINS_TOSSED_TAG | (side<<TF1_OBSERVE_RANDOM_PLAYER_SHIFT) |
                        (requested<<TF1_OBSERVE_COIN_REQUEST_SHIFT) | (count<<16) | bits;
        } else if(packet[2]>0u && packet[2]<=6u) {
            payload=TF1_OBSERVE_DIE_ROLLED_TAG | (side<<TF1_OBSERVE_RANDOM_PLAYER_SHIFT) | packet[2];
        }
    }
    consume();
    if(payload && *active && *phase==1u) tf1_onp_scan(0,0,NULL,index,payload);
    else ++s_skipped[index];
}
static void tf1_onp_dispatch_coin_result(void) {
    tf1_onp_random_result_at((void(*)(void))tf1_engine_address(0xD6070u),TF1_ONP_COIN_RESULT_INDEX,0x5Cu);
}
static void tf1_onp_dispatch_die_result(void) {
    tf1_onp_random_result_at((void(*)(void))tf1_engine_address(0xD6154u),TF1_ONP_DIE_RESULT_INDEX,0x5Du);
}
static void tf1_onp_decks_reversed_at(void (*consume)(void)) {
    const unsigned index=TF1_ONP_DECKS_REVERSED_INDEX;
    const unsigned capacity=(TF1_DUEL_FUSION_DECK_ARRAY_OFFSET-TF1_DUEL_DECK_ARRAY_OFFSET)/
                            TF1_DUEL_OFFFIELD_CARD_STRIDE;
    const volatile uint16_t *packet=(const volatile uint16_t*)tf1_engine_address(TF1_ONP_ACTIVE_COMMAND);
    const volatile uint32_t *active=(const volatile uint32_t*)tf1_engine_address(TF1_ONP_ACTIVE_PRESENT);
    const volatile uint32_t *phase=(const volatile uint32_t*)tf1_engine_address(TF1_ONP_ACTIVE_PHASE);
    const volatile uint32_t *flags=(const volatile uint32_t*)tf1_engine_address(TF1_ONP_DECK_REVERSE_FLAGS);
    const volatile uint32_t *first=(const volatile uint32_t*)tf1_engine_address(
        TF1_DUEL_PLAYER_STATE_OFFSET+TF1_DUEL_DECK_COUNT_OFFSET);
    const volatile uint32_t *second=first+TF1_DUEL_PLAYER_STATE_STRIDE/4u;
    unsigned expected=packet[1]!=0u;
    int committing=s_installed[index] && s_queue && *active && !*phase && packet[0]==0x59u;
    uint32_t count0=committing ? *first : 0u,count1=committing ? *second : 0u;
    consume();
    if(committing && !*active && ((*flags>>2)&1u)==expected &&
       count0<=capacity && count1<=capacity && count0==*first && count1==*second) {
        uint32_t payload=TF1_OBSERVE_DECKS_REVERSED_TAG | count0 | (count1<<8);
        if(expected) payload|=TF1_OBSERVE_DECKS_REVERSED_FLAG;
        tf1_onp_scan(0,0,NULL,index,payload);
    } else ++s_skipped[index];
}
static void tf1_onp_dispatch_decks_reversed(void) {
    tf1_onp_decks_reversed_at((void(*)(void))tf1_engine_address(TF1_ONP_DECKS_REVERSED_CONSUMER));
}
static void tf1_onp_deck_graveyard_at(void (*consume)(void)) {
    const unsigned index=TF1_ONP_DECK_GRAVEYARD_INDEX;
    const volatile uint16_t *command=(const volatile uint16_t*)tf1_engine_address(TF1_ONP_ACTIVE_COMMAND);
    const volatile uint32_t *phase=(const volatile uint32_t*)tf1_engine_address(TF1_ONP_ACTIVE_PHASE);
    const volatile uint32_t *active=(const volatile uint32_t*)tf1_engine_address(TF1_ONP_ACTIVE_PRESENT);
    int committing=s_installed[index] && s_queue && (*command&0x7FFFu)==0x5Bu && *active && *phase==0u;
    consume();
    if(committing && *active && *phase==1u) {
        for(unsigned side=0;side<2u;++side) {
            const volatile uint32_t *state=(const volatile uint32_t*)tf1_engine_address(
                TF1_DUEL_PLAYER_STATE_OFFSET+side*TF1_DUEL_PLAYER_STATE_STRIDE);
            uint32_t deck=state[TF1_DUEL_DECK_COUNT_OFFSET/4u];
            uint32_t graveyard=state[TF1_DUEL_GRAVEYARD_COUNT_OFFSET/4u];
            if(deck<=UINT8_MAX && graveyard<=UINT8_MAX)
                tf1_onp_scan(0,0,NULL,index,TF1_OBSERVE_DECK_GRAVEYARD_TAG|
                             (graveyard<<16)|(side<<9)|deck);
            else ++s_skipped[index];
        }
    }
}
static void tf1_onp_dispatch_deck_graveyard(void) {
    tf1_onp_deck_graveyard_at((void(*)(void))tf1_engine_address(TF1_ONP_DECK_GRAVEYARD_CONSUMER));
}
static int tf1_onp_hand_shuffle_at(unsigned player,int (*shuffle)(unsigned)) {
    const unsigned index=TF1_ONP_HAND_SHUFFLE_INDEX;
    int result=shuffle(player);
    if(s_installed[index] && s_queue && player<2u && result==1)
        tf1_onp_scan(0,0,NULL,index,tf1_observe_player_only(player));
    else
        ++s_skipped[index];
    return result;
}
static int tf1_onp_dispatch_hand_shuffle(unsigned player) {
    return tf1_onp_hand_shuffle_at(player,
        (int(*)(unsigned))tf1_engine_address(TF1_ONP_HAND_SHUFFLE_CONSUMER));
}
static void tf1_onp_turn_change_at(void (*advance)(void)) {
    const unsigned index=TF1_ONP_TURN_CHANGE_INDEX;
    const volatile uint32_t *side=(const volatile uint32_t*)tf1_engine_address(TF1_ONP_TURN_SIDE);
    const volatile uint32_t *count=(const volatile uint32_t*)tf1_engine_address(TF1_ONP_TURN_COUNT);
    unsigned previous=*side;
    uint32_t turn=*count;
    advance();
    if(s_installed[index] && s_queue && previous<2u && *side==(previous^1u) && *count==turn+1u)
        tf1_onp_scan(0,0,NULL,index,tf1_observe_player_only(previous^1u));
    else
        ++s_skipped[index];
}
static void tf1_onp_dispatch_turn_change(void) {
    tf1_onp_turn_change_at((void(*)(void))tf1_engine_address(TF1_ONP_TURN_CHANGE_CONSUMER));
}
static void tf1_onp_phase_start_at(unsigned index,unsigned target,void (*advance)(void)) {
    const volatile uint32_t *phase=(const volatile uint32_t*)tf1_engine_address(TF1_ONP_DUEL_PHASE);
    const volatile uint32_t *side=(const volatile uint32_t*)tf1_engine_address(TF1_ONP_TURN_SIDE);
    unsigned previous=*phase,player=*side;
    int scheduled=1;
    if(index==TF1_ONP_DRAW_START_INDEX || index==TF1_ONP_STANDBY_START_INDEX) {
        const volatile uint32_t *scheduler=(const volatile uint32_t*)tf1_engine_address(TF1_ONP_PHASE_SCHEDULER);
        const volatile uint32_t *substage=(const volatile uint32_t*)tf1_engine_address(TF1_ONP_PHASE_SUBSTAGE);
        scheduled=*scheduler==target+1u && *substage==1u;
    }
    advance();
    if(scheduled && s_installed[index] && s_queue && player<2u && player==*side && previous!=target && *phase==target)
        tf1_onp_scan(0,0,NULL,index,tf1_observe_player_only(player));
    else
        ++s_skipped[index];
}
static void tf1_onp_dispatch_battle_start(void) {
    tf1_onp_phase_start_at(TF1_ONP_BATTLE_START_INDEX,3u,(void(*)(void))tf1_engine_address(TF1_ONP_BATTLE_START_CONSUMER));
}
static void tf1_onp_dispatch_main2_start(void) {
    tf1_onp_phase_start_at(TF1_ONP_MAIN2_START_INDEX,4u,
        (void(*)(void))tf1_engine_address(0xD5B0Cu));
}
static void tf1_onp_dispatch_main1_start(void) {
    tf1_onp_phase_start_at(TF1_ONP_MAIN1_START_INDEX,2u,
        (void(*)(void))tf1_engine_address(0xD5AFCu));
}
static void tf1_onp_dispatch_end_start(void) {
    tf1_onp_phase_start_at(TF1_ONP_END_START_INDEX,5u,
        (void(*)(void))tf1_engine_address(0xD5B14u));
}
static void tf1_onp_dispatch_standby_start(void) {
    tf1_onp_phase_start_at(TF1_ONP_STANDBY_START_INDEX,1u,
        (void(*)(void))tf1_engine_address(0xD5AF4u));
}
static void tf1_onp_dispatch_draw_start(void) {
    tf1_onp_phase_start_at(TF1_ONP_DRAW_START_INDEX,0u,
        (void(*)(void))tf1_engine_address(0xD5AECu));
}
static int tf1_onp_battle_skip_at(unsigned index,unsigned player,int (*dispatch)(unsigned)) {
    const volatile uint32_t *stage=(const volatile uint32_t*)tf1_engine_address(TF1_ONP_BATTLE_STAGE);
    const volatile uint32_t *flag=(const volatile uint32_t*)tf1_engine_address(TF1_ONP_BATTLE_SKIP_FLAG);
    const volatile uint32_t *side=(const volatile uint32_t*)tf1_engine_address(TF1_ONP_TURN_SIDE);
    int pending=*stage==0u && *flag==0u && player<2u && player==*side;
    int result=dispatch(player);
    if(s_installed[index] && s_queue && pending && player==*side && *stage==13u && *flag==1u)
        tf1_onp_scan(0,0,NULL,index,tf1_observe_player_only(player));
    else
        ++s_skipped[index];
    return result;
}
static int tf1_onp_dispatch_battle_skip(unsigned player) {
    return tf1_onp_battle_skip_at(TF1_ONP_BATTLE_SKIP_INDEX,player,
        (int(*)(unsigned))tf1_engine_address(0x3A760u));
}
static int tf1_onp_dispatch_battle_skip_alt(unsigned player) {
    return tf1_onp_battle_skip_at(TF1_ONP_BATTLE_SKIP_ALT_INDEX,player,
        (int(*)(unsigned))tf1_engine_address(0x3A760u));
}
static int tf1_onp_dispatch_battle_skip_stage(unsigned player) {
    return tf1_onp_battle_skip_at(TF1_ONP_BATTLE_SKIP_STAGE_INDEX,player,
        (int(*)(unsigned))tf1_engine_address(0x3A760u));
}
static int tf1_onp_battle_cleanup_at(unsigned player,int (*advance)(unsigned)) {
    const unsigned index=TF1_ONP_BATTLE_CLEANUP_INDEX;
    const volatile uint32_t *stage=(const volatile uint32_t*)tf1_engine_address(TF1_ONP_BATTLE_STAGE);
    const volatile uint32_t *substage=(const volatile uint32_t*)tf1_engine_address(TF1_ONP_BATTLE_CLEANUP_SUBSTAGE);
    unsigned before=*substage;
    int pending=player<2u && *stage==11u;
    int result=advance(player);
    unsigned next=*stage;
    if(s_installed[index] && s_queue && pending && !result && *substage==0u &&
       ((before==2u && next==1u) || (before==1u && (next==2u || next==12u))))
        tf1_onp_scan(0,0,NULL,index,TF1_OBSERVE_BATTLE_CLEANUP_TAG | (player<<9) | next);
    return result;
}
static int tf1_onp_dispatch_battle_cleanup(unsigned player) {
    return tf1_onp_battle_cleanup_at(player,
        (int(*)(unsigned))tf1_engine_address(TF1_ONP_BATTLE_CLEANUP_TARGET));
}
static int tf1_onp_flag_phase_skip_at(unsigned index,int (*advance)(void)) {
    const int main_phase=index==TF1_ONP_MAIN1_SKIP_INDEX;
    const volatile uint32_t *phase=(const volatile uint32_t*)tf1_engine_address(TF1_ONP_DUEL_PHASE);
    unsigned visible_phase=*phase;
    const volatile uint32_t *substage=(const volatile uint32_t*)tf1_engine_address(TF1_ONP_PHASE_SUBSTAGE);
    const volatile uint32_t *turn=(const volatile uint32_t*)tf1_engine_address(TF1_ONP_TURN_SIDE);
    unsigned player=*turn;
    unsigned previous=*substage;
    int entered=s_installed[index] && s_queue && previous==0u && player<2u;
    if(entered) {
        const volatile uint32_t *status=(const volatile uint32_t*)tf1_engine_address(
            TF1_DUEL_PLAYER_STATE_OFFSET + player*TF1_DUEL_PLAYER_STATE_STRIDE + TF1_ONP_PLAYER_STATUS_OFFSET);
        entered=(*status & (UINT32_C(1)<<24))!=0;
    }
    int result=advance();
    int skipped=main_phase ? (result==1 && *substage==0u) : (result==0 && *substage==1u);
    if(entered && skipped && *turn==player) {
        uint32_t tag=main_phase ? TF1_OBSERVE_MAIN1_SKIP_TAG : TF1_OBSERVE_END_SKIP_TAG;
        tf1_onp_scan(0,0,NULL,index,tag | (player<<9));
    }
    if(main_phase && s_installed[index] && s_queue && player<2u && *turn==player &&
       previous==30u && result==1 && *substage==30u && *phase==visible_phase &&
       (visible_phase==2u || visible_phase==4u))
        tf1_onp_scan(0,0,NULL,TF1_ONP_MAIN_SEQUENCE_END_INDEX,
            TF1_OBSERVE_MAIN_SEQUENCE_END_TAG | (player<<9) | (visible_phase==4u));
    if(!main_phase && s_installed[index] && s_queue && player<2u && *turn==player &&
       previous==21u && result==1 && *substage==21u)
        tf1_onp_scan(0,0,NULL,TF1_ONP_END_PHASE_END_INDEX,TF1_OBSERVE_END_PHASE_END_TAG | (player<<9));
    return result;
}
static int tf1_onp_dispatch_main1_skip(void) {
    return tf1_onp_flag_phase_skip_at(TF1_ONP_MAIN1_SKIP_INDEX,
        (int(*)(void))tf1_engine_address(TF1_ONP_MAIN1_DISPATCH_TARGET));
}
static int tf1_onp_dispatch_end_skip(void) {
    return tf1_onp_flag_phase_skip_at(TF1_ONP_END_SKIP_INDEX,
        (int(*)(void))tf1_engine_address(TF1_ONP_END_DISPATCH_TARGET));
}
static int tf1_onp_draw_end_at(int (*advance)(void)) {
    const unsigned index=TF1_ONP_DRAW_END_INDEX;
    const volatile uint32_t *substage=(const volatile uint32_t*)tf1_engine_address(TF1_ONP_PHASE_SUBSTAGE);
    const volatile uint32_t *turn=(const volatile uint32_t*)tf1_engine_address(TF1_ONP_TURN_SIDE);
    unsigned player=*turn;
    int finishing=*substage==9u && player<2u;
    int result=advance();
    if(s_installed[index] && s_queue && finishing && result==1 && *substage==9u && *turn==player)
        tf1_onp_scan(0,0,NULL,index,TF1_OBSERVE_DRAW_END_TAG | (player<<9));
    return result;
}
static int tf1_onp_dispatch_draw_end(void) {
    return tf1_onp_draw_end_at((int(*)(void))tf1_engine_address(TF1_ONP_DRAW_DISPATCH_TARGET));
}
static int tf1_onp_standby_skip_at(int (*advance)(void)) {
    const unsigned index=TF1_ONP_STANDBY_SKIP_INDEX;
    const volatile uint32_t *substage=(const volatile uint32_t*)tf1_engine_address(TF1_ONP_PHASE_SUBSTAGE);
    const volatile uint32_t *turn=(const volatile uint32_t*)tf1_engine_address(TF1_ONP_TURN_SIDE);
    unsigned player=*turn;
    unsigned previous=*substage;
    int result=advance();
    if(s_installed[index] && s_queue && player<2u && *turn==player) {
        if(previous==0u && result==0 && *substage==200u)
            tf1_onp_scan(0,0,NULL,index,TF1_OBSERVE_STANDBY_SKIP_TAG | (player<<9));
        if(previous==201u && result==1 && *substage==201u)
            tf1_onp_scan(0,0,NULL,TF1_ONP_STANDBY_END_INDEX,TF1_OBSERVE_STANDBY_END_TAG | (player<<9));
    }
    return result;
}
static int tf1_onp_dispatch_standby_skip(void) {
    return tf1_onp_standby_skip_at((int(*)(void))tf1_engine_address(TF1_ONP_STANDBY_DISPATCH_TARGET));
}
static void tf1_onp_draw_skip_at(unsigned player,unsigned flag,unsigned value,
                                 void (*clear)(unsigned,unsigned,unsigned)) {
    const unsigned index=TF1_ONP_DRAW_SKIP_INDEX;
    const volatile uint32_t *turn=(const volatile uint32_t*)tf1_engine_address(TF1_ONP_TURN_SIDE);
    int valid=s_installed[index] && s_queue && player<2u && player==*turn && flag==0u && value==0u;
    clear(player,flag,value);
    if(valid)
        tf1_onp_scan(0,0,NULL,index,TF1_OBSERVE_DRAW_SKIP_TAG | (player<<9));
}
static void tf1_onp_dispatch_draw_skip(unsigned player,unsigned flag,unsigned value) {
    tf1_onp_draw_skip_at(player,flag,value,
        (void(*)(unsigned,unsigned,unsigned))tf1_engine_address(TF1_ONP_DRAW_SKIP_CLEAR));
}
static void tf1_onp_dispatch_draw_phase(unsigned code,uint32_t payload) {
    tf1_onp_phase_at(TF1_ONP_DRAW_PHASE_INDEX,code,payload);
}
static void tf1_onp_attack_at(unsigned index,unsigned code,uint32_t native_payload) {
    unsigned player=*(volatile const uint32_t*)tf1_engine_address(0x10C5A0u);
    unsigned position=*(volatile const uint32_t*)tf1_engine_address(0x10C5BCu);
    tf1_onp_battle_at(index,code,native_payload,player,position);
}
static void tf1_onp_dispatch_attack(unsigned code,uint32_t payload) {
    const volatile uint32_t *attacker=(const volatile uint32_t*)tf1_engine_address(0x10C5A0u);
    const volatile uint32_t *defender=(const volatile uint32_t*)tf1_engine_address(0x10C5A4u);
    const volatile uint32_t *attacker_slot=(const volatile uint32_t*)tf1_engine_address(0x10C5BCu);
    const volatile uint32_t *defender_slot=(const volatile uint32_t*)tf1_engine_address(0x10C5C0u);
    const volatile uint32_t *bypass=(const volatile uint32_t*)tf1_engine_address(0x10C5A8u);
    unsigned mode=*bypass, other_slot=*defender_slot;
    int direct=mode==1u && other_slot==5u;
    const volatile uint32_t *subject_side=direct ? attacker : defender;
    const volatile uint32_t *subject_slot=direct ? attacker_slot : defender_slot;
    unsigned index=direct ? TF1_ONP_DIRECT_ATTACK_INDEX : TF1_ONP_ATTACK_TARGET_INDEX;
    unsigned side=*subject_side,slot=*subject_slot;
    unsigned defense_side=*defender,attack_side=*attacker;
    Tf1FieldIdentity before,after;
    int valid=code==TF1_NATIVE_EVENT_ATTACK_DECLARED && s_installed[TF1_ONP_ATTACK_INDEX] &&
        s_counts[index] && s_queue && defense_side<2u && attack_side==(defense_side^1u) &&
        slot<5u && (direct || !mode) && tf1_capture_field_identity(side,slot,&before)==TF1_STATUS_OK;
    tf1_onp_attack_at(TF1_ONP_ATTACK_INDEX,code,payload);
    if(valid && mode==*bypass && other_slot==*defender_slot &&
       defense_side==*defender && attack_side==*attacker &&
       side==*subject_side && slot==*subject_slot &&
       tf1_capture_field_identity(side,slot,&after)==TF1_STATUS_OK &&
       before.card_id==after.card_id && before.serial==after.serial &&
       (!direct || get_field_face_state(side,slot)==TF1_FACE_STATE_UP))
        tf1_onp_scan(side,slot,&after,index,0u);
}
static uint32_t tf1_onp_proxy_subject(unsigned player,unsigned id,unsigned serial) {
    uintptr_t state=tf1_engine_address(TF1_DUEL_PLAYER_STATE_OFFSET+
                                      player*TF1_DUEL_PLAYER_STATE_STRIDE);
    unsigned count=*(const volatile uint32_t*)(state+TF1_DUEL_GRAVEYARD_COUNT_OFFSET);
    const unsigned capacity=(TF1_DUEL_BANISHED_ARRAY_OFFSET-TF1_DUEL_GRAVEYARD_ARRAY_OFFSET)/
                            sizeof(uint32_t);
    const volatile uint32_t *entries=(const volatile uint32_t*)(state+TF1_DUEL_GRAVEYARD_ARRAY_OFFSET);
    if(count<=capacity) {
        for(unsigned i=0;i<count;++i) {
            uint32_t entry=entries[i];
            unsigned key=(((entry>>22)&255u)<<1)|((entry>>13)&1u);
            if((entry&TF1_CARD_ID_MASK)==id && key==serial)
                return tf1_observe_pack(id,player,serial);
        }
    }
    return tf1_observe_player_only(player);
}
static int tf1_onp_dispatch_proxy(uint32_t request,uint32_t serial,uint32_t payload) {
    if(!s_queue) return 0;
    int result=s_queue(request,serial,payload);
    if(result && (request&0x7FFF0000u)==0x464E0000u && !payload && (request&0xFFFFu)) {
        unsigned player=request>>31;
        uint32_t subject=tf1_onp_proxy_subject(player,request&0xFFFFu,serial);
        tf1_onp_scan(0,0,NULL,TF1_ONP_PROXY_INDEX,subject);
    }
    return result;
}
static int tf1_onp_hand_effect_subject(uint32_t request,uint32_t serial) {
    unsigned player=request>>31,id=request&0xFFFFu;
    if((request&0x7FFF0000u)!=0x004E0000u || !id || serial>511u ||
       *(const volatile uint32_t*)tf1_engine_address(0x111CE0u)!=11u ||
       *(const volatile uint32_t*)tf1_engine_address(0x111CDCu)!=player ||
       *(const volatile uint32_t*)tf1_engine_address(0x111CB8u)!=id ||
       *(const volatile uint32_t*)tf1_engine_address(0x111CBCu)!=serial ||
       !condition_card_is_monster(id)) return 0;
    unsigned pos=*(const volatile uint32_t*)tf1_engine_address(0x111CE4u);
    uintptr_t state=tf1_engine_address(TF1_DUEL_PLAYER_STATE_OFFSET+player*TF1_DUEL_PLAYER_STATE_STRIDE);
    unsigned count=*(const volatile uint32_t*)(state+TF1_DUEL_HAND_COUNT_OFFSET);
    unsigned capacity=(TF1_DUEL_DECK_ARRAY_OFFSET-TF1_DUEL_HAND_ARRAY_OFFSET)/sizeof(uint32_t);
    if(pos>=count || count>capacity) return 0;
    const volatile uint32_t *hand=(const volatile uint32_t*)(state+TF1_DUEL_HAND_ARRAY_OFFSET);
    unsigned entry=hand[pos];
    unsigned key=(((entry>>22)&255u)<<1)|((entry>>13)&1u);
    return (entry&TF1_CARD_ID_MASK)==id && key==serial;
}
static int tf1_onp_hand_effect_site(unsigned index) {
    return index==TF1_ONP_HAND_EFFECT_INDEX || index==TF1_ONP_PAIRED_HAND_EFFECT_INDEX;
}
static int tf1_onp_watch_activation_request(unsigned index,uint32_t request,uint32_t serial) {
    unsigned slot=(request>>16)&31u;
    if(!s_installed[index] || !s_counts[index] || !s_queue || !g_tf1_duel_text_addr)
        return 0;
    if(tf1_onp_hand_effect_site(index)) return tf1_onp_hand_effect_subject(request,serial);
    return ((request>>21)&7u)==0u && slot>=5u && slot<11u &&
           (request&0xFFFFu) && serial<=511u;
}
static void tf1_onp_report_activation_request(unsigned index,uint32_t request,uint32_t serial,
                                             const Tf1EffectContext *queued) {
    const unsigned player=request>>31,slot=(request>>16)&31u,id=request&0xFFFFu;
    const unsigned queued_serial=(queued->runtime_flags>>TF1_RUNTIME_SOURCE_SERIAL_SHIFT)&
                                 TF1_RUNTIME_SOURCE_SERIAL_MASK;
    if(tf1_onp_hand_effect_site(index)) {
        unsigned code=(queued->source_event>>6)&63u;
        if(queued->card_id==id && (queued->source_event&63u)==(player|(slot<<1)) &&
           ((queued->source_event>>12)&3u)==2u && code!=TF1_NATIVE_EVENT_DIAMOND_DUDE_PROXY_REQUESTED &&
           queued_serial==serial && tf1_onp_hand_effect_subject(request,serial))
            tf1_onp_scan(0,0,NULL,index,tf1_observe_player_only(player));
        return;
    }
    Tf1FieldIdentity subject;
    if(queued->card_id==id && (queued->source_event&63u)==(player|(slot<<1)) &&
       ((queued->source_event>>12)&3u)==0u &&
       (serial<2u || queued_serial==serial) &&
       tf1_capture_field_identity(player,slot,&subject)==TF1_STATUS_OK &&
       subject.card_id==id && subject.serial==queued_serial &&
       (condition_card_is_spell(subject.card_id) || condition_card_is_trap(subject.card_id)))
        tf1_onp_scan(player,slot,&subject,index,0u);
}
static int tf1_onp_activation_request_at(unsigned index,uint32_t request,uint32_t serial) {
    const unsigned capacity=(TF1_ACTIVE_CHAIN_BASE-TF1_ONP_PENDING_BASE)/sizeof(Tf1EffectContext);
    unsigned count=capacity;
    if(!s_spell_trap_matcher) return 0;
    if(tf1_onp_watch_activation_request(index,request,serial))
        count=*(const volatile uint32_t*)tf1_engine_address(TF1_ONP_PENDING_COUNT);
    int result=s_spell_trap_matcher(request,serial);
    if(count<capacity &&
       *(const volatile uint32_t*)tf1_engine_address(TF1_ONP_PENDING_COUNT)==count+1u) {
        const Tf1EffectContext *pending=(const Tf1EffectContext*)tf1_engine_address(TF1_ONP_PENDING_BASE);
        tf1_onp_report_activation_request(index,request,serial,pending+count);
    }
    return result;
}
static int tf1_onp_paired_activation_request_at(unsigned index,uint32_t request,uint32_t serial,
                                               const Tf1EffectContext *source) {
    const Tf1EffectContext *chain=NULL;
    unsigned count=0;
    if(!s_paired_spell_trap_matcher) return 0;
    if(source && tf1_onp_watch_activation_request(index,request,serial)) {
        chain=(const Tf1EffectContext*)tf1_engine_address(TF1_ACTIVE_CHAIN_BASE);
        count=*(const volatile uint32_t*)tf1_engine_address(TF1_ACTIVE_CHAIN_COUNT);
    }
    int result=s_paired_spell_trap_matcher(request,serial,source);
    if(count && count<TF1_ACTIVE_CHAIN_CAPACITY && source==chain+count-1u &&
       *(const volatile uint32_t*)tf1_engine_address(TF1_ACTIVE_CHAIN_COUNT)==count+1u)
        tf1_onp_report_activation_request(index,request,serial,chain+count);
    return result;
}
static int tf1_onp_dispatch_spell_trap_request(uint32_t request,uint32_t serial) {
    return tf1_onp_activation_request_at(TF1_ONP_SPELL_TRAP_REQUEST_INDEX,request,serial);
}
static int tf1_onp_dispatch_alt_spell_trap_request(uint32_t request,uint32_t serial) {
    return tf1_onp_activation_request_at(TF1_ONP_ALT_SPELL_TRAP_INDEX,request,serial);
}
static int tf1_onp_dispatch_paired_spell_trap_request(uint32_t request,uint32_t serial,
                                                     const Tf1EffectContext *source) {
    return tf1_onp_paired_activation_request_at(TF1_ONP_PAIRED_SPELL_TRAP_INDEX,request,serial,source);
}
static int tf1_onp_dispatch_alt_paired_spell_trap_request(uint32_t request,uint32_t serial,
                                                         const Tf1EffectContext *source) {
    return tf1_onp_paired_activation_request_at(TF1_ONP_ALT_PAIRED_SPELL_TRAP_INDEX,request,serial,source);
}
static int tf1_onp_off_field_effect_at(int (*dispatch)(unsigned,unsigned,unsigned,unsigned),
                                        unsigned player,unsigned zone,unsigned id,unsigned serial) {
    const unsigned index=TF1_ONP_OFF_FIELD_EFFECT_INDEX;
    const unsigned capacity=(TF1_ACTIVE_CHAIN_BASE-TF1_ONP_PENDING_BASE)/sizeof(Tf1EffectContext);
    const volatile uint32_t *count=NULL;
    unsigned before=capacity;
    if(s_installed[index] && s_counts[index] && s_queue && g_tf1_duel_text_addr &&
       player<2u && zone>=TF1_ZONE_FUSION_DECK && zone<=TF1_ZONE_GRAVEYARD &&
       id && id<=TF1_CARD_ID_MASK && serial<=511u) {
        count=(const volatile uint32_t*)tf1_engine_address(TF1_ONP_PENDING_COUNT);
        before=*count;
    }
    int result=dispatch(player,zone,id,serial);
    if(result && count && before<capacity && *count==before+1u) {
        const Tf1EffectContext *pending=(const Tf1EffectContext*)tf1_engine_address(TF1_ONP_PENDING_BASE);
        const Tf1EffectContext *added=pending+before;
        unsigned source=added->source_event;
        unsigned slot=(source>>1)&31u;
        unsigned key=(added->runtime_flags>>TF1_RUNTIME_SOURCE_SERIAL_SHIFT)&TF1_RUNTIME_SOURCE_SERIAL_MASK;
        if(added->card_id==id && key==serial && (source&1u)==player &&
           (source>>6)==(2u<<6) && (slot==16u || (slot==14u && zone==TF1_ZONE_GRAVEYARD)))
            tf1_onp_scan(0,0,NULL,index,TF1_OBSERVE_OFF_FIELD_EFFECT_TAG|(player<<9)|zone);
    }
    return result;
}
static int tf1_onp_dispatch_off_field_effect(unsigned player,unsigned zone,unsigned id,unsigned serial) {
    return tf1_onp_off_field_effect_at(
        (int(*)(unsigned,unsigned,unsigned,unsigned))tf1_engine_address(TF1_ONP_OFF_FIELD_EFFECT_DISPATCH),
        player,zone,id,serial);
}
static int tf1_onp_dispatch_hand_effect_request(uint32_t request,uint32_t serial) {
    return tf1_onp_activation_request_at(TF1_ONP_HAND_EFFECT_INDEX,request,serial);
}
static int tf1_onp_dispatch_paired_hand_effect_request(uint32_t request,uint32_t serial,
                                                      const Tf1EffectContext *source) {
    return tf1_onp_paired_activation_request_at(TF1_ONP_PAIRED_HAND_EFFECT_INDEX,request,serial,source);
}
static int tf1_onp_dispatch_forced_activation(uint32_t request,uint32_t serial) {
    unsigned player=request>>31,slot=(request>>16)&31u;
    Tf1FieldIdentity subject;
    if(!s_force_queue) return 0;
    int valid=s_queue && ((request>>21)&7u)==0u &&
        ((request>>25)&63u)==TF1_NATIVE_EVENT_FORCED_ACTIVATION_REQUESTED &&
        slot>=5u && slot<11u &&
        tf1_capture_field_identity(player,slot,&subject)==TF1_STATUS_OK &&
        subject.card_id==(request&0xFFFFu) && subject.serial==serial;
    int result=s_force_queue(request,serial);
    if(valid) tf1_onp_scan(player,slot,&subject,TF1_ONP_FORCED_INDEX,0u);
    return result;
}
static int tf1_onp_dispatch_battle_reveal(uint32_t request,uint32_t serial,uint32_t payload) {
    unsigned player=request>>31,slot=(request>>16)&31u;
    Tf1FieldIdentity subject;
    if(!s_queue) return 0;
    int valid=((request>>21)&7u)==1u && ((request>>25)&63u)==TF1_NATIVE_EVENT_BATTLE_REVEAL_REQUESTED &&
        !payload && slot<5u && tf1_capture_field_identity(player,slot,&subject)==TF1_STATUS_OK &&
        subject.card_id==(request&0xFFFFu) && subject.serial==serial;
    int result=s_queue(request,serial,payload);
    if(valid) tf1_onp_scan(player,slot,&subject,TF1_ONP_BATTLE_REVEAL_INDEX,0u);
    return result;
}
static int tf1_onp_run_special_result_step(int (*step)(void)) {
    ++s_special_result_step;
    int result=step ? step() : 0;
    --s_special_result_step;
    return result;
}
static int tf1_onp_dispatch_special_result_step(void) {
    return tf1_onp_run_special_result_step(s_special_native_step);
}
static int tf1_onp_dispatch_special_alt_result_step(void) {
    return tf1_onp_run_special_result_step(s_special_alt_native_step);
}
/* Position policy may change as the scheduler advances. */
#define TF1_ONP_SUMMON_IDENTITY UINT32_C(0xFFFFFF1F)
static int tf1_onp_special_submit_at(int (*submit)(void)) {
    const volatile uint32_t *action=(const volatile uint32_t*)tf1_engine_address(TF1_ONP_SUMMON_ACTION);
    const volatile uint8_t *state=(const volatile uint8_t*)tf1_engine_address(0x10D0BAu);
    s_spell_summon_action=0;
    int result=submit();
    if(s_spell_summon_constructor && (state[0]&0xC0u)==0x40u &&
       tf1_onp_summon_mode()==3u && state[2]==0u) {
        s_spell_summon_action=*action&TF1_ONP_SUMMON_IDENTITY;
        s_spell_summon_phase=0u;
        s_spell_summon_method=s_spell_summon_constructor;
    }
    return result;
}
static int tf1_onp_dispatch_special_submit(void) {
    return tf1_onp_special_submit_at((int(*)(void))tf1_engine_address(0x213DCu));
}
static int tf1_onp_spell_summon_at(unsigned player,const void *descriptor,unsigned face,unsigned flags,
                                    uint32_t method_tag) {
    uint32_t previous=s_spell_summon_constructor;
    s_spell_summon_constructor=method_tag;
    int result=((int(*)(unsigned,const void *,unsigned,unsigned))tf1_engine_address(0x21BE4u))(player,descriptor,face,flags);
    s_spell_summon_constructor=previous;
    return result;
}
static int tf1_onp_dispatch_ritual_summon(unsigned player,const void *descriptor,unsigned face,unsigned flags) {
    return tf1_onp_spell_summon_at(player,descriptor,face,flags,TF1_OBSERVE_RITUAL_SUMMON_TAG);
}
static int tf1_onp_dispatch_fusion_summon(unsigned player,const void *descriptor,unsigned face,unsigned flags) {
    return tf1_onp_spell_summon_at(player,descriptor,face,flags,TF1_OBSERVE_FUSION_SUMMON_TAG);
}
static int tf1_onp_dispatch_defusion(unsigned player,const void *descriptor,unsigned face,unsigned flags) {
    return tf1_onp_spell_summon_at(player,descriptor,face,flags,TF1_OBSERVE_REVIVAL_SUMMON_TAG);
}
static int tf1_onp_source_summon_at(unsigned player,const void *descriptor,unsigned face,unsigned position,
                                      unsigned native_flags,uint32_t method_tag) {
    uint32_t previous=s_spell_summon_constructor;
    s_spell_summon_constructor=method_tag;
    int result=((int(*)(unsigned,const void *,unsigned,unsigned,unsigned))
                tf1_engine_address(0x219D8u))(player,descriptor,face,position,native_flags);
    s_spell_summon_constructor=previous;
    return result;
}
static int tf1_onp_dispatch_return_summon(unsigned player,const void *descriptor,unsigned face,
                                          unsigned position,unsigned native_flags) {
    uint32_t method_tag=0;
    if(descriptor) {
        uint32_t card=*(const uint32_t*)descriptor;
        unsigned serial=(((card>>22)&255u)<<1)|((card>>13)&1u);
        unsigned coordinates=((unsigned(*)(unsigned))tf1_engine_address(0xDEA14u))(serial);
        unsigned zone=(coordinates>>8)&255u;
        if(zone==TF1_ZONE_GRAVEYARD) method_tag=TF1_OBSERVE_REVIVAL_SUMMON_TAG;
        if(zone==TF1_ZONE_BANISHED) method_tag=TF1_OBSERVE_BANISHED_RETURN_SUMMON_TAG;
    }
    return tf1_onp_source_summon_at(player,descriptor,face,position,native_flags,method_tag);
}
static int tf1_onp_dispatch_giant_germ(unsigned player,const void *descriptor,unsigned face,
                                     unsigned position,unsigned native_flags) {
    return tf1_onp_source_summon_at(player,descriptor,face,position,native_flags,TF1_OBSERVE_DECK_SUMMON_TAG);
}
static int tf1_onp_valkyrion_summon_at(int (*step)(void)) {
    const volatile uint32_t *action=(const volatile uint32_t*)tf1_engine_address(TF1_ONP_SUMMON_ACTION);
    const volatile uint8_t *state=(const volatile uint8_t*)tf1_engine_address(0x10D0BAu);
    uint32_t before=*action;
    unsigned phase=state[2],flags=state[0];
    int completed_materials=(flags&3u)==3u && phase==3u && ((before>>8)&8191u)==5002u;
    if(!(flags&0x40u) || tf1_onp_summon_mode()!=4u || phase!=s_valkyrion_phase ||
       (before&TF1_ONP_SUMMON_IDENTITY)!=s_valkyrion_action)
        s_valkyrion_action=0;
    if((flags&0xC0u)!=0x40u || tf1_onp_summon_mode()!=3u || phase!=s_spell_summon_phase ||
       (before&TF1_ONP_SUMMON_IDENTITY)!=s_spell_summon_action)
        s_spell_summon_action=0;
    int result=step();
    uint32_t after=*action;
    if((state[0]&0xC0u)!=0x40u || tf1_onp_summon_mode()!=3u ||
       (after&TF1_ONP_SUMMON_IDENTITY)!=s_spell_summon_action)
        s_spell_summon_action=0;
    s_spell_summon_phase=state[2];
    if(completed_materials && (state[0]&0x41u)==0x40u &&
       tf1_onp_summon_mode()==4u && state[2]==0u &&
       (before&UINT32_C(0xFFFFFF01))==(after&UINT32_C(0xFFFFFF01)))
        s_valkyrion_action=after&TF1_ONP_SUMMON_IDENTITY;
    if(!(state[0]&0x40u) || tf1_onp_summon_mode()!=4u ||
       (after&TF1_ONP_SUMMON_IDENTITY)!=s_valkyrion_action)
        s_valkyrion_action=0;
    s_valkyrion_phase=state[2];
    return result;
}
static int tf1_onp_dispatch_valkyrion_summon(void) {
    return tf1_onp_valkyrion_summon_at((int(*)(void))tf1_engine_address(0x20530u));
}
static int tf1_onp_special_result_ready(unsigned mode) {
    return mode==2u || (mode==3u && s_installed[TF1_ONP_SPECIAL_RESULT_ROUTE_INDEX]) ||
           (mode==4u && s_installed[TF1_ONP_SPECIAL_ALT_ROUTE_INDEX]);
}
static void tf1_onp_dispatch_monster_set(unsigned code,uint32_t payload) {
    const unsigned index=TF1_ONP_MONSTER_SET_INDEX;
    unsigned player=(payload>>9)&1u,slot=(payload>>10)&15u;
    unsigned mode=tf1_onp_summon_mode();
    uint32_t action=(mode>=2u && mode<=4u)
        ? *(const volatile uint32_t*)tf1_engine_address(TF1_ONP_SUMMON_ACTION) : 0u;
    Tf1FieldIdentity subject;
    int valid=s_installed[index] && s_queue && code==0x09u && slot<5u &&
        (payload&0x8000u)==0 && get_field_face_state(player,slot)==TF1_FACE_STATE_DOWN &&
        tf1_capture_field_identity(player,slot,&subject)==TF1_STATUS_OK &&
        subject.serial==(payload&511u);
    uint32_t origin=0;
    if(code==TF1_NATIVE_EVENT_SPECIAL_SUMMON && mode==4u && s_valkyrion_action &&
       (action&TF1_ONP_SUMMON_IDENTITY)==s_valkyrion_action) {
        origin=TF1_OBSERVE_VALKYRION_SUMMON;
        s_valkyrion_action=0;
    } else if(code==TF1_NATIVE_EVENT_SPECIAL_SUMMON && mode==3u && s_spell_summon_action &&
              (action&TF1_ONP_SUMMON_IDENTITY)==s_spell_summon_action) {
        origin=s_spell_summon_method;
        s_spell_summon_action=0;
    }
    if(s_publish) s_publish(code,payload);
    if(valid) tf1_onp_scan(player,slot,&subject,index,0u);
    else ++s_skipped[index];
    unsigned summon_index=code==TF1_NATIVE_EVENT_FLIP_SUMMON ? 1u : 2u;
    int summon_result=(code==TF1_NATIVE_EVENT_FLIP_SUMMON && mode==2u) ||
        (code==TF1_NATIVE_EVENT_SPECIAL_SUMMON && tf1_onp_special_result_ready(mode));
    if(summon_result && s_installed[index] && s_queue && slot<5u &&
       (s_counts[summon_index] || (origin && s_counts[TF1_ONP_VALKYRION_SUMMON_INDEX])) &&
       get_field_face_state(player,slot)==TF1_FACE_STATE_UP &&
       tf1_capture_field_identity(player,slot,&subject)==TF1_STATUS_OK &&
       subject.serial==(payload&511u) &&
       tf1_onp_summon_action_matches(action,&subject))
        tf1_onp_scan(player,slot,&subject,summon_index,origin);
}
static void tf1_onp_dispatch_summon_attempt(unsigned code,uint32_t payload) {
    Tf1FieldIdentity subject;
    unsigned player=(payload>>9)&1u,slot=(payload>>10)&15u;
    int valid=s_installed[TF1_ONP_ATTEMPT_INDEX] && s_queue && tf1_lua_native_is_summon_attempt(code) &&
        slot<5u && tf1_capture_field_identity((int)player,(int)slot,&subject)==TF1_STATUS_OK &&
        subject.serial==(payload&511u);
    unsigned mode=valid ? tf1_onp_summon_mode() : 0u;
    if((mode==1u && code==TF1_NATIVE_EVENT_NORMAL_SUMMON_ATTEMPT) ||
       (mode==2u && code==TF1_NATIVE_EVENT_FLIP_SUMMON_ATTEMPT) ||
       (mode==4u && code==TF1_NATIVE_EVENT_SPECIAL_SUMMON_ATTEMPT)) {
        uint32_t action=*(const volatile uint32_t*)tf1_engine_address(TF1_ONP_SUMMON_ACTION);
        valid=tf1_onp_summon_action_matches(action,&subject);
    }
    if(s_publish) s_publish(code,payload);
    if(!valid) {++s_skipped[TF1_ONP_ATTEMPT_INDEX];return;}
    tf1_onp_scan((int)player,(int)slot,&subject,
                 TF1_ONP_ATTEMPT_INDEX+code-TF1_NATIVE_EVENT_NORMAL_SUMMON_ATTEMPT,0u);
}
static void tf1_onp_dispatch_pending_damage(unsigned code,uint32_t payload) {
    const unsigned index=TF1_ONP_PENDING_DAMAGE_INDEX;
    if(s_publish) s_publish(code,payload);
    unsigned amount=payload&0xFFFFu;
    if(!s_installed[index] || !s_queue || code!=TF1_NATIVE_EVENT_BATTLE_DAMAGE_PENDING || !amount) {
        ++s_skipped[index];
        return;
    }
    unsigned recipient=(payload>>21)&1u;
    tf1_onp_scan(0,0,NULL,index,TF1_OBSERVE_TAG | (recipient<<16) | amount);
}
static void tf1_onp_dispatch_calculation(unsigned code,uint32_t payload) {
    tf1_onp_attack_at(TF1_ONP_CALC_INDEX,code,payload);
}
static void tf1_onp_dispatch_battle_step(unsigned code,uint32_t payload) {
    tf1_onp_attack_at(TF1_ONP_BATTLE_STEP_INDEX,code,payload);
}
static void tf1_onp_dispatch_damage(unsigned code,uint32_t native_payload) {
    tf1_onp_battle_at(TF1_ONP_DAMAGE_INDEX,code,native_payload,
                      native_payload&0xFFu,(native_payload>>8)&0xFFu);
}
static void tf1_onp_dispatch_reveal(unsigned player,unsigned slot,unsigned update,unsigned face) {
    unsigned index=face ? TF1_ONP_REVEAL_INDEX : TF1_ONP_TURNED_DOWN_INDEX;
    if(s_reveal_update) s_reveal_update(player,slot,update,face);
    Tf1FieldIdentity subject;
    if(!s_installed[TF1_ONP_REVEAL_INDEX] || !s_queue || player>=2u || slot>=5u ||
       update!=19u || face>1u ||
       get_field_face_state(player,slot)!=(face ? TF1_FACE_STATE_UP : TF1_FACE_STATE_DOWN) ||
       tf1_capture_field_identity((int)player,(int)slot,&subject)!=TF1_STATUS_OK) {
        ++s_skipped[index];
        return;
    }
    tf1_onp_scan((int)player,(int)slot,&subject,index,0u);
}
static void tf1_onp_source_reorder_at(void (*consume)(void),unsigned index,unsigned command) {
    const volatile uint16_t *packet=(const volatile uint16_t*)tf1_engine_address(TF1_ONP_ACTIVE_COMMAND);
    const volatile uint32_t *active=(const volatile uint32_t*)tf1_engine_address(TF1_ONP_ACTIVE_PRESENT);
    const volatile uint32_t *phase=(const volatile uint32_t*)tf1_engine_address(TF1_ONP_ACTIVE_PHASE);
    unsigned side=packet[0]>>15,zone=packet[1],key=packet[2];
    int banished=zone==TF1_ZONE_BANISHED;
    const volatile uint32_t *count=NULL,*cards=NULL;
    unsigned size=0,previous=0;
    uint32_t descriptor=0;
    if(s_installed[index] && s_queue && *active && !*phase &&
       (packet[0]&0x7FFFu)==command && key<=511u && (banished || zone==TF1_ZONE_GRAVEYARD)) {
        uintptr_t state=tf1_engine_address(TF1_DUEL_PLAYER_STATE_OFFSET+side*TF1_DUEL_PLAYER_STATE_STRIDE);
        unsigned start=banished ? TF1_DUEL_BANISHED_ARRAY_OFFSET : TF1_DUEL_GRAVEYARD_ARRAY_OFFSET;
        unsigned end=banished ? TF1_DUEL_BANISHED_VISIBILITY_OFFSET : TF1_DUEL_BANISHED_ARRAY_OFFSET;
        count=(const volatile uint32_t*)(state+(banished ? TF1_DUEL_BANISHED_COUNT_OFFSET : TF1_DUEL_GRAVEYARD_COUNT_OFFSET));
        cards=(const volatile uint32_t*)(state+start);
        size=*count;
        if(size>=2u && size<=(end-start)/TF1_DUEL_OFFFIELD_CARD_STRIDE) {
            for(;previous<size;++previous) {
                uint32_t card=cards[previous];
                if((card&TF1_CARD_ID_MASK) && ((((card>>22)&255u)<<1)|((card>>13)&1u))==key) {
                    if(previous<size-1u) descriptor=card;
                    break;
                }
            }
        }
    }
    consume();
    if(descriptor && *active && *phase==1u && *count==size && cards[size-1u]==descriptor &&
       cards[previous]!=descriptor) {
        uint32_t payload=TF1_OBSERVE_SOURCE_REORDER_TAG | (side<<16) | ((size-1u)<<8) | previous;
        if(banished) payload|=TF1_OBSERVE_SOURCE_REORDER_BANISHED;
        tf1_onp_scan(0,0,NULL,index,payload);
    } else ++s_skipped[index];
}
static void tf1_onp_dispatch_source_reorder_28(void) {
    tf1_onp_source_reorder_at((void(*)(void))tf1_engine_address(0xD1BB8u),TF1_ONP_SOURCE_REORDER_28_INDEX,0x28u);
}
static void tf1_onp_dispatch_source_reorder_29(void) {
    tf1_onp_source_reorder_at((void(*)(void))tf1_engine_address(0xD1D80u),TF1_ONP_SOURCE_REORDER_29_INDEX,0x29u);
}

static void tf1_onp_dispatch_field_shuffle(unsigned code,unsigned side,unsigned mask,unsigned extra) {
    const unsigned index=TF1_ONP_FIELD_SHUFFLE_INDEX;
    const volatile uint16_t *packet=(const volatile uint16_t*)tf1_engine_address(TF1_ONP_ACTIVE_COMMAND);
    const volatile uint32_t *active=(const volatile uint32_t*)tf1_engine_address(TF1_ONP_ACTIVE_PRESENT);
    const volatile uint32_t *phase=(const volatile uint32_t*)tf1_engine_address(TF1_ONP_ACTIVE_PHASE);
    unsigned slots=mask&TF1_OBSERVE_FIELD_SHUFFLE_MASK;
    int eligible=s_installed[index] && s_queue && *active && !*phase &&
        code==0x27u && side<2u && packet[0]==(0x49u|(side<<15)) &&
        packet[3]==mask && !extra && tf1_observe_field_shuffle_has_multiple(slots);
    if(s_field_shuffle_notify) s_field_shuffle_notify(code,side,mask,extra);
    if(eligible) tf1_onp_scan(0,0,NULL,index,TF1_OBSERVE_FIELD_SHUFFLE_TAG |
                             (side<<TF1_OBSERVE_FIELD_SHUFFLE_PLAYER_SHIFT) | slots);
    else ++s_skipped[index];
}
static void tf1_onp_dispatch_lp_assigned(void) {
    const unsigned index=TF1_ONP_LP_ASSIGNED_INDEX;
    const volatile uint16_t *packet=(const volatile uint16_t*)tf1_engine_address(TF1_ONP_ACTIVE_COMMAND);
    const volatile uint32_t *active=(const volatile uint32_t*)tf1_engine_address(TF1_ONP_ACTIVE_PRESENT);
    const volatile uint32_t *phase=(const volatile uint32_t*)tf1_engine_address(TF1_ONP_ACTIVE_PHASE);
    unsigned command=packet[0],player=command>>15;
    uint16_t after=packet[1];
    int before=-1;
    if(s_installed[index] && s_queue && *active && *phase==1u && (command&0x7FFFu)==0x26u)
        before=get_lifepoints((int)player);
    if(s_lp_assigned_consumer) s_lp_assigned_consumer();
    if(before<0 || before==after || *active || get_lifepoints((int)player)!=after) {
        ++s_skipped[index];
        return;
    }
    uint32_t token=tf1_observe_save_lp_assignment(player,before,after);
    tf1_onp_scan(0,0,NULL,index,token);
}
static void tf1_onp_dispatch_battle_damage_cancelled(void) {
    const unsigned index=TF1_ONP_DAMAGE_CANCEL_INDEX;
    const volatile uint16_t *packet=(const volatile uint16_t*)tf1_engine_address(TF1_ONP_ACTIVE_COMMAND);
    const volatile uint32_t *active=(const volatile uint32_t*)tf1_engine_address(TF1_ONP_ACTIVE_PRESENT);
    const volatile uint32_t *record=(const volatile uint32_t*)tf1_engine_address(TF1_ONP_PENDING_DAMAGE_RECORDS);
    const volatile uint32_t *selected=NULL;
    unsigned command=packet[0],player=command>>15;
    uint32_t amount=0;
    if(s_installed[index] && s_queue && *active && (command&0x7FFFu)==0x27u) {
        for(unsigned slot=0;slot<2u;++slot,record+=5) {
            if(record[3]!=player) continue;
            selected=record;
            amount=record[0];
            break;
        }
    }
    if(s_damage_cancel_consumer) s_damage_cancel_consumer();
    if(!selected || !amount || amount>UINT16_MAX || *active || selected[0] || selected[3]!=player) {
        ++s_skipped[index];
        return;
    }
    tf1_onp_scan(0,0,NULL,index,TF1_OBSERVE_BATTLE_DAMAGE_CANCELLED_TAG | (player<<16) | amount);
}
static void tf1_onp_lp_commit(int gain) {
    const volatile uint16_t *packet=(const volatile uint16_t*)tf1_engine_address(TF1_ONP_ACTIVE_COMMAND);
    const volatile uint32_t *phase=(const volatile uint32_t*)tf1_engine_address(TF1_ONP_ACTIVE_PHASE);
    unsigned command=packet[0], player=command>>15;
    unsigned mode=packet[2];
    unsigned index=gain ? TF1_ONP_LP_GAIN_INDEX :
        mode==2u ? TF1_ONP_LP_PAID_INDEX :
        mode==3u ? TF1_ONP_LP_DEDUCTED_INDEX :
        mode ? TF1_ONP_BATTLE_DAMAGE_INDEX : TF1_ONP_EFFECT_DAMAGE_INDEX;
    unsigned installed=gain ? TF1_ONP_LP_GAIN_INDEX : TF1_ONP_BATTLE_DAMAGE_INDEX;
    void (*consumer)(void)=gain ? s_gain_consumer : s_damage_consumer;
    int before=-1;
    if(s_installed[installed] && s_queue && *phase==4u &&
       (gain ? ((command&0x7FFFu)==0x24u && mode==4u) : ((command&0x7FFFu)==0x25u && mode<=3u)))
        before=get_lifepoints((int)player);
    if(consumer) consumer();
    int after=before>=0 ? get_lifepoints((int)player) : -1;
    int delta=before<0 || after<0 ? 0 : (gain ? after-before : before-after);
    if(delta<=0 || delta>65535) {
        ++s_skipped[index];
        return;
    }
    uint32_t tag=index==TF1_ONP_LP_PAID_INDEX ? TF1_OBSERVE_LP_PAID_TAG :
        index==TF1_ONP_LP_DEDUCTED_INDEX ? TF1_OBSERVE_LP_DEDUCTED_TAG : TF1_OBSERVE_TAG;
    tf1_onp_scan(0,0,NULL,index,tag | (player<<16) | (unsigned)delta);
}
static void tf1_onp_dispatch_damage_commit(void) { tf1_onp_lp_commit(0); }
static void tf1_onp_dispatch_lp_gain(void) { tf1_onp_lp_commit(1); }
static uint32_t tf1_onp_chain_subject(const Tf1EffectContext *link) {
    unsigned player=link->source_event&1u,slot=(link->source_event>>1)&31u;
    unsigned serial=(link->runtime_flags>>TF1_RUNTIME_SOURCE_SERIAL_SHIFT)&TF1_RUNTIME_SOURCE_SERIAL_MASK;
    unsigned code=(link->source_event>>6)&63u,group=(link->source_event>>12)&3u;
    if(code==TF1_NATIVE_EVENT_DIAMOND_DUDE_PROXY_REQUESTED && group==2u && slot==14u)
        return tf1_onp_proxy_subject(player,link->card_id,serial);
    Tf1FieldIdentity subject;
    if(slot<11u && tf1_capture_field_identity(player,slot,&subject)==TF1_STATUS_OK &&
       subject.card_id==link->card_id && subject.serial==serial &&
       get_field_face_state(player,slot)==TF1_FACE_STATE_UP) {
        return tf1_observe_pack(subject.card_id,player,subject.serial);
    }
    return tf1_observe_player_only(player);
}
static int tf1_onp_dispatch_chain_link(void) {
    const unsigned index=TF1_ONP_CHAIN_LINK_INDEX;
    const volatile uint32_t *stage=(const volatile uint32_t*)tf1_engine_address(TF1_ONP_SELECTOR_STAGE);
    const volatile uint32_t *cursor=(const volatile uint32_t*)tf1_engine_address(TF1_ONP_SELECTOR_CURSOR);
    const volatile uint32_t *depth=(const volatile uint32_t*)tf1_engine_address(TF1_ACTIVE_CHAIN_COUNT);
    Tf1EffectContext saved;
    const Tf1EffectContext *link=NULL;
    unsigned position=0;
    unsigned count=0;
    if((s_installed[index] || s_installed[TF1_ONP_CHAIN_WINDOW_INDEX]) &&
       s_queue && g_tf1_duel_text_addr && *stage==6u) {
        position=*cursor;
        count=*depth;
        if(position<count && count<=TF1_ACTIVE_CHAIN_CAPACITY) {
            link=(const Tf1EffectContext*)tf1_engine_address(TF1_ACTIVE_CHAIN_BASE+position*sizeof(*link));
            saved=*link;
        }
    }
    int result=s_selector ? s_selector() : 0;
    if(!link || !result || *depth!=count || *cursor!=position+1u ||
       memcmp(link,&saved,sizeof(saved)) || !saved.card_id ||
       (saved.source_event&0x8000u)==0 || (saved.runtime_flags&1u)==0 ||
       tf1_lua_native_is_chain_link_event((saved.source_event>>6)&63u)) return result;

    uint32_t subject=tf1_onp_chain_subject(&saved);
    if(s_counts[index]) tf1_onp_scan(0,0,NULL,index,subject);
    unsigned slot=(saved.source_event>>1)&31u;
    unsigned group=(saved.source_event>>12)&3u;
    unsigned activation=group==0u ? TF1_ONP_ACTIVATION_INDEX : TF1_ONP_EFFECT_ACTIVATION_INDEX;
    if((group==0u || group==3u) && s_counts[activation] &&
       slot>=5u && slot<11u && tf1_observe_unpack(subject,NULL,NULL,NULL) &&
       (condition_card_is_spell(saved.card_id) || condition_card_is_trap(saved.card_id)))
        tf1_onp_scan(0,0,NULL,activation,subject);
    return result;
}
static int tf1_onp_same_chain_link(const Tf1EffectContext *link,const Tf1EffectContext *saved) {
    return link->card_id==saved->card_id && link->source_event==saved->source_event &&
           (((link->runtime_flags^saved->runtime_flags)>>TF1_RUNTIME_SOURCE_SERIAL_SHIFT)&
            TF1_RUNTIME_SOURCE_SERIAL_MASK)==0;
}
static int tf1_onp_resolve_chain(Tf1EffectContext *current,Tf1EffectContext *previous,unsigned index) {
    const volatile uint32_t *depth=(const volatile uint32_t*)tf1_engine_address(TF1_ACTIVE_CHAIN_COUNT);
    unsigned count=0;
    Tf1EffectContext saved, prior[TF1_ACTIVE_CHAIN_CAPACITY-1u];
    uint32_t subject=0, prior_subject[TF1_ACTIVE_CHAIN_CAPACITY-1u];
    unsigned prior_count=0;
    const Tf1EffectContext *chain=NULL;
    if(s_installed[index] && s_queue && g_tf1_duel_text_addr) {
        count=*depth;
        if(count && count<=TF1_ACTIVE_CHAIN_CAPACITY) {
            const Tf1EffectContext *top=(const Tf1EffectContext*)tf1_engine_address(
                TF1_ACTIVE_CHAIN_BASE+(count-1u)*sizeof(*top));
            if(current==top) {
                unsigned code=(current->source_event>>6)&63u;
                if(s_counts[index] && current->card_id &&
                   !(current->runtime_flags&2u) && !tf1_lua_native_is_chain_link_event(code)) {
                    saved=*current;
                    subject=tf1_onp_chain_subject(&saved);
                }
                if(s_counts[TF1_ONP_CHAIN_NEGATION_INDEX] && count>=2u && previous==top-1) {
                    chain=top-(count-1u);
                    prior_count=count-1u;
                    for(unsigned i=0;i<prior_count;++i) {
                        prior_subject[i]=0;
                        if(chain[i].card_id && !(chain[i].runtime_flags&2u) &&
                           !tf1_lua_native_is_chain_link_event((chain[i].source_event>>6)&63u)) {
                            prior[i]=chain[i];
                            prior_subject[i]=tf1_onp_chain_subject(&prior[i]);
                        }
                    }
                }
            }
        }
    }
    int result=s_resolver ? s_resolver(current,previous) : 0;
    if((subject || prior_count) && *depth==count) {
        for(unsigned i=0;i<prior_count;++i) {
            if(prior_subject[i] && (chain[i].runtime_flags&2u) &&
               tf1_onp_same_chain_link(&chain[i],&prior[i]))
                tf1_onp_scan(0,0,NULL,TF1_ONP_CHAIN_NEGATION_INDEX,prior_subject[i]);
        }
        if(subject && result==0 && tf1_onp_same_chain_link(current,&saved) &&
           !(current->runtime_flags&2u))
            tf1_onp_scan(0,0,NULL,index,subject);
    }
    return result;
}
static void tf1_onp_fusion_materials_at(void (*consume)(void)) {
    const unsigned index=TF1_ONP_FUSION_MATERIALS_INDEX;
    const volatile uint16_t *packet=(const volatile uint16_t*)tf1_engine_address(TF1_ONP_ACTIVE_COMMAND);
    const volatile uint32_t *phase=(const volatile uint32_t*)tf1_engine_address(TF1_ONP_ACTIVE_PHASE);
    const volatile uint32_t *active=(const volatile uint32_t*)tf1_engine_address(TF1_ONP_ACTIVE_PRESENT);
    unsigned command=packet[0],id=packet[1],key=packet[2],count=packet[3];
    int eligible=s_counts[index] && s_queue && *active==1u && *phase==1u &&
        (command&0x7FFFu)==0x4Du && id && id<=8191u && key<=511u &&
        count && count<=TF1_FUSION_MATERIAL_CAPACITY;
    consume();
    if(eligible && *active==1u && *phase==2u &&
       packet[0]==command && packet[1]==id && packet[2]==key && packet[3]==count)
        tf1_onp_scan(0,0,NULL,index,TF1_OBSERVE_FUSION_MATERIALS_TAG | ((command>>15)<<16) | count);
}
static void tf1_onp_dispatch_fusion_materials(void) {
    tf1_onp_fusion_materials_at((void(*)(void))tf1_engine_address(0xCBCB4u));
}
static int tf1_onp_resolve_copied_spell(int (*resolve)(Tf1EffectContext *,Tf1EffectContext *),
                                        Tf1EffectContext *current,Tf1EffectContext *previous) {
    Tf1EffectContext saved;
    uint32_t stamp=0;
    if(s_counts[TF1_ONP_COPIED_SPELL_INDEX] && s_queue && current && previous && current!=previous &&
       !(current->runtime_flags&2u) && current->card_id && current->card_id<=8191u &&
       current->card_id==previous->card_id && current->card_id!=TF1_COPY_SPELL_CARD_ID &&
       ((current->source_event^previous->source_event)&1u)==0u &&
       condition_card_is_spell(current->card_id)) {
        saved=*current;
        Tf1EffectContext copier=saved;
        copier.card_id=TF1_COPY_SPELL_CARD_ID;
        uint32_t identity=tf1_onp_chain_subject(&copier);
        unsigned slot=(saved.source_event>>1)&31u;
        if(slot>=5u && slot<11u && tf1_observe_unpack(identity,NULL,NULL,NULL))
            stamp=TF1_OBSERVE_COPIED_SPELL_TAG|((uint32_t)saved.card_id<<10)|(identity&1023u);
    }
    int result=resolve(current,previous);
    if(stamp && result==0 && !(current->runtime_flags&2u) && tf1_onp_same_chain_link(current,&saved))
        tf1_onp_scan(0,0,NULL,TF1_ONP_COPIED_SPELL_INDEX,stamp);
    return result;
}
static int tf1_onp_dispatch_copied_spell_resolution(Tf1EffectContext *current,Tf1EffectContext *previous) {
    return tf1_onp_resolve_copied_spell(s_resolver,current,previous);
}
static int tf1_onp_dispatch_chain_resolution(Tf1EffectContext *current,Tf1EffectContext *previous) {
    return tf1_onp_resolve_chain(current,previous,TF1_ONP_CHAIN_RESOLUTION_INDEX);
}
static int tf1_onp_dispatch_chain_replay(Tf1EffectContext *current,Tf1EffectContext *previous) {
    return tf1_onp_resolve_chain(current,previous,TF1_ONP_CHAIN_REPLAY_INDEX);
}
static int tf1_onp_dispatch_chain_read(void *buffer) {
    int length=s_chain_read ? s_chain_read(buffer) : 0;
    if(s_chain_read_capture && length>=2 &&
       buffer==(void*)tf1_engine_address(TF1_ONP_CHAIN_BUFFER)) {
        s_chain_read_capture->length=length;
        s_chain_read_capture->command=*(const uint16_t*)buffer;
    }
    return length;
}
static int tf1_onp_dispatch_chain_receive(void) {
    const unsigned index=TF1_ONP_CHAIN_RECEIVE_INDEX;
    const volatile uint32_t *depth=(const volatile uint32_t*)tf1_engine_address(TF1_ACTIVE_CHAIN_COUNT);
    const volatile uint32_t *stage=(const volatile uint32_t*)tf1_engine_address(0x10CF84u);
    const volatile uint32_t *phase=(const volatile uint32_t*)tf1_engine_address(0x10CF88u);
    Tf1ChainRead read={0};
    Tf1ChainRead *outer=s_chain_read_capture;
    Tf1EffectContext saved,previous_saved;
    const Tf1EffectContext *link=NULL;
    unsigned count=0;
    uint32_t subject=0,previous_subject=0;
    if(!outer && s_installed[index] && s_installed[TF1_ONP_CHAIN_READ_INDEX] &&
       s_queue && g_tf1_duel_text_addr && *stage==6u && *phase) {
        count=*depth;
        if(count && count<=TF1_ACTIVE_CHAIN_CAPACITY) {
            link=(const Tf1EffectContext*)tf1_engine_address(
                TF1_ACTIVE_CHAIN_BASE+(count-1u)*sizeof(*link));
            saved=*link;
            unsigned side=(saved.source_event&1u)^((saved.source_event>>14)&1u);
            unsigned local=*(const volatile uint32_t*)tf1_engine_address(0x10C084u);
            unsigned mode=*(const volatile uint32_t*)tf1_engine_address(0x111C7Cu);
            if(mode && local<=1u && side!=local && saved.card_id &&
               !(saved.runtime_flags&2u) &&
               !tf1_lua_native_is_chain_link_event((saved.source_event>>6)&63u)) {
                if(s_counts[index]) subject=tf1_onp_chain_subject(&saved);
                if(count>=2u && s_counts[TF1_ONP_CHAIN_NEGATION_INDEX]) {
                    previous_saved=link[-1];
                    if(previous_saved.card_id && !(previous_saved.runtime_flags&2u) &&
                       !tf1_lua_native_is_chain_link_event((previous_saved.source_event>>6)&63u))
                        previous_subject=tf1_onp_chain_subject(&previous_saved);
                }
            }
        }
    }
    s_chain_read_capture=(subject || previous_subject) ? &read : NULL;
    int result=s_chain_receive ? s_chain_receive() : 0;
    s_chain_read_capture=outer;
    if((subject || previous_subject) && result && read.command==0x19u &&
       read.length==(count==1u ? 26 : 50) &&
       *depth==count && *stage==6u && !*phase &&
       tf1_onp_same_chain_link(link,&saved) && !(link->runtime_flags&2u)) {
        if(previous_subject && (link[-1].runtime_flags&2u) &&
           tf1_onp_same_chain_link(link-1,&previous_saved))
            tf1_onp_scan(0,0,NULL,TF1_ONP_CHAIN_NEGATION_INDEX,previous_subject);
        if(subject) tf1_onp_scan(0,0,NULL,index,subject);
    }
    return result;
}
static void tf1_onp_dispatch_shuffle(void) {
    const unsigned index=TF1_ONP_SHUFFLE_INDEX;
    const volatile uint16_t *packet=(const volatile uint16_t*)tf1_engine_address(TF1_ONP_ACTIVE_COMMAND);
    const volatile uint32_t *phase=(const volatile uint32_t*)tf1_engine_address(TF1_ONP_ACTIVE_PHASE);
    const volatile uint32_t *active=(const volatile uint32_t*)tf1_engine_address(TF1_ONP_ACTIVE_PRESENT);
    unsigned command=packet[0],player=command>>15;
    int commit=s_installed[index] && s_queue && (command&0x7FFFu)==0x54u && *phase==1u && *active;
    if(s_shuffle_consumer) s_shuffle_consumer();
    if(!commit || *active) {++s_skipped[index];return;}
    tf1_onp_scan(0,0,NULL,index,tf1_observe_player_only(player));
}
static uint32_t tf1_onp_dispatch_graveyard_departure(unsigned side,const uint32_t *source) {
    const unsigned index=TF1_ONP_GRAVEYARD_DEPARTURE_INDEX;
    const volatile uint32_t *count=NULL;
    uint32_t descriptor=0, before=0;
    if(source && s_counts[index] && s_queue && side<2u) {
        count=(const volatile uint32_t*)tf1_engine_address(TF1_DUEL_PLAYER_STATE_OFFSET+
                         side*TF1_DUEL_PLAYER_STATE_STRIDE+TF1_DUEL_GRAVEYARD_COUNT_OFFSET);
        before=*count;
        descriptor=*source;
    }
    uint32_t result=s_graveyard_remove ? s_graveyard_remove(side,source) : 0u;
    if(result==1u && count && before && (descriptor&TF1_CARD_ID_MASK) && *count==before-1u) {
        Tf1FieldIdentity subject={0};
        subject.card_id=descriptor&TF1_CARD_ID_MASK;
        subject.player=side;
        subject.serial=((descriptor>>22)&255u)*2u+((descriptor>>13)&1u);
        tf1_onp_scan(side,0,&subject,index,0u);
    } else ++s_skipped[index];
    return result;
}

static uint32_t tf1_onp_dispatch_hidden_departure(unsigned side,const uint32_t *descriptor,
        unsigned index,unsigned count_offset,uint32_t tag,
        uint32_t (*remove)(unsigned,const uint32_t *)) {
    const volatile uint32_t *count=NULL;
    uint32_t before=0;
    if(side<2u && s_counts[index] && s_queue) {
        count=(const volatile uint32_t*)tf1_engine_address(TF1_DUEL_PLAYER_STATE_OFFSET+
                         side*TF1_DUEL_PLAYER_STATE_STRIDE+count_offset);
        before=*count;
    }
    uint32_t result=remove ? remove(side,descriptor) : 0u;
    if(result==1u && count && before && *count==before-1u)
        tf1_onp_scan(0,0,NULL,index,tag | (side<<9));
    else ++s_skipped[index];
    return result;
}

static uint32_t tf1_onp_dispatch_hand_departure(unsigned side,const uint32_t *descriptor) {
    return tf1_onp_dispatch_hidden_departure(side,descriptor,TF1_ONP_HAND_DEPARTURE_INDEX,
                        TF1_DUEL_HAND_COUNT_OFFSET,TF1_OBSERVE_HAND_DEPARTURE_TAG,s_hand_remove);
}
static uint32_t tf1_onp_dispatch_deck_departure(unsigned side,const uint32_t *descriptor) {
    return tf1_onp_dispatch_hidden_departure(side,descriptor,TF1_ONP_DECK_DEPARTURE_INDEX,
                        TF1_DUEL_DECK_COUNT_OFFSET,TF1_OBSERVE_DECK_DEPARTURE_TAG,s_deck_remove);
}

static uint32_t tf1_onp_masked_tribute_origin_at(uint32_t (*release)(unsigned,uint32_t),
                                                unsigned side,uint32_t mask,uint32_t *scope) {
    uint32_t previous=*scope;
    *scope=mask;
    uint32_t result=release(side,mask);
    *scope=previous;
    return result;
}
static uint32_t tf1_onp_dispatch_normal_tribute_origin(unsigned side,uint32_t mask) {
    return tf1_onp_masked_tribute_origin_at(
        (uint32_t(*)(unsigned,uint32_t))tf1_engine_address(0xCA7FCu),side,mask,&s_tribute_normal_mask);
}
static uint32_t tf1_onp_dispatch_valkyrion_field_origin(unsigned side,uint32_t mask) {
    return tf1_onp_masked_tribute_origin_at(
        (uint32_t(*)(unsigned,uint32_t))tf1_engine_address(0xCA7FCu),side,mask,&s_tribute_valkyrion_mask);
}
static int tf1_onp_tribute_packet_matches(const volatile uint16_t *packet,const Tf1TributeMark *mark) {
    return mark->card_id && packet[0]==mark->packet[0] && packet[1]==mark->packet[1] &&
        packet[2]==mark->packet[2] && packet[3]==mark->packet[3];
}
static void tf1_onp_tribute_promoted(unsigned depth,const volatile uint16_t *packet) {
    s_tribute_active.card_id=0;
    if(!depth || depth>TF1_ONP_COMMAND_CAPACITY || depth<s_tribute_depth) {
        tf1_onp_clear_tribute_provenance();
        return;
    }
    Tf1TributeMark *mark=&s_tribute_pending[s_tribute_head];
    if(mark->card_id) {
        if(!tf1_onp_tribute_packet_matches(packet,mark)) {
            tf1_onp_clear_tribute_provenance();
            return;
        }
        s_tribute_active=*mark;
    }
    mark->card_id=0;
    s_tribute_head=(s_tribute_head+1u)%TF1_ONP_COMMAND_CAPACITY;
    s_tribute_depth=depth-1u;
}
static uint32_t tf1_onp_dispatch_tribute_promotion(void *dest,const void *src,unsigned size) {
    unsigned depth=*(const volatile uint32_t*)tf1_engine_address(TF1_ONP_COMMAND_COUNT);
    uint32_t result=((uint32_t(*)(void *,const void *,unsigned))tf1_engine_address(0xF7650u))(dest,src,size);
    if(size==8u && (uintptr_t)dest==tf1_engine_address(TF1_ONP_ACTIVE_COMMAND) &&
       (uintptr_t)src==tf1_engine_address(TF1_ONP_ACTIVE_COMMAND+8u))
        tf1_onp_tribute_promoted(depth,dest);
    else tf1_onp_clear_tribute_provenance();
    return result;
}
static const volatile uint32_t *tf1_onp_tribute_hand(unsigned side) {
    return (const volatile uint32_t*)tf1_engine_address(
        TF1_DUEL_PLAYER_STATE_OFFSET+side*TF1_DUEL_PLAYER_STATE_STRIDE);
}
static unsigned tf1_onp_tribute_hand_card(const volatile uint32_t *state,unsigned serial) {
    const unsigned capacity=(TF1_DUEL_DECK_ARRAY_OFFSET-TF1_DUEL_HAND_ARRAY_OFFSET)/sizeof(uint32_t);
    unsigned count=state[TF1_DUEL_HAND_COUNT_OFFSET/4u],id=0;
    for(unsigned i=0;count<=capacity && i<count;++i) {
        uint32_t descriptor=state[TF1_DUEL_HAND_ARRAY_OFFSET/4u+i];
        unsigned key=(((descriptor>>22)&255u)<<1)|((descriptor>>13)&1u);
        if(key!=serial || !(descriptor&TF1_CARD_ID_MASK)) continue;
        if(id) return 0u;
        id=descriptor&TF1_CARD_ID_MASK;
    }
    return id;
}
static uint32_t tf1_onp_hand_tribute_origin_at(uint32_t (*release)(unsigned,unsigned,unsigned),
                                               unsigned side,unsigned index,unsigned mode,unsigned origin) {
    unsigned previous_key=s_tribute_hand_key,previous_origin=s_tribute_hand_origin;
    s_tribute_hand_key=0;
    s_tribute_hand_origin=origin;
    if(side<2u) {
        const volatile uint32_t *hand=tf1_onp_tribute_hand(side);
        unsigned count=hand[TF1_DUEL_HAND_COUNT_OFFSET/4u];
        if(count<=(TF1_DUEL_DECK_ARRAY_OFFSET-TF1_DUEL_HAND_ARRAY_OFFSET)/sizeof(uint32_t) && index<count) {
            uint32_t descriptor=hand[TF1_DUEL_HAND_ARRAY_OFFSET/4u+index];
            unsigned serial=(((descriptor>>22)&255u)<<1)|((descriptor>>13)&1u);
            if(descriptor&TF1_CARD_ID_MASK) s_tribute_hand_key=1u+(side<<9)+serial;
        }
    }
    uint32_t result=release(side,index,mode);
    s_tribute_hand_key=previous_key;
    s_tribute_hand_origin=previous_origin;
    return result;
}
static uint32_t tf1_onp_dispatch_ritual_hand_origin(unsigned side,unsigned index,unsigned mode) {
    return tf1_onp_hand_tribute_origin_at(
        (uint32_t(*)(unsigned,unsigned,unsigned))tf1_engine_address(0xC38D8u),side,index,mode,TRIBUTE_RITUAL);
}
static uint32_t tf1_onp_dispatch_valkyrion_hand_origin(unsigned side,unsigned index,unsigned mode) {
    return tf1_onp_hand_tribute_origin_at(
        (uint32_t(*)(unsigned,unsigned,unsigned))tf1_engine_address(0xC38D8u),side,index,mode,TRIBUTE_VALKYRION);
}
static uint32_t tf1_onp_ritual_field_origin_at(uint32_t (*release)(void *,uint32_t),
                                               void *context,uint32_t mask) {
    uint32_t previous=s_tribute_ritual_mask;
    s_tribute_ritual_mask=mask;
    uint32_t result=release(context,mask);
    s_tribute_ritual_mask=previous;
    return result;
}
static uint32_t tf1_onp_dispatch_ritual_field_origin(void *context,uint32_t mask) {
    return tf1_onp_ritual_field_origin_at(
        (uint32_t(*)(void *,uint32_t))tf1_engine_address(0xCA898u),context,mask);
}
static uint32_t tf1_onp_tribute_request_at(uint32_t (*queue)(unsigned,unsigned,unsigned,unsigned),
        unsigned command,unsigned slot,unsigned destination,unsigned serial,int hand) {
    const unsigned index=TF1_ONP_TRIBUTE_REQUEST_INDEX;
    const volatile uint32_t *queued=(const volatile uint32_t*)tf1_engine_address(TF1_ONP_COMMAND_COUNT);
    unsigned side=command>>15;
    Tf1FieldIdentity subject={0};
    int eligible=(s_counts[index] || s_counts[TF1_ONP_TRIBUTE_COMMIT_INDEX]) && s_queue && command<=UINT16_MAX &&
        (command&0x7FFFu)==0x46u && serial<=511u;
    if(eligible && hand && slot==TF1_ZONE_HAND && destination>=12u && destination<=15u)
        subject.card_id=(uint16_t)tf1_onp_tribute_hand_card(tf1_onp_tribute_hand(side),serial);
    else if(eligible && !hand && slot<TF1_FIELD_MONSTER_POSITION_COUNT &&
            tf1_capture_field_identity(side,slot,&subject)==TF1_STATUS_OK && serial!=subject.serial)
        subject.card_id=0;
    uint32_t before=subject.card_id ? *queued : TF1_ONP_COMMAND_CAPACITY;
    uint32_t mask=!hand && subject.card_id ? UINT32_C(1)<<(16u*side+slot) : 0u;
    unsigned origin=TRIBUTE_UNKNOWN;
    if(hand && s_tribute_hand_key==1u+(side<<9)+serial) origin=s_tribute_hand_origin;
    else if(s_tribute_ritual_mask&mask) origin=TRIBUTE_RITUAL;
    else if(s_tribute_valkyrion_mask&mask) origin=TRIBUTE_VALKYRION;
    else if(s_tribute_normal_mask&mask) origin=TRIBUTE_NORMAL;
    uint32_t result=queue(command,slot,destination,serial);
    if(before<TF1_ONP_COMMAND_CAPACITY && *queued==before+1u) {
        const volatile uint16_t *entry=(const volatile uint16_t*)tf1_engine_address(
            TF1_ONP_ACTIVE_COMMAND+8u*(before+1u));
        if(entry[0]==command && entry[1]==slot && entry[2]==(uint16_t)destination && entry[3]==serial) {
            if(s_installed[TF1_ONP_TRIBUTE_COMMIT_INDEX] && s_installed[TF1_ONP_TRIBUTE_CLEAR_INDEX]) {
                if(before<s_tribute_depth) tf1_onp_clear_tribute_provenance();
                unsigned position=(s_tribute_head+before)%TF1_ONP_COMMAND_CAPACITY;
                s_tribute_pending[position]=(Tf1TributeMark){{command,slot,destination,serial},subject.card_id,origin};
                s_tribute_depth=before+1u;
            }
            if(s_counts[index]) {
                if(hand) tf1_onp_scan(0,0,NULL,TF1_ONP_HAND_TRIBUTE_REQUEST_INDEX,
                                     TF1_OBSERVE_HAND_TRIBUTE_REQUEST_TAG | (side<<9) | (destination<<10) |
                                     (origin==TRIBUTE_RITUAL ? TF1_OBSERVE_HAND_RITUAL_ORIGIN :
                                      origin==TRIBUTE_VALKYRION ? TF1_OBSERVE_HAND_VALKYRION_ORIGIN : 0u));
                else tf1_onp_scan(side,slot,&subject,index,origin==TRIBUTE_NORMAL ? TF1_OBSERVE_TRIBUTE_NORMAL_ORIGIN :
                                  origin==TRIBUTE_RITUAL ? TF1_OBSERVE_RITUAL_REQUEST_TAG :
                                  origin==TRIBUTE_VALKYRION ? TF1_OBSERVE_VALKYRION_REQUEST_TAG : 0u);
            }
        }
    }
    return result;
}
static uint32_t tf1_onp_dispatch_tribute_request(unsigned command,unsigned slot,unsigned destination,unsigned serial) {
    return tf1_onp_tribute_request_at(
        (uint32_t(*)(unsigned,unsigned,unsigned,unsigned))tf1_engine_address(TF1_ONP_COMMAND_INSERT),
        command,slot,destination,serial,0);
}
static uint32_t tf1_onp_dispatch_hand_tribute_request(unsigned command,unsigned slot,unsigned destination,unsigned serial) {
    return tf1_onp_tribute_request_at(
        (uint32_t(*)(unsigned,unsigned,unsigned,unsigned))tf1_engine_address(TF1_ONP_COMMAND_INSERT),
        command,slot,destination,serial,1);
}
static uint32_t tf1_onp_draw_request_at(uint32_t (*queue)(unsigned,unsigned,unsigned,unsigned),
        unsigned command,unsigned aux,unsigned count,unsigned options) {
    const unsigned index=TF1_ONP_DRAW_REQUEST_INDEX;
    const volatile uint32_t *queued=(const volatile uint32_t*)tf1_engine_address(TF1_ONP_COMMAND_COUNT);
    unsigned eligible=s_counts[index] && s_queue && command<=UINT16_MAX &&
        (command&0x7FFFu)==0x55u && count>0u && count<=UINT16_MAX;
    uint32_t before=eligible ? *queued : TF1_ONP_COMMAND_CAPACITY;
    uint32_t result=queue(command,aux,count,options);
    if(before<TF1_ONP_COMMAND_CAPACITY && *queued==before+1u) {
        const volatile uint16_t *entry=(const volatile uint16_t*)tf1_engine_address(
            TF1_ONP_ACTIVE_COMMAND+8u*(before+1u));
        if(entry[0]==command && entry[1]==(uint16_t)aux && entry[2]==count &&
           entry[3]==(uint16_t)options)
            tf1_onp_scan(0,0,NULL,index,TF1_OBSERVE_DRAW_REQUEST_ADMITTED_TAG | ((command>>15)<<16) | count);
    }
    return result;
}
static uint32_t tf1_onp_dispatch_draw_request(unsigned command,unsigned aux,unsigned count,unsigned options) {
    return tf1_onp_draw_request_at(
        (uint32_t(*)(unsigned,unsigned,unsigned,unsigned))tf1_engine_address(TF1_ONP_COMMAND_INSERT),
        command,aux,count,options);
}
static int tf1_onp_count_field_records(unsigned side,unsigned slot,unsigned key,
                                       unsigned record_class) {
    uintptr_t state=tf1_engine_address(TF1_DUEL_PLAYER_STATE_OFFSET);
    const volatile uint16_t *pool=(const volatile uint16_t*)(state+TF1_ONP_FIELD_RECORD_POOL);
    const volatile uint16_t *head=(const volatile uint16_t*)(state+
        side*TF1_DUEL_PLAYER_STATE_STRIDE+TF1_ONP_FIELD_RECORD_HEAD+slot*TF1_DUEL_FIELD_CARD_STRIDE);
    int count=0;
    for(unsigned node=*head, visited=0;node;++visited) {
        if(node>=TF1_ONP_FIELD_RECORD_COUNT || visited>=TF1_ONP_FIELD_RECORD_COUNT-1u)
            return -1;
        const volatile uint16_t *record=pool+4u*node;
        unsigned kind=record[1]&15u;
        if(record[0]==key && kind==record_class) ++count;
        node=record[3];
    }
    return count;
}
static void tf1_onp_counters_changed_at(void (*consume)(void)) {
    const unsigned index=TF1_ONP_COUNTERS_CHANGED_INDEX;
    const volatile uint16_t *packet=(const volatile uint16_t*)tf1_engine_address(TF1_ONP_ACTIVE_COMMAND);
    const volatile uint32_t *active=(const volatile uint32_t*)tf1_engine_address(TF1_ONP_ACTIVE_PRESENT);
    const volatile uint32_t *phase=(const volatile uint32_t*)tf1_engine_address(TF1_ONP_ACTIVE_PHASE);
    unsigned command=packet[0], side=command>>15, slot=packet[1], channel=packet[3];
    const volatile uint32_t *counter=NULL;
    Tf1FieldIdentity subject,current;
    int64_t before=-1;
    if(s_queue && *active && !*phase && (command&0x7FFFu)==0x3Cu &&
       slot<TF1_FIELD_MONSTER_POSITION_COUNT &&
       get_field_face_state(side,slot)==TF1_FACE_STATE_UP &&
       tf1_capture_field_identity(side,slot,&subject)==TF1_STATUS_OK) {
        if(channel<=1u) {
            counter=(const volatile uint32_t*)tf1_engine_address(TF1_DUEL_PLAYER_STATE_OFFSET+
                        side*TF1_DUEL_PLAYER_STATE_STRIDE+TF1_DUEL_FIELD_CARD_ARRAY_OFFSET+
                        slot*TF1_DUEL_FIELD_CARD_STRIDE+TF1_DUEL_FIELD_COUNTER_OFFSET);
            before=*counter;
        } else before=tf1_onp_count_field_records(side,slot,channel,3u);
    }
    consume();
    if(before<0 || *phase!=1u || !*active ||
       get_field_face_state(side,slot)!=TF1_FACE_STATE_UP ||
       tf1_capture_field_identity(side,slot,&current)!=TF1_STATUS_OK ||
       current.card_id!=subject.card_id || current.serial!=subject.serial) return;
    int64_t after=counter ? (int64_t)*counter : tf1_onp_count_field_records(side,slot,channel,3u);
    int64_t delta=after-before;
    if(after<0 || delta==0 || delta<INT16_MIN || delta>INT16_MAX) return;
    uint32_t identity=(side<<25)|((uint32_t)subject.serial<<16);
    uint32_t payload;
    if(counter)
        payload=TF1_OBSERVE_COUNTERS_CHANGED_TAG | (channel<<26) | identity | (uint16_t)delta;
    else {
        unsigned magnitude=(unsigned)(delta>0 ? delta : -delta);
        unsigned direction=(uint32_t)(delta>0)<<26;
        if(magnitude==1u)
            payload=TF1_OBSERVE_COUNTER_RECORD_ONE_TAG | direction | identity | channel;
        else if(magnitude==2u)
            payload=TF1_OBSERVE_COUNTER_RECORD_TWO_TAG | direction | identity | channel;
        else if(channel<=TF1_OBSERVE_COUNTER_RECORD_CHANNEL_MASK &&
                magnitude<=TF1_OBSERVE_COUNTER_RECORD_MAGNITUDE_MAX)
            payload=TF1_OBSERVE_COUNTER_RECORD_EXACT_TAG | direction | identity | channel |
                    ((magnitude-1u)<<TF1_OBSERVE_COUNTER_RECORD_MAGNITUDE_SHIFT);
        else
            payload=TF1_OBSERVE_COUNTER_RECORD_MANY_TAG | direction | identity | channel;
    }
    tf1_onp_scan(0,0,NULL,index,payload);
}
typedef struct Tf1RelationCounts {
    int class10;
    int class11;
} Tf1RelationCounts;
static Tf1RelationCounts tf1_onp_relation_counts(unsigned side,unsigned slot,unsigned key) {
    return (Tf1RelationCounts){tf1_onp_count_field_records(side,slot,key,10u),
                               tf1_onp_count_field_records(side,slot,key,11u)};
}
static unsigned tf1_onp_removed_relation_classes(Tf1RelationCounts before,Tf1RelationCounts after) {
    if(before.class10<0 || before.class11<0 || after.class10<0 || after.class11<0) return 0u;
    return (unsigned)(after.class10<before.class10) | ((unsigned)(after.class11<before.class11)<<1);
}
static void tf1_onp_emit_relation_removed(unsigned source_side,unsigned source_slot,
                                          const Tf1FieldIdentity *target,unsigned classes) {
    uint32_t source_ref=source_slot|(source_side<<4)|(classes<<5);
    uint32_t target_ref=target->position|((uint32_t)target->player<<4)|((uint32_t)target->serial<<5);
    tf1_onp_scan(0,0,NULL,TF1_ONP_RELATION_REMOVED_INDEX,
                 TF1_OBSERVE_RELATION_REMOVED_TAG | source_ref | (target_ref<<14));
}
typedef struct Tf1RelationTarget {
    Tf1FieldIdentity card;
    Tf1RelationCounts counts;
} Tf1RelationTarget;
static unsigned tf1_onp_snapshot_relation_targets(unsigned key,Tf1RelationTarget targets[22]) {
    unsigned used=0;
    for(unsigned player=0;player<2u;++player) for(unsigned pos=0;pos<11u;++pos) {
        if(get_field_face_state(player,pos)!=TF1_FACE_STATE_UP) continue;
        Tf1RelationCounts counts=tf1_onp_relation_counts(player,pos,key);
        if((counts.class10>0 || counts.class11>0) &&
           tf1_capture_field_identity(player,pos,&targets[used].card)==TF1_STATUS_OK) {
            targets[used].counts=counts;
            ++used;
        }
    }
    return used;
}
static void tf1_onp_publish_relation_losses(unsigned side,unsigned slot,
                                            const Tf1RelationTarget *targets,unsigned count) {
    unsigned key=(slot<<8)|side;
    for(unsigned i=0;i<count;++i) {
        const Tf1FieldIdentity *target=&targets[i].card;
        Tf1FieldIdentity current;
        if(get_field_face_state(target->player,target->position)!=TF1_FACE_STATE_UP ||
           tf1_capture_field_identity(target->player,target->position,&current)!=TF1_STATUS_OK ||
           current.card_id!=target->card_id || current.serial!=target->serial) continue;
        Tf1RelationCounts after=tf1_onp_relation_counts(target->player,target->position,key);
        unsigned classes=tf1_onp_removed_relation_classes(targets[i].counts,after);
        if(classes) tf1_onp_emit_relation_removed(side,slot,target,classes);
    }
}
static void tf1_onp_counters_cleared_at(void (*consume)(unsigned,unsigned),unsigned side,unsigned slot) {
    const unsigned index=TF1_ONP_COUNTERS_CLEARED_INDEX;
    const volatile uint32_t *counter=NULL;
    Tf1FieldIdentity subject,current;
    if(s_counts[index] && s_queue && side<2u && slot<TF1_FIELD_MONSTER_POSITION_COUNT &&
       get_field_face_state(side,slot)==TF1_FACE_STATE_DOWN &&
       tf1_capture_field_identity(side,slot,&subject)==TF1_STATUS_OK)
        counter=(const volatile uint32_t*)tf1_engine_address(TF1_DUEL_PLAYER_STATE_OFFSET+
                    side*TF1_DUEL_PLAYER_STATE_STRIDE+TF1_DUEL_FIELD_CARD_ARRAY_OFFSET+
                    slot*TF1_DUEL_FIELD_CARD_STRIDE+TF1_DUEL_FIELD_COUNTER_OFFSET);
    uint32_t before=counter ? *counter : 0u;
    Tf1RelationTarget targets[22];
    unsigned target_count=0;
    if(s_counts[TF1_ONP_RELATION_REMOVED_INDEX] && s_queue && side<2u &&
       slot<TF1_FIELD_MONSTER_POSITION_COUNT &&
       get_field_face_state(side,slot)==TF1_FACE_STATE_DOWN)
        target_count=tf1_onp_snapshot_relation_targets((slot<<8)|side,targets);
    consume(side,slot);
    tf1_onp_publish_relation_losses(side,slot,targets,target_count);
    if(before && before<=UINT16_MAX && *counter==0u &&
       get_field_face_state(side,slot)==TF1_FACE_STATE_DOWN &&
       tf1_capture_field_identity(side,slot,&current)==TF1_STATUS_OK &&
       current.card_id==subject.card_id && current.serial==subject.serial)
        tf1_onp_scan(0,0,NULL,index,TF1_OBSERVE_COUNTERS_CLEARED_ON_SET_TAG |
                     (slot<<17)|(side<<16)|before);
}
static void tf1_onp_dispatch_counters_cleared(unsigned side,unsigned slot) {
    tf1_onp_counters_cleared_at((void(*)(unsigned,unsigned))tf1_engine_address(TF1_ONP_FACE_DOWN_CLEANUP),
                               side,slot);
}
static void tf1_onp_spell_trap_face_at(void (*consume)(void)) {
    const unsigned index=TF1_ONP_SPELL_TRAP_FACE_INDEX;
    const volatile uint16_t *packet=(const volatile uint16_t*)tf1_engine_address(TF1_ONP_ACTIVE_COMMAND);
    const volatile uint32_t *phase=(const volatile uint32_t*)tf1_engine_address(TF1_ONP_ACTIVE_PHASE);
    unsigned command=packet[0], side=command>>15, slot=packet[1];
    Tf1FieldIdentity subject,current;
    Tf1FaceState before=TF1_FACE_STATE_UNKNOWN;
    if(s_installed[index] && s_queue && (command&0x7FFFu)==0x35u && *phase==2u &&
       slot>=TF1_FIELD_MONSTER_POSITION_COUNT && slot<11u &&
       tf1_capture_field_identity(side,slot,&subject)==TF1_STATUS_OK)
        before=get_field_face_state(side,slot);
    consume();
    if(before==TF1_FACE_STATE_UNKNOWN ||
       tf1_capture_field_identity(side,slot,&current)!=TF1_STATUS_OK ||
       current.card_id!=subject.card_id || current.serial!=subject.serial) return;
    Tf1FaceState after=get_field_face_state(side,slot);
    if(after==TF1_FACE_STATE_UNKNOWN || before==after) return;
    uint32_t visibility=after==TF1_FACE_STATE_UP ? 32u | ((uint32_t)subject.serial<<6) : 0u;
    tf1_onp_scan(0,0,NULL,index,TF1_OBSERVE_SPELL_TRAP_FACE_TAG | visibility | (slot<<1) | side);
}
static void tf1_onp_dispatch_spell_trap_face(void) {
    tf1_onp_spell_trap_face_at((void(*)(void))tf1_engine_address(0xD11FCu));
}
static void tf1_onp_dispatch_counters_changed(void) {
    tf1_onp_counters_changed_at((void(*)(void))tf1_engine_address(TF1_ONP_COUNTER_CONSUMER));
}
static void tf1_onp_draw_shortfall_at(void (*consume)(void)) {
    const unsigned index=TF1_ONP_DRAW_SHORTFALL_INDEX;
    const volatile uint16_t *packet=(const volatile uint16_t*)tf1_engine_address(TF1_ONP_ACTIVE_COMMAND);
    uint16_t command=packet[0], remaining=packet[2];
    const volatile uint32_t *active=(const volatile uint32_t*)tf1_engine_address(TF1_ONP_ACTIVE_PRESENT);
    unsigned side=command>>15;
    const volatile uint32_t *shortfall=NULL;
    if(s_installed[index] && s_queue && *active && (command&0x7FFFu)==0x55u)
        shortfall=(const volatile uint32_t*)tf1_engine_address(TF1_DUEL_PLAYER_STATE_OFFSET+
                    side*TF1_DUEL_PLAYER_STATE_STRIDE+TF1_DUEL_DRAW_SHORTFALL_OFFSET);
    const volatile uint32_t *phase=(const volatile uint32_t*)tf1_engine_address(TF1_ONP_ACTIVE_PHASE);
    int last=shortfall && remaining==1u && *phase==2u;
    uint32_t before=shortfall ? *shortfall : 0u;
    consume();
    if(last && !*active && packet[2]==0u && s_counts[TF1_ONP_DRAW_BATCH_COMPLETED_INDEX])
        tf1_onp_scan(0,0,NULL,TF1_ONP_DRAW_BATCH_COMPLETED_INDEX,
                     TF1_OBSERVE_DRAW_BATCH_COMPLETED_TAG | (side<<9));
    if(shortfall && before==0u && *shortfall==1u && remaining)
        tf1_onp_scan(0,0,NULL,index,TF1_OBSERVE_DRAW_SHORTFALL_TAG | (side<<16) | remaining);
}
static void tf1_onp_dispatch_draw_shortfall(void) {
    tf1_onp_draw_shortfall_at((void(*)(void))tf1_engine_address(TF1_ONP_DRAW_CONSUMER));
}
static uint32_t tf1_onp_tribute_clear_at(uint32_t (*clear)(unsigned,unsigned,unsigned),
                                        unsigned side,unsigned source_zone,unsigned source_index) {
    const volatile uint16_t *packet=(const volatile uint16_t*)tf1_engine_address(TF1_ONP_ACTIVE_COMMAND);
    unsigned slot=source_zone+source_index;
    uint32_t flags=0;
    uintptr_t record=0;
    const volatile uint32_t *hand=NULL;
    unsigned hand_count=0;
    Tf1FieldIdentity subject;
    if(s_tribute_active.card_id && s_queue && side<2u &&
       *(const volatile uint32_t*)tf1_engine_address(TF1_ONP_ACTIVE_PRESENT) &&
       *(const volatile uint32_t*)tf1_engine_address(0x111CF4u)==1u &&
       !*(const volatile uint32_t*)tf1_engine_address(0x111C7Cu) &&
       tf1_onp_tribute_packet_matches(packet,&s_tribute_active) &&
       (packet[0]>>15)==side) {
        if(source_zone==TF1_ZONE_HAND && packet[1]==TF1_ZONE_HAND) {
            hand=tf1_onp_tribute_hand(side);
            hand_count=hand[TF1_DUEL_HAND_COUNT_OFFSET/4u];
            const unsigned capacity=(TF1_DUEL_DECK_ARRAY_OFFSET-TF1_DUEL_HAND_ARRAY_OFFSET)/sizeof(uint32_t);
            if(source_index<hand_count && hand_count<=capacity) {
                uint32_t descriptor=hand[TF1_DUEL_HAND_ARRAY_OFFSET/4u+source_index];
                unsigned key=(((descriptor>>22)&255u)<<1)|((descriptor>>13)&1u);
                if(key==packet[3] && (descriptor&TF1_CARD_ID_MASK)==s_tribute_active.card_id)
                    flags=TF1_OBSERVE_HAND_TRIBUTE_COMMIT_TAG | (side<<9) | ((uint32_t)packet[2]<<10) |
                          (s_tribute_active.origin==TRIBUTE_RITUAL ? TF1_OBSERVE_HAND_RITUAL_ORIGIN :
                           s_tribute_active.origin==TRIBUTE_VALKYRION ? TF1_OBSERVE_HAND_VALKYRION_ORIGIN : 0u);
            }
        } else if(source_zone<TF1_FIELD_MONSTER_POSITION_COUNT && source_index<TF1_FIELD_MONSTER_POSITION_COUNT &&
                  slot<TF1_FIELD_MONSTER_POSITION_COUNT && packet[1]==slot &&
                  tf1_capture_field_identity(side,slot,&subject)==TF1_STATUS_OK &&
                  s_tribute_active.card_id==subject.card_id && packet[3]==subject.serial) {
            record=tf1_engine_address(TF1_DUEL_PLAYER_STATE_OFFSET+TF1_DUEL_FIELD_CARD_ARRAY_OFFSET+
                                      side*TF1_DUEL_PLAYER_STATE_STRIDE+slot*TF1_DUEL_FIELD_CARD_STRIDE);
            flags=(s_tribute_active.origin==TRIBUTE_RITUAL ? TF1_OBSERVE_RITUAL_COMMIT_TAG :
                   s_tribute_active.origin==TRIBUTE_VALKYRION ? TF1_OBSERVE_VALKYRION_COMMIT_TAG :
                   TF1_OBSERVE_TRIBUTE_COMMIT_TAG) | (side<<9);
            if(s_tribute_active.origin==TRIBUTE_NORMAL) flags|=TF1_OBSERVE_TRIBUTE_NORMAL_ORIGIN;
            if(get_field_face_state(side,slot)==TF1_FACE_STATE_UP)
                flags|=tf1_observe_pack(subject.card_id,side,subject.serial)&TF1_OBSERVE_EVENT_DATA;
        }
    }
    uint32_t result=clear(side,source_zone,source_index);
    if(flags) {
        if(hand) {
            if(hand[TF1_DUEL_HAND_COUNT_OFFSET/4u]!=hand_count-1u ||
               tf1_onp_tribute_hand_card(hand,s_tribute_active.packet[3])) return result;
        } else {
            const volatile uint32_t *words=(const volatile uint32_t*)record;
            for(unsigned i=0;i<TF1_DUEL_FIELD_CARD_STRIDE/sizeof(*words);++i)
                if(words[i]) return result;
        }
        s_tribute_active.card_id=0;
        tf1_onp_scan(0,0,NULL,TF1_ONP_TRIBUTE_COMMIT_INDEX,flags);
    }
    return result;
}
static uint32_t tf1_onp_dispatch_tribute_clear(unsigned side,unsigned source_zone,unsigned source_index) {
    return tf1_onp_tribute_clear_at((uint32_t(*)(unsigned,unsigned,unsigned))tf1_engine_address(0xE0650u),
                                   side,source_zone,source_index);
}
static uint32_t tf1_onp_dispatch_field_departure_commit(void *record) {
    const unsigned index=TF1_ONP_FIELD_DEPARTURE_COMMIT_INDEX;
    uint32_t flags=0;
    unsigned side=0,slot=0;
    uintptr_t first=tf1_engine_address(TF1_DUEL_PLAYER_STATE_OFFSET+TF1_DUEL_FIELD_CARD_ARRAY_OFFSET);
    uintptr_t address=(uintptr_t)record;
    if(s_counts[index] && s_queue && address>=first &&
       address-first<2u*TF1_DUEL_PLAYER_STATE_STRIDE) {
        uintptr_t offset=address-first;
        side=offset/TF1_DUEL_PLAYER_STATE_STRIDE;
        offset%=TF1_DUEL_PLAYER_STATE_STRIDE;
        slot=offset/TF1_DUEL_FIELD_CARD_STRIDE;
        Tf1FieldIdentity subject;
        if(slot<11u && offset%TF1_DUEL_FIELD_CARD_STRIDE==0u &&
           tf1_capture_field_identity(side,slot,&subject)==TF1_STATUS_OK) {
            flags=TF1_OBSERVE_FIELD_DEPARTURE_COMMITTED_TAG | (side<<9);
            if(slot>=TF1_FIELD_MONSTER_POSITION_COUNT)
                flags|=TF1_OBSERVE_FIELD_DEPARTURE_SPELL_TRAP;
            if(get_field_face_state(side,slot)==TF1_FACE_STATE_UP)
                flags|=tf1_observe_pack(subject.card_id,side,subject.serial)&TF1_OBSERVE_EVENT_DATA;

        }
    }
    uint32_t result=s_field_clear ? s_field_clear(record) : 0u;
    if(flags) {
        const volatile uint32_t *words=record;
        for(unsigned i=0;i<TF1_DUEL_FIELD_CARD_STRIDE/sizeof(*words);++i)
            if(words[i]) { flags=0; break; }
    }
    if(flags) tf1_onp_scan(0,0,NULL,index,flags);
    else ++s_skipped[index];
    return result;
}
static uint32_t tf1_onp_dispatch_banished_departure(unsigned side,unsigned slot) {
    const unsigned index=TF1_ONP_BANISHED_DEPARTURE_INDEX;
    const unsigned capacity=(TF1_DUEL_BANISHED_VISIBILITY_OFFSET-TF1_DUEL_BANISHED_ARRAY_OFFSET)/4u;
    const volatile uint32_t *count=NULL;
    uint32_t before=0, flags=0;
    if(side<2u && s_counts[index] && s_queue) {
        const volatile uint32_t *state=(const volatile uint32_t*)tf1_engine_address(
            TF1_DUEL_PLAYER_STATE_OFFSET+side*TF1_DUEL_PLAYER_STATE_STRIDE);
        count=state+TF1_DUEL_BANISHED_COUNT_OFFSET/4u;
        before=*count;
        if(before<=capacity && slot<before) {
            flags=TF1_OBSERVE_BANISHED_DEPARTURE_TAG | (side<<9);
            if(s_zone_visible && s_zone_visible(side,TF1_ZONE_BANISHED,slot)==1) {
                uint32_t descriptor=state[TF1_DUEL_BANISHED_ARRAY_OFFSET/4u+slot];
                unsigned serial=((descriptor>>22)&255u)*2u+((descriptor>>13)&1u);
                flags|=tf1_observe_pack(descriptor&TF1_CARD_ID_MASK,side,serial)&TF1_OBSERVE_EVENT_DATA;
            }
        }
    }
    uint32_t result=s_banished_remove ? s_banished_remove(side,slot) : 0u;
    if(result==1u && flags && *count==before-1u)
        tf1_onp_scan(0,0,NULL,index,flags);
    else ++s_skipped[index];
    return result;
}
static uint32_t tf1_onp_dispatch_fusion_deck_departure(unsigned side,const uint32_t *descriptor) {
    return tf1_onp_dispatch_hidden_departure(side,descriptor,TF1_ONP_FUSION_DECK_DEPARTURE_INDEX,
                        TF1_DUEL_FUSION_DECK_COUNT_OFFSET,TF1_OBSERVE_FUSION_DECK_DEPARTURE_TAG,
                        s_fusion_deck_remove);
}
static void tf1_onp_dispatch_token_removed(void) {
    const unsigned index=TF1_ONP_TOKEN_REMOVED_INDEX;
    const volatile uint16_t *packet=(const volatile uint16_t*)tf1_engine_address(TF1_ONP_ACTIVE_COMMAND);
    const volatile uint32_t *active=(const volatile uint32_t*)tf1_engine_address(TF1_ONP_ACTIVE_PRESENT);
    unsigned side=packet[0]>>15,slot=packet[1]&255u,destination=packet[2]&255u;
    Tf1FieldIdentity subject;
    int eligible=s_installed[index] && s_queue && s_token_classifier && *active &&
        (packet[0]&0x7FFFu)==0x31u && (destination==11u || (destination>=14u && destination<=16u)) &&
        slot<TF1_FIELD_MONSTER_POSITION_COUNT &&
        get_field_face_state(side,slot)==TF1_FACE_STATE_UP &&
        tf1_capture_field_identity(side,slot,&subject)==TF1_STATUS_OK &&
        s_token_classifier(subject.card_id);
    if(s_token_remove_consumer) s_token_remove_consumer();
    if(eligible && get_field_card_id(side,slot)==0u)
        tf1_onp_scan(side,slot,&subject,index,0u);
    else ++s_skipped[index];
}

static void tf1_onp_dispatch_token_placed(unsigned code,unsigned coordinates,unsigned id,unsigned serial) {
    const unsigned index=TF1_ONP_TOKEN_PLACED_INDEX;
    unsigned side=coordinates&1u,slot=(coordinates>>1)&31u;
    const volatile uint16_t *packet=(const volatile uint16_t*)tf1_engine_address(TF1_ONP_ACTIVE_COMMAND);
    const volatile uint32_t *active=(const volatile uint32_t*)tf1_engine_address(TF1_ONP_ACTIVE_PRESENT);
    const volatile uint32_t *phase=(const volatile uint32_t*)tf1_engine_address(TF1_ONP_ACTIVE_PHASE);
    int eligible=s_installed[index] && s_queue && *active && !*phase && code==0x1Bu &&
        packet[0]==(0x48u|(side<<15)) && (packet[1]>>12)==slot && packet[2]==id &&
        slot<TF1_FIELD_MONSTER_POSITION_COUNT;
    if(s_token_notify) s_token_notify(code,coordinates,id,serial);
    Tf1FieldIdentity subject;
    if(eligible && s_token_classifier && s_token_classifier(id) &&
       get_field_face_state(side,slot)==TF1_FACE_STATE_UP &&
       tf1_capture_field_identity(side,slot,&subject)==TF1_STATUS_OK &&
       subject.card_id==id && subject.serial==serial) {
        tf1_onp_scan(side,slot,&subject,index,0u);
    } else ++s_skipped[index];
}

static void tf1_onp_dispatch_rocket_penalty(void) {
    const volatile uint16_t *packet=(const volatile uint16_t*)tf1_engine_address(TF1_ONP_ACTIVE_COMMAND);
    const volatile uint32_t *active=(const volatile uint32_t*)tf1_engine_address(TF1_ONP_ACTIVE_PRESENT);
    unsigned side=packet[0]>>15, slot=packet[1]&255u, key=packet[2];
    unsigned record_class=key==5245u ? 3u : 2u;
    unsigned index=key==5245u ? TF1_ONP_BATTLE_ATK_PENALTY_INDEX :
                   key==5452u ? TF1_ONP_EXARION_PENALTY_INDEX :
                   key==5646u ? TF1_ONP_AMAZONESS_PENALTY_INDEX : TF1_ONP_ROCKET_PENALTY_INDEX;
    uintptr_t state=tf1_engine_address(TF1_DUEL_PLAYER_STATE_OFFSET);
    const volatile uint16_t *pool=(const volatile uint16_t*)(state+TF1_ONP_FIELD_RECORD_POOL);
    const volatile uint16_t *link=NULL;
    Tf1FieldIdentity before,after;
    if(s_installed[TF1_ONP_ROCKET_PENALTY_INDEX] && s_counts[index] && s_queue && *active && (packet[0]&0x7FFFu)==0x36u &&
       packet[1]==((record_class<<8)|slot) && (key==5067u || key==5646u || key==5452u || key==5245u) && packet[3]==0u &&
       slot<TF1_FIELD_MONSTER_POSITION_COUNT &&
       get_field_face_state(side,slot)==TF1_FACE_STATE_UP &&
       tf1_capture_field_identity(side,slot,&before)==TF1_STATUS_OK) {
        link=(const volatile uint16_t*)(state+side*TF1_DUEL_PLAYER_STATE_STRIDE+
             TF1_ONP_FIELD_RECORD_HEAD+slot*TF1_DUEL_FIELD_CARD_STRIDE);
        for(unsigned remaining=TF1_ONP_FIELD_RECORD_COUNT; *link; --remaining) {
            unsigned node=*link;
            if(!remaining || node>=TF1_ONP_FIELD_RECORD_COUNT) {
                link=NULL;
                break;
            }
            link=pool+4u*node+3u;
        }
    }
    if(s_rocket_penalty_consumer) s_rocket_penalty_consumer();
    unsigned node=link ? *link : 0u;
    if(node && node<TF1_ONP_FIELD_RECORD_COUNT && pool[4u*node]==key &&
       (pool[4u*node+1u]&255u)==record_class && pool[4u*node+2u]==0u &&
       pool[4u*node+3u]==0u && !*active &&
       get_field_face_state(side,slot)==TF1_FACE_STATE_UP &&
       tf1_capture_field_identity(side,slot,&after)==TF1_STATUS_OK &&
       before.card_id==after.card_id && before.serial==after.serial) {
        tf1_onp_scan(side,slot,&after,index,0u);
    } else ++s_skipped[index];
}

static uint32_t tf1_onp_relation_pair(const Tf1FieldIdentity *source,const Tf1FieldIdentity *target) {
    uint32_t first=source->position|((uint32_t)source->player<<4)|((uint32_t)source->serial<<5);
    uint32_t second=target->position|((uint32_t)target->player<<4)|((uint32_t)target->serial<<5);
    return first | (second<<14);
}
static void tf1_onp_relation_removed_at(void (*consume)(void)) {
    const unsigned index=TF1_ONP_RELATION_REMOVED_INDEX;
    const volatile uint16_t *packet=(const volatile uint16_t*)tf1_engine_address(TF1_ONP_ACTIVE_COMMAND);
    const volatile uint32_t *active=(const volatile uint32_t*)tf1_engine_address(TF1_ONP_ACTIVE_PRESENT);
    unsigned command=packet[0], selector=packet[1], key=packet[2];
    unsigned target_side=command>>15, target_slot=selector&255u;
    unsigned source_side=key&255u, source_slot=key>>8;
    Tf1FieldIdentity target,current_target;
    Tf1RelationCounts before={-1,-1};
    if(s_installed[index] && s_queue && *active && (command&0x7FFFu)==0x37u &&
       (selector>>8)>=6u && target_slot<11u && source_side<2u && source_slot<11u &&
       (packet[3]>>8)==0u && (source_side!=target_side || source_slot!=target_slot) &&
       tf1_capture_field_identity(target_side,target_slot,&target)==TF1_STATUS_OK &&
       get_field_face_state(target_side,target_slot)==TF1_FACE_STATE_UP)
        before=tf1_onp_relation_counts(target_side,target_slot,key);
    consume();
    if((before.class10<=0 && before.class11<=0) || *active ||
       tf1_capture_field_identity(target_side,target_slot,&current_target)!=TF1_STATUS_OK ||
       current_target.card_id!=target.card_id || current_target.serial!=target.serial ||
       get_field_face_state(target_side,target_slot)!=TF1_FACE_STATE_UP) return;
    Tf1RelationCounts after=tf1_onp_relation_counts(target_side,target_slot,key);
    unsigned classes=tf1_onp_removed_relation_classes(before,after);
    if(classes) tf1_onp_emit_relation_removed(source_side,source_slot,&target,classes);
}
static void tf1_onp_dispatch_relation_removed(void) {
    tf1_onp_relation_removed_at((void(*)(void))tf1_engine_address(0xD1660u));
}
static void tf1_onp_dispatch_relation(void) {
    const unsigned index=TF1_ONP_RELATION_INDEX;
    const volatile uint16_t *packet=(const volatile uint16_t*)tf1_engine_address(TF1_ONP_ACTIVE_COMMAND);
    const volatile uint32_t *phase=(const volatile uint32_t*)tf1_engine_address(TF1_ONP_ACTIVE_PHASE);
    const volatile uint32_t *active=(const volatile uint32_t*)tf1_engine_address(TF1_ONP_ACTIVE_PRESENT);
    unsigned source=packet[1], target=packet[2], kind=packet[3];
    Tf1FieldIdentity a,b,current_a,current_b;
    int eligible=s_installed[index] && s_queue && (packet[0]&0x7FFFu)==0x42u && *phase==1u &&
        *active && (kind==10u || kind==11u) && source!=target &&
        (source&255u)<2u && (target&255u)<2u && (source>>8)<11u && (target>>8)<11u &&
        tf1_capture_field_identity(source&1u,source>>8,&a)==TF1_STATUS_OK &&
        tf1_capture_field_identity(target&1u,target>>8,&b)==TF1_STATUS_OK;
    int before=eligible ? tf1_onp_count_field_records(b.player,b.position,source,kind) : -1;
    if(s_relation_consumer) s_relation_consumer();
    if(before<0 || *active ||
       tf1_capture_field_identity(a.player,a.position,&current_a)!=TF1_STATUS_OK ||
       tf1_capture_field_identity(b.player,b.position,&current_b)!=TF1_STATUS_OK ||
       current_a.card_id!=a.card_id || current_a.serial!=a.serial ||
       current_b.card_id!=b.card_id || current_b.serial!=b.serial ||
       get_field_face_state(a.player,a.position)!=TF1_FACE_STATE_UP ||
       get_field_face_state(b.player,b.position)!=TF1_FACE_STATE_UP ||
       tf1_onp_count_field_records(b.player,b.position,source,kind)<=before) {
        ++s_skipped[index];
        return;
    }
    uint32_t tag=kind==11u ? TF1_OBSERVE_RELATION_CLASS_11_TAG : TF1_OBSERVE_RELATION_TAG;
    tf1_onp_scan(0,0,NULL,index,tag | tf1_onp_relation_pair(&a,&b));
}
static void tf1_onp_dispatch_attack_negated(void) {
    const unsigned index=TF1_ONP_ATTACK_NEGATED_INDEX;
    const volatile uint16_t *packet=(const volatile uint16_t*)tf1_engine_address(TF1_ONP_ACTIVE_COMMAND);
    const volatile uint32_t *active=(const volatile uint32_t*)tf1_engine_address(TF1_ONP_ACTIVE_PRESENT);
    unsigned command=packet[0],player=command>>15,slot=packet[1];
    Tf1FieldIdentity before,after;
    int watch=s_installed[index] && s_counts[index] && s_queue &&
        (command&0x7FFFu)==0x20u && *active && slot<5u &&
        tf1_capture_field_identity(player,slot,&before)==TF1_STATUS_OK &&
        get_field_face_state(player,slot)==TF1_FACE_STATE_UP;
    if(s_attack_negated_consumer) s_attack_negated_consumer();
    if(watch && !*active &&
       tf1_capture_field_identity(player,slot,&after)==TF1_STATUS_OK &&
       before.card_id==after.card_id && before.serial==after.serial &&
       get_field_face_state(player,slot)==TF1_FACE_STATE_UP)
        tf1_onp_scan(player,slot,&after,index,0u);
}
static void tf1_onp_dispatch_battle_buffer(void) {
    const unsigned index=TF1_ONP_BATTLE_BUFFER_INDEX;
    const volatile uint16_t *packet=(const volatile uint16_t*)tf1_engine_address(TF1_ONP_ACTIVE_COMMAND);
    const volatile uint32_t *phase=(const volatile uint32_t*)tf1_engine_address(TF1_ONP_ACTIVE_PHASE);
    const volatile uint32_t *active=(const volatile uint32_t*)tf1_engine_address(TF1_ONP_ACTIVE_PRESENT);
    unsigned command=packet[0], player=command>>15, slot=packet[1], role=packet[2];
    Tf1FieldIdentity subject, after;
    int watch=s_installed[index] && s_counts[index] && s_queue &&
        (command&0x7FFFu)==0x21u && *active && *phase==1u && slot<5u && role<2u &&
        tf1_capture_field_identity(player,slot,&subject)==TF1_STATUS_OK;
    uint32_t flags=watch && get_field_face_state(player,slot)==TF1_FACE_STATE_UP
        ? TF1_OBSERVE_PUBLIC_BATTLE_BUFFER : 0u;
    if(s_battle_buffer_consumer) s_battle_buffer_consumer();
    if(!watch || *active ||
       tf1_capture_field_identity(player,slot,&after)!=TF1_STATUS_TARGET_UNAVAILABLE) return;
    unsigned entry=*(const volatile uint32_t*)tf1_engine_address(0x10C664u+20u*role);
    unsigned key=(((entry>>22)&255u)<<1)|((entry>>13)&1u);
    if((entry&TF1_CARD_ID_MASK)==subject.card_id && key==subject.serial)
        tf1_onp_scan(player,slot,&subject,index,flags);
}
static void tf1_onp_dispatch_battle_return(void) {
    const unsigned index=TF1_ONP_BATTLE_RETURN_INDEX;
    const volatile uint16_t *packet=(const volatile uint16_t*)tf1_engine_address(TF1_ONP_ACTIVE_COMMAND);
    const volatile uint32_t *phase=(const volatile uint32_t*)tf1_engine_address(TF1_ONP_ACTIVE_PHASE);
    const volatile uint32_t *active=(const volatile uint32_t*)tf1_engine_address(TF1_ONP_ACTIVE_PRESENT);
    const volatile uint32_t *saved=NULL;
    unsigned destination=packet[1],serial=packet[2],player=destination&1u,slot=destination>>8;
    unsigned id=0, source_player=0;
    Tf1FieldIdentity subject;
    if(s_installed[index] && s_counts[index] && s_queue && s_battle_return_lookup &&
       (packet[0]&0x7FFFu)==0x2Du && *phase==0u && *active &&
       serial<=511u && (destination&255u)<2u && slot<5u &&
       tf1_capture_field_identity(player,slot,&subject)==TF1_STATUS_TARGET_UNAVAILABLE) {
        unsigned location=s_battle_return_lookup(serial);
        const volatile uint32_t *battle=(const volatile uint32_t*)tf1_engine_address(0x10C5A0u);
        unsigned attacker=battle[0],defender=battle[1];
        unsigned attack_slot=battle[7],defend_slot=battle[8],source_slot=(location>>8)&255u;
        source_player=location&255u;
        if(location>>16==0xFFFFu && source_player<2u && source_slot>=16u &&
           source_slot<32u && attacker<2u && defender==(attacker^1u) &&
           source_slot==(source_player==attacker ? attack_slot : defend_slot)) {
            saved=(const volatile uint32_t*)tf1_engine_address(source_player==attacker ? 0x10C664u : 0x10C678u);
            unsigned entry=*saved;
            unsigned key=(((entry>>22)&255u)<<1)|((entry>>13)&1u);
            if(key==serial) id=entry&TF1_CARD_ID_MASK;
        }
    }
    if(s_battle_return_consumer) s_battle_return_consumer();
    if(id && *phase==1u && (*saved&TF1_CARD_ID_MASK)==0 &&
       tf1_capture_field_identity(player,slot,&subject)==TF1_STATUS_OK &&
       subject.card_id==id && subject.serial==serial)
        tf1_onp_scan(player,slot,&subject,index,source_player==player ? 0u : TF1_OBSERVE_BATTLE_RETURN_CROSS_SIDE);
}
static void tf1_onp_dispatch_control(void) {
    const volatile uint16_t *packet=(const volatile uint16_t*)tf1_engine_address(TF1_ONP_ACTIVE_COMMAND);
    const volatile uint32_t *phase=(const volatile uint32_t*)tf1_engine_address(TF1_ONP_ACTIVE_PHASE);
    const volatile uint32_t *active=(const volatile uint32_t*)tf1_engine_address(TF1_ONP_ACTIVE_PRESENT);
    unsigned command=packet[0],source=packet[1],target=packet[2];
    unsigned player=source&1u,other=target&1u,slot=source>>8,destination=target>>8;
    Tf1FieldIdentity before,after,unused;
    int eligible=s_queue && (command&0x7FFFu)==0x3Du && *active && *phase==1u &&
        (source&255u)==(command>>15) && (target&255u)==(player^1u) &&
        slot<5u && destination<5u &&
        tf1_capture_field_identity(player,slot,&before)==TF1_STATUS_OK &&
        tf1_capture_field_identity(other,destination,&unused)==TF1_STATUS_TARGET_UNAVAILABLE;
    if(s_control_consumer) s_control_consumer();
    if(eligible && *phase==2u && tf1_capture_field_identity(player,slot,&unused)==TF1_STATUS_TARGET_UNAVAILABLE &&
       tf1_capture_field_identity(other,destination,&after)==TF1_STATUS_OK &&
       before.card_id==after.card_id && before.serial==after.serial)
        tf1_onp_scan(other,destination,&after,TF1_ONP_CONTROL_INDEX,0u);
}
static void tf1_onp_dispatch_exchange(void) {
    const volatile uint16_t *packet=(const volatile uint16_t*)tf1_engine_address(TF1_ONP_ACTIVE_COMMAND);
    const volatile uint32_t *phase=(const volatile uint32_t*)tf1_engine_address(TF1_ONP_ACTIVE_PHASE);
    const volatile uint32_t *active=(const volatile uint32_t*)tf1_engine_address(TF1_ONP_ACTIVE_PRESENT);
    unsigned command=packet[0],source=packet[1],target=packet[2];
    unsigned player=source&1u,other=target&1u,slot=source>>8,destination=target>>8;
    uint32_t first=0,second=0;
    unsigned first_id=0,second_id=0;
    if(s_queue && (command&0x7FFFu)==0x3Eu && *active && *phase==2u &&
       (source&255u)<2u && (target&255u)==(player^1u) && slot<5u && destination<5u) {
        uintptr_t base=tf1_engine_address(TF1_DUEL_PLAYER_STATE_OFFSET+TF1_DUEL_FIELD_CARD_ARRAY_OFFSET);
        first=*(const volatile uint32_t*)(base+player*TF1_DUEL_PLAYER_STATE_STRIDE+
                                         slot*TF1_DUEL_FIELD_CARD_STRIDE);
        second=*(const volatile uint32_t*)(base+other*TF1_DUEL_PLAYER_STATE_STRIDE+
                                          destination*TF1_DUEL_FIELD_CARD_STRIDE);
        first_id=packet[3]&TF1_CARD_ID_MASK;
        second_id=*(const volatile uint16_t*)tf1_engine_address(0x10D8D8u)&TF1_CARD_ID_MASK;
    }
    if(s_exchange_consumer) s_exchange_consumer();
    Tf1FieldIdentity after_a,after_b;
    if(first_id && second_id && !(first&TF1_CARD_ID_MASK) && !(second&TF1_CARD_ID_MASK) && !*active &&
       tf1_capture_field_identity(player,slot,&after_a)==TF1_STATUS_OK &&
       tf1_capture_field_identity(other,destination,&after_b)==TF1_STATUS_OK &&
       after_a.card_id==first_id && after_a.serial==((((first>>22)&255u)<<1)|((first>>13)&1u)) &&
       after_b.card_id==second_id && after_b.serial==((((second>>22)&255u)<<1)|((second>>13)&1u))) {
        tf1_onp_scan(other,destination,&after_b,TF1_ONP_EXCHANGE_INDEX,0u);
        tf1_onp_scan(player,slot,&after_a,TF1_ONP_EXCHANGE_INDEX,0u);
        if(s_counts[TF1_ONP_CONTROL_EXCHANGED_INDEX]) {
            tf1_onp_scan(other,destination,&after_b,TF1_ONP_CONTROL_EXCHANGED_INDEX,0u);
            tf1_onp_scan(player,slot,&after_a,TF1_ONP_CONTROL_EXCHANGED_INDEX,0u);
        }
    }
}
static void tf1_onp_dispatch_position(void) {
    const unsigned index=TF1_ONP_POSITION_INDEX;
    const volatile uint16_t *packet=(const volatile uint16_t*)tf1_engine_address(TF1_ONP_ACTIVE_COMMAND);
    const volatile uint32_t *phase=(const volatile uint32_t*)tf1_engine_address(TF1_ONP_ACTIVE_PHASE);
    unsigned command=packet[0], player=command>>15, slot=packet[1];
    Tf1FieldIdentity before,after;
    const volatile uint16_t *position=NULL;
    unsigned old=0,target_count=0;
    Tf1RelationTarget targets[22];
    Tf1FaceState old_face=TF1_FACE_STATE_UNKNOWN;
    if(s_installed[index] && s_queue && (command&0x7FFFu)==0x34u && *phase==2u && slot<5u &&
       tf1_capture_field_identity((int)player,(int)slot,&before)==TF1_STATUS_OK) {
        position=(const volatile uint16_t*)tf1_engine_address(TF1_DUEL_PLAYER_STATE_OFFSET+
            player*TF1_DUEL_PLAYER_STATE_STRIDE+TF1_DUEL_FIELD_CARD_ARRAY_OFFSET+
            slot*TF1_DUEL_FIELD_CARD_STRIDE+6u);
        old=*position!=0u;
        old_face=get_field_face_state(player,slot);
        if(s_counts[TF1_ONP_RELATION_REMOVED_INDEX] && !old &&
           ((old_face==TF1_FACE_STATE_UP && packet[2]==0u) ||
            (old_face==TF1_FACE_STATE_DOWN && packet[2]==1u)))
            target_count=tf1_onp_snapshot_relation_targets((slot<<8)|player,targets);
    }
    if(s_position_consumer) s_position_consumer();
    if(!position || tf1_capture_field_identity((int)player,(int)slot,&after)!=TF1_STATUS_OK ||
       before.card_id!=after.card_id || before.serial!=after.serial) {
        ++s_skipped[index];
        return;
    }
    Tf1FaceState new_face=get_field_face_state(player,slot);
    unsigned current=*position!=0u;
    if(current && !old && new_face==TF1_FACE_STATE_UP)
        tf1_onp_publish_relation_losses(player,slot,targets,target_count);
    if(current!=old)
        tf1_onp_scan(player,slot,&after,index,current ? TF1_OBSERVE_POSITION_DEFENSE : 0u);
    if(old_face==TF1_FACE_STATE_UP && new_face==TF1_FACE_STATE_DOWN)
        tf1_onp_scan(player,slot,&after,TF1_ONP_TURNED_DOWN_INDEX,0u);
    else if(old_face==TF1_FACE_STATE_DOWN && new_face==TF1_FACE_STATE_UP)
        tf1_onp_scan(player,slot,&after,TF1_ONP_REVEAL_INDEX,0u);
}
static void tf1_onp_dispatch_departure(unsigned code,uint32_t native_payload) {
    tf1_onp_battle_at(TF1_ONP_DEPARTURE_INDEX,code,native_payload,
                      (native_payload>>9)&1u,(native_payload>>10)&15u);
}
static void tf1_onp_dispatch_destroy(unsigned code,uint32_t native_payload) {
    /* The payload uses the same coordinates at both movement publishers. */
    /* CAAD0 decodes the physical subject here before C8844 moves it. */
    tf1_onp_battle_at(TF1_ONP_DESTROY_INDEX,code,native_payload,
                      (native_payload>>9)&1u,(native_payload>>10)&15u);
}
#endif

static int tf1_onp_install_one(uintptr_t base,uint32_t size,unsigned index,
                               unsigned site_offset,unsigned target_offset,
                               uint32_t delay,uintptr_t hook) {
    volatile uint32_t *site;
    uint32_t patched,original_call;
#ifndef TF1_HOST_TEST
    unsigned irq;
#endif
    if(s_installed[index]) return -10;
    if(!s_counts[index]
#ifdef TF1_NATIVE_BATTLE_SUBSCRIPTIONS
       && !((index==TF1_ONP_CHAIN_RESOLUTION_INDEX || index==TF1_ONP_CHAIN_RECEIVE_INDEX ||
             index==TF1_ONP_CHAIN_READ_INDEX || index==TF1_ONP_CHAIN_REPLAY_INDEX) && s_counts[TF1_ONP_CHAIN_NEGATION_INDEX])
       && !((index==TF1_ONP_CHAIN_LINK_INDEX || index==TF1_ONP_CHAIN_WINDOW_INDEX) &&
            (s_counts[TF1_ONP_ACTIVATION_INDEX] || s_counts[TF1_ONP_EFFECT_ACTIVATION_INDEX]))
       && !(index==TF1_ONP_FIELD_CARD_ID_INDEX &&
            (s_counts[TF1_ONP_OFF_FIELD_CARD_ID_INDEX] || s_counts[TF1_ONP_BATTLE_BUFFER_CARD_ID_INDEX] ||
             s_counts[TF1_ONP_DESCRIPTOR_ID_CLEARED_INDEX]))
       && !(index==TF1_ONP_BATTLE_DAMAGE_INDEX &&
            (s_counts[TF1_ONP_LP_PAID_INDEX] || s_counts[TF1_ONP_LP_DEDUCTED_INDEX]))
       && !(index==TF1_ONP_ATTACK_INDEX &&
            (s_counts[TF1_ONP_ATTACK_TARGET_INDEX] || s_counts[TF1_ONP_DIRECT_ATTACK_INDEX] ||
             s_counts[TF1_ONP_ATTACK_REDECLARED_INDEX]))
       && !(index==TF1_ONP_ROCKET_PENALTY_INDEX &&
            (s_counts[TF1_ONP_AMAZONESS_PENALTY_INDEX] || s_counts[TF1_ONP_EXARION_PENALTY_INDEX] ||
             s_counts[TF1_ONP_BATTLE_ATK_PENALTY_INDEX]))
       && !(index==TF1_ONP_TURN_SKIP_INDEX && s_counts[TF1_ONP_BATTLE_PROTECTION_INDEX])
       && !(index==TF1_ONP_EXCHANGE_INDEX && s_counts[TF1_ONP_CONTROL_EXCHANGED_INDEX])
       && !((index==TF1_ONP_MONSTER_SET_INDEX || index==TF1_ONP_SPECIAL_ALT_ROUTE_INDEX) &&
            (s_counts[1] || s_counts[2] || s_counts[TF1_ONP_VALKYRION_SUMMON_INDEX]))
       && !(index==TF1_ONP_DEPARTURE_INDEX && s_counts[TF1_ONP_DESTRUCTION_REQUEST_INDEX])
       && !(index==TF1_ONP_DRAW_INDEX && s_counts[TF1_ONP_DRAW_REDIRECTED_INDEX])
       && !(index==TF1_ONP_DRAW_SHORTFALL_INDEX && s_counts[TF1_ONP_DRAW_BATCH_COMPLETED_INDEX])
       && !(index==TF1_ONP_GY_INDEX && s_counts[TF1_ONP_MILL_INDEX])
       && !((index==TF1_ONP_COUNTERS_CLEARED_INDEX || index==TF1_ONP_COUNTERS_CLEARED_ALT_INDEX) &&
            s_counts[TF1_ONP_RELATION_REMOVED_INDEX])
       && !((index==TF1_ONP_TRIBUTE_REQUEST_INDEX || index==TF1_ONP_HAND_TRIBUTE_REQUEST_INDEX ||
            index==TF1_ONP_TRIBUTE_NORMAL_ORIGIN_INDEX || index==TF1_ONP_RITUAL_FIELD_INDEX ||
            index==TF1_ONP_RITUAL_HAND_INDEX || index==TF1_ONP_VALKYRION_FIELD_INDEX ||
            index==TF1_ONP_VALKYRION_HAND_INDEX) &&
            s_counts[TF1_ONP_TRIBUTE_COMMIT_INDEX])
       && !(index==TF1_ONP_POSITION_INDEX &&
            (s_counts[TF1_ONP_REVEAL_INDEX] || s_counts[TF1_ONP_RELATION_REMOVED_INDEX]))
       && !((index==TF1_ONP_POSITION_INDEX || index==TF1_ONP_REVEAL_INDEX) &&
            s_counts[TF1_ONP_TURNED_DOWN_INDEX])
#endif
       ) return 1;
    if(!base || (base&3u) || size<=site_offset+8u ||
       size<=target_offset+4u || size<=TF1_ONP_QUEUE+4u || size<=TF1_ONP_COLLECTOR+4u) return -1;
    if(((base+site_offset+4u)^hook)&UINT32_C(0xF0000000))return -2;
    site=(volatile uint32_t*)(base+site_offset);
    original_call=UINT32_C(0x0C000000) |
        (((uint32_t)(base+target_offset)>>2)&UINT32_C(0x03FFFFFF));
    patched=UINT32_C(0x0C000000)|(((uint32_t)hook>>2)&UINT32_C(0x03FFFFFF));
#ifndef TF1_HOST_TEST
    irq=sceKernelCpuSuspendIntr();
#endif
    if(site[0]!=original_call || site[1]!=delay) {
#ifndef TF1_HOST_TEST
        sceKernelPrintf("[TF1OBS] site=%u actual=%u\n",site_offset,(unsigned)site[0]);
        sceKernelPrintf("[TF1OBS] expected=%u delay=%u\n",(unsigned)original_call,(unsigned)site[1]);
        sceKernelCpuResumeIntr(irq);
#endif
        return -3;
    }
    s_collector=(void(*)(int,int))tf1_engine_address(TF1_ONP_COLLECTOR);
    s_queue=(int(*)(uint32_t,uint32_t,uint32_t))tf1_engine_address(TF1_ONP_QUEUE);
#ifdef TF1_NATIVE_BATTLE_SUBSCRIPTIONS
    if(target_offset==TF1_ONP_DRAW_MOVE) s_draw=(void(*)(unsigned))tf1_engine_address(TF1_ONP_DRAW_MOVE);
    if(target_offset==TF1_ONP_PLACE)
        s_place=(void(*)(const uint32_t *))tf1_engine_address(TF1_ONP_PLACE);
    if(target_offset==TF1_ONP_BANISH_APPEND) {
        s_banish_append=(void(*)(const uint32_t *,unsigned))tf1_engine_address(TF1_ONP_BANISH_APPEND);
        s_zone_visible=(int(*)(unsigned,unsigned,unsigned))tf1_engine_address(TF1_ONP_ZONE_VISIBILITY);
    }
    if(target_offset==TF1_ONP_HAND_APPEND)
        s_hand_append=(void(*)(unsigned,const uint32_t *))tf1_engine_address(TF1_ONP_HAND_APPEND);
    if(target_offset==TF1_ONP_SET_PLACE)
        s_set_place=(void(*)(unsigned,unsigned,const uint32_t *,unsigned))tf1_engine_address(TF1_ONP_SET_PLACE);
    if(index==TF1_ONP_FIELD_SHUFFLE_INDEX)
        s_field_shuffle_notify=(void(*)(unsigned,unsigned,unsigned,unsigned))tf1_engine_address(target_offset);
    if(target_offset==TF1_ONP_LP_ASSIGNED_CONSUMER)
        s_lp_assigned_consumer=(void(*)(void))tf1_engine_address(target_offset);
    if(target_offset==TF1_ONP_DAMAGE_CANCEL_CONSUMER)
        s_damage_cancel_consumer=(void(*)(void))tf1_engine_address(target_offset);
    if(target_offset==TF1_ONP_LP_GAIN_CONSUMER)
        s_gain_consumer=(void(*)(void))tf1_engine_address(TF1_ONP_LP_GAIN_CONSUMER);
    if(target_offset==TF1_ONP_BATTLE_DAMAGE_CONSUMER)
        s_damage_consumer=(void(*)(void))tf1_engine_address(TF1_ONP_BATTLE_DAMAGE_CONSUMER);
    if(target_offset==TF1_ONP_PAIRED_SPELL_TRAP_MATCHER)
        s_paired_spell_trap_matcher=(int(*)(uint32_t,uint32_t,const Tf1EffectContext *))tf1_engine_address(target_offset);
    if(target_offset==TF1_ONP_SPELL_TRAP_MATCHER)
        s_spell_trap_matcher=(int(*)(uint32_t,uint32_t))tf1_engine_address(target_offset);
    if(target_offset==TF1_ONP_FORCED_QUEUE) s_force_queue=(int(*)(uint32_t,uint32_t))tf1_engine_address(TF1_ONP_FORCED_QUEUE);
    if(target_offset==TF1_ONP_RESOLVER) s_resolver=(int(*)(Tf1EffectContext *,Tf1EffectContext *))tf1_engine_address(TF1_ONP_RESOLVER);
    if(target_offset==TF1_ONP_SELECTOR) s_selector=(int(*)(void))tf1_engine_address(TF1_ONP_SELECTOR);
    if(target_offset==TF1_ONP_SHUFFLE_CONSUMER)
        s_shuffle_consumer=(void(*)(void))tf1_engine_address(TF1_ONP_SHUFFLE_CONSUMER);
    if(target_offset==TF1_ONP_EXCHANGE_CONSUMER)
        s_exchange_consumer=(void(*)(void))tf1_engine_address(TF1_ONP_EXCHANGE_CONSUMER);
    if(target_offset==TF1_ONP_SPECIAL_ALT_NATIVE_STEP)
        s_special_alt_native_step=(int(*)(void))tf1_engine_address(target_offset);
    if(target_offset==TF1_ONP_SPECIAL_NATIVE_STEP)
        s_special_native_step=(int(*)(void))tf1_engine_address(target_offset);
    if(target_offset==TF1_ONP_CHAIN_READ)
        s_chain_read=(int(*)(void *))tf1_engine_address(target_offset);
    if(target_offset==TF1_ONP_CHAIN_RECEIVE)
        s_chain_receive=(int(*)(void))tf1_engine_address(target_offset);
    if(target_offset==TF1_ONP_ATTACK_NEGATED_CONSUMER)
        s_attack_negated_consumer=(void(*)(void))tf1_engine_address(target_offset);
    if(target_offset==TF1_ONP_BATTLE_BUFFER_CONSUMER)
        s_battle_buffer_consumer=(void(*)(void))tf1_engine_address(target_offset);
    if(target_offset==TF1_ONP_BATTLE_RETURN_CONSUMER) {
        s_battle_return_consumer=(void(*)(void))tf1_engine_address(target_offset);
        s_battle_return_lookup=(uint32_t(*)(unsigned))tf1_engine_address(TF1_DUEL_RESOLVE_PHYSICAL_IDENTITY_OFFSET);
    }
    if(target_offset==TF1_ONP_CONTROL_CONSUMER)
        s_control_consumer=(void(*)(void))tf1_engine_address(TF1_ONP_CONTROL_CONSUMER);
    if(target_offset==TF1_ONP_FIELD_CLEAR)
        s_field_clear=(uint32_t(*)(void *))tf1_engine_address(target_offset);
    if(target_offset==TF1_ONP_BANISHED_REMOVE) {
        s_banished_remove=(uint32_t(*)(unsigned,unsigned))tf1_engine_address(target_offset);
        s_zone_visible=(int(*)(unsigned,unsigned,unsigned))tf1_engine_address(TF1_ONP_ZONE_VISIBILITY);
    }
    if(target_offset==TF1_ONP_FUSION_DECK_REMOVE)
        s_fusion_deck_remove=(uint32_t(*)(unsigned,const uint32_t *))tf1_engine_address(target_offset);
    if(target_offset==TF1_ONP_DECK_REMOVE)
        s_deck_remove=(uint32_t(*)(unsigned,const uint32_t *))tf1_engine_address(target_offset);
    if(target_offset==TF1_ONP_HAND_REMOVE)
        s_hand_remove=(uint32_t(*)(unsigned,const uint32_t *))tf1_engine_address(target_offset);
    if(target_offset==TF1_ONP_GRAVEYARD_REMOVE)
        s_graveyard_remove=(uint32_t(*)(unsigned,const uint32_t *))tf1_engine_address(target_offset);
    if(index==TF1_ONP_TOKEN_REMOVED_INDEX) {
        s_token_remove_consumer=(void(*)(void))tf1_engine_address(target_offset);
        s_token_classifier=(int(*)(unsigned))tf1_engine_address(TF1_ONP_TOKEN_CLASSIFIER);
    }
    if(index==TF1_ONP_TOKEN_PLACED_INDEX) {
        s_token_notify=(void(*)(unsigned,unsigned,unsigned,unsigned))tf1_engine_address(target_offset);
        s_token_classifier=(int(*)(unsigned))tf1_engine_address(TF1_ONP_TOKEN_CLASSIFIER);
    }
    if(target_offset==TF1_ONP_ROCKET_PENALTY_CONSUMER)
        s_rocket_penalty_consumer=(void(*)(void))tf1_engine_address(target_offset);
    if(target_offset==TF1_ONP_RELATION_CONSUMER)
        s_relation_consumer=(void(*)(void))tf1_engine_address(TF1_ONP_RELATION_CONSUMER);
    if(target_offset==TF1_ONP_POSITION_CONSUMER)
        s_position_consumer=(void(*)(void))tf1_engine_address(TF1_ONP_POSITION_CONSUMER);
    if(target_offset==TF1_ONP_REVEAL_UPDATE)
        s_reveal_update=(void(*)(unsigned,unsigned,unsigned,unsigned))tf1_engine_address(TF1_ONP_REVEAL_UPDATE);
    if(target_offset==TF1_ONP_PUBLISHER)
        s_publish=(void(*)(unsigned,uint32_t))tf1_engine_address(TF1_ONP_PUBLISHER);
#endif
    site[0]=patched; /* Original delay instruction is not modified. */
#ifndef TF1_HOST_TEST
    sceKernelDcacheWritebackInvalidateAll();sceKernelIcacheInvalidateAll();
#endif
    if(site[0]!=patched || site[1]!=delay) {
        site[0]=original_call;
#ifndef TF1_HOST_TEST
        sceKernelDcacheWritebackInvalidateAll();sceKernelIcacheInvalidateAll();
        sceKernelCpuResumeIntr(irq);
#endif
        return -4;
    }
    s_installed[index]=1u;
#ifndef TF1_HOST_TEST
    sceKernelCpuResumeIntr(irq);
#endif
    return 0;
}
int tf1_onp_install(uintptr_t base,uint32_t size) {
    return tf1_onp_install_one(base,size,0u,TF1_ONP_NORMAL_SITE,TF1_ONP_COLLECTOR,
                              TF1_ONP_COLLECTOR_DELAY,(uintptr_t)&tf1_onp_dispatch);
}
int tf1_onp_install_flip(uintptr_t base,uint32_t size) {
    return tf1_onp_install_one(base,size,1u,TF1_ONP_FLIP_SITE,TF1_ONP_COLLECTOR,
                              TF1_ONP_COLLECTOR_DELAY,(uintptr_t)&tf1_onp_dispatch_flip);
}
int tf1_onp_install_special(uintptr_t base,uint32_t size) {
    return tf1_onp_install_one(base,size,2u,TF1_ONP_SPECIAL_SITE,TF1_ONP_QUEUE,
                              TF1_ONP_SPECIAL_DELAY,(uintptr_t)&tf1_onp_dispatch_special);
}
#ifdef TF1_NATIVE_BATTLE_SUBSCRIPTIONS
int tf1_onp_install_attack(uintptr_t base,uint32_t size) {
    return tf1_onp_install_one(base,size,TF1_ONP_ATTACK_INDEX,TF1_ONP_ATTACK_SITE,
                              TF1_ONP_PUBLISHER,TF1_ONP_ATTACK_DELAY,
                              (uintptr_t)&tf1_onp_dispatch_attack);
}
int tf1_onp_install_damage(uintptr_t base,uint32_t size) {
    return tf1_onp_install_one(base,size,TF1_ONP_DAMAGE_INDEX,TF1_ONP_DAMAGE_SITE,
                              TF1_ONP_PUBLISHER,TF1_ONP_DAMAGE_DELAY,
                              (uintptr_t)&tf1_onp_dispatch_damage);
}
int tf1_onp_install_summon_attempt(uintptr_t base,uint32_t size) {
    if(!s_counts[TF1_ONP_ATTEMPT_INDEX])
        s_counts[TF1_ONP_ATTEMPT_INDEX]=s_counts[TF1_ONP_ATTEMPT_INDEX+1u]+s_counts[TF1_ONP_ATTEMPT_INDEX+2u];
    return tf1_onp_install_one(base,size,TF1_ONP_ATTEMPT_INDEX,TF1_ONP_ATTEMPT_SITE,
                              TF1_ONP_PUBLISHER,UINT32_C(0x8FA5001C),(uintptr_t)&tf1_onp_dispatch_summon_attempt);
}
int tf1_onp_install_chain_receive(uintptr_t base,uint32_t size) {
    int status=tf1_onp_install_one(base,size,TF1_ONP_CHAIN_READ_INDEX,TF1_ONP_CHAIN_READ_SITE,
                                   TF1_ONP_CHAIN_READ,TF1_ONP_CHAIN_READ_DELAY,
                                   (uintptr_t)&tf1_onp_dispatch_chain_read);
    if(status) return status;
    status=tf1_onp_install_one(base,size,TF1_ONP_CHAIN_RECEIVE_INDEX,TF1_ONP_CHAIN_RECEIVE_SITE,
                              TF1_ONP_CHAIN_RECEIVE,0u,(uintptr_t)&tf1_onp_dispatch_chain_receive);
    if(status) {
#ifndef TF1_HOST_TEST
        unsigned irq=sceKernelCpuSuspendIntr();
#endif
        *(volatile uint32_t*)(base+TF1_ONP_CHAIN_READ_SITE)=UINT32_C(0x0C000000) |
            (((uint32_t)(base+TF1_ONP_CHAIN_READ)>>2)&UINT32_C(0x03FFFFFF));
        s_installed[TF1_ONP_CHAIN_READ_INDEX]=0;
        s_chain_read=0;
#ifndef TF1_HOST_TEST
        sceKernelDcacheWritebackInvalidateAll();sceKernelIcacheInvalidateAll();
        sceKernelCpuResumeIntr(irq);
#endif
    }
    return status;
}
int tf1_onp_install_chain_replay(uintptr_t base,uint32_t size) {
    return tf1_onp_install_one(base,size,TF1_ONP_CHAIN_REPLAY_INDEX,TF1_ONP_CHAIN_REPLAY_SITE,
                              TF1_ONP_RESOLVER,TF1_ONP_CHAIN_REPLAY_DELAY,
                              (uintptr_t)&tf1_onp_dispatch_chain_replay);
}
int tf1_onp_install_fusion_materials(uintptr_t base,uint32_t size,uint32_t image_size) {
    if(image_size<TF1_ONP_ACTIVE_PHASE+sizeof(uint32_t)) return -1;
    return tf1_onp_install_one(base,size,TF1_ONP_FUSION_MATERIALS_INDEX,0xCDDCCu,0xCBCB4u,0u,
                              (uintptr_t)&tf1_onp_dispatch_fusion_materials);
}
int tf1_onp_install_copied_spell_resolution(uintptr_t base,uint32_t size) {
    return tf1_onp_install_one(base,size,TF1_ONP_COPIED_SPELL_INDEX,0x9BFECu,
                              TF1_ONP_RESOLVER,UINT32_C(0xA4820000),
                              (uintptr_t)&tf1_onp_dispatch_copied_spell_resolution);
}
int tf1_onp_install_chain_resolution(uintptr_t base,uint32_t size) {
    return tf1_onp_install_one(base,size,TF1_ONP_CHAIN_RESOLUTION_INDEX,TF1_ONP_CHAIN_RESOLUTION_SITE,
                              TF1_ONP_RESOLVER,0x02202821u,(uintptr_t)&tf1_onp_dispatch_chain_resolution);
}
int tf1_onp_install_main_end(uintptr_t base,uint32_t size) {
    return tf1_onp_install_one(base,size,TF1_ONP_MAIN_END_INDEX,TF1_ONP_MAIN_END_SITE,
                              TF1_ONP_PUBLISHER,0x00002821u,(uintptr_t)&tf1_onp_dispatch_main_end);
}
int tf1_onp_install_main_end_alt(uintptr_t base,uint32_t size) {
    return tf1_onp_install_one(base,size,TF1_ONP_MAIN_END_ALT_INDEX,TF1_ONP_MAIN_END_ALT_SITE,
                              TF1_ONP_PUBLISHER,0u,(uintptr_t)&tf1_onp_dispatch_main_end_alt);
}
int tf1_onp_install_main_final(uintptr_t base,uint32_t size) {
    return tf1_onp_install_one(base,size,TF1_ONP_MAIN_FINAL_INDEX,TF1_ONP_MAIN_FINAL_SITE,
                              TF1_ONP_PUBLISHER,0x00002821u,(uintptr_t)&tf1_onp_dispatch_main_final);
}
int tf1_onp_install_card_reveal(uintptr_t base,uint32_t size) {
    return tf1_onp_install_one(base,size,TF1_ONP_CARD_REVEAL_INDEX,TF1_ONP_CARD_REVEAL_SITE,
                              TF1_ONP_CARD_REVEAL_CONSUMER,0u,(uintptr_t)&tf1_onp_dispatch_card_reveal);
}
int tf1_onp_install_deck_graveyard_exchange(uintptr_t base,uint32_t size,uint32_t image_size) {
    if(image_size<TF1_DUEL_PLAYER_STATE_OFFSET+2u*TF1_DUEL_PLAYER_STATE_STRIDE) return -1;
    return tf1_onp_install_one(base,size,TF1_ONP_DECK_GRAVEYARD_INDEX,TF1_ONP_DECK_GRAVEYARD_SITE,
                              TF1_ONP_DECK_GRAVEYARD_CONSUMER,0u,(uintptr_t)&tf1_onp_dispatch_deck_graveyard);
}
int tf1_onp_install_exchange(uintptr_t base,uint32_t size) {
    return tf1_onp_install_one(base,size,TF1_ONP_EXCHANGE_INDEX,TF1_ONP_EXCHANGE_SITE,
                              TF1_ONP_EXCHANGE_CONSUMER,0u,(uintptr_t)&tf1_onp_dispatch_exchange);
}
int tf1_onp_install_attack_negated(uintptr_t base,uint32_t size) {
    return tf1_onp_install_one(base,size,TF1_ONP_ATTACK_NEGATED_INDEX,TF1_ONP_ATTACK_NEGATED_SITE,
                              TF1_ONP_ATTACK_NEGATED_CONSUMER,0u,(uintptr_t)&tf1_onp_dispatch_attack_negated);
}
int tf1_onp_install_battle_buffer(uintptr_t base,uint32_t size) {
    return tf1_onp_install_one(base,size,TF1_ONP_BATTLE_BUFFER_INDEX,TF1_ONP_BATTLE_BUFFER_SITE,
                              TF1_ONP_BATTLE_BUFFER_CONSUMER,0u,(uintptr_t)&tf1_onp_dispatch_battle_buffer);
}
int tf1_onp_install_battle_return(uintptr_t base,uint32_t size) {
    if(size<=TF1_DUEL_RESOLVE_PHYSICAL_IDENTITY_OFFSET+4u) return -1;
    return tf1_onp_install_one(base,size,TF1_ONP_BATTLE_RETURN_INDEX,TF1_ONP_BATTLE_RETURN_SITE,
                              TF1_ONP_BATTLE_RETURN_CONSUMER,0u,(uintptr_t)&tf1_onp_dispatch_battle_return);
}
int tf1_onp_install_control(uintptr_t base,uint32_t size) {
    return tf1_onp_install_one(base,size,TF1_ONP_CONTROL_INDEX,TF1_ONP_CONTROL_SITE,
                              TF1_ONP_CONTROL_CONSUMER,0u,(uintptr_t)&tf1_onp_dispatch_control);
}
int tf1_onp_install_proxy(uintptr_t base,uint32_t size) {
    return tf1_onp_install_one(base,size,TF1_ONP_PROXY_INDEX,TF1_ONP_PROXY_SITE,
                              TF1_ONP_QUEUE,0x00003021u,(uintptr_t)&tf1_onp_dispatch_proxy);
}
unsigned tf1_onp_install_off_field_effect_requests(uintptr_t base,uint32_t size) {
    static const uint32_t sites[]={0x1C61Cu,0x1CB1Cu,0x1CBC8u,0x2FF14u};
    static const uint32_t delays[]={0x2405000Cu,0x2405000Du,0x2405000Eu,0x02023821u};
    unsigned installed=0;
    for(unsigned i=0;i<sizeof(sites)/sizeof(sites[0]);++i) {
        if(tf1_onp_install_one(base,size,TF1_ONP_OFF_FIELD_EFFECT_INDEX,sites[i],
                               TF1_ONP_OFF_FIELD_EFFECT_DISPATCH,delays[i],
                               (uintptr_t)&tf1_onp_dispatch_off_field_effect)==0)
            installed|=1u<<i;
    }
    return installed;
}
unsigned tf1_onp_install_hand_effect_requests(uintptr_t base,uint32_t size) {
    unsigned installed=0;
    if(tf1_onp_install_one(base,size,TF1_ONP_HAND_EFFECT_INDEX,0x2FC5Cu,
                           TF1_ONP_SPELL_TRAP_MATCHER,0x00832025u,
                           (uintptr_t)&tf1_onp_dispatch_hand_effect_request)==0)
        installed|=1u;
    if(tf1_onp_install_one(base,size,TF1_ONP_PAIRED_HAND_EFFECT_INDEX,0x2FC24u,
                           TF1_ONP_PAIRED_SPELL_TRAP_MATCHER,0x00832025u,
                           (uintptr_t)&tf1_onp_dispatch_paired_hand_effect_request)==0)
        installed|=2u;
    return installed;
}
unsigned tf1_onp_install_alt_spell_trap_requests(uintptr_t base,uint32_t size) {
    unsigned installed=0;
    if(tf1_onp_install_one(base,size,TF1_ONP_ALT_SPELL_TRAP_INDEX,
                           TF1_ONP_ALT_SPELL_TRAP_SITE,TF1_ONP_SPELL_TRAP_MATCHER,
                           0x00642025u,(uintptr_t)&tf1_onp_dispatch_alt_spell_trap_request)==0)
        installed|=1u;
    if(tf1_onp_install_one(base,size,TF1_ONP_ALT_PAIRED_SPELL_TRAP_INDEX,
                           TF1_ONP_ALT_PAIRED_SPELL_TRAP_SITE,TF1_ONP_PAIRED_SPELL_TRAP_MATCHER,
                           0x00642025u,(uintptr_t)&tf1_onp_dispatch_alt_paired_spell_trap_request)==0)
        installed|=2u;
    return installed;
}
int tf1_onp_install_paired_spell_trap_request(uintptr_t base,uint32_t size) {
    return tf1_onp_install_one(base,size,TF1_ONP_PAIRED_SPELL_TRAP_INDEX,
                              TF1_ONP_PAIRED_SPELL_TRAP_SITE,TF1_ONP_PAIRED_SPELL_TRAP_MATCHER,
                              0x00642025u,(uintptr_t)&tf1_onp_dispatch_paired_spell_trap_request);
}
int tf1_onp_install_spell_trap_request(uintptr_t base,uint32_t size) {
    return tf1_onp_install_one(base,size,TF1_ONP_SPELL_TRAP_REQUEST_INDEX,
                              TF1_ONP_SPELL_TRAP_REQUEST_SITE,TF1_ONP_SPELL_TRAP_MATCHER,
                              0x00642025u,(uintptr_t)&tf1_onp_dispatch_spell_trap_request);
}
int tf1_onp_install_forced_activation(uintptr_t base,uint32_t size) {
    return tf1_onp_install_one(base,size,TF1_ONP_FORCED_INDEX,TF1_ONP_FORCED_SITE,
                              TF1_ONP_FORCED_QUEUE,0x00822025u,(uintptr_t)&tf1_onp_dispatch_forced_activation);
}
unsigned tf1_onp_install_battle_reveal(uintptr_t base,uint32_t size) {
    static const unsigned sites[]={0x36BACu,0x36D30u,0x36F6Cu};
    unsigned installed=0;
    for(unsigned i=0;i<sizeof(sites)/sizeof(sites[0]);++i) {
        if(tf1_onp_install_one(base,size,TF1_ONP_BATTLE_REVEAL_INDEX+i,sites[i],
                               TF1_ONP_QUEUE,0x00003021u,(uintptr_t)&tf1_onp_dispatch_battle_reveal)==0)
            installed|=1u<<i;
    }
    return installed;
}
int tf1_onp_install_special_result_step(uintptr_t base,uint32_t size) {
    if(!s_installed[TF1_ONP_MONSTER_SET_INDEX] || !s_counts[2]) return 1;
    return tf1_onp_install_one(base,size,TF1_ONP_SPECIAL_RESULT_ROUTE_INDEX,
                              TF1_ONP_SPECIAL_RESULT_ROUTE_SITE,TF1_ONP_SPECIAL_NATIVE_STEP,
                              0u,(uintptr_t)&tf1_onp_dispatch_special_result_step);
}
unsigned tf1_onp_install_spell_summon_origins(uintptr_t base,uint32_t size) {
    if(!s_installed[TF1_ONP_VALKYRION_SUMMON_INDEX] || !s_installed[TF1_ONP_SPECIAL_RESULT_ROUTE_INDEX]) return 0u;
    int submit=tf1_onp_install_one(base,size,TF1_ONP_SPECIAL_SUBMIT_INDEX,0x21BB8u,0x213DCu,0u,
                                   (uintptr_t)&tf1_onp_dispatch_special_submit);
    if(submit!=0 && submit!=-10) return 1u;
    int ritual=tf1_onp_install_one(base,size,TF1_ONP_RITUAL_SUMMON_INDEX,0xACC34u,0x21BE4u,
                                   UINT32_C(0x24450120),(uintptr_t)&tf1_onp_dispatch_ritual_summon);
    int fusion=tf1_onp_install_one(base,size,TF1_ONP_FUSION_SUMMON_INDEX,0xA1934u,0x21BE4u,
                                   UINT32_C(0x24450620),(uintptr_t)&tf1_onp_dispatch_fusion_summon);
    int revival=tf1_onp_install_one(base,size,TF1_ONP_REVIVAL_SUMMON_INDEX,0x84C70u,0x219D8u,
                                    UINT32_C(0x24080020),(uintptr_t)&tf1_onp_dispatch_return_summon);
    int deck=tf1_onp_install_one(base,size,TF1_ONP_DECK_SUMMON_INDEX,0x82A34u,0x219D8u,
                                  UINT32_C(0x244503A0),(uintptr_t)&tf1_onp_dispatch_giant_germ);
    int deck_alt=tf1_onp_install_one(base,size,TF1_ONP_DECK_SUMMON_ALT_INDEX,0x82A84u,0x219D8u,
                                     UINT32_C(0x244503A0),(uintptr_t)&tf1_onp_dispatch_giant_germ);
    int future_fusion=tf1_onp_install_one(base,size,TF1_ONP_FUTURE_FUSION_SUMMON_INDEX,0xA2C9Cu,0x21BE4u,
                                           UINT32_C(0x34470001),(uintptr_t)&tf1_onp_dispatch_fusion_summon);
    int defusion=tf1_onp_install_one(base,size,TF1_ONP_DEFUSION_SUMMON_INDEX,0x876A8u,0x21BE4u,
                                      UINT32_C(0x24070020),(uintptr_t)&tf1_onp_dispatch_defusion);
    return ((ritual!=0 && ritual!=-10) ? 2u : 0u) |
           ((fusion!=0 && fusion!=-10) ? 4u : 0u) |
           ((revival!=0 && revival!=-10) ? 8u : 0u) |
           ((deck!=0 && deck!=-10) ? 16u : 0u) |
           ((deck_alt!=0 && deck_alt!=-10) ? 32u : 0u) |
           ((future_fusion!=0 && future_fusion!=-10) ? 64u : 0u) |
           ((defusion!=0 && defusion!=-10) ? 128u : 0u);
}
int tf1_onp_install_valkyrion_summon(uintptr_t base,uint32_t size,uint32_t image_size) {
    if(image_size<=0x10D0BCu) return -1;
    return tf1_onp_install_one(base,size,TF1_ONP_VALKYRION_SUMMON_INDEX,0x48320u,0x20530u,0u,
                              (uintptr_t)&tf1_onp_dispatch_valkyrion_summon);
}
int tf1_onp_install_special_alt_step(uintptr_t base,uint32_t size) {
    if(!s_installed[TF1_ONP_MONSTER_SET_INDEX] ||
       !(s_counts[2] || s_counts[TF1_ONP_VALKYRION_SUMMON_INDEX])) return 1;
    return tf1_onp_install_one(base,size,TF1_ONP_SPECIAL_ALT_ROUTE_INDEX,
                              TF1_ONP_SPECIAL_ALT_ROUTE_SITE,TF1_ONP_SPECIAL_ALT_NATIVE_STEP,
                              0u,(uintptr_t)&tf1_onp_dispatch_special_alt_result_step);
}
int tf1_onp_install_monster_set(uintptr_t base,uint32_t size) {
    return tf1_onp_install_one(base,size,TF1_ONP_MONSTER_SET_INDEX,TF1_ONP_MONSTER_SET_SITE,
                              TF1_ONP_PUBLISHER,0x3284FFFFu,(uintptr_t)&tf1_onp_dispatch_monster_set);
}
unsigned tf1_onp_install_deck_arrival(uintptr_t base,uint32_t size) {
    unsigned installed=0;
    if(tf1_onp_install_one(base,size,TF1_ONP_DECK_FRONT_INDEX,0xE0868u,0xDF624u,0u,
                          (uintptr_t)&tf1_onp_dispatch_deck_front)==0) installed|=1u;
    if(tf1_onp_install_one(base,size,TF1_ONP_DECK_BACK_INDEX,0xE0858u,0xDF6CCu,0x02002821u,
                          (uintptr_t)&tf1_onp_dispatch_deck_back)==0) installed|=2u;
    if(tf1_onp_install_one(base,size,TF1_ONP_FUSION_DECK_INDEX,0xE0840u,0xDF730u,0x02002821u,
                          (uintptr_t)&tf1_onp_dispatch_fusion_deck)==0) installed|=4u;
    if(tf1_onp_install_one(base,size,TF1_ONP_DECK_CREATE_INDEX,0xD4C58u,0xDF624u,0x27A50028u,
                          (uintptr_t)&tf1_onp_dispatch_deck_create)==0) installed|=8u;
    if(tf1_onp_install_one(base,size,TF1_ONP_FUSION_CREATE_INDEX,0xD4C48u,0xDF730u,0x27A50028u,
                          (uintptr_t)&tf1_onp_dispatch_fusion_create)==0) installed|=16u;
    if(tf1_onp_install_one(base,size,TF1_ONP_FUSION_REDIRECT_INDEX,0xE9E9Cu,0xDF730u,0x000227C2u,
                          (uintptr_t)&tf1_onp_dispatch_fusion_redirect)==0) installed|=32u;
    if(tf1_onp_install_one(base,size,TF1_ONP_DECK_REORDER_FRONT_INDEX,0xD5778u,0xDF624u,0x27A5001Cu,
                          (uintptr_t)&tf1_onp_dispatch_deck_reorder_front)==0) installed|=64u;
    if(tf1_onp_install_one(base,size,TF1_ONP_DECK_REORDER_BACK_INDEX,0xD5768u,0xDF6CCu,0x27A5001Cu,
                          (uintptr_t)&tf1_onp_dispatch_deck_reorder_back)==0) installed|=128u;
    return installed;
}
int tf1_onp_install_hand_visibility(uintptr_t base,uint32_t size) {
    return tf1_onp_install_one(base,size,TF1_ONP_HAND_VISIBILITY_INDEX,TF1_ONP_HAND_VISIBILITY_SITE,
                              TF1_ONP_HAND_VISIBILITY_CONSUMER,0u,(uintptr_t)&tf1_onp_dispatch_hand_visibility);
}
int tf1_onp_install_hand_shuffle(uintptr_t base,uint32_t size) {
    return tf1_onp_install_one(base,size,TF1_ONP_HAND_SHUFFLE_INDEX,TF1_ONP_HAND_SHUFFLE_SITE,
                              TF1_ONP_HAND_SHUFFLE_CONSUMER,0x02002021u,(uintptr_t)&tf1_onp_dispatch_hand_shuffle);
}
int tf1_onp_install_turn_change(uintptr_t base,uint32_t size) {
    return tf1_onp_install_one(base,size,TF1_ONP_TURN_CHANGE_INDEX,TF1_ONP_TURN_CHANGE_SITE,
                              TF1_ONP_TURN_CHANGE_CONSUMER,0u,(uintptr_t)&tf1_onp_dispatch_turn_change);
}
int tf1_onp_install_battle_start(uintptr_t base,uint32_t size) {
    return tf1_onp_install_one(base,size,TF1_ONP_BATTLE_START_INDEX,TF1_ONP_BATTLE_START_SITE,
                              TF1_ONP_BATTLE_START_CONSUMER,0u,(uintptr_t)&tf1_onp_dispatch_battle_start);
}
unsigned tf1_onp_install_main_starts(uintptr_t base,uint32_t size) {
    unsigned installed=0;
    if(tf1_onp_install_one(base,size,TF1_ONP_MAIN1_START_INDEX,0xCD9DCu,0xD5AFCu,0u,
                          (uintptr_t)&tf1_onp_dispatch_main1_start)==0) installed|=1u;
    if(tf1_onp_install_one(base,size,TF1_ONP_MAIN2_START_INDEX,0xCD9FCu,0xD5B0Cu,0u,
                          (uintptr_t)&tf1_onp_dispatch_main2_start)==0) installed|=2u;
    return installed;
}
int tf1_onp_install_end_start(uintptr_t base,uint32_t size) {
    return tf1_onp_install_one(base,size,TF1_ONP_END_START_INDEX,0xCDA0Cu,0xD5B14u,0u,
                              (uintptr_t)&tf1_onp_dispatch_end_start);
}
unsigned tf1_onp_install_initial_phase_starts(uintptr_t base,uint32_t size) {
    unsigned installed=0;
    if(tf1_onp_install_one(base,size,TF1_ONP_DRAW_START_INDEX,0xCD9BCu,0xD5AECu,0u,
                          (uintptr_t)&tf1_onp_dispatch_draw_start)==0) installed|=1u;
    if(tf1_onp_install_one(base,size,TF1_ONP_STANDBY_START_INDEX,0xCD9CCu,0xD5AF4u,0u,
                          (uintptr_t)&tf1_onp_dispatch_standby_start)==0) installed|=2u;
    return installed;
}
int tf1_onp_install_battle_skip(uintptr_t base,uint32_t size) {
    return tf1_onp_install_one(base,size,TF1_ONP_BATTLE_SKIP_INDEX,0x3E658u,0x3A760u,0u,
                              (uintptr_t)&tf1_onp_dispatch_battle_skip);
}
int tf1_onp_install_battle_skip_alt(uintptr_t base,uint32_t size) {
    return tf1_onp_install_one(base,size,TF1_ONP_BATTLE_SKIP_ALT_INDEX,0x119Cu,0x3A760u,0u,
                              (uintptr_t)&tf1_onp_dispatch_battle_skip_alt);
}
int tf1_onp_install_battle_skip_stage(uintptr_t base,uint32_t size) {
    return tf1_onp_install_one(base,size,TF1_ONP_BATTLE_SKIP_STAGE_INDEX,0x3EC4Cu,0x3A760u,0x02002021u,
                              (uintptr_t)&tf1_onp_dispatch_battle_skip_stage);
}
static int tf1_onp_install_phase_entry(uintptr_t base,uint32_t text_size,uint32_t image_size,
                                       unsigned index,unsigned slot_offset,unsigned target_offset,
                                       uintptr_t hook) {
    if(s_installed[index]) return -10;
    if(!s_counts[index] &&
       !(index==TF1_ONP_STANDBY_SKIP_INDEX && s_counts[TF1_ONP_STANDBY_END_INDEX]) &&
       !(index==TF1_ONP_END_SKIP_INDEX && s_counts[TF1_ONP_END_PHASE_END_INDEX]) &&
       !(index==TF1_ONP_MAIN1_SKIP_INDEX && s_counts[TF1_ONP_MAIN_SEQUENCE_END_INDEX])) return 1;
    if(!base || (base&3u) || base>UINTPTR_MAX-image_size || image_size<slot_offset+4u ||
       image_size<TF1_ONP_PHASE_SUBSTAGE+4u ||
       text_size<target_offset+4u || text_size<TF1_ONP_QUEUE+4u)
        return -1;
    volatile uint32_t *slot=(volatile uint32_t*)(base+slot_offset);
    uint32_t original=(uint32_t)(base+target_offset);
#ifndef TF1_HOST_TEST
    unsigned irq=sceKernelCpuSuspendIntr();
#endif
    int status=-3;
    if(*slot==original) {
        s_queue=(int(*)(uint32_t,uint32_t,uint32_t))(base+TF1_ONP_QUEUE);
        *slot=(uint32_t)hook;
        s_installed[index]=1u;
        status=0;
#ifndef TF1_HOST_TEST
        sceKernelDcacheWritebackInvalidateAll();
#endif
    }
#ifndef TF1_HOST_TEST
    sceKernelCpuResumeIntr(irq);
#endif
    return status;
}
int tf1_onp_install_turn_skip_clear(uintptr_t base,uint32_t size) {
    return tf1_onp_install_one(base,size,TF1_ONP_TURN_SKIP_CLEAR_INDEX,TF1_ONP_TURN_SKIP_CLEAR_SITE,
                              TF1_ONP_TURN_SKIP_CLEAR_CONSUMER,0u,(uintptr_t)&tf1_onp_dispatch_turn_skip_clear);
}
int tf1_onp_install_turn_skip(uintptr_t base,uint32_t size) {
    return tf1_onp_install_one(base,size,TF1_ONP_TURN_SKIP_INDEX,TF1_ONP_TURN_SKIP_SITE,
                              TF1_ONP_TURN_SKIP_CONSUMER,0u,(uintptr_t)&tf1_onp_dispatch_turn_skip);
}
int tf1_onp_install_end_skip(uintptr_t base,uint32_t text_size,uint32_t image_size) {
    return tf1_onp_install_phase_entry(base,text_size,image_size,TF1_ONP_END_SKIP_INDEX,
        TF1_ONP_END_DISPATCH_SLOT,TF1_ONP_END_DISPATCH_TARGET,(uintptr_t)tf1_onp_dispatch_end_skip);
}
int tf1_onp_install_battle_cleanup(uintptr_t base,uint32_t text_size,uint32_t image_size) {
    if(image_size<TF1_ONP_BATTLE_CLEANUP_SUBSTAGE+4u) return -1;
    return tf1_onp_install_phase_entry(base,text_size,image_size,TF1_ONP_BATTLE_CLEANUP_INDEX,
        TF1_ONP_BATTLE_CLEANUP_ENTRY,TF1_ONP_BATTLE_CLEANUP_TARGET,
        (uintptr_t)tf1_onp_dispatch_battle_cleanup);
}
int tf1_onp_install_main1_skip(uintptr_t base,uint32_t text_size,uint32_t image_size) {
    return tf1_onp_install_phase_entry(base,text_size,image_size,TF1_ONP_MAIN1_SKIP_INDEX,
        TF1_ONP_MAIN1_DISPATCH_SLOT,TF1_ONP_MAIN1_DISPATCH_TARGET,(uintptr_t)tf1_onp_dispatch_main1_skip);
}
int tf1_onp_install_draw_end(uintptr_t base,uint32_t text_size,uint32_t image_size) {
    return tf1_onp_install_phase_entry(base,text_size,image_size,TF1_ONP_DRAW_END_INDEX,
        TF1_ONP_DRAW_DISPATCH_SLOT,TF1_ONP_DRAW_DISPATCH_TARGET,(uintptr_t)tf1_onp_dispatch_draw_end);
}
int tf1_onp_install_standby_skip(uintptr_t base,uint32_t text_size,uint32_t image_size) {
    return tf1_onp_install_phase_entry(base,text_size,image_size,TF1_ONP_STANDBY_SKIP_INDEX,
        TF1_ONP_STANDBY_DISPATCH_SLOT,TF1_ONP_STANDBY_DISPATCH_TARGET,(uintptr_t)tf1_onp_dispatch_standby_skip);
}
int tf1_onp_install_draw_skip(uintptr_t base,uint32_t size) {
    return tf1_onp_install_one(base,size,TF1_ONP_DRAW_SKIP_INDEX,TF1_ONP_DRAW_SKIP_SITE,
                              TF1_ONP_DRAW_SKIP_CLEAR,0x00003021u,(uintptr_t)&tf1_onp_dispatch_draw_skip);
}
int tf1_onp_install_draw_phase(uintptr_t base,uint32_t size) {
    return tf1_onp_install_one(base,size,TF1_ONP_DRAW_PHASE_INDEX,TF1_ONP_DRAW_PHASE_SITE,
                              TF1_ONP_PUBLISHER,0x00002821u,(uintptr_t)&tf1_onp_dispatch_draw_phase);
}
int tf1_onp_install_chain_window(uintptr_t base,uint32_t size) {
    return tf1_onp_install_one(base,size,TF1_ONP_CHAIN_WINDOW_INDEX,TF1_ONP_CHAIN_WINDOW_SITE,
                              TF1_ONP_SELECTOR,0u,(uintptr_t)&tf1_onp_dispatch_chain_link);
}
int tf1_onp_install_chain_link(uintptr_t base,uint32_t size) {
    return tf1_onp_install_one(base,size,TF1_ONP_CHAIN_LINK_INDEX,TF1_ONP_CHAIN_LINK_SITE,
                              TF1_ONP_SELECTOR,0u,(uintptr_t)&tf1_onp_dispatch_chain_link);
}
int tf1_onp_install_shuffle(uintptr_t base,uint32_t size) {
    return tf1_onp_install_one(base,size,TF1_ONP_SHUFFLE_INDEX,TF1_ONP_SHUFFLE_SITE,
                              TF1_ONP_SHUFFLE_CONSUMER,0u,(uintptr_t)&tf1_onp_dispatch_shuffle);
}
int tf1_onp_install_pending_damage(uintptr_t base,uint32_t size) {
    return tf1_onp_install_one(base,size,TF1_ONP_PENDING_DAMAGE_INDEX,TF1_ONP_PENDING_DAMAGE_SITE,
                              TF1_ONP_PUBLISHER,UINT32_C(0x2404000E),(uintptr_t)&tf1_onp_dispatch_pending_damage);
}
int tf1_onp_install_calculation(uintptr_t base,uint32_t size) {
    return tf1_onp_install_one(base,size,TF1_ONP_CALC_INDEX,TF1_ONP_CALC_SITE,
                              TF1_ONP_PUBLISHER,UINT32_C(0x2404000D),(uintptr_t)&tf1_onp_dispatch_calculation);
}
int tf1_onp_install_battle_step(uintptr_t base,uint32_t size) {
    return tf1_onp_install_one(base,size,TF1_ONP_BATTLE_STEP_INDEX,TF1_ONP_BATTLE_STEP_SITE,
                              TF1_ONP_PUBLISHER,UINT32_C(0x00002821),(uintptr_t)&tf1_onp_dispatch_battle_step);
}
int tf1_onp_install_graveyard_departure(uintptr_t base,uint32_t size,uint32_t image_size) {
    if(image_size<TF1_DUEL_PLAYER_STATE_OFFSET+2u*TF1_DUEL_PLAYER_STATE_STRIDE) return -1;
    return tf1_onp_install_one(base,size,TF1_ONP_GRAVEYARD_DEPARTURE_INDEX,
                              TF1_ONP_GRAVEYARD_DEPARTURE_SITE,TF1_ONP_GRAVEYARD_REMOVE,
                              UINT32_C(0x02002821),(uintptr_t)&tf1_onp_dispatch_graveyard_departure);
}
int tf1_onp_install_draw_deck_pop(uintptr_t base,uint32_t size,uint32_t image_size) {
    if(image_size<TF1_DUEL_PLAYER_STATE_OFFSET+2u*TF1_DUEL_PLAYER_STATE_STRIDE) return -1;
    return tf1_onp_install_one(base,size,TF1_ONP_DRAW_DECK_POP_INDEX,
                              TF1_ONP_DRAW_DECK_POP_SITE,TF1_ONP_DRAW_DECK_POP,
                              UINT32_C(0x27A6001C),(uintptr_t)&tf1_onp_dispatch_draw_deck_pop);
}
int tf1_onp_install_deck_departure(uintptr_t base,uint32_t size,uint32_t image_size) {
    if(image_size<TF1_DUEL_PLAYER_STATE_OFFSET+2u*TF1_DUEL_PLAYER_STATE_STRIDE) return -1;
    return tf1_onp_install_one(base,size,TF1_ONP_DECK_DEPARTURE_INDEX,
                              TF1_ONP_DECK_REMOVE_SITE,TF1_ONP_DECK_REMOVE,
                              UINT32_C(0x02002821),(uintptr_t)&tf1_onp_dispatch_deck_departure);
}
unsigned tf1_onp_install_valkyrion_tribute_origin(uintptr_t base,uint32_t size,uint32_t image_size) {
    int field=tf1_onp_install_one(base,size,TF1_ONP_VALKYRION_FIELD_INDEX,0x28530u,0xCA7FCu,
                                  UINT32_C(0x30440001),(uintptr_t)&tf1_onp_dispatch_valkyrion_field_origin);
    int hand=image_size<TF1_DUEL_PLAYER_STATE_OFFSET+2u*TF1_DUEL_PLAYER_STATE_STRIDE ? -1 :
        tf1_onp_install_one(base,size,TF1_ONP_VALKYRION_HAND_INDEX,0x28504u,0xC38D8u,
                             UINT32_C(0x00003021),(uintptr_t)&tf1_onp_dispatch_valkyrion_hand_origin);
    return (unsigned)(field<0 && field!=-10) | ((unsigned)(hand<0 && hand!=-10)<<1);
}
unsigned tf1_onp_install_ritual_tribute_origin(uintptr_t base,uint32_t size,uint32_t image_size) {
    int field=tf1_onp_install_one(base,size,TF1_ONP_RITUAL_FIELD_INDEX,0xACBCCu,0xCA898u,
                                  UINT32_C(0x02402821),(uintptr_t)&tf1_onp_dispatch_ritual_field_origin);
    int hand=image_size<TF1_DUEL_PLAYER_STATE_OFFSET+2u*TF1_DUEL_PLAYER_STATE_STRIDE ? -1 :
        tf1_onp_install_one(base,size,TF1_ONP_RITUAL_HAND_INDEX,0xACBACu,0xC38D8u,
                             UINT32_C(0x24060001),(uintptr_t)&tf1_onp_dispatch_ritual_hand_origin);
    return (unsigned)(field<0 && field!=-10) | ((unsigned)(hand<0 && hand!=-10)<<1);
}
int tf1_onp_install_normal_tribute_origin(uintptr_t base,uint32_t size) {
    return tf1_onp_install_one(base,size,TF1_ONP_TRIBUTE_NORMAL_ORIGIN_INDEX,0x1DBCCu,0xCA7FCu,
                              UINT32_C(0x30440001),(uintptr_t)&tf1_onp_dispatch_normal_tribute_origin);
}
int tf1_onp_install_tribute_clear(uintptr_t base,uint32_t size,uint32_t image_size) {
    if(image_size<0x111CF8u) return -1;
    return tf1_onp_install_one(base,size,TF1_ONP_TRIBUTE_CLEAR_INDEX,0xD35D4u,0xE0650u,
                              UINT32_C(0x00023602),(uintptr_t)&tf1_onp_dispatch_tribute_clear);
}
int tf1_onp_install_tribute_promotion(uintptr_t base,uint32_t size,uint32_t image_size) {
    if(image_size<0x111CF8u) return -1;
    return tf1_onp_install_one(base,size,TF1_ONP_TRIBUTE_COMMIT_INDEX,0xCE124u,0xF7650u,
                              UINT32_C(0x24060008),(uintptr_t)&tf1_onp_dispatch_tribute_promotion);
}
int tf1_onp_install_hand_tribute_request(uintptr_t base,uint32_t size,uint32_t image_size) {
    if(image_size<TF1_DUEL_PLAYER_STATE_OFFSET+2u*TF1_DUEL_PLAYER_STATE_STRIDE) return -1;
    return tf1_onp_install_one(base,size,TF1_ONP_HAND_TRIBUTE_REQUEST_INDEX,0xC3350u,
                              TF1_ONP_COMMAND_INSERT,UINT32_C(0x304701FF),
                              (uintptr_t)&tf1_onp_dispatch_hand_tribute_request);
}
int tf1_onp_install_tribute_request(uintptr_t base,uint32_t size,uint32_t image_size) {
    if(image_size<TF1_ONP_COMMAND_COUNT+4u) return -1;
    return tf1_onp_install_one(base,size,TF1_ONP_TRIBUTE_REQUEST_INDEX,0xC9AC0u,
                              TF1_ONP_COMMAND_INSERT,UINT32_C(0x304701FF),
                              (uintptr_t)&tf1_onp_dispatch_tribute_request);
}
unsigned tf1_onp_install_draw_request(uintptr_t base,uint32_t size,uint32_t image_size) {
    static const struct { unsigned index,site; } sites[]={
        {TF1_ONP_DRAW_REQUEST_INDEX,TF1_ONP_DRAW_REQUEST_SITE},
        {TF1_ONP_DRAW_OPENING_FIRST_INDEX,0x46F2Cu},
        {TF1_ONP_DRAW_OPENING_SECOND_INDEX,0x46F7Cu},
        {TF1_ONP_DRAW_FIXED_FIRST_INDEX,0x45E8Cu},
        {TF1_ONP_DRAW_FIXED_SECOND_INDEX,0x45EC0u}
    };
    if(image_size<TF1_ONP_COMMAND_COUNT+4u) return (1u<<(sizeof(sites)/sizeof(sites[0])))-1u;
    unsigned failures=0;
    for(unsigned i=0;i<sizeof(sites)/sizeof(sites[0]);++i) {
        int result=tf1_onp_install_one(base,size,sites[i].index,sites[i].site,
                                      TF1_ONP_COMMAND_INSERT,UINT32_C(0x00003821),
                                      (uintptr_t)&tf1_onp_dispatch_draw_request);
        if(result<0 && result!=-10) failures|=1u<<i;
    }
    return failures;
}
unsigned tf1_onp_install_counters_cleared_on_set(uintptr_t base,uint32_t size,uint32_t image_size) {
    if(image_size<TF1_DUEL_PLAYER_STATE_OFFSET+TF1_ONP_FIELD_RECORD_POOL+
                  TF1_ONP_FIELD_RECORD_COUNT*8u) return 3u;
    int primary=tf1_onp_install_one(base,size,TF1_ONP_COUNTERS_CLEARED_INDEX,0xD107Cu,
                    TF1_ONP_FACE_DOWN_CLEANUP,UINT32_C(0x02002821),
                    (uintptr_t)&tf1_onp_dispatch_counters_cleared);
    int alternate=tf1_onp_install_one(base,size,TF1_ONP_COUNTERS_CLEARED_ALT_INDEX,0xD1480u,
                    TF1_ONP_FACE_DOWN_CLEANUP,UINT32_C(0x02A02821),
                    (uintptr_t)&tf1_onp_dispatch_counters_cleared);
    return (unsigned)(primary<0 && primary!=-10) |
           ((unsigned)(alternate<0 && alternate!=-10)<<1);
}
int tf1_onp_install_spell_trap_face(uintptr_t base,uint32_t size,uint32_t image_size) {
    if(image_size<TF1_DUEL_PLAYER_STATE_OFFSET+2u*TF1_DUEL_PLAYER_STATE_STRIDE) return -1;
    return tf1_onp_install_one(base,size,TF1_ONP_SPELL_TRAP_FACE_INDEX,0xCDC4Cu,0xD11FCu,
                              0u,(uintptr_t)&tf1_onp_dispatch_spell_trap_face);
}
int tf1_onp_install_counters_changed(uintptr_t base,uint32_t size,uint32_t image_size) {
    if(image_size<TF1_DUEL_PLAYER_STATE_OFFSET+TF1_ONP_FIELD_RECORD_POOL+
                  TF1_ONP_FIELD_RECORD_COUNT*8u) return -1;
    return tf1_onp_install_one(base,size,TF1_ONP_COUNTERS_CHANGED_INDEX,
                              TF1_ONP_COUNTERS_CHANGED_SITE,TF1_ONP_COUNTER_CONSUMER,
                              0u,(uintptr_t)&tf1_onp_dispatch_counters_changed);
}
int tf1_onp_install_draw_shortfall(uintptr_t base,uint32_t size,uint32_t image_size) {
    if(image_size<TF1_DUEL_PLAYER_STATE_OFFSET+2u*TF1_DUEL_PLAYER_STATE_STRIDE) return -1;
    return tf1_onp_install_one(base,size,TF1_ONP_DRAW_SHORTFALL_INDEX,
                              TF1_ONP_DRAW_SHORTFALL_SITE,TF1_ONP_DRAW_CONSUMER,
                              0u,(uintptr_t)&tf1_onp_dispatch_draw_shortfall);
}
int tf1_onp_install_field_departure_commit(uintptr_t base,uint32_t size,uint32_t image_size) {
    if(image_size<TF1_DUEL_PLAYER_STATE_OFFSET+2u*TF1_DUEL_PLAYER_STATE_STRIDE) return -1;
    return tf1_onp_install_one(base,size,TF1_ONP_FIELD_DEPARTURE_COMMIT_INDEX,
                              TF1_ONP_FIELD_CLEAR_SITE,TF1_ONP_FIELD_CLEAR,
                              UINT32_C(0x24440030),(uintptr_t)&tf1_onp_dispatch_field_departure_commit);
}
int tf1_onp_install_banished_departure(uintptr_t base,uint32_t size,uint32_t image_size) {
    if(image_size<TF1_DUEL_PLAYER_STATE_OFFSET+2u*TF1_DUEL_PLAYER_STATE_STRIDE) return -1;
    return tf1_onp_install_one(base,size,TF1_ONP_BANISHED_DEPARTURE_INDEX,
                              TF1_ONP_BANISHED_REMOVE_SITE,TF1_ONP_BANISHED_REMOVE,
                              UINT32_C(0x02202821),(uintptr_t)&tf1_onp_dispatch_banished_departure);
}
int tf1_onp_install_fusion_deck_departure(uintptr_t base,uint32_t size,uint32_t image_size) {
    if(image_size<TF1_DUEL_PLAYER_STATE_OFFSET+2u*TF1_DUEL_PLAYER_STATE_STRIDE) return -1;
    return tf1_onp_install_one(base,size,TF1_ONP_FUSION_DECK_DEPARTURE_INDEX,
                              TF1_ONP_FUSION_DECK_REMOVE_SITE,TF1_ONP_FUSION_DECK_REMOVE,
                              UINT32_C(0x02002821),(uintptr_t)&tf1_onp_dispatch_fusion_deck_departure);
}
int tf1_onp_install_hand_departure(uintptr_t base,uint32_t size,uint32_t image_size) {
    if(image_size<TF1_DUEL_PLAYER_STATE_OFFSET+2u*TF1_DUEL_PLAYER_STATE_STRIDE) return -1;
    return tf1_onp_install_one(base,size,TF1_ONP_HAND_DEPARTURE_INDEX,
                              TF1_ONP_HAND_REMOVE_SITE,TF1_ONP_HAND_REMOVE,
                              UINT32_C(0x02002821),(uintptr_t)&tf1_onp_dispatch_hand_departure);
}
int tf1_onp_install_token_removed(uintptr_t base,uint32_t size,uint32_t image_size) {
    if(size<TF1_ONP_TOKEN_CLASSIFIER+8u ||
       image_size<TF1_DUEL_PLAYER_STATE_OFFSET+2u*TF1_DUEL_PLAYER_STATE_STRIDE) return -1;
    return tf1_onp_install_one(base,size,TF1_ONP_TOKEN_REMOVED_INDEX,TF1_ONP_TOKEN_REMOVED_SITE,
                              TF1_ONP_TOKEN_REMOVED_CONSUMER,0u,(uintptr_t)&tf1_onp_dispatch_token_removed);
}
int tf1_onp_install_token_placed(uintptr_t base,uint32_t size,uint32_t image_size) {
    if(size<TF1_ONP_TOKEN_CLASSIFIER+8u ||
       image_size<TF1_DUEL_PLAYER_STATE_OFFSET+2u*TF1_DUEL_PLAYER_STATE_STRIDE) return -1;
    return tf1_onp_install_one(base,size,TF1_ONP_TOKEN_PLACED_INDEX,TF1_ONP_TOKEN_PLACED_SITE,
                              TF1_ONP_TOKEN_NOTIFY,UINT32_C(0x00623821),(uintptr_t)&tf1_onp_dispatch_token_placed);
}
int tf1_onp_install_rocket_penalty(uintptr_t base,uint32_t size,uint32_t image_size) {
    if(image_size<TF1_DUEL_PLAYER_STATE_OFFSET+TF1_ONP_FIELD_RECORD_POOL+
                  TF1_ONP_FIELD_RECORD_COUNT*8u) return -1;
    return tf1_onp_install_one(base,size,TF1_ONP_ROCKET_PENALTY_INDEX,TF1_ONP_ROCKET_PENALTY_SITE,
                              TF1_ONP_ROCKET_PENALTY_CONSUMER,0u,(uintptr_t)&tf1_onp_dispatch_rocket_penalty);
}
int tf1_onp_install_relation_removed(uintptr_t base,uint32_t size,uint32_t image_size) {
    if(image_size<TF1_DUEL_PLAYER_STATE_OFFSET+TF1_ONP_FIELD_RECORD_POOL+
                  TF1_ONP_FIELD_RECORD_COUNT*8u) return -1;
    return tf1_onp_install_one(base,size,TF1_ONP_RELATION_REMOVED_INDEX,0xCDC6Cu,0xD1660u,
                              0u,(uintptr_t)&tf1_onp_dispatch_relation_removed);
}
int tf1_onp_install_relation(uintptr_t base,uint32_t size,uint32_t image_size) {
    if(image_size<TF1_DUEL_PLAYER_STATE_OFFSET+TF1_ONP_FIELD_RECORD_POOL+
                  TF1_ONP_FIELD_RECORD_COUNT*8u) return -1;
    return tf1_onp_install_one(base,size,TF1_ONP_RELATION_INDEX,TF1_ONP_RELATION_SITE,
                              TF1_ONP_RELATION_CONSUMER,0u,(uintptr_t)&tf1_onp_dispatch_relation);
}
int tf1_onp_install_banish(uintptr_t base,uint32_t size) {
    return tf1_onp_install_one(base,size,TF1_ONP_BANISH_INDEX,TF1_ONP_BANISH_SITE,
                              TF1_ONP_BANISH_APPEND,UINT32_C(0x02002021),(uintptr_t)&tf1_onp_dispatch_banish);
}
int tf1_onp_install_banish_direct(uintptr_t base,uint32_t size) {
    return tf1_onp_install_one(base,size,TF1_ONP_BANISH_DIRECT_INDEX,TF1_ONP_BANISH_DIRECT_SITE,
                              TF1_ONP_BANISH_APPEND,0x00002821u,(uintptr_t)&tf1_onp_dispatch_banish_direct);
}
int tf1_onp_install_discard(uintptr_t base,uint32_t size) {
    return tf1_onp_install_one(base,size,TF1_ONP_DISCARD_INDEX,TF1_ONP_DISCARD_SITE,
                              TF1_ONP_PUBLISHER,UINT32_C(0x32E4FFFF),(uintptr_t)&tf1_onp_dispatch_discard);
}
int tf1_onp_install_hand(uintptr_t base,uint32_t size) {
    return tf1_onp_install_one(base,size,TF1_ONP_HAND_INDEX,TF1_ONP_HAND_SITE,
                              TF1_ONP_HAND_APPEND,UINT32_C(0x02002821),(uintptr_t)&tf1_onp_dispatch_hand);
}
int tf1_onp_install_set(uintptr_t base,uint32_t size) {
    return tf1_onp_install_one(base,size,TF1_ONP_SET_INDEX,TF1_ONP_SET_SITE,
                              TF1_ONP_SET_PLACE,UINT32_C(0x02003021),(uintptr_t)&tf1_onp_dispatch_set);
}
int tf1_onp_install_set_direct(uintptr_t base,uint32_t size) {
    return tf1_onp_install_one(base,size,TF1_ONP_SET_DIRECT_INDEX,TF1_ONP_SET_DIRECT_SITE,
                              TF1_ONP_SET_PLACE,UINT32_C(0x02403821),(uintptr_t)&tf1_onp_dispatch_set_direct);
}
int tf1_onp_install_battle_end(uintptr_t base,uint32_t size) {
    return tf1_onp_install_one(base,size,TF1_ONP_BATTLE_END_INDEX,TF1_ONP_BATTLE_END_SITE,
                              TF1_ONP_PUBLISHER,UINT32_C(0x00002821),(uintptr_t)&tf1_onp_dispatch_battle_end);
}
int tf1_onp_install_field_environment(uintptr_t base,uint32_t size,uint32_t image_size) {
    if(image_size<TF1_ONP_FIELD_ENVIRONMENT+sizeof(uint32_t)) return -1;
    return tf1_onp_install_one(base,size,TF1_ONP_FIELD_ENVIRONMENT_INDEX,0xCDA3Cu,
                              0xD5E68u,0u,(uintptr_t)&tf1_onp_dispatch_field_environment);
}
int tf1_onp_install_battle_state_flag(uintptr_t base,uint32_t size,uint32_t image_size) {
    if(image_size<TF1_ONP_BATTLE_STATE_FLAGS+sizeof(uint32_t)) return -1;
    int result=1;
    const struct { unsigned index,site,target; uint32_t delay; uintptr_t callback; } sites[]={
        {TF1_ONP_BATTLE_STATE_FLAG_INDEX,0xCD98Cu,0xD5CCCu,0u,
         (uintptr_t)&tf1_onp_dispatch_battle_state_flag},
        {TF1_ONP_BATTLE_STATE_FLAG_LOCAL_INDEX,0xC0AD8u,0xCD700u,UINT32_C(0x00003821),
         (uintptr_t)&tf1_onp_dispatch_battle_state_flag_local},
        {TF1_ONP_BATTLE_STATE_FLAG_TARGETED_INDEX,0xCE628u,0xD7F84u,UINT32_C(0x00802821),
         (uintptr_t)&tf1_onp_dispatch_battle_state_flag_targeted},
        {TF1_ONP_BATTLE_STATE_FLAG_DIRECT_INDEX,0xCE7D4u,0xD7F84u,UINT32_C(0x00802821),
         (uintptr_t)&tf1_onp_dispatch_battle_state_flag_direct},
        {TF1_ONP_BATTLE_STATE_FLAG_1C_INDEX,0xCDABCu,0xCEC9Cu,0u,
         (uintptr_t)&tf1_onp_dispatch_battle_state_flag_1c},
        {TF1_ONP_BATTLE_STATE_FLAG_1D_INDEX,0xCDACCu,0xCED80u,0u,
         (uintptr_t)&tf1_onp_dispatch_battle_state_flag_1d},
        {TF1_ONP_BATTLE_STATE_FLAG_1E_INDEX,0xCDADCu,0xCEDC8u,0u,
         (uintptr_t)&tf1_onp_dispatch_battle_state_flag_1e},
    };
    for(unsigned i=0;i<sizeof(sites)/sizeof(sites[0]);++i) {
        int installed=tf1_onp_install_one(base,size,sites[i].index,sites[i].site,
                                          sites[i].target,sites[i].delay,sites[i].callback);
        if(result>=0 && installed<result) result=installed;
    }
    return result;
}
int tf1_onp_install_field_card_id(uintptr_t base,uint32_t size,uint32_t image_size) {
    if(image_size<TF1_ONP_DESCRIPTOR_KEY_MAP+512u*4u) return -1;
    return tf1_onp_install_one(base,size,TF1_ONP_FIELD_CARD_ID_INDEX,TF1_ONP_FIELD_CARD_ID_SITE,
                              TF1_ONP_FIELD_CARD_ID_CONSUMER,0u,(uintptr_t)&tf1_onp_dispatch_field_card_id);
}
int tf1_onp_install_hand_card_reveal(uintptr_t base,uint32_t size,uint32_t image_size) {
    if(image_size<TF1_ONP_ACTIVE_PHASE+sizeof(uint32_t)) return -1;
    return tf1_onp_install_one(base,size,TF1_ONP_HAND_CARD_REVEAL_INDEX,TF1_ONP_HAND_CARD_REVEAL_SITE,
                              TF1_ONP_HAND_CARD_REVEAL_NOTIFY,UINT32_C(0x00003821),(uintptr_t)&tf1_onp_dispatch_hand_card_reveal);
}
int tf1_onp_install_random_results(uintptr_t base,uint32_t size) {
    int a=tf1_onp_install_one(base,size,TF1_ONP_COIN_RESULT_INDEX,0xCDEBCu,0xD6070u,0u,
                              (uintptr_t)&tf1_onp_dispatch_coin_result);
    int b=tf1_onp_install_one(base,size,TF1_ONP_DIE_RESULT_INDEX,0xCDECCu,0xD6154u,0u,
                              (uintptr_t)&tf1_onp_dispatch_die_result);
    return a<0 ? a : b<0 ? b : (a==0 || b==0 ? 0 : 1);
}
int tf1_onp_install_decks_reversed(uintptr_t base,uint32_t size,uint32_t image_size) {
    if(image_size<TF1_ONP_DECK_REVERSE_FLAGS+4u ||
       image_size<TF1_DUEL_PLAYER_STATE_OFFSET+2u*TF1_DUEL_PLAYER_STATE_STRIDE) return -1;
    return tf1_onp_install_one(base,size,TF1_ONP_DECKS_REVERSED_INDEX,TF1_ONP_DECKS_REVERSED_SITE,
                              TF1_ONP_DECKS_REVERSED_CONSUMER,0u,(uintptr_t)&tf1_onp_dispatch_decks_reversed);
}
int tf1_onp_install_source_reorder(uintptr_t base,uint32_t size,uint32_t image_size) {
    if(image_size<TF1_DUEL_PLAYER_STATE_OFFSET+2u*TF1_DUEL_PLAYER_STATE_STRIDE) return -1;
    int a=tf1_onp_install_one(base,size,TF1_ONP_SOURCE_REORDER_28_INDEX,0xCDB7Cu,0xD1BB8u,0u,
                              (uintptr_t)&tf1_onp_dispatch_source_reorder_28);
    int b=tf1_onp_install_one(base,size,TF1_ONP_SOURCE_REORDER_29_INDEX,0xCDB8Cu,0xD1D80u,0u,
                              (uintptr_t)&tf1_onp_dispatch_source_reorder_29);
    return a!=0 ? a : b;
}
int tf1_onp_install_field_shuffle(uintptr_t base,uint32_t size) {
    return tf1_onp_install_one(base,size,TF1_ONP_FIELD_SHUFFLE_INDEX,TF1_ONP_FIELD_SHUFFLE_SITE,
                              TF1_ONP_FIELD_SHUFFLE_NOTIFY,0u,(uintptr_t)&tf1_onp_dispatch_field_shuffle);
}
int tf1_onp_install_lp_assigned(uintptr_t base,uint32_t size) {
    return tf1_onp_install_one(base,size,TF1_ONP_LP_ASSIGNED_INDEX,TF1_ONP_LP_ASSIGNED_SITE,
                              TF1_ONP_LP_ASSIGNED_CONSUMER,0u,(uintptr_t)&tf1_onp_dispatch_lp_assigned);
}
int tf1_onp_install_battle_damage_cancelled(uintptr_t base,uint32_t size) {
    return tf1_onp_install_one(base,size,TF1_ONP_DAMAGE_CANCEL_INDEX,TF1_ONP_DAMAGE_CANCEL_SITE,
                              TF1_ONP_DAMAGE_CANCEL_CONSUMER,0u,(uintptr_t)&tf1_onp_dispatch_battle_damage_cancelled);
}
int tf1_onp_install_lp_gain(uintptr_t base,uint32_t size) {
    return tf1_onp_install_one(base,size,TF1_ONP_LP_GAIN_INDEX,TF1_ONP_LP_GAIN_SITE,
                              TF1_ONP_LP_GAIN_CONSUMER,0u,(uintptr_t)&tf1_onp_dispatch_lp_gain);
}
int tf1_onp_install_damage_commit(uintptr_t base,uint32_t size) {
    if(!s_counts[TF1_ONP_BATTLE_DAMAGE_INDEX] && s_counts[TF1_ONP_EFFECT_DAMAGE_INDEX])
        s_counts[TF1_ONP_BATTLE_DAMAGE_INDEX]=s_counts[TF1_ONP_EFFECT_DAMAGE_INDEX];
    return tf1_onp_install_one(base,size,TF1_ONP_BATTLE_DAMAGE_INDEX,TF1_ONP_BATTLE_DAMAGE_SITE,
                              TF1_ONP_BATTLE_DAMAGE_CONSUMER,0u,(uintptr_t)&tf1_onp_dispatch_damage_commit);
}
int tf1_onp_install_reveal(uintptr_t base,uint32_t size) {
    return tf1_onp_install_one(base,size,TF1_ONP_REVEAL_INDEX,TF1_ONP_REVEAL_SITE,
                              TF1_ONP_REVEAL_UPDATE,TF1_ONP_REVEAL_DELAY,
                              (uintptr_t)&tf1_onp_dispatch_reveal);
}
int tf1_onp_install_position(uintptr_t base,uint32_t size,uint32_t image_size) {
    if(s_counts[TF1_ONP_RELATION_REMOVED_INDEX] &&
       image_size<TF1_DUEL_PLAYER_STATE_OFFSET+TF1_ONP_FIELD_RECORD_POOL+
                  TF1_ONP_FIELD_RECORD_COUNT*8u) return -1;
    return tf1_onp_install_one(base,size,TF1_ONP_POSITION_INDEX,TF1_ONP_POSITION_SITE,
                              TF1_ONP_POSITION_CONSUMER,TF1_ONP_POSITION_DELAY,
                              (uintptr_t)&tf1_onp_dispatch_position);
}
int tf1_onp_install_draw(uintptr_t base,uint32_t size) {
    return tf1_onp_install_one(base,size,TF1_ONP_DRAW_INDEX,TF1_ONP_DRAW_SITE,
                              TF1_ONP_DRAW_MOVE,TF1_ONP_DRAW_DELAY,(uintptr_t)&tf1_onp_dispatch_draw);
}
int tf1_onp_install_graveyard(uintptr_t base,uint32_t size) {
    return tf1_onp_install_one(base,size,TF1_ONP_GY_INDEX,TF1_ONP_GY_SITE,
                              TF1_ONP_PLACE,TF1_ONP_GY_DELAY,(uintptr_t)&tf1_onp_dispatch_graveyard);
}
int tf1_onp_install_departure(uintptr_t base,uint32_t size) {
    return tf1_onp_install_one(base,size,TF1_ONP_DEPARTURE_INDEX,TF1_ONP_DEPARTURE_SITE,
                              TF1_ONP_PUBLISHER,TF1_ONP_DEPARTURE_DELAY,
                              (uintptr_t)&tf1_onp_dispatch_departure);
}
int tf1_onp_install_destroy(uintptr_t base,uint32_t size) {
    return tf1_onp_install_one(base,size,TF1_ONP_DESTROY_INDEX,TF1_ONP_DESTROY_SITE,
                              TF1_ONP_PUBLISHER,TF1_ONP_DESTROY_DELAY,
                              (uintptr_t)&tf1_onp_dispatch_destroy);
}
#endif
void tf1_onp_forget(void) {
    unsigned j;
#ifdef TF1_NATIVE_BATTLE_SUBSCRIPTIONS
    tf1_observe_clear_lp_assignments();
    tf1_onp_clear_tribute_provenance();
    s_tribute_normal_mask=s_tribute_ritual_mask=s_tribute_valkyrion_mask=0;
    s_tribute_hand_key=s_tribute_hand_origin=0;
#endif
    for(j=0;j<TF1_ONP_EVENTS;++j)s_installed[j]=0;
    s_collector=0;s_queue=0;
#ifdef TF1_NATIVE_BATTLE_SUBSCRIPTIONS
    s_publish=0;s_place=0;s_draw=0;s_reveal_update=0;s_position_consumer=0;s_damage_consumer=0;s_gain_consumer=0;s_damage_cancel_consumer=0;s_lp_assigned_consumer=0;s_field_shuffle_notify=0;s_set_place=0;s_hand_append=0;s_zone_visible=0;s_banish_append=0;s_relation_consumer=0;s_rocket_penalty_consumer=0;s_token_notify=0;s_token_classifier=0;s_token_remove_consumer=0;s_field_clear=0;s_banished_remove=0;s_fusion_deck_remove=0;s_deck_remove=0;s_hand_remove=0;s_graveyard_remove=0;s_control_consumer=0;s_battle_return_consumer=0;s_battle_buffer_consumer=0;s_attack_negated_consumer=0;s_special_native_step=0;s_special_alt_native_step=0;s_special_result_step=0;s_valkyrion_action=s_valkyrion_phase=0;s_spell_summon_action=s_spell_summon_phase=s_spell_summon_constructor=s_spell_summon_method=0;s_chain_receive=0;s_chain_read=0;s_chain_read_capture=0;s_battle_return_lookup=0;s_exchange_consumer=0;s_shuffle_consumer=0;s_selector=0;s_resolver=0;s_force_queue=0;s_spell_trap_matcher=0;s_paired_spell_trap_matcher=0;
#endif
}
void tf1_onp_worker_tick(void) {
    unsigned j;
    if(++s_ticks<75u)return;
    s_ticks=0u;
    for(j=0;j<TF1_ONP_EVENTS;++j) {
        if(s_logged_events[j]==s_events[j] && s_logged_requests[j]==s_requests[j] &&
           s_logged_queued[j]==s_queued[j] && s_logged_skipped[j]==s_skipped[j])continue;
        s_logged_events[j]=s_events[j];s_logged_requests[j]=s_requests[j];
        s_logged_queued[j]=s_queued[j];s_logged_skipped[j]=s_skipped[j];
#ifndef TF1_HOST_TEST
        sceKernelPrintf("[TF1OBS] code=%u seen=%u\n",s_event_codes[j],(unsigned)s_events[j]);
        sceKernelPrintf("[TF1OBS] code=%u request=%u\n",s_event_codes[j],(unsigned)s_requests[j]);
        sceKernelPrintf("[TF1OBS] code=%u queued=%u\n",s_event_codes[j],(unsigned)s_queued[j]);
        sceKernelPrintf("[TF1OBS] code=%u skipped=%u\n",s_event_codes[j],(unsigned)s_skipped[j]);
#endif
    }
}
#ifdef TF1_HOST_TEST
void tf1_onp_test_dispatch(int p,int s) {tf1_onp_dispatch(p,s);}
void tf1_onp_test_bind(void (*original)(int,int),int (*queue)(uint32_t,uint32_t,uint32_t)) {
    s_collector=original;s_queue=queue;s_installed[0]=1u;
}
void tf1_onp_test_bind_extended(void (*original)(int,int),int (*queue)(uint32_t,uint32_t,uint32_t)) {
    unsigned i;
    s_collector=original;s_queue=queue;
    for(i=0;i<TF1_ONP_EVENTS;++i)s_installed[i]=1u;
}
#endif

#if defined(TF1_HOST_TEST) && defined(TF1_NATIVE_BATTLE_SUBSCRIPTIONS)
void tf1_onp_test_attack(void (*publish)(unsigned,uint32_t),int (*queue)(uint32_t,uint32_t,uint32_t),
                         unsigned code,uint32_t payload,unsigned player,unsigned slot) {
    s_publish=publish;
    s_queue=queue;
    s_installed[TF1_ONP_ATTACK_INDEX]=1u;
    tf1_onp_battle_at(TF1_ONP_ATTACK_INDEX,code,payload,player,slot);
}
void tf1_onp_test_damage(uint32_t payload) {
    s_installed[TF1_ONP_DAMAGE_INDEX]=1u;
    tf1_onp_dispatch_damage(TF1_NATIVE_EVENT_DAMAGE_STEP_STARTED,payload);
}
void tf1_onp_test_summon_attempt(unsigned code,uint32_t payload) {
    s_installed[TF1_ONP_ATTEMPT_INDEX]=1u;
    tf1_onp_dispatch_summon_attempt(code,payload);
}
int tf1_onp_test_chain_read(void *buffer) {
    return tf1_onp_dispatch_chain_read(buffer);
}
int tf1_onp_test_chain_receive(int (*receive)(void),int (*read)(void *)) {
    s_chain_receive=receive;
    s_chain_read=read;
    s_installed[TF1_ONP_CHAIN_READ_INDEX]=s_installed[TF1_ONP_CHAIN_RECEIVE_INDEX]=1u;
    return tf1_onp_dispatch_chain_receive();
}
int tf1_onp_test_chain_replay(int (*resolver)(Tf1EffectContext *,Tf1EffectContext *),
                              Tf1EffectContext *current,Tf1EffectContext *previous) {
    s_resolver=resolver;
    s_installed[TF1_ONP_CHAIN_REPLAY_INDEX]=1u;
    return tf1_onp_dispatch_chain_replay(current,previous);
}
void tf1_onp_test_fusion_materials(void (*consume)(void)) {
    tf1_onp_fusion_materials_at(consume);
}
int tf1_onp_test_copied_spell_resolution(int (*resolver)(Tf1EffectContext *,Tf1EffectContext *),
                                         Tf1EffectContext *current,Tf1EffectContext *previous) {
    return tf1_onp_resolve_copied_spell(resolver,current,previous);
}
int tf1_onp_test_chain_resolution(int (*resolver)(Tf1EffectContext *,Tf1EffectContext *),
                                Tf1EffectContext *current,Tf1EffectContext *previous) {
    s_resolver=resolver;
    s_installed[TF1_ONP_CHAIN_RESOLUTION_INDEX]=1u;
    return tf1_onp_dispatch_chain_resolution(current,previous);
}
int tf1_onp_test_chain_link(int (*selector)(void)) {
    s_selector=selector;
    s_installed[TF1_ONP_CHAIN_LINK_INDEX]=1u;
    return tf1_onp_dispatch_chain_link();
}
void tf1_onp_test_shuffle(void (*consumer)(void)) {
    s_shuffle_consumer=consumer;
    s_installed[TF1_ONP_SHUFFLE_INDEX]=1u;
    tf1_onp_dispatch_shuffle();
}
void tf1_onp_test_main_end(unsigned code,uint32_t payload) {
    s_installed[TF1_ONP_MAIN_END_INDEX]=1u;
    tf1_onp_dispatch_main_end(code,payload);
}
void tf1_onp_test_main_end_alt(unsigned code,uint32_t payload) {
    s_installed[TF1_ONP_MAIN_END_ALT_INDEX]=1u;
    tf1_onp_dispatch_main_end_alt(code,payload);
}
void tf1_onp_test_main_final(unsigned code,uint32_t payload) {
    s_installed[TF1_ONP_MAIN_FINAL_INDEX]=1u;
    tf1_onp_dispatch_main_final(code,payload);
}
void tf1_onp_test_attack_target(unsigned code,uint32_t payload) {
    tf1_onp_dispatch_attack(code,payload);
}
void tf1_onp_test_card_reveal(void (*consumer)(void)) {
    tf1_onp_card_reveal_at(consumer);
}
void tf1_onp_test_deck_graveyard(void (*consume)(void)) {
    tf1_onp_deck_graveyard_at(consume);
}
void tf1_onp_test_exchange(void (*consumer)(void)) {
    s_exchange_consumer=consumer;
    tf1_onp_dispatch_exchange();
}
void tf1_onp_test_attack_negated(void (*consumer)(void)) {
    s_attack_negated_consumer=consumer;
    s_installed[TF1_ONP_ATTACK_NEGATED_INDEX]=1u;
    tf1_onp_dispatch_attack_negated();
}
void tf1_onp_test_battle_buffer(void (*consumer)(void)) {
    s_battle_buffer_consumer=consumer;
    s_installed[TF1_ONP_BATTLE_BUFFER_INDEX]=1u;
    tf1_onp_dispatch_battle_buffer();
}
void tf1_onp_test_battle_return(void (*consumer)(void),uint32_t (*lookup)(unsigned)) {
    s_battle_return_consumer=consumer;
    s_battle_return_lookup=lookup;
    s_installed[TF1_ONP_BATTLE_RETURN_INDEX]=1u;
    tf1_onp_dispatch_battle_return();
}
void tf1_onp_test_control(void (*consumer)(void)) {
    s_control_consumer=consumer;
    tf1_onp_dispatch_control();
}
int tf1_onp_test_proxy(uint32_t request,uint32_t serial,uint32_t payload) {
    return tf1_onp_dispatch_proxy(request,serial,payload);
}
int tf1_onp_test_paired_spell_trap_request(int (*matcher)(uint32_t,uint32_t,const Tf1EffectContext *),
                                         uint32_t request,uint32_t serial,const Tf1EffectContext *source) {
    s_paired_spell_trap_matcher=matcher;
    s_installed[TF1_ONP_PAIRED_SPELL_TRAP_INDEX]=1u;
    return tf1_onp_dispatch_paired_spell_trap_request(request,serial,source);
}
int tf1_onp_test_hand_effect_request(int (*matcher)(uint32_t,uint32_t),uint32_t request,uint32_t serial) {
    s_spell_trap_matcher=matcher;
    s_installed[TF1_ONP_HAND_EFFECT_INDEX]=1u;
    return tf1_onp_dispatch_hand_effect_request(request,serial);
}
int tf1_onp_test_spell_trap_request(int (*matcher)(uint32_t,uint32_t),uint32_t request,uint32_t serial) {
    s_spell_trap_matcher=matcher;
    s_installed[TF1_ONP_SPELL_TRAP_REQUEST_INDEX]=1u;
    return tf1_onp_dispatch_spell_trap_request(request,serial);
}
int tf1_onp_test_forced_activation(int (*queue)(uint32_t,uint32_t),uint32_t request,uint32_t serial) {
    s_force_queue=queue;
    return tf1_onp_dispatch_forced_activation(request,serial);
}
int tf1_onp_test_battle_reveal(uint32_t request,uint32_t serial,uint32_t payload) {
    return tf1_onp_dispatch_battle_reveal(request,serial,payload);
}
int tf1_onp_test_special_result_step(int (*step)(void)) {
    s_special_native_step=step;
    return tf1_onp_dispatch_special_result_step();
}
int tf1_onp_test_spell_summon_submit(int (*submit)(void),uint32_t method_tag) {
    s_spell_summon_constructor=method_tag;
    int result=tf1_onp_special_submit_at(submit);
    s_spell_summon_constructor=0u;
    return result;
}
int tf1_onp_test_valkyrion_summon(int (*step)(void)) {
    return tf1_onp_valkyrion_summon_at(step);
}
int tf1_onp_test_special_alt_step(int (*step)(void),int installed) {
    s_special_alt_native_step=step;
    s_installed[TF1_ONP_SPECIAL_ALT_ROUTE_INDEX]=installed ? 1u : 0u;
    return installed ? tf1_onp_dispatch_special_alt_result_step() : step();
}
void tf1_onp_test_monster_set_installed(int installed) {
    s_installed[TF1_ONP_MONSTER_SET_INDEX]=installed ? 1u : 0u;
}
void tf1_onp_test_monster_set(unsigned code,uint32_t payload) {
    s_installed[TF1_ONP_MONSTER_SET_INDEX]=1u;
    tf1_onp_dispatch_monster_set(code,payload);
}
void tf1_onp_test_deck_arrival(unsigned route,unsigned player,const uint32_t *descriptor,
                               void (*append)(unsigned,const uint32_t *)) {
    unsigned index=TF1_ONP_DECK_FRONT_INDEX+route;
    s_installed[index]=1u;
    tf1_onp_deck_at(index,player,descriptor,append);
}
void tf1_onp_test_hand_visibility(void (*consume)(void)) {
    s_installed[TF1_ONP_HAND_VISIBILITY_INDEX]=1u;
    tf1_onp_hand_visibility_at(consume);
}
int tf1_onp_test_hand_shuffle(unsigned player,int (*shuffle)(unsigned)) {
    s_installed[TF1_ONP_HAND_SHUFFLE_INDEX]=1u;
    return tf1_onp_hand_shuffle_at(player,shuffle);
}
void tf1_onp_test_turn_change(void (*advance)(void)) {
    s_installed[TF1_ONP_TURN_CHANGE_INDEX]=1u;
    tf1_onp_turn_change_at(advance);
}
void tf1_onp_test_phase_start(unsigned target,void (*advance)(void)) {
    unsigned index=target==0u ? TF1_ONP_DRAW_START_INDEX :
                   target==1u ? TF1_ONP_STANDBY_START_INDEX :
                   target==2u ? TF1_ONP_MAIN1_START_INDEX :
                   target==4u ? TF1_ONP_MAIN2_START_INDEX :
                   target==5u ? TF1_ONP_END_START_INDEX : TF1_ONP_BATTLE_START_INDEX;
    s_installed[index]=1u;
    tf1_onp_phase_start_at(index,target,advance);
}
int tf1_onp_test_off_field_effect(int (*dispatch)(unsigned,unsigned,unsigned,unsigned),
                                     unsigned player,unsigned zone,unsigned id,unsigned serial) {
    s_installed[TF1_ONP_OFF_FIELD_EFFECT_INDEX]=1u;
    return tf1_onp_off_field_effect_at(dispatch,player,zone,id,serial);
}
int tf1_onp_test_battle_cleanup(unsigned player,int (*advance)(unsigned)) {
    s_installed[TF1_ONP_BATTLE_CLEANUP_INDEX]=1u;
    return tf1_onp_battle_cleanup_at(player,advance);
}
int tf1_onp_test_battle_skip(unsigned player,int (*dispatch)(unsigned),unsigned alternate) {
    unsigned index=alternate==2u ? TF1_ONP_BATTLE_SKIP_STAGE_INDEX :
                   alternate ? TF1_ONP_BATTLE_SKIP_ALT_INDEX : TF1_ONP_BATTLE_SKIP_INDEX;
    s_installed[index]=1u;
    return tf1_onp_battle_skip_at(index,player,dispatch);
}
int tf1_onp_test_main1_skip(int (*advance)(void)) {
    return tf1_onp_flag_phase_skip_at(TF1_ONP_MAIN1_SKIP_INDEX,advance);
}
void tf1_onp_test_turn_skip_clear(void (*consume)(void)) {
    tf1_onp_turn_skip_clear_at(consume);
}
void tf1_onp_test_turn_skip(void (*consume)(void)) {
    tf1_onp_player_rule_at(consume);
}
int tf1_onp_test_end_skip(int (*advance)(void)) {
    return tf1_onp_flag_phase_skip_at(TF1_ONP_END_SKIP_INDEX,advance);
}
int tf1_onp_test_draw_end(int (*advance)(void)) {
    return tf1_onp_draw_end_at(advance);
}
int tf1_onp_test_standby_skip(int (*advance)(void)) {
    return tf1_onp_standby_skip_at(advance);
}
void tf1_onp_test_draw_skip(unsigned player,unsigned flag,unsigned value,
                           void (*clear)(unsigned,unsigned,unsigned)) {
    tf1_onp_draw_skip_at(player,flag,value,clear);
}
void tf1_onp_test_draw_phase(unsigned code,uint32_t payload) {
    s_installed[TF1_ONP_DRAW_PHASE_INDEX]=1u;
    tf1_onp_dispatch_draw_phase(code,payload);
}
void tf1_onp_test_pending_damage(unsigned code,uint32_t payload) {
    s_installed[TF1_ONP_PENDING_DAMAGE_INDEX]=1u;
    tf1_onp_dispatch_pending_damage(code,payload);
}
void tf1_onp_test_calculation(unsigned code,uint32_t payload) {
    s_installed[TF1_ONP_CALC_INDEX]=1u;
    tf1_onp_dispatch_calculation(code,payload);
}
void tf1_onp_test_battle_step(unsigned code,uint32_t payload) {
    s_installed[TF1_ONP_BATTLE_STEP_INDEX]=1u;
    tf1_onp_dispatch_battle_step(code,payload);
}
uint32_t tf1_onp_test_deck_departure(uint32_t (*remove)(unsigned,const uint32_t *),
                                      unsigned side,const uint32_t *descriptor) {
    s_deck_remove=remove;
    return tf1_onp_dispatch_deck_departure(side,descriptor);
}
uint32_t tf1_onp_test_valkyrion_hand_origin(uint32_t (*release)(unsigned,unsigned,unsigned),
                                            unsigned side,unsigned index,unsigned mode) {
    return tf1_onp_hand_tribute_origin_at(release,side,index,mode,TRIBUTE_VALKYRION);
}
uint32_t tf1_onp_test_valkyrion_field_origin(uint32_t (*release)(unsigned,uint32_t),
                                             unsigned side,uint32_t mask) {
    return tf1_onp_masked_tribute_origin_at(release,side,mask,&s_tribute_valkyrion_mask);
}
uint32_t tf1_onp_test_ritual_field_origin(uint32_t (*release)(void *,uint32_t),
                                          void *context,uint32_t mask) {
    return tf1_onp_ritual_field_origin_at(release,context,mask);
}
uint32_t tf1_onp_test_ritual_hand_origin(uint32_t (*release)(unsigned,unsigned,unsigned),
                                         unsigned side,unsigned index,unsigned mode) {
    return tf1_onp_hand_tribute_origin_at(release,side,index,mode,TRIBUTE_RITUAL);
}
uint32_t tf1_onp_test_normal_tribute_origin(uint32_t (*release)(unsigned,uint32_t),
                                           unsigned side,uint32_t mask) {
    return tf1_onp_masked_tribute_origin_at(release,side,mask,&s_tribute_normal_mask);
}
void tf1_onp_test_tribute_provenance_enable(void) {
    tf1_onp_clear_tribute_provenance();
    s_installed[TF1_ONP_TRIBUTE_COMMIT_INDEX]=1u;
    s_installed[TF1_ONP_TRIBUTE_CLEAR_INDEX]=1u;
}
uint32_t tf1_onp_test_tribute_clear(uint32_t (*clear)(unsigned,unsigned,unsigned),
                                   unsigned side,unsigned slot,unsigned source_zone) {
    return tf1_onp_tribute_clear_at(clear,side,slot,source_zone);
}
void tf1_onp_test_tribute_promoted(unsigned depth,const uint16_t *packet) {
    tf1_onp_tribute_promoted(depth,packet);
}
uint32_t tf1_onp_test_tribute_request(uint32_t (*queue)(unsigned,unsigned,unsigned,unsigned),
                                     unsigned command,unsigned slot,unsigned destination,unsigned serial) {
    return tf1_onp_tribute_request_at(queue,command,slot,destination,serial,slot==TF1_ZONE_HAND);
}
uint32_t tf1_onp_test_draw_request(uint32_t (*queue)(unsigned,unsigned,unsigned,unsigned),
        unsigned command,unsigned aux,unsigned count,unsigned options) {
    return tf1_onp_draw_request_at(queue,command,aux,count,options);
}
void tf1_onp_test_counters_cleared_on_set(void (*consume)(unsigned,unsigned),unsigned side,unsigned slot) {
    tf1_onp_counters_cleared_at(consume,side,slot);
}
void tf1_onp_test_spell_trap_face(void (*consume)(void)) {
    s_installed[TF1_ONP_SPELL_TRAP_FACE_INDEX]=1u;
    tf1_onp_spell_trap_face_at(consume);
}
void tf1_onp_test_counters_changed(void (*consume)(void)) {
    tf1_onp_counters_changed_at(consume);
}
void tf1_onp_test_draw_shortfall(void (*consume)(void)) {
    s_installed[TF1_ONP_DRAW_SHORTFALL_INDEX]=1u;
    tf1_onp_draw_shortfall_at(consume);
}
uint32_t tf1_onp_test_field_departure_commit(uint32_t (*clear)(void *),void *record) {
    s_field_clear=clear;
    return tf1_onp_dispatch_field_departure_commit(record);
}
uint32_t tf1_onp_test_banished_departure(uint32_t (*remove)(unsigned,unsigned),
        int (*visible)(unsigned,unsigned,unsigned),unsigned side,unsigned slot) {
    s_banished_remove=remove;
    s_zone_visible=visible;
    return tf1_onp_dispatch_banished_departure(side,slot);
}
uint32_t tf1_onp_test_fusion_deck_departure(uint32_t (*remove)(unsigned,const uint32_t *),
                                            unsigned side,const uint32_t *descriptor) {
    s_fusion_deck_remove=remove;
    return tf1_onp_dispatch_fusion_deck_departure(side,descriptor);
}
uint32_t tf1_onp_test_hand_departure(uint32_t (*remove)(unsigned,const uint32_t *),
                                      unsigned side,const uint32_t *descriptor) {
    s_hand_remove=remove;
    return tf1_onp_dispatch_hand_departure(side,descriptor);
}
uint32_t tf1_onp_test_graveyard_departure(uint32_t (*remove)(unsigned,const uint32_t *),
                                        unsigned side,const uint32_t *source) {
    s_graveyard_remove=remove;
    return tf1_onp_dispatch_graveyard_departure(side,source);
}
void tf1_onp_test_token_removed(void (*consumer)(void),int (*classifier)(unsigned)) {
    s_token_remove_consumer=consumer;
    s_token_classifier=classifier;
    s_installed[TF1_ONP_TOKEN_REMOVED_INDEX]=1u;
    tf1_onp_dispatch_token_removed();
}
void tf1_onp_test_token_placed(void (*notify)(unsigned,unsigned,unsigned,unsigned),
                               int (*classifier)(unsigned),unsigned code,unsigned coordinates,
                               unsigned id,unsigned serial) {
    s_token_notify=notify;
    s_token_classifier=classifier;
    s_installed[TF1_ONP_TOKEN_PLACED_INDEX]=1u;
    tf1_onp_dispatch_token_placed(code,coordinates,id,serial);
}
void tf1_onp_test_rocket_penalty(void (*consumer)(void)) {
    s_rocket_penalty_consumer=consumer;
    s_installed[TF1_ONP_ROCKET_PENALTY_INDEX]=1u;
    tf1_onp_dispatch_rocket_penalty();
}
void tf1_onp_test_relation_removed(void (*consumer)(void)) {
    s_installed[TF1_ONP_RELATION_REMOVED_INDEX]=1u;
    tf1_onp_relation_removed_at(consumer);
}
void tf1_onp_test_relation(void (*consumer)(void)) {
    s_relation_consumer=consumer;
    s_installed[TF1_ONP_RELATION_INDEX]=1u;
    tf1_onp_dispatch_relation();
}
void tf1_onp_test_banish(void (*append)(const uint32_t *,unsigned),
                        int (*visible)(unsigned,unsigned,unsigned),
                        const uint32_t *descriptor,unsigned direct) {
    s_banish_append=append;
    s_zone_visible=visible;
    unsigned index=direct ? TF1_ONP_BANISH_DIRECT_INDEX : TF1_ONP_BANISH_INDEX;
    s_installed[index]=1u;
    tf1_onp_banish_at(index,descriptor,0u);
}
void tf1_onp_test_discard(unsigned code,uint32_t payload) {
    s_installed[TF1_ONP_DISCARD_INDEX]=1u;
    tf1_onp_dispatch_discard(code,payload);
}
void tf1_onp_test_hand(void (*append)(unsigned,const uint32_t *),
                      unsigned player,const uint32_t *descriptor) {
    s_hand_append=append;
    s_installed[TF1_ONP_HAND_INDEX]=1u;
    tf1_onp_dispatch_hand(player,descriptor);
}
void tf1_onp_test_set(void (*place)(unsigned,unsigned,const uint32_t *,unsigned),
                      unsigned player,unsigned slot,const uint32_t *descriptor,unsigned face) {
    s_set_place=place;
    s_installed[TF1_ONP_SET_INDEX]=1u;
    tf1_onp_dispatch_set(player,slot,descriptor,face);
}
void tf1_onp_test_battle_end(unsigned code,uint32_t payload) {
    s_installed[TF1_ONP_BATTLE_END_INDEX]=1u;
    tf1_onp_dispatch_battle_end(code,payload);
}
void tf1_onp_test_field_environment(void (*consume)(void)) {
    s_installed[TF1_ONP_FIELD_ENVIRONMENT_INDEX]=1u;
    tf1_onp_field_environment_at(consume);
}
void tf1_onp_test_battle_state_flag(void (*consume)(void)) {
    s_installed[TF1_ONP_BATTLE_STATE_FLAG_INDEX]=1u;
    tf1_onp_battle_state_flag_at(consume);
}
void tf1_onp_test_battle_state_flag_local(void (*enqueue)(unsigned,unsigned,unsigned,unsigned),
                                         unsigned command,unsigned bit,unsigned enabled,unsigned extra) {
    s_installed[TF1_ONP_BATTLE_STATE_FLAG_LOCAL_INDEX]=1u;
    tf1_onp_battle_state_flag_local_at(enqueue,command,bit,enabled,extra);
}
void tf1_onp_test_battle_state_flag_set(void (*set)(unsigned,unsigned),
                                       unsigned direct,unsigned bit,unsigned enabled) {
    unsigned index=direct ? TF1_ONP_BATTLE_STATE_FLAG_DIRECT_INDEX : TF1_ONP_BATTLE_STATE_FLAG_TARGETED_INDEX;
    s_installed[index]=1u;
    tf1_onp_battle_state_flag_set_at(set,index,bit,enabled);
}
void tf1_onp_test_battle_state_flag_command(void (*consume)(void),unsigned command) {
    unsigned index=TF1_ONP_BATTLE_STATE_FLAG_1C_INDEX+command-0x1Cu;
    s_installed[index]=1u;
    tf1_onp_battle_state_flag_command_at(consume,index,command==0x1Cu ? 3u : 1u);
}
void tf1_onp_test_field_card_id(void (*consume)(void)) {
    s_installed[TF1_ONP_FIELD_CARD_ID_INDEX]=1u;
    tf1_onp_field_card_id_at(consume);
}
void tf1_onp_test_hand_card_reveal(void (*notify)(unsigned,unsigned,unsigned,unsigned),
                                  unsigned request,unsigned side,unsigned position,unsigned extra) {
    s_installed[TF1_ONP_HAND_CARD_REVEAL_INDEX]=1u;
    tf1_onp_hand_card_reveal_at(notify,request,side,position,extra);
}
void tf1_onp_test_random_result(void (*consume)(void),unsigned command) {
    unsigned index=command==0x5Cu ? TF1_ONP_COIN_RESULT_INDEX : TF1_ONP_DIE_RESULT_INDEX;
    s_installed[index]=1u;
    tf1_onp_random_result_at(consume,index,command);
}
void tf1_onp_test_decks_reversed(void (*consume)(void)) {
    s_installed[TF1_ONP_DECKS_REVERSED_INDEX]=1u;
    tf1_onp_decks_reversed_at(consume);
}
void tf1_onp_test_source_reorder(void (*consume)(void),unsigned command) {
    unsigned index=command==0x28u ? TF1_ONP_SOURCE_REORDER_28_INDEX : TF1_ONP_SOURCE_REORDER_29_INDEX;
    s_installed[index]=1u;
    tf1_onp_source_reorder_at(consume,index,command);
}
void tf1_onp_test_field_shuffle(void (*notify)(unsigned,unsigned,unsigned,unsigned),
                               unsigned code,unsigned side,unsigned mask,unsigned extra) {
    s_field_shuffle_notify=notify;
    s_installed[TF1_ONP_FIELD_SHUFFLE_INDEX]=1u;
    tf1_onp_dispatch_field_shuffle(code,side,mask,extra);
}
void tf1_onp_test_lp_assigned(void (*consumer)(void)) {
    s_lp_assigned_consumer=consumer;
    s_installed[TF1_ONP_LP_ASSIGNED_INDEX]=1u;
    tf1_onp_dispatch_lp_assigned();
}
void tf1_onp_test_battle_damage_cancelled(void (*consumer)(void)) {
    s_damage_cancel_consumer=consumer;
    s_installed[TF1_ONP_DAMAGE_CANCEL_INDEX]=1u;
    tf1_onp_dispatch_battle_damage_cancelled();
}
void tf1_onp_test_lp_gain(void (*consumer)(void)) {
    s_gain_consumer=consumer;
    s_installed[TF1_ONP_LP_GAIN_INDEX]=1u;
    tf1_onp_dispatch_lp_gain();
}
void tf1_onp_test_damage_commit(void (*consumer)(void)) {
    s_damage_consumer=consumer;
    s_installed[TF1_ONP_BATTLE_DAMAGE_INDEX]=1u;
    tf1_onp_dispatch_damage_commit();
}
void tf1_onp_test_reveal(void (*update)(unsigned,unsigned,unsigned,unsigned),
                        unsigned player,unsigned slot,unsigned face) {
    s_reveal_update=update;
    s_installed[TF1_ONP_REVEAL_INDEX]=1u;
    tf1_onp_dispatch_reveal(player,slot,19u,face);
}
void tf1_onp_test_position(void (*consumer)(void)) {
    s_position_consumer=consumer;
    s_installed[TF1_ONP_POSITION_INDEX]=1u;
    tf1_onp_dispatch_position();
}
uint32_t tf1_onp_test_draw_deck_pop(uint32_t (*pop)(unsigned,unsigned,uint32_t *),
        unsigned side,unsigned slot,uint32_t *descriptor) {
    return tf1_onp_draw_deck_pop_at(pop,side,slot,descriptor);
}
void tf1_onp_test_draw(void (*draw)(unsigned),unsigned player) {
    s_draw=draw;
    s_installed[TF1_ONP_DRAW_INDEX]=1u;
    tf1_onp_dispatch_draw(player);
}
void tf1_onp_test_graveyard(void (*place)(const uint32_t *),const uint32_t *descriptor) {
    s_place=place;
    s_installed[TF1_ONP_GY_INDEX]=1u;
    tf1_onp_dispatch_graveyard(descriptor);
}
void tf1_onp_test_departure(uint32_t payload) {
    s_installed[TF1_ONP_DEPARTURE_INDEX]=1u;
    tf1_onp_dispatch_departure(TF1_NATIVE_EVENT_FIELD_DEPARTURE,payload);
}
void tf1_onp_test_destroy(uint32_t payload) {
    s_installed[TF1_ONP_DESTROY_INDEX]=1u;
    tf1_onp_dispatch_destroy(TF1_NATIVE_EVENT_BATTLE_DESTROYED,payload);
}
#endif
