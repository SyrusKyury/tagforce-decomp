#include "tf1_authoring_protocols.h"
#include "tf1_engine.h"
#include "tf1_deck_tools.h"
#include "tf1_monster_tools.h"
#include "tf1_counters.h"
#include "tf1_stat_formula_backend.h"
static int ready(void){return g_tf1_duel_text_addr&&g_tf1_duel_text_addr<=UINT32_MAX-0x112910u;}
int tf1_authoring_resolution_phase(void){return ready()?(int)*(const volatile unsigned *)(uintptr_t)(g_tf1_duel_text_addr+0x10CF88u):-1;}
static unsigned phase(void){return *(const volatile unsigned *)(uintptr_t)(g_tf1_duel_text_addr+0x10CF88u);}
static int selected_normal(Tf1EffectContext *c,unsigned operand,int set,Tf1OffFieldCard *out)
{
 typedef int (*Provider)(int,unsigned);Provider provider;Tf1OffFieldCard t;int mask;
 if(!c||!out||(set!=0&&set!=1)||!ready()||get_selected_off_field_card_in_zone(c,operand,TF1_ZONE_HAND,&t)!=TF1_STATUS_OK||t.player!=get_effect_controller(c)||t.identity>511||!condition_card_is_monster(t.card_id))return 0;
#ifdef TF1_HOST_TEST
 extern int tf1_host_normal_provider(int,unsigned);provider=tf1_host_normal_provider;
#else
 provider=(Provider)tf1_engine_address(0x235E8u);
#endif
 mask=provider(t.player,t.identity);
 if(!(mask&(set?0x40:0x10)))return 0;
 if(get_selected_off_field_card_in_zone(c,operand,TF1_ZONE_HAND,out)!=TF1_STATUS_OK||out->identity!=t.identity||out->card_id!=t.card_id)return 0;
 return 1;
}
int condition_can_normal_summon_selected(Tf1EffectContext *c,unsigned operand,int set)
{Tf1OffFieldCard t;return selected_normal(c,operand,set,&t);}
int tf1_resolve_normal_summon_selected(Tf1EffectContext *c,unsigned operand,int set)
{
 Tf1OffFieldCard t;
 if(!c||!ready()||c->operand_count>4||c->cardref_count>4)return 0;
 if(phase()==0x80){
  if(!selected_normal(c,operand,set,&t))return 0;
#ifdef TF1_HOST_TEST
  extern void tf1_host_start_normal(int,unsigned,int,int);tf1_host_start_normal(t.player,t.identity,!set,0);
#else
  ((void (*)(int,unsigned,int,int))tf1_engine_address(0x26528u))(t.player,t.identity,!set,0);
#endif
  c->operand[4]=0x6A01;return 0x7F;
 }
 if(phase()==0x7F&&c->operand[4]==0x6A01)c->operand[4]=0;
 return 0;
}
Tf1Status effect_set_selected_spell_trap(Tf1EffectContext *c,unsigned operand,Tf1OffFieldZone zone)
{
 Tf1OffFieldCard t;Tf1Status s;int p,type;unsigned pos;
 if(!c||(zone!=TF1_ZONE_HAND&&zone!=TF1_ZONE_DECK&&zone!=TF1_ZONE_GRAVEYARD))return TF1_STATUS_INVALID_ARGUMENT;
 if(!ready())return TF1_STATUS_ENGINE_UNAVAILABLE;
 s=get_selected_off_field_card_in_zone(c,operand,zone,&t);if(s!=TF1_STATUS_OK)return s;
 p=get_effect_controller(c);type=get_card_base_type(t.card_id);
 if(t.player!=p||t.identity>511||(type!=0x17&&!condition_card_is_nonfield_spell(t.card_id)))return TF1_STATUS_TARGET_UNAVAILABLE;
 for(pos=5;pos<10;++pos)if(!get_field_card_id_in_any_zone(p,pos))break;
 if(pos==10)return TF1_STATUS_TARGET_UNAVAILABLE;
#ifdef TF1_HOST_TEST
 extern void tf1_host_generic_set(int,int,unsigned,int,unsigned,unsigned,unsigned);tf1_host_generic_set(p,zone,t.identity,p,pos,0,0);
#else
 ((void (*)(int,int,unsigned,int,unsigned,unsigned,unsigned))tf1_engine_address(0xC440Cu))(p,zone,t.identity,p,pos,0,0);
#endif
 return TF1_STATUS_OK;
}
Tf1Status effect_reveal_selected_off_field(Tf1EffectContext *c,unsigned operand,Tf1OffFieldZone zone)
{
 Tf1OffFieldCard t;Tf1Status s;
 if(!c||zone<TF1_ZONE_HAND||zone>TF1_ZONE_BANISHED)return TF1_STATUS_INVALID_ARGUMENT;
 if(!ready())return TF1_STATUS_ENGINE_UNAVAILABLE;
 s=get_selected_off_field_card_in_zone(c,operand,zone,&t);if(s!=TF1_STATUS_OK)return s;
 if(t.identity>511)return TF1_STATUS_TARGET_UNAVAILABLE;
#ifdef TF1_HOST_TEST
 extern void tf1_host_public_reveal(unsigned,unsigned,unsigned,unsigned);tf1_host_public_reveal(0x2B,t.identity,0,0);
#else
 ((void (*)(unsigned,unsigned,unsigned,unsigned))tf1_engine_address(0xCD700u))(0x2B,t.identity,0,0);
#endif
 return TF1_STATUS_OK;
}
Tf1Status effect_attach_continuous_source(Tf1EffectContext *c,const Tf1FieldIdentity *source,const Tf1FieldIdentity *target)
{
 Tf1Status s;typedef int (*Produce)(Tf1EffectContext *,int,int,unsigned,unsigned,unsigned);Produce produce;
 if(!c||!source||!target||source->player>1||source->position>=11||target->player>1||target->position>=5||
 (source->player==target->player&&source->position==target->position))return TF1_STATUS_INVALID_ARGUMENT;
 if(!ready())return TF1_STATUS_ENGINE_UNAVAILABLE;
 if(!tf1_stat_formula_backend_has_provider(source->card_id,TF1_STAT_SOURCE_CONTINUOUS))return TF1_STATUS_TARGET_UNAVAILABLE;
 s=tf1_revalidate_field_identity(source);if(s!=TF1_STATUS_OK)return s;
 s=tf1_revalidate_field_identity(target);if(s!=TF1_STATUS_OK)return s;
 if(get_field_face_state(source->player,source->position)!=TF1_FACE_STATE_UP||get_field_face_state(target->player,target->position)!=TF1_FACE_STATE_UP)return TF1_STATUS_TARGET_UNAVAILABLE;
#ifdef TF1_HOST_TEST
 extern int tf1_host_continuous_source(Tf1EffectContext *,int,int,unsigned,unsigned,unsigned);produce=tf1_host_continuous_source;
#else
 produce=(Produce)tf1_engine_address(0xC14E4u);
#endif
 return produce(c,target->player,target->position,source->player|((unsigned)source->position<<8),7u,0u)?TF1_STATUS_OK:TF1_STATUS_TARGET_UNAVAILABLE;
}
int tf1_payment_plan_available(Tf1EffectContext *c,const Tf1PaymentAtom *atoms,unsigned count)
{
 unsigned i,j,deck=0;int actor;
 if(!c||!atoms||!count||count>8||!ready())return 0;
 actor=get_effect_controller(c);if(actor<0||actor>1)return 0;
 for(i=0;i<count;++i){unsigned sum=0;
  if(!atoms[i].amount||atoms[i].amount>32767)return 0;
  if(atoms[i].kind==TF1_PAY_DECK_MILL){if(deck>32767-atoms[i].amount)return 0;deck+=atoms[i].amount;}
  else if(atoms[i].kind==TF1_PAY_FIELD_COUNTERS){
   for(j=0;j<count;++j)if(atoms[j].kind==TF1_PAY_FIELD_COUNTERS&&atoms[j].resource.player==atoms[i].resource.player&&atoms[j].resource.position==atoms[i].resource.position){
    if(atoms[j].resource.serial!=atoms[i].resource.serial||atoms[j].resource.card_id!=atoms[i].resource.card_id||atoms[j].amount>32767-sum)return 0;
    sum+=atoms[j].amount;
   }
   if(!condition_can_pay_field_counter_cost(&atoms[i].resource,actor,sum,0))return 0;
  }else return 0;
 }
 return !deck||condition_can_mill_top_deck_cost(c,deck);
}
Tf1Status tf1_pay_plan(Tf1EffectContext *c,const Tf1PaymentAtom *atoms,unsigned count,Tf1PaymentReport *out)
{
 Tf1PaymentReport report={count,0};unsigned i;
 if(!out||!c||!atoms||!count||count>8)return TF1_STATUS_INVALID_ARGUMENT;
 if(!ready())return TF1_STATUS_ENGINE_UNAVAILABLE;
 if(!tf1_payment_plan_available(c,atoms,count)){*out=report;return TF1_STATUS_TARGET_UNAVAILABLE;}
 for(i=0;i<count;++i){int ok=atoms[i].kind==TF1_PAY_DECK_MILL?cost_mill_top_deck(c,atoms[i].amount):cost_pay_field_counters(c,&atoms[i].resource,atoms[i].amount,0);
  if(ok!=1){*out=report;return TF1_STATUS_TARGET_UNAVAILABLE;}++report.dispatched;
 }
 *out=report;return TF1_STATUS_OK;
}

