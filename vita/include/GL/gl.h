#ifndef VITA_GL_SHIM_H
#define VITA_GL_SHIM_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef unsigned int GLenum;
typedef unsigned char GLboolean;
typedef unsigned int GLbitfield;
typedef signed char GLbyte;
typedef short GLshort;
typedef int GLint;
typedef int GLsizei;
typedef unsigned char GLubyte;
typedef unsigned short GLushort;
typedef unsigned int GLuint;
typedef float GLfloat;
typedef float GLclampf;
typedef double GLdouble;
typedef double GLclampd;
typedef void GLvoid;
typedef ptrdiff_t GLintptr;
typedef ptrdiff_t GLsizeiptr;
typedef char GLchar;

#define GL_FALSE 0
#define GL_TRUE 1
#define GL_NO_ERROR 0

#define GL_BYTE 0x1400
#define GL_UNSIGNED_BYTE 0x1401
#define GL_SHORT 0x1402
#define GL_UNSIGNED_SHORT 0x1403
#define GL_INT 0x1404
#define GL_UNSIGNED_INT 0x1405
#define GL_FLOAT 0x1406
#define GL_DOUBLE 0x140A

#define GL_POINTS 0x0000
#define GL_LINES 0x0001
#define GL_LINE_LOOP 0x0002
#define GL_LINE_STRIP 0x0003
#define GL_TRIANGLES 0x0004
#define GL_TRIANGLE_STRIP 0x0005
#define GL_TRIANGLE_FAN 0x0006
#define GL_QUADS 0x0007
#define GL_QUAD_STRIP 0x0008
#define GL_POLYGON 0x0009

#define GL_DEPTH_BUFFER_BIT 0x00000100
#define GL_STENCIL_BUFFER_BIT 0x00000400
#define GL_COLOR_BUFFER_BIT 0x00004000

#define GL_TEXTURE_2D 0x0DE1
#define GL_TEXTURE_WIDTH 0x1000
#define GL_TEXTURE_HEIGHT 0x1001
#define GL_TEXTURE_MAG_FILTER 0x2800
#define GL_TEXTURE_MIN_FILTER 0x2801
#define GL_TEXTURE_WRAP_S 0x2802
#define GL_TEXTURE_WRAP_T 0x2803
#define GL_NEAREST 0x2600
#define GL_LINEAR 0x2601
#define GL_NEAREST_MIPMAP_NEAREST 0x2700
#define GL_LINEAR_MIPMAP_NEAREST 0x2701
#define GL_NEAREST_MIPMAP_LINEAR 0x2702
#define GL_LINEAR_MIPMAP_LINEAR 0x2703
#define GL_REPEAT 0x2901
#define GL_CLAMP 0x2900
#define GL_CLAMP_TO_EDGE 0x812F

#define GL_RGB 0x1907
#define GL_RGBA 0x1908
#define GL_ALPHA 0x1906
#define GL_LUMINANCE 0x1909
#define GL_LUMINANCE_ALPHA 0x190A
#define GL_BGRA 0x80E1
#define GL_RGBA8 0x8058
#define GL_RGB8 0x8051

#define GL_BLEND 0x0BE2
#define GL_DEPTH_TEST 0x0B71
#define GL_CULL_FACE 0x0B44
#define GL_SCISSOR_TEST 0x0C11
#define GL_ALPHA_TEST 0x0BC0
#define GL_LIGHTING 0x0B50
#define GL_FOG 0x0B60
#define GL_NORMALIZE 0x0BA1
#define GL_COLOR_MATERIAL 0x0B57

#define GL_SRC_ALPHA 0x0302
#define GL_ONE_MINUS_SRC_ALPHA 0x0303
#define GL_ONE 1
#define GL_ZERO 0
#define GL_SRC_COLOR 0x0300
#define GL_ONE_MINUS_SRC_COLOR 0x0301
#define GL_DST_ALPHA 0x0304
#define GL_ONE_MINUS_DST_ALPHA 0x0305
#define GL_DST_COLOR 0x0306
#define GL_ONE_MINUS_DST_COLOR 0x0307

