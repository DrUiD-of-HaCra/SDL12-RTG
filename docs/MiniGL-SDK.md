# Optional MiniGL support in SDL12-RTG

This SDL 1.2.15-RTG r11 test SDK targets AmigaOS 3.x, RTG, GCC 16, the 68k stack ABI and an FPU. The libraries target the 68020. A 68060 client can use the same archives. The SDL licence in `COPYING` applies. The package excludes 3D drivers.

## Building

Run the following commands in PowerShell from the repository root. The test script builds clients from the extracted `build/minigl-sdk.zip` and leaves the shared SDK installation unchanged.

```powershell
.\build.ps1
.\build.ps1 -Shared
.\tests\build-minigl.ps1
```

To build the example from the extracted SDK directory, put the toolchain on PATH and run the commands below. For a 68060, replace `-mcpu=68020` with `-mcpu=68060`.

```text
m68k-amigaos-gcc -O2 -std=gnu99 -mcpu=68020 -mhard-float -mcrt=nix20 -D_HAVE_STDINT_H -Iinclude examples/minigl.c lib/libSDL.a -lm -o static-proc
m68k-amigaos-gcc -O2 -std=gnu99 -mcpu=68020 -mhard-float -mcrt=nix20 -D_HAVE_STDINT_H -Iinclude examples/minigl.c lib/libSDL12RTG.a -lm -o shared-proc
m68k-amigaos-gcc -O2 -std=gnu99 -mcpu=68020 -mhard-float -mcrt=nix20 -D_HAVE_STDINT_H -Iinclude -DLINK_GL examples/minigl.c lib/libGL.a lib/libSDL.a -lm -o static-link
m68k-amigaos-gcc -O2 -std=gnu99 -mcpu=68020 -mhard-float -mcrt=nix20 -D_HAVE_STDINT_H -Iinclude -DLINK_GL examples/minigl.c lib/libGL.a lib/libSDL12RTG.a -lm -o shared-link
```

The shared variant requires the matching `Libs/SDL12RTG.library` in the Amiga’s `LIBS:`. The vectors in `shared/SDL12RTG.def` are unchanged. The example opens cybergraphics.library V40 or later and, for the input test, intuition.library V39 or later. It measures VRAM on the first board with Picasso96API. The cycles mode requires working AHI.

```text
Stack 1048576
shared-proc software
shared-proc opengl
shared-proc auto
shared-link opengl LIBS:minigl.library
shared-proc cycles
shared-proc input
```

## Using MiniGL in an application

- After `SDL_Init`, set `SDL_GL_DEPTH_SIZE` to 16 and `SDL_GL_DOUBLEBUFFER` to 1. Create a 320 × 200, 16 bpp mode with `SDL_OPENGL`. For fullscreen add `SDL_FULLSCREEN`.
- SDL opens `minigl.library` only when you request GL or call `SDL_GL_LoadLibrary( NULL )` explicitly. Supply a custom path before the first open. Use a compatible MiniGL library. Close the video subsystem before selecting a different path.
- The local ABI requires at least MiniGL Classic 29.1 with a version 5 dispatch table of at least 840 bytes. The table in version 29.0 is too short. Classic requires working Warp3D. Tests covered Wazp3D and a separate MiniGL 30.0 library with QuarkTex NG 1.2 beta 2. Opening a context alone does not establish hardware acceleration.
- If `SDL_SetVideoMode` fails, record `SDL_GetError( )`. In the tested cases, retrying with `SDL_SetVideoMode( 320, 200, 16, SDL_SWSURFACE )` worked. Use the new pointer. The application decides whether to fall back automatically.
- Resolve addresses with `SDL_GL_GetProcAddress` after creating the context. Alternatively, link `lib/libGL.a` explicitly and call `SDL_MiniGL_Bind( )` before the first GL call. Check for a return value of zero. The archive caches addresses in the executable. It requires no MiniGL import library, GLU or host headers.
- Use one context per SDL device. Delete textures before changing modes. After each change, resolve the addresses again or repeat the bind and rebuild the textures. Discard old addresses when leaving GL. Present once per frame with `SDL_GL_SwapBuffers( )`. A CPU-rendered HUD can use a separate surface.
- Read attributes with `SDL_GL_GetAttribute` and check its return value. Classic 29.1 returned zero values even when the depth test worked. For these depth and double-buffer readings SDL reports that reliable data is unavailable. QuarkTex reported a depth of 24 and double buffering of 0. Requesting 16 and 1 does not guarantee those values.

## SDL_OPENGLBLIT overlay in r10

The r11 shared build includes SDL12RTG.library 1.12. The MiniGL functions introduced in r10 require at least 1.11.
After changing modes, call `SDL_MiniGL_Bind( )` from the new libGL.a or resolve each function separately.
`SDL_OPENGLBLIT` returns a 32 bpp RGBA surface even on a 16 bpp screen.
Respect the pitch and use `SDL_MapRGBA` to set opacity.

1. Draw the GL scene. Clear the overlay to a transparent colour and draw the HUD.
2. Call `SDL_UpdateRects` for parts of the HUD or `SDL_Flip` for the entire surface. You can group several updates between `SDL_GL_Lock` and `SDL_GL_Unlock`. Make only SDL update calls inside that block.
3. Call `SDL_GL_SwapBuffers( )` once. Redraw the overlay each time you clear the scene.

SDL uses two 64 × 64 textures and a 16 KiB scratch buffer. Its wrappers track state including current colour, texture, alpha testing, blending and viewport. The projection and model matrix stacks each need one free slot. Private MiniGL calls that change state directly bypass the wrappers. Classic uses the limited precision of RGBA4444.

## Cube demo and benchmark

```text
m68k-amigaos-gcc -O2 -std=gnu99 -mcpu=68020 -mhard-float -mcrt=nix20 -D_HAVE_STDINT_H -Iinclude examples/minigl-cube.c lib/libGL.a lib/libSDL.a -lm -o cube
cube
cube bench
static-proc blit
```

Press Esc to close the interactive demo. The bench mode runs 180 frames after warm-up.
The draw_ms and swap_ms values time client calls. The total_ms value also includes event handling.
The driver may execute commands asynchronously.
The blit mode checks overlay pixels in both windowed and fullscreen modes.

## Available functions

See `include/SDL/SDL_opengl.h`, `SDL_minigl.h` and the `SDL_glprocs.h` list for full prototypes. The headers expose the subset of OpenGL that the client needs.

- State and buffer functions include glViewport, glClearColor, glClear, glEnable, glDisable, glDepthFunc, glDepthMask, glAlphaFunc, glBlendFunc, glGetError, glGetIntegerv, glGetString, glFinish and glFlush.
- Matrix functions include glMatrixMode, glLoadIdentity, glLoadMatrixf, glMultMatrixf, glPushMatrix, glPopMatrix, glRotatef, glScalef, glTranslatef, glFrustum and glOrtho.
- Texture functions include glGenTextures, glBindTexture, glTexParameteri, glTexImage2D, glTexSubImage2D and glDeleteTextures.
- Array functions include glEnableClientState, glDisableClientState, glVertexPointer, glTexCoordPointer, glDrawArrays and glDrawElements.
- Immediate mode includes glBegin, glEnd, glColor3f, glColor4f, glTexCoord2f, glVertex2f, glVertex3f and glVertex4f.
- Use glReadPixels for pixel readback.

The example uses three-component positions in arrays and four-component vertices in immediate mode. The Wazp3D array test verified colours using a texture. With glColor4f alone, the triangle drawn from arrays appeared white. The client checks the RPort after a warm-up frame. In the first QuarkTex test the RPort still showed the window background after one swap.
