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

#ifdef __EMSCRIPTEN__
EMSCRIPTEN_KEEPALIVE
#endif
const char *tf1_tag_run(unsigned seed)
{
    static char text[2048];
    (void)solo_web_run_tag(seed, text, sizeof text);
    return text;
}

#ifdef __EMSCRIPTEN__
EMSCRIPTEN_KEEPALIVE
#endif
const char *tf1_custom_run(unsigned seed, const char *table_text, unsigned seats)
{
    static char text[2048];
    (void)solo_web_run_custom(seed, table_text, seats, text, sizeof text);
    return text;
}

#ifdef __EMSCRIPTEN__
EMSCRIPTEN_KEEPALIVE
#endif
const char *tf1_catalog_run(unsigned seed, const void *data, unsigned length, unsigned seats)
{
    static char text[2048];
    (void)solo_web_run_catalog(seed, data, length, seats, text, sizeof text);
    return text;
}

#ifdef __EMSCRIPTEN__
EMSCRIPTEN_KEEPALIVE
#endif
const char *tf1_deck_run(unsigned seed, const void *data, unsigned length, unsigned seats, const char *deck_text)
{
    static char text[2048];
    (void)solo_web_run_deck(seed, data, length, seats, deck_text, text, sizeof text);
    return text;
}

/* Returns a SoloWebStatus; the caller owns `out`. */
#ifdef __EMSCRIPTEN__
EMSCRIPTEN_KEEPALIVE
#endif
int tf1_catalog_check(const void *data, unsigned length, char *out, unsigned capacity)
{
    return (int)solo_web_check_catalog(data, length, out, capacity);
}

int main(int argc, char **argv)
{
    unsigned seed = argc > 1 ? (unsigned)strtoul(argv[1], NULL, 10) : 20260101u;
    int tag = argc > 2 && argv[2][0] == 't';
    if (argc > 4 && argv[2][0] == 'c') { /* program SEED custom SEATS TABLE_TEXT */
        fputs(tf1_custom_run(seed, argv[4], (unsigned)strtoul(argv[3], NULL, 10)), stdout);
        return 0;
    }
    if (argc > 4 && argv[2][0] == 'f') { /* program SEED file SEATS FILE.tfcards */
        FILE *in = fopen(argv[4], "rb");
        static unsigned char buffer[1u << 20];
        size_t n = in == NULL ? 0u : fread(buffer, 1u, sizeof buffer, in);
        if (in != NULL) {
            (void)fclose(in);
        }
        fputs(tf1_catalog_run(seed, buffer, (unsigned)n, (unsigned)strtoul(argv[3], NULL, 10)), stdout);
        return 0;
    }
    fputs(tag ? tf1_tag_run(seed) : tf1_solo_run(seed), stdout);
    return 0;
}
