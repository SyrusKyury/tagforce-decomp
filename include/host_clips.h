/* Videos of the player's cards (platform/pc/clip.c). Only for the port. The formats: docs/features/F458/FEATURE.md, section 5. */
#ifndef HOST_CLIPS_H
#define HOST_CLIPS_H

#define CLIP_W 480
#define CLIP_H 272
#define CLIP_STRIDE 512            /* pixels of a line of the picture memory */
#define CLIP_FRAMES_MAX 150
#define CLIP_SOUND_RATE 22050
#define CLIP_SAMPLES_MAX (5 * CLIP_SOUND_RATE)
#define CLIP_BYTES_MAX (8 * 1024 * 1024)

typedef struct Clip {
    const unsigned char *data;
    unsigned int size;
    int rate;                      /* pictures each second */
    int frames;
    int samples;                   /* sound: 16 bit, mono; 0 for none */
    const unsigned char *sound;    /* little endian, may be at an odd address */
} Clip;

/* 1 when data is a clip whose every number and place is right. clip then points into data, which stays the caller's. */
int clip_open(const unsigned char *data, unsigned int size, Clip *clip);

/* Picture i as 8888 pixels, CLIP_STRIDE for each of the CLIP_H lines. 0 when it cannot be read: pixels is then unchanged. */
int clip_frame(const Clip *clip, int i, unsigned int *pixels);

enum { HOST_CLIP_SUMMON, HOST_CLIP_ATTACK, HOST_CLIP_ACTIVATE, HOST_CLIP_FIELD, HOST_CLIP_EFFECT, HOST_CLIP_MOMENTS };

/* The number of a video, -1 when there is none. effect counts from 0 and is read for HOST_CLIP_EFFECT only: an effect without a video has
   that of the activation of its card. The first call reads the table of $TAGFORCE_CLIPS. */
int host_clip_find(int card, int moment, int effect);

/* The videos of a character of the player (host_characters.h), in place of the scenes where the game shows him. In the file their slot is HOST_CLIP_CHARACTER + his number.
   One without a video for this scene has that of HOST_SCENE_OTHER. */
#define HOST_CLIP_CHARACTER 0x8000
enum { HOST_SCENE_START, HOST_SCENE_DRAW, HOST_SCENE_SUMMON, HOST_SCENE_ACTIVATE, HOST_SCENE_ATTACK, HOST_SCENE_DAMAGE, HOST_SCENE_WIN, HOST_SCENE_LOSE, HOST_SCENE_OTHER, HOST_SCENES };
int host_clip_character(int character, int scene);

/* Plays a video over the whole screen, on the thread of the game: returns after its end or after a button. The caller has finished its frame
   (sys_frame_end). 1 when it was shown to the end, 0 when a button ended it, -1 when it could not be shown. */
int host_clip_play(int number);

/* The host call that says "an effect of a card of the player is activated": player, card, effect. The game uses none above 0x4A. */
#define HOST_CALL_ACTIVATED 0x50

/* In the engine (include/host_effects.h): link act (DuelAct) is in the chain and its cost is paid. Makes the call for the player's cards. */
int duel_host_call(int, int, unsigned int, int);
void host_clip_activated(void *act);

#endif
