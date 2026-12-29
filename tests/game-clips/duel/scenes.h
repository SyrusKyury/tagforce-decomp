/* The game's own queue of scenes in a program of tests/game-duel, with a list of what is shown in place of the player and of the characters. */
/* The game's file as it is; the names that duel_test.c or the test's small C library already have get others. */
#define memset scene_memset
#define memcpy scene_memcpy
#define card_get_level scene_card_level
#define game_state_get scene_state
#define game_state2_get scene_state2
#define sysvar_get_a98 scene_watched
static void *scene_state(void);
#include "../../../src/libduel_mgr/dmgr_event.c"
#undef dd_voice_state
#undef dd_voice_set
#undef dd_voice_play
#undef memset
#undef memcpy
#undef card_get_level
#undef game_state_get
#undef game_state2_get
#undef sysvar_get_a98
unsigned int card_get_level(int id);
void *scene_memset(void *d, int c, unsigned int n) { return memset(d, c, n); }
void *scene_memcpy(void *d, const void *s, unsigned int n) { return memcpy(d, s, n); }
int scene_card_level(int id) { return card_get_level(id); }

DuelMgr dmgr;
static DmgrGameHdr header;
static int option = 1, watched, voices, frames, plays, none;
static char shown[400];
static void note(const char *s) { int n = 0; while (shown[n]) n++; while (*s && n < (int)sizeof(shown) - 1) shown[n++] = *s++; shown[n] = 0; }
static void note_number(int v) { char b[2] = { '0' + v % 10, 0 }; if (v > 9) note_number(v / 10); note(b); }

/* the video of slot s at moment m, effect e has the number 1000 + 100 s + 10 m + e; `none`: a bit for each moment without videos */
int host_clip_find(int card, int moment, int effect)
{
    int slot = host_card_slot(card);

    if (slot < 0) return -1;
    return none >> moment & 1 ? -1 : 1000 + 100 * slot + 10 * moment + (moment == HOST_CLIP_EFFECT ? effect : 0);
}
/* character 47 of the player has videos for the scenes with a bit in `scenes`, the video of scene n has the number 2000 + n; bit 8: of all others */
static int scenes;
int host_clip_character(int character, int scene)
{
    if (character != 47) return -1;
    return scenes >> scene & 1 ? 2000 + scene : scenes >> HOST_SCENE_OTHER & 1 ? 2000 + HOST_SCENE_OTHER : -1;
}
int host_clip_play(int n) { note(voices > 0 ? "[too early " : "["); note_number(n - 1000); note("]"); plays++; return 1; }
int sys_frame_end(void) { frames++; return 1; }

static void *scene_state(void) { return &header; }
void *scene_state2(void) { static unsigned char state[0x400]; return state; }
int scene_watched(void) { return watched; }
unsigned int cfg_get_flag(int which) { return which == 0 ? option : 0; }
int dd_voice_active(void) { return 0; }
void dd_voice_enable(int on) { (void)on; }
void dd_voice_state(int slot, int kind) { (void)slot; (void)kind; note("v"); voices = 3; }
void dd_voice_play(int a, int b) { (void)a; (void)b; }
void dd_voice_set(int card) { (void)card; }
int dd_voice_idle(void) { return voices > 0 && voices-- > 0; }             /* the character speaks for three pictures */
void dd_state_se_play(int a) { (void)a; }
void dd_movie_preload(int a, int b) { (void)a; (void)b; }
int dd_movie_show(int a, int b, int c) { (void)a; (void)b; (void)c; note("GAME"); return 0; }
int snd_is_muted(void) { return 1; }
int snd_count_bgm(void) { return 0; }
int snd_count_se(void) { return 0; }
void dd_event_dispatch(int cmd, int a, int b, int c) { (void)cmd; (void)a; (void)b; (void)c; }
void frame_counter_reset(void) { }
unsigned int frame_counter_get(void) { return 0; }
void se_play(int id) { (void)id; }
void bgm_play(int id) { (void)id; }
void bgm_fade_out(int x, int ms) { (void)x; (void)ms; }
int gamestate_slot_snd(int slot, int arg) { (void)slot; (void)arg; return 0; }
void dmgr_answer_time_reset(void) { }
void bgm_cmd(int a) { (void)a; }
void stat_event_record(int a, int b) { (void)a; (void)b; }
unsigned short scene_stack_peek_arg(unsigned short scene) { (void)scene; return 0; }
void req_flag_set(int i) { (void)i; }

static void draw(void)                                                    /* the pictures of the game until no scene waits */
{
    int n;

    for (n = 0; n < 100 && dmgr.queue.head != dmgr.queue.tail; n++) dmgr_events_draw();
    if (n == 100) { say("FAIL the queue does not end\n"); stop(); }
}