#define GL_LESS 0x0201
#define GL_EQUAL 0x0202
#define GL_LEQUAL 0x0203
#define GL_GREATER 0x0204
#define GL_NOTEQUAL 0x0205
#define GL_GEQUAL 0x0206
#define GL_ALWAYS 0x0207

#define GL_FRONT 0x0404
#define GL_BACK 0x0405
#define GL_FRONT_AND_BACK 0x0408
#define GL_CW 0x0900
#define GL_CCW 0x0901

#define GL_MODELVIEW 0x1700
#define GL_PROJECTION 0x1701
#define GL_TEXTURE 0x1702

#define GL_VENDOR 0x1F00
#define GL_RENDERER 0x1F01
#define GL_VERSION 0x1F02
#define GL_EXTENSIONS 0x1F03
#define GL_MAJOR_VERSION 0x821B
#define GL_MINOR_VERSION 0x821C
#define GL_MAX_TEXTURE_SIZE 0x0D33
#define GL_VIEWPORT 0x0BA2
#define GL_SCISSOR_BOX 0x0C10

#define GL_VERTEX_ARRAY 0x8074
#define GL_NORMAL_ARRAY 0x8075
#define GL_COLOR_ARRAY 0x8076
#define GL_TEXTURE_COORD_ARRAY 0x8078

