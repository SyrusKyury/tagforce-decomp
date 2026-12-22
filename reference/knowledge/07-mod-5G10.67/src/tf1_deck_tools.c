#include "tf1_deck_tools.h"
#include "tf1_engine.h"
#include "tf1_field_set.h"
#include "tf1_candidate_registry.h"
Tf1Status effect_mill_top_deck(Tf1EffectContext *c,int p,unsigned n)
{typedef void (*Mill)(int,unsigned,int);Mill mill;if(!c||p<0||p>1||!n||n>65535)return TF1_STATUS_INVALID_ARGUMENT;
 if(get_off_field_zone_count(p,TF1_ZONE_DECK)<0)return TF1_STATUS_ENGINE_UNAVAILABLE;
#ifdef TF1_HOST_TEST
 extern void tf1_host_mill(int,unsigned,int);mill=tf1_host_mill;
#else
 mill=(Mill)tf1_engine_address(0xBEFECu);
#endif
 mill(p,n,get_effect_controller(c));return TF1_STATUS_OK;}
Tf1Status effect_discard_selected_hand(Tf1EffectContext *c,unsigned operand)
{typedef void (*Discard)(int,int,int);Discard discard;Tf1OffFieldCard card;Tf1Status s;
 if(!c)return TF1_STATUS_INVALID_ARGUMENT;
 if(!g_tf1_duel_text_addr)return TF1_STATUS_ENGINE_UNAVAILABLE;
 s=get_selected_off_field_card_in_zone(c,operand,TF1_ZONE_HAND,&card);if(s!=TF1_STATUS_OK)return s;
#ifdef TF1_HOST_TEST
 extern void tf1_host_discard(int,int,int);discard=tf1_host_discard;
#else
 discard=(Discard)tf1_engine_address(0xC37E8u);
#endif
 discard(card.player,card.index,card.player!=get_effect_controller(c));return TF1_STATUS_OK;}
Tf1Status effect_shuffle_selected_hand_into_deck(Tf1EffectContext *c,unsigned operand)
{typedef void (*Return)(int,int,int);Return move;Tf1OffFieldCard card;Tf1Status s;
 if(!c)return TF1_STATUS_INVALID_ARGUMENT;
 if(!g_tf1_duel_text_addr)return TF1_STATUS_ENGINE_UNAVAILABLE;
 s=get_selected_off_field_card_in_zone(c,operand,TF1_ZONE_HAND,&card);if(s!=TF1_STATUS_OK)return s;
#ifdef TF1_HOST_TEST
 extern void tf1_host_hand_deck(int,int,int);move=tf1_host_hand_deck;
#else
 move=(Return)tf1_engine_address(0xC3068u);
#endif
 move(card.player,card.index,1);return effect_shuffle_deck_for_player(card.player);}
Tf1Status effect_banish_selected_graveyard(Tf1EffectContext *c,unsigned operand)
{typedef void (*Banish)(int,const void *,int);Banish move;Tf1OffFieldCard card;Tf1Status s;const void *e;
 if(!c)return TF1_STATUS_INVALID_ARGUMENT;
 if(!g_tf1_duel_text_addr)return TF1_STATUS_ENGINE_UNAVAILABLE;
 s=get_selected_off_field_card_in_zone(c,operand,TF1_ZONE_GRAVEYARD,&card);if(s!=TF1_STATUS_OK)return s;
 e=(const void *)(uintptr_t)(g_tf1_duel_text_addr+TF1_DUEL_PLAYER_STATE_OFFSET+card.player*TF1_DUEL_PLAYER_STATE_STRIDE+TF1_DUEL_GRAVEYARD_ARRAY_OFFSET+card.index*TF1_DUEL_OFFFIELD_CARD_STRIDE);
 if(get_off_field_zone_count(card.player,TF1_ZONE_GRAVEYARD)<=(int)card.index)return TF1_STATUS_TARGET_UNAVAILABLE;
#ifdef TF1_HOST_TEST
 extern void tf1_host_gy_banish(int,const void *,int);move=tf1_host_gy_banish;
#else
 move=(Banish)tf1_engine_address(0xC40F4u);
#endif
 move(card.player,e,card.player!=get_effect_controller(c));return TF1_STATUS_OK;}
int tf1_resolve_reorder_top_deck(Tf1EffectContext *c,unsigned n)
{typedef void (*Prompt)(int,unsigned);typedef void (*Apply)(int);Prompt prompt;Apply apply;unsigned phase;int p;
 if(!c||!n||n>32||!g_tf1_duel_text_addr)return 0;
 p=get_effect_controller(c);if(p<0||p>1)return 0;
 phase=*(const volatile unsigned *)(uintptr_t)(g_tf1_duel_text_addr+0x10CF88u);
 if(phase==0x80){if(get_off_field_zone_count(p,TF1_ZONE_DECK)<(int)n)return 0;
#ifdef TF1_HOST_TEST
 extern void tf1_host_order_prompt(int,unsigned);prompt=tf1_host_order_prompt;
#else
 prompt=(Prompt)tf1_engine_address(0x4589Cu);
#endif
 prompt(p,0xF5u);return 0x7F;}
 if(phase==0x7F)return tf1_candidate_dispatch_order_list(c,n)<0?0:0x7E;
 if(phase==0x7E){
#ifdef TF1_HOST_TEST
 extern void tf1_host_apply_order(int);apply=tf1_host_apply_order;
#else
 apply=(Apply)tf1_engine_address(0xBF83Cu);
#endif
 apply(p);}
 return 0;}

Tf1Status effect_shuffle_selected_graveyard_into_deck(Tf1EffectContext *c,unsigned operand)
{
 typedef int (*Move)(int,unsigned,int);Move move;Tf1OffFieldCard card;Tf1Status s;
 if(!c)return TF1_STATUS_INVALID_ARGUMENT;
 if(!g_tf1_duel_text_addr)return TF1_STATUS_ENGINE_UNAVAILABLE;
 s=get_selected_off_field_card_in_zone(c,operand,TF1_ZONE_GRAVEYARD,&card);if(s!=TF1_STATUS_OK)return s;
 if(card.identity>511u)return TF1_STATUS_TARGET_UNAVAILABLE;
#ifdef TF1_HOST_TEST
 {extern int tf1_host_grave_deck(int,unsigned,int);move=tf1_host_grave_deck;}
#else
 move=(Move)tf1_engine_address(0xC310Cu);
#endif
 if(!move(card.player,card.identity,1))return TF1_STATUS_TARGET_UNAVAILABLE;
 return effect_shuffle_deck_for_player(card.player);
}
