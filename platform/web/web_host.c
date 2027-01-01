/* Browser host (wasm32, emscripten with -pthread -sPROXY_TO_PTHREAD): video dispatch, WebGL2 context, pad and name entry.

   Same contract as platform/pc/video/dispatch.c + window.c, so ge.c and kernel.c are unchanged (HOST_SDL_VIDEO):
     - `main` runs on a worker (PROXY_TO_PTHREAD), the "video thread". It owns the OffscreenCanvas (#canvas) and the
       WebGL2 context and executes the jobs host_video_call() receives; the browser's main thread stays free for events.
     - the game (kernel_init + the game's main) runs on a second pthread, as the SDL host does.
     - the pad is a word JS writes with web_set_pad(): the key handlers run on the browser's main thread.
   Without a canvas (node) the context cannot be created and the GE only follows the display lists. */
#include <emscripten.h>
#include <emscripten/html5.h>
#include <emscripten/threading.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <unistd.h>
#include <GLES3/gl3.h>
#include "host_pointer.h"
#include "host_cards.h"
#include "host_unlock.h"

extern int ge_rs;   /* ge.c: render scale of the FBOs */
int __wrap_main(void);

/* ---- dispatch ---- */
static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t wake = PTHREAD_COND_INITIALIZER, finished = PTHREAD_COND_INITIALIZER;
static void (*pending)(void *);
static void *payload;
static int job_done, game_over;
static pthread_t video_thread;
static int video_known;

void host_video_call(void (*job)(void *), void *argument)
{
    if (video_known && pthread_equal(pthread_self(), video_thread)) {
        job(argument);
        return;
    }
    pthread_mutex_lock(&lock);
    pending = job;
    payload = argument;
    job_done = 0;
    pthread_cond_signal(&wake);
    while (!job_done)
        pthread_cond_wait(&finished, &lock);
    pthread_mutex_unlock(&lock);
}

static void *run_game(void *start)
{
    ((void (*)(void))start)();
    pthread_mutex_lock(&lock);
    game_over = 1;
    pthread_cond_signal(&wake);
    pthread_mutex_unlock(&lock);
    return 0;
}

int host_video_loop(void (*start)(void))
{
    pthread_t game;

    video_thread = pthread_self();
    video_known = 1;
    if (pthread_create(&game, 0, run_game, (void *)start)) {
        fprintf(stderr, "video: cannot start the game thread\n");
        return 1;
    }
    pthread_mutex_lock(&lock);
    for (;;) {
        while (!pending && !game_over)
            pthread_cond_wait(&wake, &lock);
        if (pending) {
            void (*job)(void *) = pending;
            void *arg = payload;
            pending = 0;
            pthread_mutex_unlock(&lock);   /* the job may call host_video_call again (same thread: direct) */
            job(arg);
            pthread_mutex_lock(&lock);
            job_done = 1;
            pthread_cond_signal(&finished);
        } else if (game_over) {
            break;
        }
    }
    pthread_mutex_unlock(&lock);
    pthread_join(game, 0);
    return 0;
}

/* crt1 calls main(argc, argv); the game's is `void main(void)`, kernel.c wraps it */
int __main_argc_argv(int argc, char **argv)
{
    (void)argc;
    (void)argv;
    return __wrap_main();
}

/* ---- GL context ---- */
static EMSCRIPTEN_WEBGL_CONTEXT_HANDLE ctx;
static int state;                 /* 0 not tried, 1 GL ready, -1 no GL */

int host_gfx_init(void)
{
    EmscriptenWebGLContextAttributes a;

    if (state)
        return state > 0;
    state = -1;
    emscripten_webgl_init_context_attributes(&a);
    a.majorVersion = 2;
    a.minorVersion = 0;
    a.alpha = 0;
    a.depth = 1;
    a.stencil = 1;
    a.antialias = 0;
    a.premultipliedAlpha = 0;
    a.preserveDrawingBuffer = 0;
    a.explicitSwapControl = 0;
    a.renderViaOffscreenBackBuffer = 0;
    a.proxyContextToMainThread = EMSCRIPTEN_WEBGL_CONTEXT_PROXY_DISALLOW;
    ctx = emscripten_webgl_create_context("#canvas", &a);
    if (ctx <= 0) {
        fprintf(stderr, "window: no WebGL2 context (%d): the GE only follows the lists\n", (int)ctx);
        return 0;
    }
    emscripten_webgl_make_context_current(ctx);
    state = 1;
    return 1;
}

/* The scale the game is drawn at, which can be smaller than the one asked for; 0 when the browser took the graphics card away, -1 before the
   first picture. The page asks for it (ui/features/40-graphics.js). */
