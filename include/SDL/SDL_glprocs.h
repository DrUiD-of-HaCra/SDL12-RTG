// SDL12-RTG MiniGL entry points. Define SDL_GL_PROC before inclusion.

// Forward glViewport to the current context.
SDL_GL_PROC( void, glViewport, ( GLint x, GLint y, GLsizei width, GLsizei height ), ( x, y, width, height ), GLViewport, ( state->context, x, y, width, height ) )

// Forward glClearColor to the current context.
SDL_GL_PROC( void, glClearColor, ( GLclampf red, GLclampf green, GLclampf blue, GLclampf alpha ), ( red, green, blue, alpha ), GLClearColor, ( state->context, red, green, blue, alpha ) )

// Forward glClear to the current context.
SDL_GL_PROC( void, glClear, ( GLbitfield mask ), ( mask ), GLClear, ( state->context, mask ) )

// Forward glEnable to the current context.
SDL_GL_PROC( void, glEnable, ( GLenum cap ), ( cap ), MGLSetState, ( state->context, cap, 1 ) )

// Forward glDisable to the current context.
SDL_GL_PROC( void, glDisable, ( GLenum cap ), ( cap ), MGLSetState, ( state->context, cap, 0 ) )

// Forward glDepthFunc to the current context.
SDL_GL_PROC( void, glDepthFunc, ( GLenum func ), ( func ), GLDepthFunc, ( state->context, func ) )

// Forward glDepthMask to the current context.
SDL_GL_PROC( void, glDepthMask, ( GLboolean flag ), ( flag ), GLDepthMask, ( state->context, flag ) )

// Forward glAlphaFunc to the current context.
SDL_GL_PROC( void, glAlphaFunc, ( GLenum func, GLclampf ref ), ( func, ref ), GLAlphaFunc, ( state->context, func, ref ) )

// Forward glBlendFunc to the current context.
SDL_GL_PROC( void, glBlendFunc, ( GLenum sfactor, GLenum dfactor ), ( sfactor, dfactor ), GLBlendFunc, ( state->context, sfactor, dfactor ) )

// Forward glGetError to the current context.
SDL_GL_PROC( GLenum, glGetError, ( void ), (  ), GLGetError, ( state->context ) )

// Forward glMatrixMode to the current context.
SDL_GL_PROC( void, glMatrixMode, ( GLenum mode ), ( mode ), GLMatrixMode, ( state->context, mode ) )

// Forward glLoadIdentity to the current context.
SDL_GL_PROC( void, glLoadIdentity, ( void ), (  ), GLLoadIdentity, ( state->context ) )

// Forward glLoadMatrixf to the current context.
SDL_GL_PROC( void, glLoadMatrixf, ( const GLfloat *m ), ( m ), GLLoadMatrixf, ( state->context, m ) )

// Forward glGenTextures to the current context.
SDL_GL_PROC( void, glGenTextures, ( GLsizei n, GLuint *textures ), ( n, textures ), GLGenTextures, ( state->context, n, textures ) )

// Forward glBindTexture to the current context.
SDL_GL_PROC( void, glBindTexture, ( GLenum target, GLuint texture ), ( target, texture ), GLBindTexture, ( state->context, target, texture ) )

// Forward glTexParameteri to the current context.
SDL_GL_PROC( void, glTexParameteri, ( GLenum target, GLenum pname, GLint param ), ( target, pname, param ), GLTexParameteri, ( state->context, target, pname, param ) )

// Forward glTexImage2D to the current context.
SDL_GL_PROC( void, glTexImage2D, ( GLenum target, GLint level, GLint internalformat, GLsizei width, GLsizei height, GLint border, GLenum format, GLenum type, const GLvoid *pixels ), ( target, level, internalformat, width, height, border, format, type, pixels ), GLTexImage2D, ( state->context, target, level, internalformat, width, height, border, format, type, pixels ) )

// Forward glDeleteTextures to the current context.
SDL_GL_PROC( void, glDeleteTextures, ( GLsizei n, const GLuint *textures ), ( n, textures ), GLDeleteTextures, ( state->context, n, textures ) )

// Forward glEnableClientState to the current context.
SDL_GL_PROC( void, glEnableClientState, ( GLenum cap ), ( cap ), GLEnableClientState, ( state->context, cap ) )

// Forward glDisableClientState to the current context.
SDL_GL_PROC( void, glDisableClientState, ( GLenum cap ), ( cap ), GLDisableClientState, ( state->context, cap ) )

// Forward glVertexPointer to the current context.
SDL_GL_PROC( void, glVertexPointer, ( GLint size, GLenum type, GLsizei stride, const GLvoid *pointer ), ( size, type, stride, pointer ), GLVertexPointer, ( state->context, size, type, stride, pointer ) )

// Forward glTexCoordPointer to the current context.
SDL_GL_PROC( void, glTexCoordPointer, ( GLint size, GLenum type, GLsizei stride, const GLvoid *pointer ), ( size, type, stride, pointer ), GLTexCoordPointer, ( state->context, size, type, stride, pointer ) )

// Forward glDrawArrays to the current context.
SDL_GL_PROC( void, glDrawArrays, ( GLenum mode, GLint first, GLsizei count ), ( mode, first, count ), GLDrawArrays, ( state->context, mode, first, count ) )

// Forward glBegin to the current context.
SDL_GL_PROC( void, glBegin, ( GLenum mode ), ( mode ), GLBegin, ( state->context, mode ) )

