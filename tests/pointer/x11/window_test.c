/* The X11 window of the port with a made-up X server: events go in, calls of the pointer service come out. window.c is included, and
   its own functions run. */
#include "../../../platform/pc/window.c"

unsigned int host_pad_polls;
int ge_rs = 1;
void host_text_bitmap(const char *s, unsigned char *rgba, int w, int h) { (void)s; memset(rgba, 0, (size_t)(w * h * 4)); }

static int failures;

static void expect(const char *what, long got, long want)
{
    if (got != want) {
        failures++;
        fprintf(stderr, "%s: got %ld, want %ld\n", what, got, want);
    }
}

/* ---- the pointer service: a log of what was posted ---- */
static char record[512];

static void note(const char *format, int a, int b, int c, int d)
{
    size_t n = strlen(record);

    snprintf(record + n, sizeof record - n, format, a, b, c, d);
}

void host_pointer_post_move(int x, int y, int w, int h) { note("move %d,%d in %dx%d;", x, y, w, h); }
void host_pointer_post_button(int button, int down) { note("button %d %d;", button, down, 0, 0); }
void host_pointer_post_wheel(int steps) { note("wheel %d;", steps, 0, 0, 0); }
void host_pointer_post_leave(void) { note("leave;", 0, 0, 0, 0); }

/* ---- the pointer image (cursor.c) and the screen ---- */
static int hint, no_image, reads;
static unsigned char screen[272][480], uploaded[16 * 16 * 4];
static int uploaded_w;

int host_pointer_shown(void) { return hint; }

/* 4 x 4 pixels with the point at (1, 2): white where the state has its column, half black in the last row, nothing elsewhere */
int host_cursor_chosen(HostCursor *out)
{
    static unsigned char pixels[HOST_CURSOR_STATES][4 * 4 * 4];
    int i, k;

    memset(out, 0, sizeof *out);
    if (no_image)
        return 0;
    for (i = 0; i < HOST_CURSOR_STATES; i++) {
        for (k = 0; k < 4 && i < 4; k++)
            memset(&pixels[i][4 * (i + 4 * k)], 255, 4);
        for (k = 0; k < 4; k++) {
            memset(&pixels[i][4 * (k + 12)], 0, 3);
            pixels[i][4 * (k + 12) + 3] = 128;
        }
        out->image[i] = pixels[i];
    }
    out->size = 4;
    out->hot_x = 1;
    out->hot_y = 2;
    return 1;
}
void host_cursor_free(HostCursor *c) { (void)c; }

/* GL counts rows from the bottom. The screen of the test is 480 x 272 and gray. */
void shim_read(int x, int y, int w, int h, unsigned char *p)
{
    int i, k;

    reads++;
    if (x < 0 || y < 0 || x + w > 480 || y + h > 272) {
        failures++;
        fprintf(stderr, "read outside of the window\n");
        return;
    }
    for (i = 0; i < w * h; i++) {
        for (k = 0; k < 4; k++)
            p[4 * i + k] = screen[271 - y - i / w][x + i % w];
    }
}
void shim_upload(int w, int h, const unsigned char *p)
{
    uploaded_w = w;
    memcpy(uploaded, p, (size_t)(w * h * 4));
}
void shim_blit(int w, int h, int x0, int y0, int x1, int y1)
{
    int i;

    if (w > 16 || x1 - x0 != w || y1 - y0 != h || uploaded_w != w)
        return;                        /* the game picture and the text */
    for (i = 0; i < w * h; i++)
        screen[271 - y0 - i / w][x0 + i % w] = uploaded[4 * i + 1];
}

/* ---- the X server ---- */
static int cursor;                     /* 0 the arrow of the system, 7 the empty one */

Pixmap XCreateBitmapFromData(Display *d, Window w, const char *data, unsigned int width, unsigned int height) { (void)d; (void)w; return data[0] == 0 && width == 1 && height == 1 ? 5 : 0; }
Cursor XCreatePixmapCursor(Display *d, Pixmap source, Pixmap mask, XColor *a, XColor *b, unsigned int x, unsigned int y) { (void)d; (void)a; (void)b; (void)x; (void)y; return source == 5 && mask == 5 ? 7 : 0; }
int XFreePixmap(Display *d, Pixmap p) { (void)d; (void)p; return 1; }
int XDefineCursor(Display *d, Window w, Cursor c) { (void)d; (void)w; cursor = (int)c; return 1; }
int XUndefineCursor(Display *d, Window w) { (void)d; (void)w; cursor = 0; return 1; }
static XEvent queue[16];
static int queued, taken;
static long selected;