static volatile int scale_shown = -1;
EMSCRIPTEN_KEEPALIVE int web_render_scale(void) { return scale_shown; }

/* one thread draws (the video thread), so the context never moves */
void host_gfx_bind(void) {}
void host_gfx_release(void) {}

/* A worker's OffscreenCanvas only shows a frame when the worker returns to its event loop (Chromium has no commit()),
   and the video thread never does. So the frame leaves as an ImageBitmap on a BroadcastChannel and the page draws it
   on a visible canvas (bitmaprenderer): see index.html. */
EM_JS(void, web_send_frame, (void), {
    var c = GL.currentContext.GLctx.canvas;
    if (!Module.webFrameChannel) Module.webFrameChannel = new BroadcastChannel('tf-frame');
    var bmp = c.transferToImageBitmap();
    Module.webFrameChannel.postMessage(bmp);
    bmp.close();
});

/* shows the 480x272 (times ge_rs) top-left of the bound read framebuffer, fitted to the canvas with the aspect kept */
void host_present(void)
{
    int ww = 0, wh = 0, w, h, x, y;
    GLboolean sc;

    if (state <= 0)
        return;
    if (emscripten_is_webgl_context_lost(ctx)) {
        scale_shown = 0;
        return;
    }
    if (scale_shown != ge_rs) {      /* the first picture, or the device could not hold the scale before */
        emscripten_set_canvas_element_size("#canvas", 480 * ge_rs, 272 * ge_rs);
        scale_shown = ge_rs;
    }
    emscripten_get_canvas_element_size("#canvas", &ww, &wh);
    if (ww <= 0 || wh <= 0) {
        ww = 480 * ge_rs;
        wh = 272 * ge_rs;
    }
    w = ww * 272 <= wh * 480 ? ww : wh * 480 / 272;
    h = w * 272 / 480;
    x = (ww - w) / 2;
    y = (wh - h) / 2;
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
    sc = glIsEnabled(GL_SCISSOR_TEST);
    glDisable(GL_SCISSOR_TEST);
    glViewport(0, 0, ww, wh);
    glColorMask(1, 1, 1, 1);
    glClearColor(0, 0, 0, 1);
    glClear(GL_COLOR_BUFFER_BIT);
    glBlitFramebuffer(0, 0, 480 * ge_rs, 272 * ge_rs, x, y + h, x + w, y, GL_COLOR_BUFFER_BIT,
                      w != 480 * ge_rs || h != 272 * ge_rs ? GL_LINEAR : GL_NEAREST);
    if (sc)
        glEnable(GL_SCISSOR_TEST);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    web_send_frame();
}

/* musl's dprintf, vsnprintf and vfprintf end in the vfprintf the game's newlib interposes (BOOT/vfprintf.c, its own
   FILE layout): trace lines came out empty. This formats the subset the platform's traces use (%d %i %u %x %X %c %s
   %p, flags 0 and -, width, l/ll/h/z; %f prints through a conversion to integer parts) without libc and write()s. */
static char *put_num(char *o, char *end, unsigned long long v, int base, int upper, int neg, int width, int zero, int left)
{
    char t[32];
    int n = 0, pad;

    do {
        int d = (int)(v % base);
        t[n++] = d < 10 ? '0' + d : (upper ? 'A' : 'a') + d - 10;
        v /= base;
    } while (v);
    pad = width - n - neg;
    if (neg && zero && o < end) *o++ = '-';
    while (!left && pad-- > 0 && o < end) *o++ = zero ? '0' : ' ';
    if (neg && !zero && o < end) *o++ = '-';
    while (n && o < end) *o++ = t[--n];
    while (left && pad-- > 0 && o < end) *o++ = ' ';
    return o;
}

