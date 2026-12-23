#ifndef SHIM_XUTIL_H
#define SHIM_XUTIL_H
#include <X11/Xlib.h>
typedef struct { Visual *visual; int screen, depth; } XVisualInfo;
#endif
