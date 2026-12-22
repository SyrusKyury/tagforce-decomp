#define _GNU_SOURCE
#include <assert.h>
#include <string.h>
#include <sys/mman.h>
#include "tf1_authoring_protocols.h"
#include "tf1_stat_formula_backend.h"
volatile uint32_t g_tf1_duel_text_addr;
static Tf1OffFieldCard selected={.card_id=5648,.identity=33,.zone=TF1_ZONE_HAND,.player=0};
static int stale,normal_allowed=0x50,stale_provider,full,trap_type=0x17,have=2,deck=2,queued,providers=1;
static unsigned starts,sets,reveals,records,menu_calls,candidate_calls;
static unsigned last_mask;
int get_effect_controller(const Tf1EffectContext *c){assert(c);return c->source_event&1u;}
Tf1Status get_selected_off_field_card_in_zone(Tf1EffectContext *c,unsigned i,Tf1OffFieldZone zone,Tf1OffFieldCard *out)
{assert(c&&i==0);if(stale||zone!=selected.zone)return TF1_STATUS_TARGET_UNAVAILABLE;*out=selected;return TF1_STATUS_OK;}
int condition_card_is_monster(uint16_t id){return id==5648;}
int tf1_host_normal_provider(int p,unsigned serial){assert(!p&&serial==33);if(stale_provider)stale=1;return normal_allowed;}
void tf1_host_start_normal(int p,unsigned serial,int set,int extra){assert(!p&&serial==33&&set==1&&extra==0);++starts;}
int get_card_base_type(uint16_t id){assert(id==5648);return trap_type;}
int condition_card_is_nonfield_spell(uint16_t id){(void)id;return 0;}
uint16_t get_field_card_id_in_any_zone(int p,int pos){assert(!p&&pos>=5&&pos<10);return full?5000:0;}
void tf1_host_generic_set(int p,int z,unsigned serial,int to,unsigned pos,unsigned a,unsigned b)
{assert(!p&&z==TF1_ZONE_HAND&&serial==33&&!to&&pos==5&&!a&&!b);++sets;}
void tf1_host_public_reveal(unsigned cmd,unsigned serial,unsigned a,unsigned b){assert(cmd==0x2B&&serial==33&&!a&&!b);++reveals;}
Tf1Status tf1_revalidate_field_identity(const Tf1FieldIdentity *t){return t&&t->serial==42&&!stale?TF1_STATUS_OK:TF1_STATUS_TARGET_UNAVAILABLE;}
Tf1FaceState get_field_face_state(int p,int pos){assert(!p&&pos<5);return TF1_FACE_STATE_UP;}
int tf1_stat_formula_backend_has_provider(uint16_t id,Tf1StatSourceKind kind){return providers&&id==5648&&kind==TF1_STAT_SOURCE_CONTINUOUS;}
int tf1_host_continuous_source(Tf1EffectContext *c,int p,int pos,unsigned key,unsigned cls,unsigned value)
{assert(c&&!p&&pos==1&&key==0&&cls==7&&!value);++records;return 1;}
int condition_can_pay_field_counter_cost(const Tf1FieldIdentity *t,int actor,unsigned n,int release)
{assert(!actor&&!release);return !stale&&t->serial==42&&have>=(int)n;}
int condition_can_mill_top_deck_cost(Tf1EffectContext *c,unsigned n){assert(c);return deck>=(int)n;}
int cost_mill_top_deck(Tf1EffectContext *c,unsigned n){assert(c);if(deck<(int)n)return 0;deck-=n;++queued;return 1;}
int cost_pay_field_counters(Tf1EffectContext *c,const Tf1FieldIdentity *t,unsigned n,int release)
{assert(c&&t->serial==42&&!release);if(have<(int)n)return -1;have-=n;++queued;return 1;}
void tf1_host_mode_menu(unsigned prompt,unsigned a,unsigned b,unsigned cc,unsigned d,unsigned mask)
{assert(prompt==0x103&&a==0x1D3&&b==0x1D4&&!cc&&!d);++menu_calls;last_mask=mask;}
int select_target(Tf1EffectContext *c,Tf1EffectContext *p){(void)p;assert(!c->cardref_count);c->cardref_count=c->operand_count=1;c->operand[0]=123;return 1;}
int tf1_candidate_dispatch_selector_append1(Tf1EffectContext *c,Tf1EffectContext *p)
{(void)p;assert(c->cardref_count==1&&c->operand[0]==123);c->cardref_count=c->operand_count=2;c->operand[1]=456;return 1;}
void tf1_host_normal_candidate(int p,int z,int index){assert(!p&&z==TF1_ZONE_HAND&&index==0);++candidate_calls;}
int get_off_field_zone_count(int p,Tf1OffFieldZone z){assert(!p&&z==TF1_ZONE_HAND);return 1;}
static void phase(unsigned v){*(unsigned *)(uintptr_t)(g_tf1_duel_text_addr+0x10CF88)=v;}
static void choice(unsigned v){*(unsigned *)(uintptr_t)(g_tf1_duel_text_addr+0x111CB4)=v;}
int main(void)
{
 void *memory=mmap((void *)0x09000000,0x120000,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS|MAP_FIXED_NOREPLACE,-1,0);
 Tf1EffectContext c={.card_id=4348,.operand_count=1,.cardref_count=1};Tf1FieldIdentity a={5648,42,0,0},b={4008,42,0,1};
 Tf1PaymentAtom atoms[3]={{TF1_PAY_FIELD_COUNTERS,1,a},{TF1_PAY_FIELD_COUNTERS,1,a},{.kind=TF1_PAY_DECK_MILL,.amount=1}};
 Tf1PaymentReport report={99,99};const Tf1ModeMenu menu={2,{0x1D3,0x1D4}};Tf1OrderedModes modes={0};
 assert(memory!=MAP_FAILED);g_tf1_duel_text_addr=(uintptr_t)memory;
 assert(condition_can_normal_summon_selected(&c,0,0));normal_allowed=0x40;assert(!condition_can_normal_summon_selected(&c,0,0));normal_allowed=0x50;
 stale_provider=1;assert(!condition_can_normal_summon_selected(&c,0,0));stale=stale_provider=0;
 phase(0x80);assert(tf1_resolve_normal_summon_selected(&c,0,0)==0x7F&&starts==1);phase(0x7F);assert(tf1_resolve_normal_summon_selected(&c,0,0)==0&&!c.operand[4]&&starts==1);
 assert(effect_set_selected_spell_trap(&c,0,TF1_ZONE_HAND)==TF1_STATUS_OK&&sets==1);full=1;assert(effect_set_selected_spell_trap(&c,0,TF1_ZONE_HAND)==TF1_STATUS_TARGET_UNAVAILABLE&&sets==1);full=0;trap_type=0x16;assert(effect_set_selected_spell_trap(&c,0,TF1_ZONE_HAND)==TF1_STATUS_TARGET_UNAVAILABLE);trap_type=0x17;
 assert(effect_reveal_selected_off_field(&c,0,TF1_ZONE_HAND)==TF1_STATUS_OK&&reveals==1);
 stale=1;assert(effect_reveal_selected_off_field(&c,0,TF1_ZONE_HAND)==TF1_STATUS_TARGET_UNAVAILABLE&&reveals==1);stale=0;
 assert(effect_attach_continuous_source(&c,&a,&b)==TF1_STATUS_OK&&records==1);providers=0;assert(effect_attach_continuous_source(&c,&a,&b)==TF1_STATUS_TARGET_UNAVAILABLE&&records==1);providers=1;
 have=1;assert(!tf1_payment_plan_available(&c,atoms,3));assert(tf1_pay_plan(&c,atoms,3,&report)==TF1_STATUS_TARGET_UNAVAILABLE&&report.dispatched==0&&report.requested==3&&!queued);
 have=2;deck=0;assert(!tf1_payment_plan_available(&c,atoms,3)&&have==2&&!queued);deck=2;
 assert(tf1_pay_plan(&c,atoms,3,&report)==TF1_STATUS_OK&&report.requested==3&&report.dispatched==3&&have==0&&deck==1&&queued==3);
 atoms[1].resource.serial=41;have=2;queued=0;assert(!tf1_payment_plan_available(&c,atoms,3)&&!queued);
 phase(0x80);assert(tf1_resolve_ordered_modes(&c,&menu,3,2,0,&modes)==TF1_STATUS_OK&&!modes.ready&&last_mask==3);
 choice(1);phase(0x7F);assert(tf1_resolve_ordered_modes(&c,&menu,3,2,0,&modes)==TF1_STATUS_OK&&!modes.ready&&last_mask==1);
 choice(1);phase(0x7E);assert(tf1_resolve_ordered_modes(&c,&menu,3,2,0,&modes)==TF1_STATUS_TARGET_UNAVAILABLE);
 choice(0);assert(tf1_resolve_ordered_modes(&c,&menu,3,2,0,&modes)==TF1_STATUS_OK&&modes.ready&&modes.count==2&&modes.packed==1);
 phase(0x80);assert(tf1_resolve_ordered_modes(&c,&menu,3,2,1,&modes)==TF1_STATUS_OK);choice(1);phase(0x7F);assert(tf1_resolve_ordered_modes(&c,&menu,3,2,1,&modes)==TF1_STATUS_OK&&last_mask==3);phase(0x7E);assert(tf1_resolve_ordered_modes(&c,&menu,3,2,1,&modes)==TF1_STATUS_OK&&modes.ready&&modes.packed==5);
 memset(&c,0,sizeof c);assert(tf1_select_field_then_off_field(&c,NULL)==0&&c.operand[0]==123&&c.cardref_count==1);assert(tf1_select_field_then_off_field(&c,NULL)==1&&c.operand[0]==123&&c.operand[1]==456&&c.cardref_count==2&&!c.operand[4]);
 *(uint32_t *)(uintptr_t)(g_tf1_duel_text_addr+TF1_DUEL_PLAYER_STATE_OFFSET+TF1_DUEL_HAND_ARRAY_OFFSET)=5648u|(1u<<13)|(16u<<22);
 {
 Tf1PaymentAtom counter={TF1_PAY_FIELD_COUNTERS,3,{.player=0,.position=0,.serial=42,.card_id=5648}};
 Tf1PaymentAtom mill={.kind=TF1_PAY_DECK_MILL,.amount=1};
 Tf1PaymentAlternative alternatives[2]={{&counter,1},{&mill,1}};unsigned chosen=99;int before=queued;
 assert(tf1_choose_payment_alternative(&c,alternatives,2,&chosen)==TF1_STATUS_OK&&chosen==1&&queued==before);
 counter.amount=1;assert(tf1_choose_payment_alternative(&c,alternatives,2,&chosen)==TF1_STATUS_OK&&chosen==0&&queued==before);
 counter.amount=3;mill.amount=99;chosen=99;assert(tf1_choose_payment_alternative(&c,alternatives,2,&chosen)==TF1_STATUS_TARGET_UNAVAILABLE&&chosen==99&&queued==before);
 }
 assert(candidates_add_normal_summon_hand(0,0)==1&&candidate_calls==1);
 munmap(memory,0x120000);return 0;
}
