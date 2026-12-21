// SDL12-RTG public OpenGL subset. LGPL-2.1-or-later.
#ifndef SDL_MINIGL_H
#define SDL_MINIGL_H

typedef unsigned int GLenum;
typedef unsigned int GLuint;
typedef unsigned int GLbitfield;
typedef unsigned char GLboolean;
typedef unsigned char GLubyte;
typedef int GLint;
typedef int GLsizei;
typedef double GLdouble;
typedef float GLfloat;
typedef float GLclampf;
typedef void GLvoid;

#define GL_FALSE 0
#define GL_TRUE 1
#define GL_NO_ERROR 0x0000
#define GL_INVALID_ENUM 0x0500
#define GL_INVALID_VALUE 0x0501
#define GL_INVALID_OPERATION 0x0502
#define GL_OUT_OF_MEMORY 0x0505
#define GL_COLOR_BUFFER_BIT 0x00004000
#define GL_DEPTH_BUFFER_BIT 0x00000100
#define GL_VENDOR 0x1F00
#define GL_RENDERER 0x1F01
#define GL_VERSION 0x1F02
#define GL_EXTENSIONS 0x1F03
#define GL_UNSIGNED_SHORT 0x1403
#define GL_UNSIGNED_INT 0x1405
#define GL_QUADS 0x0007
#define GL_TRIANGLE_STRIP 0x0005
#define GL_LINEAR 0x2601
#define GL_FOG 0x0B60
#define GL_SCISSOR_TEST 0x0C11
#define GL_TRIANGLES 0x0004
#define GL_TRIANGLE_FAN 0x0006
#define GL_TEXTURE_2D 0x0DE1
#define GL_DEPTH_TEST 0x0B71
#define GL_ALPHA_TEST 0x0BC0
#define GL_BLEND 0x0BE2
#define GL_ALWAYS 0x0207
#define GL_LESS 0x0201
#define GL_LEQUAL 0x0203
#define GL_GREATER 0x0204
#define GL_SRC_ALPHA 0x0302
#define GL_ONE_MINUS_SRC_ALPHA 0x0303
#define GL_PROJECTION 0x1701
#define GL_MODELVIEW 0x1700
#define GL_TEXTURE_MIN_FILTER 0x2801
#define GL_TEXTURE_MAG_FILTER 0x2800
#define GL_NEAREST 0x2600
#define GL_RGBA 0x1908
#define GL_RGB 0x1907
#define GL_UNSIGNED_BYTE 0x1401
#define GL_FLOAT 0x1406
#define GL_VERTEX_ARRAY 0x8074
#define GL_TEXTURE_COORD_ARRAY 0x8078
#define GL_DEPTH_BITS 0x0D56
#define GL_DOUBLEBUFFER 0x0C32
#define GL_RED_BITS 0x0D52
#define GL_GREEN_BITS 0x0D53
#define GL_BLUE_BITS 0x0D54
#define GL_ALPHA_BITS 0x0D55
#define GL_LIGHTING 0x0B50
#define GL_CULL_FACE 0x0B44
#define GL_MAX_TEXTURE_SIZE 0x0D33
#define GL_VIEWPORT 0x0BA2
#define GL_ONE 0x0001
#define GL_ZERO 0x0000

#ifdef __cplusplus
extern "C" {
#endif

// Declare the standard stack ABI for the client archive.
#define SDL_GL_PROC( result, name, params, args, member, call ) result name params;
#include "SDL_glprocs.h"
#undef SDL_GL_PROC

// Resolve the complete client archive after each successful GL mode change.
int SDL_MiniGL_Bind( void );

#ifdef __cplusplus
}
#endif
#endif
