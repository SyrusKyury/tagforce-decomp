/* The volume of the voices (src/BOOT/sndapi.c): the game keeps it at 0 when its language is not Japanese; with the switch of the page they are heard. */
#include "check.h"
#include "game.h"
#include "host_observer.h"

void snd_set_volume(int ch, int vol);
void snd_channels_update(void);
int voice_play(int obj, int idx);

volatile int host_voices;
static SysConfig config;
static int language, volume[3], sets, played;
SysConfig *cfg_get(void) { return &config; }
int cfg_get_language(void) { return language; }
void snd_set_channel_volume(int ch, int vol, int time) { (void)time; volume[ch] = vol; sets++; }
int snd_obj_base_id(int obj) { return obj; }
int se_play_pan(int id, int pan, int x) { (void)pan; (void)x; played = id; return 1; }

void suite(void)
{
    int i;

    test_case("without the switch as in the game");
    language = 1;
    snd_set_volume(2, 12); EQUAL(volume[2], 0);
    language = 0;
    snd_set_volume(2, 12); EQUAL(volume[2], 103);
    test_case("switched on in English: heard from the next frame of a duel, at the volume of the options");
    language = 1;
    snd_set_volume(2, 5); EQUAL(volume[2], 0);
    host_voices = 1; sets = 0;
    snd_channels_update(); EQUAL(volume[2], 47);
    for (i = 0; i < 5; i++) snd_channels_update();
    EQUAL(sets, 1);
    snd_set_volume(2, 0); EQUAL(volume[2], 0);
    snd_set_volume(2, 15); EQUAL(volume[2], 127);
    test_case("the others are as they were");
    snd_set_volume(0, 3); EQUAL(volume[0], 31);
    test_case("switched off again, also for a voice on its own");
    host_voices = 0;
    voice_play(100, 7); EQUAL(volume[2], 0); EQUAL(played, 107);
}