int XInitThreads(void) { return 1; }
Display *XOpenDisplay(const char *name) { (void)name; return (Display *)queue; }
Colormap XCreateColormap(Display *d, Window w, Visual *v, int alloc) { (void)d; (void)w; (void)v; (void)alloc; return 1; }
Window XCreateWindow(Display *d, Window parent, int x, int y, unsigned int w, unsigned int h, unsigned int border, int depth,
                     unsigned int class_, Visual *v, unsigned long mask, XSetWindowAttributes *a)
{
    (void)d, (void)parent, (void)x, (void)y, (void)w, (void)h, (void)border, (void)depth, (void)class_, (void)v;
    selected = mask & CWEventMask ? a->event_mask : 0;
    return 2;
}
int XStoreName(Display *d, Window w, const char *name) { (void)d; (void)w; (void)name; return 1; }
Atom XInternAtom(Display *d, const char *name, Bool only) { (void)d; (void)name; (void)only; return 99; }
Status XSetWMProtocols(Display *d, Window w, Atom *protocols, int n) { (void)d; (void)w; (void)protocols; (void)n; return 1; }
int XMapWindow(Display *d, Window w) { (void)d; (void)w; return 1; }
int XFlush(Display *d) { (void)d; return 1; }
int XFree(void *p) { (void)p; return 1; }
int XPending(Display *d) { (void)d; return queued - taken; }
int XNextEvent(Display *d, XEvent *e) { (void)d; *e = queue[taken++]; return 0; }
Bool XkbSetDetectableAutoRepeat(Display *d, Bool on, Bool *supported) { (void)d; (void)on; (void)supported; return True; }
KeySym XLookupKeysym(XKeyEvent *e, int index) { (void)index; return e->shim_key; }
int XLookupString(XKeyEvent *e, char *t, int n, KeySym *key, void *status)
{
    (void)n, (void)status;
    *key = e->shim_key;
    t[0] = (char)e->shim_key;
    return e->shim_key < 0x80;
}

static GLXFBConfig configs[1];
static XVisualInfo visual;
GLXFBConfig *glXChooseFBConfig(Display *d, int screen, const int *attributes, int *n) { (void)d; (void)screen; (void)attributes; *n = 1; return configs; }
XVisualInfo *glXGetVisualFromFBConfig(Display *d, GLXFBConfig c) { (void)d; (void)c; return &visual; }
static void *context(void) { return configs; }
void (*glXGetProcAddressARB(const GLubyte *name))(void)
{
    return strcmp((const char *)name, "glXCreateContextAttribsARB") ? 0 : (void (*)(void))context;
}
Bool glXMakeCurrent(Display *d, GLXDrawable w, GLXContext c) { (void)d; (void)w; (void)c; return True; }
void glXSwapBuffers(Display *d, GLXDrawable w) { (void)d; (void)w; }

/* sends the waiting events through host_buttons and compares what was posted */
static unsigned int send(const char *what, const char *want)
{
    unsigned int pad;

    record[0] = 0;
    pad = host_buttons();
    queued = taken = 0;
    if (want && strcmp(record, want)) {
        failures++;
        fprintf(stderr, "%s:\n  got  %s\n  want %s\n", what, record, want);
    }
    return pad;
}

static XEvent *add(int type)
{
    XEvent *e = &queue[queued++];

    memset(e, 0, sizeof *e);
    e->type = type;
    return e;
}

static void motion(int x, int y)
{
    XEvent *e = add(MotionNotify);

    e->xmotion.x = x;
    e->xmotion.y = y;
}

static void button(int type, unsigned int which, int x, int y)
{
    XEvent *e = add(type);

    e->xbutton.button = which;
    e->xbutton.x = x;
    e->xbutton.y = y;
}

static void key(int type, KeySym k)
{
    add(type)->xkey.shim_key = k;
}

/* one frame with the mouse at (x, y); what is on the screen around it, by rows from two above the point */
static void drawn(const char *what, int x, int y, int state, const char *want)
{
    char got[64] = "";
    int i;

    hint = state;
    motion(x, y);
    send(what, 0);
    memset(screen, 100, sizeof screen);
    host_present();
    for (i = 0; i < 16; i++) {
        int px = x - 1 + i % 4, py = y - 2 + i / 4;

        got[i] = px < 0 || py < 0 || px >= 480 || py >= 272 ? '-' : screen[py][px] == 255 ? 'W' : screen[py][px] == 100 ? '.' :
                 screen[py][px] == 50 ? 'h' : '?';
    }
    if (strcmp(got, want)) {
        failures++;
        fprintf(stderr, "%s:\n  got  %s\n  want %s\n", what, got, want);
    }
}

