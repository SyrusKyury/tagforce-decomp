#define _GNU_SOURCE
#include <assert.h>
#include <stdint.h>
#include <string.h>
#include <sys/mman.h>
#include "tf1_card_program.h"
#include "tf1_dependent_selection.h"
#include "tf1_state.h"

extern const Tf1Card tf1_card_4345;
volatile uint32_t g_tf1_duel_text_addr;
typedef struct Card { Tf1FieldIdentity id; int attack, defense, face; } Card;
static Card board[2][11];
static Tf1FieldIdentity refs[2];
static Tf1Target next[2];
static int hand_moves, deck_moves, negated;
int get_effect_controller(const Tf1EffectContext *c) { (void)c; return 0; }
int get_effect_opponent(const Tf1EffectContext *c) { (void)c; return 1; }
Tf1Status tf1_capture_field_identity(int p,int pos,Tf1FieldIdentity *out)
{
    if (!out || p<0 || p>1 || pos<0 || pos>=11) return TF1_STATUS_INVALID_ARGUMENT;
    if (!board[p][pos].id.card_id) return TF1_STATUS_TARGET_UNAVAILABLE;
    *out=board[p][pos].id; return TF1_STATUS_OK;
}
Tf1Status tf1_revalidate_field_identity(const Tf1FieldIdentity *id)
{
    Tf1FieldIdentity now;
    if (!id || tf1_capture_field_identity(id->player,id->position,&now)!=TF1_STATUS_OK) return TF1_STATUS_TARGET_UNAVAILABLE;
    return now.serial==id->serial && now.card_id==id->card_id ? TF1_STATUS_OK : TF1_STATUS_TARGET_UNAVAILABLE;
}
Tf1FaceState get_field_face_state(int p,int pos) { return board[p][pos].face ? TF1_FACE_STATE_UP : TF1_FACE_STATE_DOWN; }
int condition_is_targetable_monster(Tf1EffectContext *c,int p,int pos) { (void)c; return pos<5 && board[p][pos].id.card_id; }
Tf1Status tf1_read_effective_monster_state(const Tf1FieldIdentity *id,Tf1EffectiveMonsterState *out)
{
    if (tf1_revalidate_field_identity(id)!=TF1_STATUS_OK) return TF1_STATUS_TARGET_UNAVAILABLE;
    *out=(Tf1EffectiveMonsterState){.attack=board[id->player][id->position].attack,.defense=board[id->player][id->position].defense};
    return TF1_STATUS_OK;
}
Tf1Status get_selected_target(Tf1EffectContext *c,unsigned i,Tf1Target *out)
{
    if (i>=c->cardref_count || tf1_revalidate_field_identity(refs+i)!=TF1_STATUS_OK) return TF1_STATUS_TARGET_UNAVAILABLE;
    *out=(Tf1Target){refs[i].player,refs[i].position}; return TF1_STATUS_OK;
}
int tf1_spell_accept_field_candidate(const Tf1SpellSelection *s,Tf1EffectContext *c,int p,int pos)
{ return s->field_gate(c,p,pos); }
int select_target(Tf1EffectContext *c,Tf1EffectContext *previous)
{
    unsigned i=c->cardref_count; const Tf1Effect *fx=tf1_card_4345.effects; (void)previous;
    assert(i<2 && fx->accept_candidate.target.accept_candidate(c,next[i].player,next[i].position));
    assert(tf1_capture_field_identity(next[i].player,next[i].position,refs+i)==TF1_STATUS_OK);
    ++c->cardref_count; ++c->operand_count; return 1;
}
int condition_effect_is_negated(const Tf1EffectContext *c) { (void)c; return negated; }
Tf1Status effect_return_to_hand(Tf1EffectContext *c,Tf1Target t)
{ (void)c; assert(t.player==0 && t.position==1); ++hand_moves; return TF1_STATUS_OK; }
Tf1Status effect_return_to_deck_bottom(Tf1EffectContext *c,Tf1Target t)
{ (void)c; assert(t.player==1 && t.position==0); ++deck_moves; return TF1_STATUS_OK; }
static int any(Tf1EffectContext *c,unsigned role,const Tf1FieldIdentity *prefix,const Tf1FieldIdentity *candidate)
{ (void)c;(void)role;(void)prefix;(void)candidate; return 1; }
static void put(int p,int pos,unsigned serial,int atk,int def)
{ board[p][pos]=(Card){{4008,(uint16_t)serial,(uint8_t)p,(uint8_t)pos},atk,def,1}; }
int main(void)
{
    void *memory=mmap((void *)0x09000000,0x120000,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS|MAP_FIXED_NOREPLACE,-1,0);
    Tf1EffectContext c={.card_id=4345}; const Tf1Effect *fx=tf1_card_4345.effects;
    const Tf1DependentFieldPlan unrestricted={any};
    Tf1FieldIdentity out[2]={{123,4,0,0},{456,5,0,1}}, saved[2];
    assert(memory!=MAP_FAILED);g_tf1_duel_text_addr=(uintptr_t)memory;
    assert(!tf1_dependent_field_available(&unrestricted,&c));
    put(0,0,10,100,500);
    assert(!tf1_dependent_field_available(&unrestricted,&c)); /* one physical card cannot fill two roles */
    put(0,1,11,100,1500);put(0,2,12,100,2500);
    assert(!fx->check_feasibility.target.check_feasibility(&c,0)); /* independent own match isn't enough */
    put(1,0,20,1000,100);put(1,1,21,2000,100);
    assert(fx->check_feasibility.target.check_feasibility(&c,0)==2);
    assert(!fx->accept_candidate.target.accept_candidate(&c,0,0)); /* dead-end first choice */
    assert(fx->accept_candidate.target.accept_candidate(&c,0,1));
    assert(fx->accept_candidate.target.accept_candidate(&c,0,2));
    next[0]=(Tf1Target){0,1};next[1]=(Tf1Target){1,0};
    *(unsigned *)(uintptr_t)(g_tf1_duel_text_addr+0x10CF98)=99;
    assert(fx->select_operands.target.select_operands(&c,NULL)==0 && c.cardref_count==1);
    assert(!*(unsigned *)(uintptr_t)(g_tf1_duel_text_addr+0x10CF98));
    assert(!fx->accept_candidate.target.accept_candidate(&c,1,1)); /* B ATK2000 > A DEF1500 */
    assert(fx->accept_candidate.target.accept_candidate(&c,1,0));
    { Tf1FieldIdentity saved_first=refs[0];
      refs[0]=board[0][2].id;
      assert(fx->accept_candidate.target.accept_candidate(&c,1,1));
      refs[0]=saved_first;
      assert(!fx->accept_candidate.target.accept_candidate(&c,1,1)); }

    assert(!tf1_dependent_field_accept(&unrestricted,&c,0,1)); /* duplicate physical card */
    assert(fx->select_operands.target.select_operands(&c,NULL)==1 && c.cardref_count==2);
    assert(tf1_dependent_field_accept(&unrestricted,&c,0,1)); /* full-pair native revalidation */
    assert(!tf1_dependent_field_accept(&unrestricted,&c,0,2));
    /* Constraint changed while chain pending: neither visible operation may run. */
    board[1][0].attack=1600;
    assert(!fx->resolve.target.resolve(&c,NULL) && !hand_moves && !deck_moves);
    board[1][0].attack=1000;
    negated=1;assert(!fx->resolve.target.resolve(&c,NULL)&&!hand_moves&&!deck_moves);negated=0;
    assert(!fx->resolve.target.resolve(&c,NULL)&&hand_moves==1&&deck_moves==1);
    memcpy(saved,out,sizeof out);board[0][1].id.serial=99;
    assert(tf1_get_dependent_field_pair(&unrestricted,&c,out)==TF1_STATUS_TARGET_UNAVAILABLE);
    assert(!memcmp(out,saved,sizeof out)); /* same-name replacement is not the old reference */
    board[0][1].id.serial=11;board[1][0].id.serial=11;
    assert(tf1_get_dependent_field_pair(&unrestricted,&c,out)==TF1_STATUS_TARGET_UNAVAILABLE);
    assert(!memcmp(out,saved,sizeof out));
    assert(tf1_get_dependent_field_pair(NULL,&c,out)==TF1_STATUS_INVALID_ARGUMENT);
    c.operand_count=1;assert(tf1_select_dependent_field(&unrestricted,&c,NULL)==-1);
    munmap(memory,0x120000);return 0;
}
