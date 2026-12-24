/* The drawing of the pointer image is played by window_test.c; the other calls of window.c do nothing. */
#ifndef SHIM_GL_H
#define SHIM_GL_H
typedef unsigned int GLenum, GLuint;
typedef int GLint;
typedef unsigned char GLboolean, GLubyte;
enum {
    GL_ACTIVE_TEXTURE, GL_COLOR_ATTACHMENT0, GL_COLOR_BUFFER_BIT, GL_DRAW_FRAMEBUFFER, GL_FRAMEBUFFER, GL_LINEAR, GL_NEAREST,
    GL_PACK_ALIGNMENT, GL_PACK_ROW_LENGTH, GL_PIXEL_PACK_BUFFER, GL_PIXEL_PACK_BUFFER_BINDING, GL_PIXEL_UNPACK_BUFFER, GL_PIXEL_UNPACK_BUFFER_BINDING, GL_READ_FRAMEBUFFER, GL_READ_FRAMEBUFFER_BINDING, GL_RENDERER, GL_RGBA,
    GL_RGBA8, GL_SCISSOR_TEST, GL_TEXTURE0, GL_TEXTURE_2D, GL_TEXTURE_BINDING_2D, GL_UNPACK_ALIGNMENT, GL_UNPACK_ROW_LENGTH,
    GL_UNSIGNED_BYTE, GL_VERSION
};
#define glActiveTexture(...) ((void)0)
#define glBindBuffer(...) ((void)0)
#define glBindFramebuffer(...) ((void)0)
#define glBindTexture(...) ((void)0)
#define glBlitFramebuffer(sx0, sy0, sx1, sy1, x0, y0, x1, y1, mask, filter) shim_blit(sx1, sy1, x0, y0, x1, y1)
#define glReadPixels(x, y, w, h, format, type, pixels) shim_read(x, y, w, h, pixels)
#define glClear(...) ((void)0)
#define glClearColor(...) ((void)0)
#define glColorMask(...) ((void)0)
#define glDisable(...) ((void)0)
#define glEnable(...) ((void)0)
#define glFramebufferTexture2D(...) ((void)0)
#define glGenFramebuffers(...) ((void)0)
#define glGenTextures(...) ((void)0)
#define glGetIntegerv(name, value) ((void)(*(value) = 0))
#define glIsEnabled(...) 0
#define glPixelStorei(...) ((void)0)
#define glTexImage2D(...) ((void)0)
#define glTexSubImage2D(target, level, x, y, w, h, format, type, pixels) shim_upload(w, h, pixels)
void shim_blit(int w, int h, int x0, int y0, int x1, int y1);
void shim_read(int x, int y, int w, int h, unsigned char *pixels);
void shim_upload(int w, int h, const unsigned char *pixels);
#define glViewport(...) ((void)0)
#define glGetString(name) "test"
#endif
