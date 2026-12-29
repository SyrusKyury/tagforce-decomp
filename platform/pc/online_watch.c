/* A duel with another player tells the console why it waits and where its time goes. Nobody can look into two computers at once: both players send their console instead.
     host_online_step   in every frame of the duel, from src/libduel_eng/duel_end.c, with what the engine is at (the names are in `names`)
     host_online_said   each message of the duel, from src/libduel_eng/msg.c
   A line at each new turn: the frames per second, and the seconds of the turn with a scene of this side, with the other side (its scene, or the line), with a question to this player.
   When nothing changes for 15 seconds: the whole state and the last messages, once for each time it stands still. */
#include <stdio.h>
#include <string.h>
#include "host_link.h"

long long sceKernelGetSystemTimeWide(void);

static const char *const names[HOST_ONLINE_COUNT] = { "turn", "phase", "of", "me", "asked", "scene", "command", "queued", "busy", "busy2", "remote", "msg", "ev", "choice", "shown", "picked",
    "part", "step", "chain", "chainof", "chainyes", "links", "flags", "flags1", "flags2" };
#define SAID 16
static struct { char out; unsigned char n; unsigned short m[4]; } said[SAID];
static unsigned int said_n;
static long long since, turn_since, last, spent[4];
static int was[HOST_ONLINE_COUNT], told, turn, frames;
static unsigned int was_said;

void host_online_said(int out, const unsigned short *m, int words)
{
    int i = said_n++ % SAID;

    said[i].out = out;
    said[i].n = words > 4 ? 4 : words;
    memcpy(said[i].m, m, said[i].n * 2);
}

static void report(const int *now, long long seconds)
{
    char line[900];
    int n, i;
    unsigned int k;

    n = snprintf(line, sizeof line, "online: nothing has moved for %d s. State:", (int)seconds);
    for (i = 0; i < HOST_ONLINE_COUNT; i++)
        n += snprintf(line + n, sizeof line - n, i >= HOST_ONLINE_COUNT - 3 ? " %s %x" : " %s %d", names[i], now[i]);
    printf("%s\n", line);
    n = snprintf(line, sizeof line, "online: last messages, > to the other, < from him, %u in all:", said_n);
    for (k = said_n > SAID ? said_n - SAID : 0; k != said_n; k++) {
        n += snprintf(line + n, sizeof line - n, " %c", said[k % SAID].out ? '>' : '<');
        for (i = 0; i < said[k % SAID].n; i++)
            n += snprintf(line + n, sizeof line - n, i ? ",%x" : "%x", said[k % SAID].m[i]);
    }
    printf("%s\n", line);
    fflush(stdout);
}

void host_online_step(const int *now)
{
    long long t = sceKernelGetSystemTimeWide();
    int what;

    if (last == 0 || t - last > 5000000 || now[HOST_ONLINE_TURN] < turn) {         /* a new duel */
        turn = now[HOST_ONLINE_TURN];
        turn_since = last = since = t;
        frames = told = 0;
        memset(spent, 0, sizeof spent);
    }
    what = now[HOST_ONLINE_SCENE] == 2 ? 1 : now[HOST_ONLINE_SCENE] == 1 || now[HOST_ONLINE_REMOTE] ? 0 : now[HOST_ONLINE_ASKED] ? 2 : 3;
    spent[what] += t - last;
    last = t;
    frames++;
    if (now[HOST_ONLINE_TURN] != turn) {
        long long all = t - turn_since;

        printf("online: turn %d took %d s at %d frames a second: %d s of scenes here, %d s until the other side was ready, %d s to choose here, %d s for the rest\n", turn + 1, (int)(all / 1000000),
               all > 0 ? (int)(frames * 1000000LL / all) : 0, (int)(spent[0] / 1000000), (int)(spent[1] / 1000000), (int)(spent[2] / 1000000), (int)(spent[3] / 1000000));
        fflush(stdout);
        turn = now[HOST_ONLINE_TURN];
        turn_since = t;
        frames = 0;
        memset(spent, 0, sizeof spent);
    }
    if (said_n != was_said || memcmp(was, now, sizeof was) != 0) {
        was_said = said_n;
        memcpy(was, now, sizeof was);
        since = t;
        told = 0;
    } else if (!told && t - since > 15000000) {
        told = 1;
        report(now, (t - since) / 1000000);
    }
}
