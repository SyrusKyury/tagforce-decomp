#ifndef SHIM_GLX_H
#define SHIM_GLX_H
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <GL/glcorearb.h>
typedef void *GLXContext, *GLXFBConfig;
typedef XID GLXDrawable;
enum {
    GLX_BLUE_SIZE = 1, GLX_DOUBLEBUFFER, GLX_DRAWABLE_TYPE, GLX_GREEN_SIZE, GLX_RED_SIZE, GLX_RENDER_TYPE, GLX_RGBA_BIT, GLX_WINDOW_BIT,
    GLX_CONTEXT_CORE_PROFILE_BIT_ARB, GLX_CONTEXT_MAJOR_VERSION_ARB, GLX_CONTEXT_MINOR_VERSION_ARB, GLX_CONTEXT_PROFILE_MASK_ARB
};
GLXFBConfig *glXChooseFBConfig(Display *d, int screen, const int *attributes, int *n);
XVisualInfo *glXGetVisualFromFBConfig(Display *d, GLXFBConfig c);
void (*glXGetProcAddressARB(const GLubyte *name))(void);
Bool glXMakeCurrent(Display *d, GLXDrawable w, GLXContext c);
void glXSwapBuffers(Display *d, GLXDrawable w);
#endif
