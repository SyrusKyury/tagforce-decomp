/* Entry for native and node runs: prints the transcript of one solo duel. For a browser the same function is exported as
 * tf1_solo_run (see check_solo.py). */
#include <stdio.h>
#include <stdlib.h>

#include "../solo_web.h"

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
EMSCRIPTEN_KEEPALIVE
#endif
const char *tf1_solo_run(unsigned seed)
{
    static char text[2048];
    (void)solo_web_run(seed, text, sizeof text);
    return text;
}

int main(int argc, char **argv)
{
    unsigned seed = argc > 1 ? (unsigned)strtoul(argv[1], NULL, 10) : 20260101u;
    fputs(tf1_solo_run(seed), stdout);
    return 0;
}
