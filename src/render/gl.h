#ifndef SB_GL_H
#define SB_GL_H
/* OpenGL 3.3 core (desktop) / OpenGL ES 3.0 (WebGL2) entry points used by the engine. */
#include <stdbool.h>

#ifdef __EMSCRIPTEN__
#include <GLES3/gl3.h>
#define SB_GLSL_HEADER "#version 300 es\nprecision highp float;\nprecision highp int;\nprecision highp sampler2D;\nprecision highp sampler2DShadow;\n"
#else
#include <SDL3/SDL_opengl.h>
#ifndef APIENTRY
#define APIENTRY
#endif
#define SB_GLSL_HEADER "#version 330 core\n"

/* X(return type, name, parameter list) */
#define SB_GL_FUNCS(X) \
    X(void, glClear, (GLbitfield)) \
    X(void, glClearColor, (GLfloat, GLfloat, GLfloat, GLfloat)) \
    X(void, glViewport, (GLint, GLint, GLsizei, GLsizei)) \
    X(void, glScissor, (GLint, GLint, GLsizei, GLsizei)) \
    X(const GLubyte *, glGetString, (GLenum)) \
    X(GLenum, glGetError, (void)) \
    X(void, glGetIntegerv, (GLenum, GLint *)) \
    X(void, glEnable, (GLenum)) \
    X(void, glDisable, (GLenum)) \
    X(void, glBlendFunc, (GLenum, GLenum)) \
    X(void, glBlendFuncSeparate, (GLenum, GLenum, GLenum, GLenum)) \
    X(void, glDepthFunc, (GLenum)) \
    X(void, glDepthMask, (GLboolean)) \
    X(void, glColorMask, (GLboolean, GLboolean, GLboolean, GLboolean)) \
    X(void, glCullFace, (GLenum)) \
    X(void, glPolygonOffset, (GLfloat, GLfloat)) \
    X(void, glPixelStorei, (GLenum, GLint)) \
    X(void, glReadPixels, (GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, void *)) \
    X(GLuint, glCreateShader, (GLenum)) \
    X(void, glShaderSource, (GLuint, GLsizei, const GLchar *const *, const GLint *)) \
    X(void, glCompileShader, (GLuint)) \
    X(void, glGetShaderiv, (GLuint, GLenum, GLint *)) \
    X(void, glGetShaderInfoLog, (GLuint, GLsizei, GLsizei *, GLchar *)) \
    X(void, glDeleteShader, (GLuint)) \
    X(GLuint, glCreateProgram, (void)) \
    X(void, glAttachShader, (GLuint, GLuint)) \
    X(void, glLinkProgram, (GLuint)) \
    X(void, glGetProgramiv, (GLuint, GLenum, GLint *)) \
    X(void, glGetProgramInfoLog, (GLuint, GLsizei, GLsizei *, GLchar *)) \
    X(void, glDeleteProgram, (GLuint)) \
    X(void, glUseProgram, (GLuint)) \
    X(void, glBindAttribLocation, (GLuint, GLuint, const GLchar *)) \
    X(GLint, glGetUniformLocation, (GLuint, const GLchar *)) \
    X(void, glUniform1i, (GLint, GLint)) \
    X(void, glUniform1f, (GLint, GLfloat)) \
    X(void, glUniform2f, (GLint, GLfloat, GLfloat)) \
    X(void, glUniform3f, (GLint, GLfloat, GLfloat, GLfloat)) \
    X(void, glUniform4f, (GLint, GLfloat, GLfloat, GLfloat, GLfloat)) \
    X(void, glUniform3fv, (GLint, GLsizei, const GLfloat *)) \
    X(void, glUniform4fv, (GLint, GLsizei, const GLfloat *)) \
    X(void, glUniformMatrix4fv, (GLint, GLsizei, GLboolean, const GLfloat *)) \
    X(void, glGenVertexArrays, (GLsizei, GLuint *)) \
    X(void, glBindVertexArray, (GLuint)) \
    X(void, glDeleteVertexArrays, (GLsizei, const GLuint *)) \
    X(void, glGenBuffers, (GLsizei, GLuint *)) \
    X(void, glBindBuffer, (GLenum, GLuint)) \
    X(void, glBufferData, (GLenum, GLsizeiptr, const void *, GLenum)) \
    X(void, glBufferSubData, (GLenum, GLintptr, GLsizeiptr, const void *)) \
    X(void, glDeleteBuffers, (GLsizei, const GLuint *)) \
    X(void, glVertexAttribPointer, (GLuint, GLint, GLenum, GLboolean, GLsizei, const void *)) \
    X(void, glVertexAttribDivisor, (GLuint, GLuint)) \
    X(void, glEnableVertexAttribArray, (GLuint)) \
    X(void, glDrawArrays, (GLenum, GLint, GLsizei)) \
    X(void, glDrawElements, (GLenum, GLsizei, GLenum, const void *)) \
    X(void, glDrawArraysInstanced, (GLenum, GLint, GLsizei, GLsizei)) \
    X(void, glGenTextures, (GLsizei, GLuint *)) \
    X(void, glBindTexture, (GLenum, GLuint)) \
    X(void, glTexImage2D, (GLenum, GLint, GLint, GLsizei, GLsizei, GLint, GLenum, GLenum, const void *)) \
    X(void, glTexSubImage2D, (GLenum, GLint, GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, const void *)) \
    X(void, glTexParameteri, (GLenum, GLenum, GLint)) \
    X(void, glActiveTexture, (GLenum)) \
    X(void, glGenerateMipmap, (GLenum)) \
    X(void, glDeleteTextures, (GLsizei, const GLuint *)) \
    X(void, glGenFramebuffers, (GLsizei, GLuint *)) \
    X(void, glBindFramebuffer, (GLenum, GLuint)) \
    X(void, glFramebufferTexture2D, (GLenum, GLenum, GLenum, GLuint, GLint)) \
    X(GLenum, glCheckFramebufferStatus, (GLenum)) \
    X(void, glDeleteFramebuffers, (GLsizei, const GLuint *)) \
    X(void, glDrawBuffers, (GLsizei, const GLenum *)) \
    X(void, glReadBuffer, (GLenum)) \
    X(void, glBlitFramebuffer, (GLint, GLint, GLint, GLint, GLint, GLint, GLint, GLint, GLbitfield, GLenum))