inline GLenum glGetError(void) { return GL_NO_ERROR; }
inline const GLubyte* glGetString(GLenum name) {
    switch (name) {
        case GL_VENDOR: return (const GLubyte*)"Irrlicht";
        case GL_RENDERER: return (const GLubyte*)"BurningsVideo";
        case GL_VERSION: return (const GLubyte*)"1.5";
        default: return (const GLubyte*)"";
    }
}
inline void glGetIntegerv(GLenum pname, GLint* params) {
    if (!params) return;
    if (pname == GL_MAJOR_VERSION) *params = 1;
    else if (pname == GL_MINOR_VERSION) *params = 5;
    else if (pname == GL_MAX_TEXTURE_SIZE) *params = 2048;
    else *params = 0;
}
inline void glGetFloatv(GLenum pname, GLfloat* params) { (void)pname; (void)params; }
inline void glGetBooleanv(GLenum pname, GLboolean* params) { (void)pname; if (params) *params = GL_FALSE; }
inline GLboolean glIsEnabled(GLenum cap) { (void)cap; return GL_FALSE; }
inline void glEnable(GLenum cap) { (void)cap; }
inline void glDisable(GLenum cap) { (void)cap; }
inline void glBlendFunc(GLenum s, GLenum d) { (void)s; (void)d; }
inline void glDepthFunc(GLenum f) { (void)f; }
inline void glDepthMask(GLboolean f) { (void)f; }
inline void glColorMask(GLboolean r, GLboolean g, GLboolean b, GLboolean a) { (void)r;(void)g;(void)b;(void)a; }
inline void glCullFace(GLenum m) { (void)m; }
inline void glFrontFace(GLenum m) { (void)m; }
inline void glAlphaFunc(GLenum f, GLclampf r) { (void)f;(void)r; }
inline void glViewport(GLint x, GLint y, GLsizei w, GLsizei h) { (void)x;(void)y;(void)w;(void)h; }
inline void glScissor(GLint x, GLint y, GLsizei w, GLsizei h) { (void)x;(void)y;(void)w;(void)h; }
inline void glClearColor(GLclampf r, GLclampf g, GLclampf b, GLclampf a) { (void)r;(void)g;(void)b;(void)a; }
inline void glClearDepth(GLclampd d) { (void)d; }
inline void glClear(GLbitfield mask) { (void)mask; }
inline void glFlush(void) {}
inline void glFinish(void) {}
inline void glPixelStorei(GLenum p, GLint param) { (void)p;(void)param; }
inline void glReadPixels(GLint x, GLint y, GLsizei w, GLsizei h, GLenum f, GLenum t, GLvoid* d) { (void)x;(void)y;(void)w;(void)h;(void)f;(void)t;(void)d; }
inline void glGenTextures(GLsizei n, GLuint* t) { for (int i = 0; i < n; ++i) t[i] = (GLuint)(i + 1); }
inline void glDeleteTextures(GLsizei n, const GLuint* t) { (void)n;(void)t; }
inline void glBindTexture(GLenum target, GLuint tex) { (void)target;(void)tex; }
inline void glTexParameteri(GLenum t, GLenum p, GLint v) { (void)t;(void)p;(void)v; }
inline void glTexParameterf(GLenum t, GLenum p, GLfloat v) { (void)t;(void)p;(void)v; }
inline void glTexImage2D(GLenum t, GLint l, GLint i, GLsizei w, GLsizei h, GLint b, GLenum f, GLenum ty, const GLvoid* p) { (void)t;(void)l;(void)i;(void)w;(void)h;(void)b;(void)f;(void)ty;(void)p; }
inline void glTexSubImage2D(GLenum t, GLint l, GLint x, GLint y, GLsizei w, GLsizei h, GLenum f, GLenum ty, const GLvoid* p) { (void)t;(void)l;(void)x;(void)y;(void)w;(void)h;(void)f;(void)ty;(void)p; }
inline void glMatrixMode(GLenum m) { (void)m; }
inline void glLoadIdentity(void) {}
inline void glLoadMatrixf(const GLfloat* m) { (void)m; }
inline void glMultMatrixf(const GLfloat* m) { (void)m; }
inline void glPushMatrix(void) {}
inline void glPopMatrix(void) {}
inline void glOrtho(GLdouble l, GLdouble r, GLdouble b, GLdouble t, GLdouble n, GLdouble f) { (void)l;(void)r;(void)b;(void)t;(void)n;(void)f; }
inline void glTranslatef(GLfloat x, GLfloat y, GLfloat z) { (void)x;(void)y;(void)z; }
inline void glRotatef(GLfloat a, GLfloat x, GLfloat y, GLfloat z) { (void)a;(void)x;(void)y;(void)z; }
inline void glScalef(GLfloat x, GLfloat y, GLfloat z) { (void)x;(void)y;(void)z; }
inline void glColor4f(GLfloat r, GLfloat g, GLfloat b, GLfloat a) { (void)r;(void)g;(void)b;(void)a; }
inline void glColor4ub(GLubyte r, GLubyte g, GLubyte b, GLubyte a) { (void)r;(void)g;(void)b;(void)a; }
inline void glBegin(GLenum m) { (void)m; }
inline void glEnd(void) {}
inline void glVertex2f(GLfloat x, GLfloat y) { (void)x;(void)y; }
inline void glVertex2i(GLint x, GLint y) { (void)x;(void)y; }
inline void glVertex3f(GLfloat x, GLfloat y, GLfloat z) { (void)x;(void)y;(void)z; }
inline void glTexCoord2f(GLfloat s, GLfloat t) { (void)s;(void)t; }
inline void glNormal3f(GLfloat x, GLfloat y, GLfloat z) { (void)x;(void)y;(void)z; }
inline void glEnableClientState(GLenum a) { (void)a; }
inline void glDisableClientState(GLenum a) { (void)a; }
inline void glVertexPointer(GLint s, GLenum t, GLsizei st, const GLvoid* p) { (void)s;(void)t;(void)st;(void)p; }
inline void glTexCoordPointer(GLint s, GLenum t, GLsizei st, const GLvoid* p) { (void)s;(void)t;(void)st;(void)p; }
inline void glColorPointer(GLint s, GLenum t, GLsizei st, const GLvoid* p) { (void)s;(void)t;(void)st;(void)p; }
inline void glNormalPointer(GLenum t, GLsizei st, const GLvoid* p) { (void)t;(void)st;(void)p; }
inline void glDrawArrays(GLenum m, GLint f, GLsizei c) { (void)m;(void)f;(void)c; }
inline void glDrawElements(GLenum m, GLsizei c, GLenum t, const GLvoid* i) { (void)m;(void)c;(void)t;(void)i; }

#ifdef __cplusplus
}
#endif

#endif