#include "tf1_candidate_registry.h"
int tf1_select_field_then_off_field(Tf1EffectContext *c,Tf1EffectContext *previous)
{
 int result;
 if(!c||!ready()||c->cardref_count>2||c->operand_count!=c->cardref_count)return -1;
 if(c->operand[4]!=0x6E01){
  if(c->cardref_count>1)return -1;
  result=select_target(c,previous);if(result!=1)return result;
  if(c->cardref_count!=1||c->operand_count!=1)return -1;
  c->operand[4]=0x6E01;*(volatile unsigned *)(uintptr_t)(g_tf1_duel_text_addr+0x10CF98u)=0;return 0;
 }
 result=tf1_candidate_dispatch_selector_append1(c,previous);
 if(result==1){if(c->cardref_count!=2||c->operand_count!=2)return -1;c->operand[4]=0;}
 return result;
}

unsigned candidates_add_normal_summon_hand(int player,int set)
{
 typedef int (*Provider)(int,unsigned);typedef void (*Insert)(int,int,int);Provider provider;Insert insert;int count;unsigned i,added=0;
 if(!ready()||player<0||player>1||(set!=0&&set!=1))return 0;
 count=get_off_field_zone_count(player,TF1_ZONE_HAND);if(count<0||count>128)return 0;
#ifdef TF1_HOST_TEST
 extern int tf1_host_normal_provider(int,unsigned);provider=tf1_host_normal_provider;
 extern void tf1_host_normal_candidate(int,int,int);insert=tf1_host_normal_candidate;
#else
 provider=(Provider)tf1_engine_address(0x235E8u);insert=(Insert)tf1_engine_address(TF1_DUEL_CANDIDATE_INSERT_OFFSET);
#endif
 for(i=0;i<(unsigned)count;++i){uint32_t raw=*(const volatile uint32_t *)(uintptr_t)(g_tf1_duel_text_addr+TF1_DUEL_PLAYER_STATE_OFFSET+player*TF1_DUEL_PLAYER_STATE_STRIDE+TF1_DUEL_HAND_ARRAY_OFFSET+i*4u);unsigned serial=((raw>>13)&1u)|(((raw>>22)&255u)<<1);
  if((raw&TF1_CARD_ID_MASK)&&condition_card_is_monster(raw&TF1_CARD_ID_MASK)&&(provider(player,serial)&(set?0x40:0x10))){insert(player,TF1_ZONE_HAND,i);++added;}}
 return added;
}

Tf1Status tf1_choose_payment_alternative(Tf1EffectContext *c,const Tf1PaymentAlternative *plans,unsigned count,unsigned *out)
{unsigned i;if(!c||!plans||!out||!count||count>8)return TF1_STATUS_INVALID_ARGUMENT;
 for(i=0;i<count;++i)if(!plans[i].atoms||!plans[i].count||plans[i].count>8)return TF1_STATUS_INVALID_ARGUMENT;
 if(!ready())return TF1_STATUS_ENGINE_UNAVAILABLE;
 for(i=0;i<count;++i)if(tf1_payment_plan_available(c,plans[i].atoms,plans[i].count)){*out=i;return TF1_STATUS_OK;}
 return TF1_STATUS_TARGET_UNAVAILABLE;}
