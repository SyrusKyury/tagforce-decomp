#define _GNU_SOURCE
#include <assert.h>
#include <sys/mman.h>
#include "tf1_modes.h"
#include "tf1_card_program.h"
#include "tf1_position.h"
#include "tf1_deck_tools.h"
#include "tf1_exchange.h"
volatile uint32_t g_tf1_duel_text_addr;
static unsigned menu_calls,commands,records,swaps,orders;
static int valid=1,allowed=1,source_blocked;
static Tf1OffFieldCard selected={.player=1,.index=2,.identity=13};
int get_effect_controller(const Tf1EffectContext *c){return c->source_event&1u;}
int get_off_field_zone_count(int p,Tf1OffFieldZone z){assert(p==0||p==1);(void)z;return valid?5:-1;}
void tf1_host_mode_menu(unsigned prompt,unsigned a,unsigned b,unsigned c,unsigned d,unsigned mask)
{assert(prompt==0x103&&a==0x1BE&&b==0x1BF&&!c&&!d&&(mask==1||mask==2||mask==3));++menu_calls;}
Tf1Status get_selected_off_field_card_in_zone(Tf1EffectContext *c,unsigned i,Tf1OffFieldZone z,Tf1OffFieldCard *out)
{assert(c&&i==0&&(z==TF1_ZONE_HAND||z==TF1_ZONE_GRAVEYARD));if(!valid)return TF1_STATUS_TARGET_UNAVAILABLE;*out=selected;return TF1_STATUS_OK;}
void tf1_host_mill(int p,unsigned n,int actor){assert(p==1&&n==3&&actor==0);++commands;}
void tf1_host_discard(int p,int i,int other){assert(p==1&&i==2&&other==1);++commands;}
void tf1_host_hand_deck(int p,int i,int mode){assert(p==1&&i==2&&mode==1);++commands;}
Tf1Status effect_shuffle_deck_for_player(int p){assert(p==1);++commands;return TF1_STATUS_OK;}
void tf1_host_gy_banish(int p,const void *e,int other)
{assert(p==1&&(uintptr_t)e==g_tf1_duel_text_addr+0x10E4ECu+0xFACu+0x710u+8u&&other==1);++commands;}
void tf1_host_order_prompt(int p,unsigned id){assert(p==0&&id==0xF5);++orders;}
void tf1_host_apply_order(int p){assert(p==0);++orders;}
int tf1_candidate_dispatch_order_list(Tf1EffectContext *c,unsigned n){assert(c&&n==3);++orders;return valid?0:-1;}
uint16_t get_field_card_id(int p,int pos){assert(p>=0&&p<2&&pos>=0&&pos<5);return 4008;}
Tf1Status tf1_revalidate_field_identity(const Tf1FieldIdentity *t){assert(t);return valid?TF1_STATUS_OK:TF1_STATUS_TARGET_UNAVAILABLE;}
int tf1_host_exchange_gate(int p,int pos,unsigned id){assert(p>=0&&p<2&&pos>=0&&pos<5&&(id==4347||id==4348));return allowed;}
int tf1_host_exchange_applies(Tf1EffectContext *c,int p,int pos){assert(c&&p>=0&&p<2&&pos>=0&&pos<5);return source_blocked;}
void tf1_host_exchange_record(int p,int pos,unsigned key,unsigned cls,unsigned controller)
{assert(p<2&&pos<5&&key==5162&&cls==5&&controller==(unsigned)(1-p));++records;}
void tf1_host_exchange_swap(int actor,unsigned a,unsigned b){assert(actor==0&&a==0x200&&b==0x301);++swaps;}
extern const Tf1Card tf1_card_4348;
static int can_release=1,release_calls,position_calls,control_calls;
int get_effect_opponent(const Tf1EffectContext *c){return 1-get_effect_controller(c);}
Tf1FaceState get_field_face_state(int p,int pos){(void)p;(void)pos;return TF1_FACE_STATE_UP;}
int condition_is_targetable_monster(Tf1EffectContext *c,int p,int pos){(void)c;return p==1&&pos==3;}
int condition_can_release(const Tf1EffectContext *c,unsigned n){(void)c;assert(n==1);return can_release;}
int condition_can_take_control(Tf1EffectContext *c,int p,int pos){return condition_is_targetable_monster(c,p,pos);}
int cost_release(Tf1EffectContext *c,unsigned n){assert(c&&n==1);++release_calls;return 1;}
int tf1_spell_accept_field_candidate(const Tf1SpellSelection *s,Tf1EffectContext *c,int p,int pos){return s->field_gate(c,p,pos);}
int tf1_spell_candidate_matches(const Tf1SpellSelection *s,uint16_t id){(void)s;(void)id;return 0;}
unsigned tf1_spell_enumerate_candidates(const Tf1SpellSelection *s,int p,Tf1CardPredicate pred){(void)s;(void)p;(void)pred;return 0;}
int tf1_spell_select_cards(const Tf1SpellSelection *s,Tf1EffectContext *c,Tf1EffectContext *prev){(void)s;(void)c;(void)prev;return 77;}
Tf1Status get_revalidated_target(Tf1EffectContext *c,unsigned i,Tf1Target *out){assert(c&&i==0);*out=(Tf1Target){1,3};return TF1_STATUS_OK;}
Tf1Status tf1_capture_field_identity(int p,int pos,Tf1FieldIdentity *out){*out=(Tf1FieldIdentity){4008,1,p,pos};return TF1_STATUS_OK;}
int get_monster_battle_state(int p,int pos){assert(p==1&&pos==3);return 1;}
Tf1Status effect_set_faceup_battle_position(Tf1EffectContext *c,const Tf1FieldIdentity *t,int attack){assert(c&&t->player==1&&attack==1);++position_calls;return TF1_STATUS_OK;}
Tf1Status effect_request_temporary_control(Tf1EffectContext *c,const Tf1FieldIdentity *t){assert(c&&t->player==1);++control_calls;return TF1_STATUS_OK;}