int dprintf(int fd, const char *fmt, ...)
{
    char line[1024], *o = line, *end = line + sizeof line - 1;
    va_list ap;

    va_start(ap, fmt);
    for (; *fmt && o < end; fmt++) {
        int width = 0, zero = 0, left = 0, lng = 0;
        long long sv;
        unsigned long long uv;

        if (*fmt != '%') { *o++ = *fmt; continue; }
        fmt++;
        for (;; fmt++) {
            if (*fmt == '0') zero = 1;
            else if (*fmt == '-') left = 1;
            else if (*fmt != '+' && *fmt != ' ' && *fmt != '#') break;
        }
        if (*fmt == '*') { width = va_arg(ap, int); fmt++; }
        while (*fmt >= '0' && *fmt <= '9') width = width * 10 + *fmt++ - '0';
        if (*fmt == '.') { fmt++; if (*fmt == '*') { (void)va_arg(ap, int); fmt++; } while (*fmt >= '0' && *fmt <= '9') fmt++; }
        while (*fmt == 'l' || *fmt == 'h' || *fmt == 'z' || *fmt == 'j' || *fmt == 't') { lng += *fmt == 'l' || *fmt == 'j'; fmt++; }
        switch (*fmt) {
        case 'd': case 'i':
            sv = lng > 1 ? va_arg(ap, long long) : va_arg(ap, int);
            o = put_num(o, end, sv < 0 ? -sv : sv, 10, 0, sv < 0, width, zero, left);
            break;
        case 'u': case 'x': case 'X': case 'p':
            uv = lng > 1 ? va_arg(ap, unsigned long long) : va_arg(ap, unsigned);
            if (*fmt == 'p') { if (o + 2 < end) { *o++ = '0'; *o++ = 'x'; } }
            o = put_num(o, end, uv, *fmt == 'u' ? 10 : 16, *fmt == 'X', 0, width, zero, left);
            break;
        case 'c': *o++ = (char)va_arg(ap, int); break;
        case 's': {
            const char *a = va_arg(ap, const char *);
            if (!a) a = "(null)";
            while (*a && o < end) *o++ = *a++;
            break;
        }
        case 'f': case 'g': case 'e': {
            double d = va_arg(ap, double);
            long long ip = (long long)d;
            double fr = d - ip;
            if (fr < 0) fr = -fr;
            if (d < 0 && ip == 0 && o < end) *o++ = '-';
            o = put_num(o, end, ip < 0 ? -ip : ip, 10, 0, ip < 0, 0, 0, 0);
            if (o < end) *o++ = '.';
            o = put_num(o, end, (unsigned long long)(fr * 1000000), 10, 0, 0, 6, 1, 0);
            break;
        }
        case '%': *o++ = '%'; break;
        default: break;
        }
    }
    va_end(ap);
    if (o > line)
        write(fd, line, o - line);
    return (int)(o - line);
}

/* ---- input ---- */
static volatile unsigned int pad;

void host_set_text_instant(int on);
EMSCRIPTEN_KEEPALIVE void web_set_text_instant(int on) { host_set_text_instant(on); }
void host_set_speed(int speed);
void host_set_skip_loading(int on);
extern volatile int host_hands_shown;          /* include/host_observer.h */
EMSCRIPTEN_KEEPALIVE void web_set_show_hands(int on) { host_hands_shown = on != 0; }
/* The log of the duel (platform/pc/duel_log.c), for ui/features/26-duel-log.js. The page reads while the game writes: the text only grows, and its length is written last. */
const char *host_duel_log(void);
unsigned int host_duel_log_size(void), host_duel_log_state(void);
EMSCRIPTEN_KEEPALIVE const char *web_duel_log(void) { return host_duel_log(); }
EMSCRIPTEN_KEEPALIVE unsigned int web_duel_log_size(void) { return host_duel_log_size(); }
EMSCRIPTEN_KEEPALIVE unsigned int web_duel_log_state(void) { return host_duel_log_state(); }
extern volatile int host_computer_tries;       /* include/host_observer.h */
EMSCRIPTEN_KEEPALIVE void web_set_computer_tries(int on) { host_computer_tries = on != 0; }
extern volatile int host_voices;               /* include/host_observer.h */
EMSCRIPTEN_KEEPALIVE void web_set_voices(int on) { host_voices = on != 0; }
extern volatile int host_foils;                /* include/host_foils.h */
EMSCRIPTEN_KEEPALIVE void web_set_foils(int on) { host_foils = on != 0; }
extern volatile int host_here[7];              /* include/host_characters.h */
EMSCRIPTEN_KEEPALIVE const volatile int *web_here(void) { return host_here; }
EMSCRIPTEN_KEEPALIVE void web_set_speed(int speed) { host_set_speed(speed); }
EMSCRIPTEN_KEEPALIVE void web_set_skip_loading(int on) { host_set_skip_loading(on); }
extern unsigned int frame_no, host_pad_polls;   /* ge.c, kernel.c */
EMSCRIPTEN_KEEPALIVE unsigned int web_frames(void) { return frame_no; }
EMSCRIPTEN_KEEPALIVE unsigned int web_pad_polls(void) { return host_pad_polls; }
EMSCRIPTEN_KEEPALIVE void web_set_pad(unsigned int mask) { pad = mask; }
/* The mouse, from ui/lib/mouse.js on the browser's main thread, the only one that posts. px, py: position in a box of w x h that the
   picture fills. button: HOST_POINTER_*. hint: HOST_HINT_*, what the pointer should look like. */
