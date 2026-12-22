/* Entry for native and node runs: prints the transcript of the slice. For a browser the same function is exported as
 * tf1_slice_run (see check_browser.py). */
#include <stdio.h>
#include <stdlib.h>

#include "../slice.h"

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
EMSCRIPTEN_KEEPALIVE
#endif
const char *tf1_slice_run(unsigned seed)
{
    static char text[16384];
    (void)slice_run(seed, text, sizeof text);
    return text;
}

int main(int argc, char **argv)
{
    unsigned seed = argc > 1 ? (unsigned)strtoul(argv[1], NULL, 10) : 20260101u;
    const char *t = tf1_slice_run(seed);
    fputs(t, stdout);
    return 0;
}