/* argument: "image" draws the pointer, "arrow" has no image, "off" has no mouse; none tests the events */
static int pointer_images(const char *mode)
{
    unsetenv("TAGFORCE_SCALE");
    setenv("TAGFORCE_SCALE", "1", 1);
    setenv("TAGFORCE_MOUSE", strcmp(mode, "off") ? "1" : "0", 1);
    no_image = !strcmp(mode, "arrow");
    expect("window", host_gfx_init(), 1);
    if (!strcmp(mode, "image")) {
        drawn("normal", 100, 50, 0, "W...W...W...hhhh");
        expect("the arrow is hidden", cursor, 7);
        drawn("clickable", 100, 50, 2, "..W...W...W.hhhh");
        drawn("another place", 300, 200, 1, ".W...W...W..hhhh");
        drawn("the corner of the window", 0, 0, 0, "---------...-hhh");
        drawn("the other corner", 479, 271, 1, ".W--.W--.W------");
        drawn("with the pad", 100, 50, -1, "................");
        expect("still hidden", cursor, 7);
        drawn("back", 100, 50, 0, "W...W...W...hhhh");
        add(LeaveNotify)->xcrossing.mode = NotifyNormal;
        send("leaving", "leave;");
        reads = 0;
        host_present();
        expect("nothing is drawn outside of the window", reads, 0);
    } else if (!strcmp(mode, "arrow")) {
        drawn("no image", 100, 50, 0, "................");
        expect("the arrow of the system", cursor, 0);
        drawn("with the pad", 100, 50, -1, "................");
        expect("no arrow", cursor, 7);
        drawn("back", 100, 50, 2, "................");
        expect("the arrow again", cursor, 0);
    } else {
        drawn("no mouse", 100, 50, -1, "................");
        expect("the arrow stays", cursor, 0);
    }
    return failures != 0;
}

int main(int argc, char **argv)
{
    char name[16];

    if (argc > 1)
        return pointer_images(argv[1]);

    unsetenv("TAGFORCE_PAD");
    unsetenv("TAGFORCE_PADFILE");
    unsetenv("TAGFORCE_HEADLESS");
    setenv("TAGFORCE_SCALE", "3", 1);
    expect("window", host_gfx_init(), 1);
    expect("mouse events are asked for",
           selected & (PointerMotionMask | ButtonPressMask | ButtonReleaseMask | LeaveWindowMask),
           PointerMotionMask | ButtonPressMask | ButtonReleaseMask | LeaveWindowMask);
    expect("and the others still are", selected & (KeyPressMask | KeyReleaseMask | StructureNotifyMask | FocusChangeMask),
           KeyPressMask | KeyReleaseMask | StructureNotifyMask | FocusChangeMask);

    motion(5, 6);
    send("before the first size", "move 5,6 in 1440x816;");
    {
        XEvent *e = add(ConfigureNotify);

        e->xconfigure.width = 1000;
        e->xconfigure.height = 700;
    }
    motion(-3, 9);
    send("after a new size", "move -3,9 in 1000x700;");

    button(ButtonPress, Button1, 10, 20);
    button(ButtonRelease, Button1, 11, 20);
    send("click", "move 10,20 in 1000x700;button 1 1;move 11,20 in 1000x700;button 1 0;");
    button(ButtonPress, Button2, 1, 1);
    button(ButtonPress, Button3, 1, 1);
    send("middle and right", "move 1,1 in 1000x700;button 4 1;move 1,1 in 1000x700;button 2 1;");
    button(ButtonPress, Button4, 1, 1);
    button(ButtonRelease, Button4, 1, 1);
    button(ButtonPress, Button5, 1, 1);
    button(ButtonRelease, Button5, 1, 1);
    button(ButtonPress, 8, 1, 1);
    send("wheel and an extra button", "move 1,1 in 1000x700;wheel 1;move 1,1 in 1000x700;move 1,1 in 1000x700;wheel -1;"
         "move 1,1 in 1000x700;move 1,1 in 1000x700;");

    add(LeaveNotify)->xcrossing.mode = NotifyNormal;
    add(LeaveNotify)->xcrossing.mode = NotifyGrab;
    send("leaving", "leave;");

    key(KeyPress, XK_z);
    key(KeyPress, XK_Up);
    expect("keys", send("keys", ""), 0x4010);
    key(KeyRelease, XK_z);
    expect("a key up", send("a key up", ""), 0x10);
    add(FocusOut);
    expect("focus lost", send("focus lost", "leave;"), 0);

    /* typing a name, with the mouse moving */
    expect("text", host_text_start("ab", 8), 1);
    key(KeyPress, 'c');
    motion(7, 7);
    key(KeyPress, XK_BackSpace);
    key(KeyPress, 'd');
    expect("no buttons while typing", send("typing", "move 7,7 in 1000x700;"), 0);
    key(KeyPress, XK_Return);
    send("enter", "");
    expect("text done", host_text_poll(name, sizeof name), 1);
    expect("text", strcmp(name, "abd"), 0);
    return failures != 0;
}