static int grave_move_result=1;
int tf1_host_grave_deck(int p,unsigned identity,int mode)
{assert(p==1&&identity==13&&mode==1);++commands;return grave_move_result;}
int main(void)
{
 void *m=mmap(0,0x120000,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS|MAP_32BIT,-1,0);
 Tf1EffectContext a={.card_id=4348},b=a;Tf1ModeMenu menu={2,{0x1BE,0x1BF}};
 Tf1FieldIdentity x={4008,7,0,2},y={4009,8,1,3};unsigned *phase,*result,*resolve_phase;
 assert(m!=MAP_FAILED&&(uintptr_t)m<=UINT32_MAX);g_tf1_duel_text_addr=(uint32_t)(uintptr_t)m;
 phase=(unsigned *)((char *)m+0x10CF94);result=(unsigned *)((char *)m+0x111CB4);resolve_phase=(unsigned *)((char *)m+0x10CF88);
 assert(tf1_get_chosen_mode(&a,&menu)==-1);
 assert(tf1_prepare_mode_choice(&a,&menu,0)==-1&&menu_calls==0);
 assert(tf1_prepare_mode_choice(&a,&menu,3)==0&&*phase==1&&menu_calls==1);
 *result=1;assert(tf1_prepare_mode_choice(&a,&menu,0)==0&&*phase==2);
 assert(tf1_prepare_mode_choice(&a,&menu,0)==1&&tf1_get_chosen_mode(&a,&menu)==1);
 *phase=0;assert(tf1_prepare_mode_choice(&b,&menu,1)==0);*result=1;
 assert(tf1_prepare_mode_choice(&b,&menu,3)==-1&&tf1_get_chosen_mode(&a,&menu)==1);
 *result=0;assert(tf1_prepare_mode_choice(&b,&menu,3)==0&&tf1_get_chosen_mode(&b,&menu)==0);
 b.operand_count=3;assert(tf1_get_chosen_mode(&b,&menu)==-1&&tf1_prepare_mode_choice(&b,&menu,1)==-1);b.operand_count=0;
 *(unsigned *)((char *)m+0x10C088)=1;*phase=0;
 assert(tf1_prepare_mode_choice(&b,&menu,2)==0&&*result==1&&menu_calls==2);
 assert(tf1_prepare_mode_choice(&b,&menu,2)==0);assert(tf1_prepare_mode_choice(&b,&menu,2)==1);
 assert(effect_mill_top_deck(&a,1,3)==TF1_STATUS_OK);
 assert(effect_mill_top_deck(&a,1,0)==TF1_STATUS_INVALID_ARGUMENT);
 assert(effect_discard_selected_hand(&a,0)==TF1_STATUS_OK);
 assert(effect_shuffle_selected_hand_into_deck(&a,0)==TF1_STATUS_OK);
 assert(effect_banish_selected_graveyard(&a,0)==TF1_STATUS_OK&&commands==5);
 assert(effect_shuffle_selected_graveyard_into_deck(&a,0)==TF1_STATUS_OK&&commands==7);
 grave_move_result=0;assert(effect_shuffle_selected_graveyard_into_deck(&a,0)==TF1_STATUS_TARGET_UNAVAILABLE&&commands==8);grave_move_result=1;
 valid=0;assert(effect_discard_selected_hand(&a,0)==TF1_STATUS_TARGET_UNAVAILABLE);
 assert(effect_shuffle_selected_hand_into_deck(&a,0)==TF1_STATUS_TARGET_UNAVAILABLE);
 assert(effect_banish_selected_graveyard(&a,0)==TF1_STATUS_TARGET_UNAVAILABLE&&commands==8);valid=1;
 *resolve_phase=0x80;assert(tf1_resolve_reorder_top_deck(&a,3)==0x7F);
 *resolve_phase=0x7F;assert(tf1_resolve_reorder_top_deck(&a,3)==0x7E);
 *resolve_phase=0x7E;assert(tf1_resolve_reorder_top_deck(&a,3)==0&&orders==3);
 a.card_id=4347;assert(effect_exchange_monster_control(&a,&x,&y)==TF1_STATUS_OK&&records==2&&swaps==1);
 allowed=0;assert(effect_exchange_monster_control(&a,&x,&y)==TF1_STATUS_TARGET_UNAVAILABLE&&records==2);allowed=1;
 source_blocked=1;assert(effect_exchange_monster_control(&a,&x,&y)==TF1_STATUS_TARGET_UNAVAILABLE&&swaps==1);source_blocked=0;
 valid=0;assert(effect_exchange_monster_control(&a,&x,&y)==TF1_STATUS_TARGET_UNAVAILABLE&&records==2);
 valid=1;a=(Tf1EffectContext){.card_id=4348};
 {
  const Tf1Effect *program=&tf1_card_4348.effects[0];
  assert(program->check_feasibility.target.check_feasibility(&a,0)==2);
  *(unsigned *)((char *)m+0x10C088)=0;*phase=0;
  assert(program->prepare_cost.target.prepare_cost(&a,0)==0);*result=0;
  assert(program->prepare_cost.target.prepare_cost(&a,0)==0);
  assert(program->prepare_cost.target.prepare_cost(&a,0)==1&&release_calls==0);
  assert(program->accept_candidate.target.accept_candidate(&a,1,3));
  assert(program->select_operands.target.select_operands(&a,0)==77);
  assert(program->resolve.target.resolve(&a,0)==0&&position_calls==1&&control_calls==0);
  *phase=0;a.operand_count=a.cardref_count=0;
  assert(program->prepare_cost.target.prepare_cost(&a,0)==0);*result=1;
  assert(program->prepare_cost.target.prepare_cost(&a,0)==0);
  assert(program->prepare_cost.target.prepare_cost(&a,0)==1&&release_calls==1);
  assert(program->resolve.target.resolve(&a,0)==0&&control_calls==1&&position_calls==1);
  can_release=0;*phase=0;assert(program->prepare_cost.target.prepare_cost(&a,0)==0);*result=1;
  assert(program->prepare_cost.target.prepare_cost(&a,0)==-1&&release_calls==1);
 }
 munmap(m,0x120000);return 0;
}