#define SB_GL_DECLARE(ret, name, params) \
    typedef ret (APIENTRY *sb_pfn_##name) params; \
    extern sb_pfn_##name sb_##name;
SB_GL_FUNCS(SB_GL_DECLARE)
#undef SB_GL_DECLARE

#define glClear sb_glClear
#define glGenerateMipmap sb_glGenerateMipmap
#define glClearColor sb_glClearColor
#define glViewport sb_glViewport
#define glScissor sb_glScissor
#define glGetString sb_glGetString
#define glGetError sb_glGetError
#define glGetIntegerv sb_glGetIntegerv
#define glEnable sb_glEnable
#define glDisable sb_glDisable
#define glBlendFunc sb_glBlendFunc
#define glBlendFuncSeparate sb_glBlendFuncSeparate
#define glDepthFunc sb_glDepthFunc
#define glDepthMask sb_glDepthMask
#define glColorMask sb_glColorMask
#define glCullFace sb_glCullFace
#define glPolygonOffset sb_glPolygonOffset
#define glPixelStorei sb_glPixelStorei
#define glReadPixels sb_glReadPixels
#define glCreateShader sb_glCreateShader
#define glShaderSource sb_glShaderSource
#define glCompileShader sb_glCompileShader
#define glGetShaderiv sb_glGetShaderiv
#define glGetShaderInfoLog sb_glGetShaderInfoLog
#define glDeleteShader sb_glDeleteShader
#define glCreateProgram sb_glCreateProgram
#define glAttachShader sb_glAttachShader
#define glLinkProgram sb_glLinkProgram
#define glGetProgramiv sb_glGetProgramiv
#define glGetProgramInfoLog sb_glGetProgramInfoLog
#define glDeleteProgram sb_glDeleteProgram
#define glUseProgram sb_glUseProgram
#define glBindAttribLocation sb_glBindAttribLocation
#define glGetUniformLocation sb_glGetUniformLocation
#define glUniform1i sb_glUniform1i
#define glUniform1f sb_glUniform1f
#define glUniform2f sb_glUniform2f
#define glUniform3f sb_glUniform3f
#define glUniform4f sb_glUniform4f
#define glUniform3fv sb_glUniform3fv
#define glUniform4fv sb_glUniform4fv
#define glUniformMatrix4fv sb_glUniformMatrix4fv
#define glGenVertexArrays sb_glGenVertexArrays
#define glBindVertexArray sb_glBindVertexArray
#define glDeleteVertexArrays sb_glDeleteVertexArrays
#define glGenBuffers sb_glGenBuffers
#define glBindBuffer sb_glBindBuffer
#define glBufferData sb_glBufferData
#define glBufferSubData sb_glBufferSubData
#define glDeleteBuffers sb_glDeleteBuffers
#define glVertexAttribPointer sb_glVertexAttribPointer
#define glVertexAttribDivisor sb_glVertexAttribDivisor
#define glEnableVertexAttribArray sb_glEnableVertexAttribArray
#define glDrawArrays sb_glDrawArrays
#define glDrawElements sb_glDrawElements
#define glDrawArraysInstanced sb_glDrawArraysInstanced
#define glGenTextures sb_glGenTextures
#define glBindTexture sb_glBindTexture
#define glTexImage2D sb_glTexImage2D
#define glTexSubImage2D sb_glTexSubImage2D
#define glTexParameteri sb_glTexParameteri
#define glActiveTexture sb_glActiveTexture
#define glDeleteTextures sb_glDeleteTextures
#define glGenFramebuffers sb_glGenFramebuffers
#define glBindFramebuffer sb_glBindFramebuffer
#define glFramebufferTexture2D sb_glFramebufferTexture2D
#define glCheckFramebufferStatus sb_glCheckFramebufferStatus
#define glDeleteFramebuffers sb_glDeleteFramebuffers
#define glDrawBuffers sb_glDrawBuffers
#define glReadBuffer sb_glReadBuffer
#define glBlitFramebuffer sb_glBlitFramebuffer
#endif /* !__EMSCRIPTEN__ */

/* Loads entry points from the current context. Returns false if one is missing. */
bool sb_gl_load(void);

#endif