EMSCRIPTEN_KEEPALIVE void web_pointer_move(int px, int py, int w, int h) { host_pointer_post_move(px, py, w, h); }
EMSCRIPTEN_KEEPALIVE void web_pointer_button(int button, int down) { host_pointer_post_button(button, down); }
EMSCRIPTEN_KEEPALIVE void web_pointer_wheel(int steps) { host_pointer_post_wheel(steps); }
EMSCRIPTEN_KEEPALIVE void web_pointer_leave(void) { host_pointer_post_leave(); }
EMSCRIPTEN_KEEPALIVE void web_pointer_enable(int on) { host_pointer_enable(on); }
EMSCRIPTEN_KEEPALIVE int web_pointer_hint(void) { return host_pointer_shown(); }
unsigned short *host_original_name(int id);      /* cards.c */
/* The name of a card of the disc (UTF-16), for the list of numbers of the Cards menu; the text never changes after it is loaded. */
EMSCRIPTEN_KEEPALIVE unsigned short *web_card_name(int id) { return host_original_name(id); }
void host_pump(void) {}

/* TAGFORCE_PAD="poll:mask[:polls],...": hold the PSP buttons mask (hex) from that pad poll on, for polls (default 1);
   TAGFORCE_PADFILE=path: the mask (hex) is read from that file on every poll. For runs without a keyboard (tests);
   same as platform/pc/window.c */
static unsigned int scripted(void)
{
    extern unsigned int host_pad_polls;   /* kernel.c */
    static const char *spec, *file;
    const char *p;
    unsigned int b = 0;

    if (!spec && !(spec = getenv("TAGFORCE_PAD")))
        spec = "";
    if (!file && !(file = getenv("TAGFORCE_PADFILE")))
        file = "";
    if (*file) {
        FILE *f = fopen(file, "r");

        if (f) {
            if (fscanf(f, "%x", &b) != 1)
                b = 0;
            fclose(f);
        }
    }
    for (p = spec; *p;) {
        char *e;
        unsigned int f = strtoul(p, &e, 0), m = 0, n = 1;

        if (*e == ':')
            m = strtoul(e + 1, &e, 16);
        if (*e == ':')
            n = strtoul(e + 1, &e, 0);
        if (host_pad_polls >= f && host_pad_polls < f + n)
            b |= m;
        p = *e == ',' ? e + 1 : e + strlen(e);
    }
    return b;
}

/* Options > Unlock all cards (ui/features/48-unlock.js): asked on the page, done by the game between two pictures. web_unlocked: how many cards that changed, -1 not yet. */
static volatile int unlock_asked, unlocked = -1;
void *sysstate_get(void);
EMSCRIPTEN_KEEPALIVE void web_unlock_all(void) { unlocked = -1; unlock_asked = 1; }
EMSCRIPTEN_KEEPALIVE int web_unlocked(void) { return unlocked; }

unsigned int host_buttons(void)
{
    if (unlock_asked && sysstate_get() != 0) {
        unlock_asked = 0;
        unlocked = host_unlock(host_card_number, HOST_CARDS_MAX);
    }
    return pad | scripted();
}

/* ---- name entry: the browser's prompt, on the main thread ---- */
static char name[64];
static int name_state;   /* 0 idle, 1 asked */

int host_text_start(const char *init, int max)
{
    if (!init || max < 0)
        return 0;
    snprintf(name, sizeof name, "%.*s", max < 63 ? max : 63, init);
    if (getenv("TAGFORCE_NICK"))   /* TAGFORCE_NICK: that name, no prompt (tests) */
        snprintf(name, sizeof name, "%.*s", max < 63 ? max : 63, getenv("TAGFORCE_NICK"));
    name_state = getenv("TAGFORCE_NICK") ? 2 : 1;
    return 1;
}

int host_text_poll(char *out, int n)
{
    int r;

    if (!name_state)
        return 0;
    if (name_state == 2) {
        name_state = 0;
        if (out && n > 0)
            snprintf(out, n, "%s", name);
        return 1;
    }
    r = MAIN_THREAD_EM_ASM_INT({
        var s = prompt("Name:", UTF8ToString($0));
        if (s === null) return -1;
        stringToUTF8(s.substring(0, $2 - 1), $1, $2);
        return 1;
    }, name, name, (int)sizeof name);
    name_state = 0;
    if (r > 0 && out && n > 0)
        snprintf(out, n, "%s", name);
    if (r > 0)
        MAIN_THREAD_EM_ASM({ Module.webName = UTF8ToString($0); }, name);
    return r;
}

