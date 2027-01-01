/* Save and Next day of the menu while walking around, on the side of the story (docs/features/F489): the game's own s_mode.c and s_story.c, from the
   reason that ends the walk to the room that opens again. Everything that matters is written down in the order in which it happens. */
#include "check.h"
#include "libstory.h"
#include "host_menu.h"
#include "host_events.h"

void st_field_walk_poll(void);
void story_update(void);

static char log[400];
static int n, reason, opens, answer, waits, field = 1;
static void note(const char *s) { while (*s && n < (int)sizeof(log) - 2) log[n++] = *s++; log[n] = 0; }
static void saw(const char *want)
{
    int i = 0;

    while (log[i] && log[i] == want[i]) i++;
    check_true(log[i] == want[i], log, __FILE__, __LINE__);
    n = 0;
    log[0] = 0;
}

/* the game around them */
int fld_cmd_poll(int cmd, void *out) { if (cmd != 0x11) return 1; memset(out, 0, 0x228); *(int *)out = reason; return 1; }
void st_pl_pos_set(float x, float y, int z) { note("place "); }
void st_pl_x18_set(int id) { }
int st_sv_alt(void) { return 0; }
void st_fade(int in, int wait, int frames) { note(in ? "light " : "dark "); }
void gfx_overlay_enable(int on) { }
void st_req_set_exit(int v) { note(v == 0 ? "room " : "elsewhere "); }
void st_fld_fade_out_wait(void) { }
static int bed = 0xE;
void st_pl_room_set(int place) { EQUAL(place, bed); note("bed "); }
void scal_next_day(void) { note("morning "); }
void scal_set_slot(int slot) { EQUAL(slot, 1); }
int scal_day_changed(void) { return 0; }
void st_chr_update_all(int same_day) { }
static int holds;                      /* an event that has to happen keeps the day */
int host_event_clock(int kind, int *arg) { return holds ? 1 : kind; }
/* a scene that goes on in another room */
int st_pl_x14_get(void) { return -1; }
int st_fld_place_chrs(void) { note("people "); return 1; }
void st_fld_fade_in(int on) { note("in "); }
int st_fld_fade_in_done(void) { return 1; }
void st_bgm_play_room(void) { note("tune "); }
void host_event_music(int what, int track) { note("music "); }
void host_event_left(int x, int z) { EQUAL(x, -1); note("left "); }
void host_stage_op(const StoryCmd *c) { note(c->op == HOST_OP_PLACE ? "stands " : "goes "); }
int host_scene_room(const StoryCmd *script, int pc);
void st_mod_switch(int id, int load) { EQUAL(id, 0); field = load; note(load ? "field " : "away "); }
void *heap_create(void *mem, unsigned int size) { CHECK(size >= 0x10000 + 0x950 + 0x200 + 0x80000 && ((int)mem & 7) == 0); return mem; }
int msd_open(int mode, void *heap) { EQUAL(mode, 5); EQUAL(field, 0); note("save "); waits = 3; return opens; }
int msd_update(void) { return waits-- > 0 ? 1 : answer; }
void msd_update_dialog(void) { }

static void end_walk(int why)
{
    reason = why;
    field = 1;
    story_ctx.state = 6;
    story_update();
}

void suite(void)
{
    int i;

    test_case("Save: each way it can end leads back to the room");
    opens = 1;
    for (answer = 2; answer <= 3; answer++) {
        end_walk(HOST_WALK_SAVE);
        for (i = 0; i < 20 && story_ctx.state != 4; i++)
            story_update();
        EQUAL(story_ctx.state, 4);                                        /* the state that opens the room */
        EQUAL(i, 5);
        saw("place dark away room save light dark ");
    }
    test_case("Save: it cannot open");
    opens = 0;
    end_walk(HOST_WALK_SAVE);
    story_update();
    EQUAL(story_ctx.state, 4);
    saw("place dark away room save ");
    test_case("Next day: the reason of the bed");
    end_walk(HOST_WALK_BED);
    EQUAL(story_ctx.state, 4);
    saw("place dark bed morning ");
    test_case("Next day: not before an event that has to happen");
    holds = 1;
    end_walk(HOST_WALK_BED);
    EQUAL(story_ctx.state, 4);
    saw("place dark ");
    holds = 0;
    test_case("another room in a scene: who stands there is there before it is seen");
    {
        static const StoryCmd walk[] = { { HOST_OP_ROOM, 3, 0, 0, 0 }, { HOST_OP_PLACE, 1, 2, 3, 1 }, { HOST_OP_MUSIC, 2, 4, 0, 0 }, { HOST_OP_PLACE, 0, 2, 4, 1 }, { 0xC358, 0, 0, 0, 0 }, { HOST_OP_ROOM, 5, 0, 0, 0 }, { 0, 0, 0, 0, 0 } };

        bed = 3; EQUAL(host_scene_room(walk, 0), 3);
        saw("dark left bed place people stands music stands in light ");
        bed = 5; EQUAL(host_scene_room(walk, 5), 5);
        saw("dark left bed place people tune in light ");
    }
}
