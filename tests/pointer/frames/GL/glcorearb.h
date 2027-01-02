/* As much of OpenGL as platform/pc/ge.c names: test_frames.c writes down what matters, the rest does nothing. */
#ifndef FAKE_GL_H
#define FAKE_GL_H
typedef unsigned int GLenum, GLuint, GLbitfield;
typedef int GLint, GLsizei;
typedef unsigned char GLboolean;
typedef float GLfloat;
enum { GL_NO_ERROR, GL_FALSE = 0, GL_OUT_OF_MEMORY = 0x505, FAKE_FIRST = 0x1000,
      GL_ALWAYS, GL_ARRAY_BUFFER, GL_BACK, GL_BLEND, GL_CLAMP_TO_EDGE, GL_COLOR_ATTACHMENT0, GL_COLOR_BUFFER_BIT, GL_COMPILE_STATUS,
      GL_CONSTANT_COLOR, GL_CULL_FACE, GL_DECR, GL_DEPTH24_STENCIL8, GL_DEPTH_BUFFER_BIT, GL_DEPTH_CLAMP, GL_DEPTH_STENCIL_ATTACHMENT,
      GL_DEPTH_TEST, GL_DRAW_FRAMEBUFFER, GL_DST_ALPHA, GL_DST_COLOR, GL_EQUAL, GL_FLOAT, GL_FRAGMENT_SHADER, GL_FRAMEBUFFER,
      GL_FRAMEBUFFER_COMPLETE, GL_FRONT, GL_FUNC_ADD, GL_FUNC_REVERSE_SUBTRACT, GL_FUNC_SUBTRACT, GL_GEQUAL, GL_GREATER, GL_INCR, GL_INVERT,
      GL_KEEP, GL_LEQUAL, GL_LESS, GL_LINEAR, GL_LINES, GL_MAX, GL_MAX_TEXTURE_SIZE, GL_MIN, GL_NEAREST, GL_NEVER, GL_NOTEQUAL, GL_ONE,
      GL_ONE_MINUS_DST_ALPHA, GL_ONE_MINUS_DST_COLOR, GL_ONE_MINUS_SRC_ALPHA, GL_ONE_MINUS_SRC_COLOR, GL_PACK_ALIGNMENT, GL_POINTS,
      GL_READ_FRAMEBUFFER, GL_RENDERBUFFER, GL_REPEAT, GL_REPLACE, GL_RGBA, GL_RGBA8, GL_SCISSOR_TEST, GL_SRC_ALPHA, GL_SRC_COLOR,
      GL_STENCIL_BUFFER_BIT, GL_STENCIL_TEST, GL_STREAM_DRAW, GL_TEXTURE0, GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_TEXTURE_MIN_FILTER,
      GL_TEXTURE_WRAP_S, GL_TEXTURE_WRAP_T, GL_TRIANGLES, GL_UNPACK_ALIGNMENT, GL_UNPACK_ROW_LENGTH, GL_UNSIGNED_BYTE, GL_VERTEX_SHADER,
      GL_ZERO, FAKE_LAST };
#define GL_BIT(x) x
#define glActiveTexture(...) ((void)0)
#define glAttachShader(...) ((void)0)
#define glBindBuffer(...) ((void)0)
#define glBindRenderbuffer(...) ((void)0)
#define glBindVertexArray(...) ((void)0)
#define glBlendColor(...) ((void)0)
#define glBlendEquation(...) ((void)0)
#define glBlendFunc(...) ((void)0)
#define glClear(...) ((void)0)
#define glClearColor(...) ((void)0)
#define glClearDepth(...) ((void)0)
#define glColorMask(...) ((void)0)
#define glCompileShader(...) ((void)0)
#define glCreateProgram(...) 1
#define glCreateShader(...) 1
#define glCullFace(...) ((void)0)
#define glDepthFunc(...) ((void)0)
#define glDepthMask(...) ((void)0)
#define glDisable(...) ((void)0)
#define glEnable(...) ((void)0)
#define glEnableVertexAttribArray(...) ((void)0)
#define glFramebufferRenderbuffer(...) ((void)0)
#define glGenBuffers(...) ((void)0)
#define glGenVertexArrays(...) ((void)0)
#define glGetShaderInfoLog(...) ((void)0)
#define glGetUniformLocation(...) 1
#define glLinkProgram(...) ((void)0)
#define glPixelStorei(...) ((void)0)
#define glReadPixels(...) ((void)0)
#define glScissor(...) ((void)0)
#define glShaderSource(...) ((void)0)
#define glStencilFunc(...) ((void)0)
#define glStencilMask(...) ((void)0)
#define glStencilOp(...) ((void)0)
#define glTexParameteri(...) ((void)0)
#define glUniform1i(...) ((void)0)
#define glUniform1f(...) ((void)0)
#define glUniform3fv(...) ((void)0)
#define glUniform4fv(...) ((void)0)
#define glUseProgram(...) ((void)0)
#define glVertexAttribPointer(...) ((void)0)
#define glViewport(...) ((void)0)
GLenum glGetError(void), glCheckFramebufferStatus(GLenum target);
void glBindTexture(GLenum t, GLuint id), glTexSubImage2D(GLenum t, GLint l, GLint x, GLint y, GLsizei w, GLsizei h, GLenum f, GLenum b, const void *p);
void glGetIntegerv(GLenum what, GLint *out), glGetShaderiv(GLuint s, GLenum what, GLint *out);
void glGenTextures(GLsizei n, GLuint *out), glGenFramebuffers(GLsizei n, GLuint *out), glGenRenderbuffers(GLsizei n, GLuint *out);
void glDeleteTextures(GLsizei n, const GLuint *in), glDeleteFramebuffers(GLsizei n, const GLuint *in), glDeleteRenderbuffers(GLsizei n, const GLuint *in);
void glTexImage2D(GLenum t, GLint l, GLint i, GLsizei w, GLsizei h, GLint b, GLenum f, GLenum y, const void *p);
void glRenderbufferStorage(GLenum t, GLenum f, GLsizei w, GLsizei h);
void glFramebufferTexture2D(GLenum t, GLenum a, GLenum x, GLuint tex, GLint l);
void glBindFramebuffer(GLenum t, GLuint f), glDrawArrays(GLenum m, GLint first, GLsizei n);
void glBlitFramebuffer(GLint a, GLint b, GLint c, GLint d, GLint e, GLint f, GLint g, GLint h, GLbitfield m, GLenum filter);
void glBufferData(GLenum t, long n, const void *p, GLenum u);
#endif