// Forward glEnd to the current context.
SDL_GL_PROC( void, glEnd, ( void ), (  ), GLEnd, ( state->context ) )

// Forward glColor4f to the current context.
SDL_GL_PROC( void, glColor4f, ( GLfloat red, GLfloat green, GLfloat blue, GLfloat alpha ), ( red, green, blue, alpha ), GLColor4f, ( state->context, red, green, blue, alpha ) )

// Forward glTexCoord2f to the current context.
SDL_GL_PROC( void, glTexCoord2f, ( GLfloat s, GLfloat t ), ( s, t ), GLTexCoord2f, ( state->context, s, t ) )

// Forward glVertex3f to the current context.
SDL_GL_PROC( void, glVertex3f, ( GLfloat x, GLfloat y, GLfloat z ), ( x, y, z ), GLVertex4f, ( state->context, x, y, z, 1.0f ) )

// Forward glVertex4f to the current context.
SDL_GL_PROC( void, glVertex4f, ( GLfloat x, GLfloat y, GLfloat z, GLfloat w ), ( x, y, z, w ), GLVertex4f, ( state->context, x, y, z, w ) )

// Forward glReadPixels to the current context.
SDL_GL_PROC( void, glReadPixels, ( GLint x, GLint y, GLsizei width, GLsizei height, GLenum format, GLenum type, GLvoid *pixels ), ( x, y, width, height, format, type, pixels ), GLReadPixels, ( state->context, x, y, width, height, format, type, pixels ) )

// Forward glGetIntegerv to the current context.
SDL_GL_PROC( void, glGetIntegerv, ( GLenum pname, GLint *params ), ( pname, params ), GLGetIntegerv, ( state->context, pname, params ) )

// Forward glPushMatrix to the current context.
SDL_GL_PROC( void, glPushMatrix, ( void ), (  ), GLPushMatrix, ( state->context ) )

// Forward glPopMatrix to the current context.
SDL_GL_PROC( void, glPopMatrix, ( void ), (  ), GLPopMatrix, ( state->context ) )

// Forward glTranslatef to the current context.
SDL_GL_PROC( void, glTranslatef, ( GLfloat x, GLfloat y, GLfloat z ), ( x, y, z ), GLTranslatef, ( state->context, x, y, z ) )

// Forward glRotatef to the current context.
SDL_GL_PROC( void, glRotatef, ( GLfloat angle, GLfloat x, GLfloat y, GLfloat z ), ( angle, x, y, z ), GLRotatef, ( state->context, angle, x, y, z ) )

// Forward glScalef to the current context.
SDL_GL_PROC( void, glScalef, ( GLfloat x, GLfloat y, GLfloat z ), ( x, y, z ), GLScalef, ( state->context, x, y, z ) )

// Forward glMultMatrixf to the current context.
SDL_GL_PROC( void, glMultMatrixf, ( const GLfloat *m ), ( m ), GLMultMatrixf, ( state->context, m ) )

// Forward glFrustum to the current context.
SDL_GL_PROC( void, glFrustum, ( GLdouble left, GLdouble right, GLdouble bottom, GLdouble top, GLdouble zNear, GLdouble zFar ), ( left, right, bottom, top, zNear, zFar ), GLFrustum, ( state->context, left, right, bottom, top, zNear, zFar ) )

// Forward glOrtho to the current context.
SDL_GL_PROC( void, glOrtho, ( GLdouble left, GLdouble right, GLdouble bottom, GLdouble top, GLdouble zNear, GLdouble zFar ), ( left, right, bottom, top, zNear, zFar ), GLOrtho, ( state->context, left, right, bottom, top, zNear, zFar ) )

// Forward glGetString to the current context.
SDL_GL_PROC( const GLubyte *, glGetString, ( GLenum name ), ( name ), GLGetString, ( state->context, name ) )

// Forward glFinish to the current context.
SDL_GL_PROC( void, glFinish, ( void ), (  ), GLFinish, ( state->context ) )

// Forward glFlush to the current context.
SDL_GL_PROC( void, glFlush, ( void ), (  ), GLFlush, ( state->context ) )

// Forward glDrawElements to the current context.
SDL_GL_PROC( void, glDrawElements, ( GLenum mode, GLsizei count, GLenum type, const GLvoid *indices ), ( mode, count, type, indices ), GLDrawElements, ( state->context, mode, count, type, indices ) )

// Forward glTexSubImage2D to the current context.
SDL_GL_PROC( void, glTexSubImage2D, ( GLenum target, GLint level, GLint xoffset, GLint yoffset, GLsizei width, GLsizei height, GLenum format, GLenum type, const GLvoid *pixels ), ( target, level, xoffset, yoffset, width, height, format, type, pixels ), GLTexSubImage2D, ( state->context, target, level, xoffset, yoffset, width, height, format, type, pixels ) )

// Forward glVertex2f to the current context.
SDL_GL_PROC( void, glVertex2f, ( GLfloat x, GLfloat y ), ( x, y ), GLVertex4f, ( state->context, x, y, 0.0f, 1.0f ) )

// Forward glColor3f to the current context.
SDL_GL_PROC( void, glColor3f, ( GLfloat red, GLfloat green, GLfloat blue ), ( red, green, blue ), GLColor4f, ( state->context, red, green, blue, 1.0f ) )
