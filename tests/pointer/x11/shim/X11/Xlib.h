/* The part of Xlib that platform/pc/window.c uses, with the values of the X11 protocol, so that the test needs no X11 packages.
   The functions are played by window_test.c. */
#ifndef SHIM_XLIB_H
#define SHIM_XLIB_H
typedef unsigned long XID, Atom, Window, Pixmap, Cursor, Colormap, Time, VisualID, KeySym;
typedef int Bool, Status;
typedef struct ShimDisplay Display;
typedef struct ShimVisual Visual;
#define True 1
#define False 0
#define None 0L
#define AllocNone 0
#define InputOutput 1
#define CWEventMask (1L << 11)
#define CWColormap (1L << 13)

#define KeyPressMask (1L << 0)
#define KeyReleaseMask (1L << 1)
#define ButtonPressMask (1L << 2)
#define ButtonReleaseMask (1L << 3)
#define LeaveWindowMask (1L << 5)
#define PointerMotionMask (1L << 6)
#define StructureNotifyMask (1L << 17)
#define FocusChangeMask (1L << 21)

#define KeyPress 2
#define KeyRelease 3
#define ButtonPress 4
#define ButtonRelease 5
#define MotionNotify 6
#define LeaveNotify 8
#define FocusOut 10
#define ConfigureNotify 22
#define ClientMessage 33

#define Button1 1
#define Button2 2
#define Button3 3
#define Button4 4
#define Button5 5
#define NotifyNormal 0
#define NotifyGrab 1

typedef struct { int type; KeySym shim_key; } XKeyEvent;
typedef struct { int type; int x, y; unsigned int button; } XButtonEvent;
typedef struct { int type; int x, y; } XMotionEvent;
typedef struct { int type; int x, y, mode; } XCrossingEvent;
typedef struct { int type; int width, height; } XConfigureEvent;
typedef struct { int type; union { long l[5]; } data; } XClientMessageEvent;
typedef union {
    int type;
    XKeyEvent xkey;
    XButtonEvent xbutton;
    XMotionEvent xmotion;
    XCrossingEvent xcrossing;
    XConfigureEvent xconfigure;
    XClientMessageEvent xclient;
} XEvent;
typedef struct { unsigned long pixel; unsigned short red, green, blue; char flags, pad; } XColor;
typedef struct { long event_mask; Colormap colormap; } XSetWindowAttributes;

int XInitThreads(void);
Display *XOpenDisplay(const char *name);
Colormap XCreateColormap(Display *d, Window w, Visual *v, int alloc);
Window XCreateWindow(Display *d, Window parent, int x, int y, unsigned int w, unsigned int h, unsigned int border, int depth,
                     unsigned int class_, Visual *v, unsigned long mask, XSetWindowAttributes *a);
int XStoreName(Display *d, Window w, const char *name);
Atom XInternAtom(Display *d, const char *name, Bool only);
Status XSetWMProtocols(Display *d, Window w, Atom *protocols, int n);
int XMapWindow(Display *d, Window w);
int XFlush(Display *d);
Pixmap XCreateBitmapFromData(Display *d, Window w, const char *data, unsigned int width, unsigned int height);
Cursor XCreatePixmapCursor(Display *d, Pixmap source, Pixmap mask, XColor *front, XColor *back, unsigned int x, unsigned int y);
int XFreePixmap(Display *d, Pixmap p);
int XDefineCursor(Display *d, Window w, Cursor c);
int XUndefineCursor(Display *d, Window w);
int XFree(void *p);
int XPending(Display *d);
int XNextEvent(Display *d, XEvent *e);
KeySym XLookupKeysym(XKeyEvent *e, int index);
int XLookupString(XKeyEvent *e, char *text, int n, KeySym *key, void *status);
#define DefaultScreen(d) 0
#define RootWindow(d, screen) 1L
#endif
