SDL12-RTG r10 adds SDL_OPENGLBLIT and 15 MiniGL functions. Run `Examples/minigl-cube` for the textured cube, `Examples/minigl-cube bench` for 180 timed frames or `Examples/minigl blit` to check the overlay.

**Shared library 1.11**

Quit clients using the old library and copy `Libs/SDL12RTG.library` to `LIBS:`. Restart the system if the previous version is still resident. Use the SDK and import archive from `SDL12-RTG_lib.lha` for new builds.

Both packages include source and seventeen AmigaShell examples. They target AmigaOS 3.x on a 68020 or later with FPU and CyberGraphX or Picasso96.

## Changes in r10

- SDL_OPENGLBLIT provides a 32-bit RGBA surface over the MiniGL scene.
- SDL_UpdateRects clips the overlay to the screen and uploads only the
  requested areas in tiles of up to 64 by 64 pixels.
- The driver alternates two textures to keep consecutive tiles separate.
- Tiles with only opaque or transparent pixels use an alpha test
  to avoid colour bleed on Classic. Other tiles use alpha blending.
- SDL_GL_Lock and SDL_GL_Unlock support nested overlay updates.
- SDL_GL_GetProcAddress and libGL.a expose 46 functions, up from 31.
- Matrix operations include glRotatef, glTranslatef, glScalef,
  glFrustum, glOrtho, glPushMatrix, glPopMatrix and glMultMatrixf.
- glDrawElements accepts indexed geometry.
- glTexSubImage2D updates a region of an existing texture.
- glColor3f and glVertex2f extend immediate mode drawing.
- glGetString, glFlush and glFinish are available through both bindings.
- SDL12RTG.library 1.11 preserves the shared vector table from r9.
- Examples/minigl blit tests the overlay in a window and fullscreen.
- Examples/minigl-cube draws a rotating textured cube with a depth test.
- Examples/minigl-cube bench times 180 frames after warm-up.

## Trying MiniGL

```text
Stack 1048576
Examples/minigl auto
Examples/minigl blit
Examples/minigl-cube
Examples/minigl-cube bench
```

Press Esc to close the interactive cube. The benchmark reports draw,
swap and total loop times in milliseconds. These are client timings.
They include no guarantee that the display has finished each frame.

Use SDL_MapRGBA on the overlay. Respect the surface pitch even on a
16-bit display. SDL_Flip updates the whole overlay. Finish the frame
with one SDL_GL_SwapBuffers call. Classic uses RGBA4444 textures.
On Wazp3D an immediate GL read before swap can miss the last tile.
The full image test reads the native window after presentation.

GL requires a compatible minigl.library in LIBS: with dispatch ABI 5
and at least 840 bytes in the table. MiniGL Classic 29.1 needs Warp3D.
MiniGL 29.0 is too old. No third-party 3D drivers are included.

The example requests 320x200, 16 bpp, a 16-bit depth buffer and double
buffering. In auto mode the client logs any failure to create a GL mode
and calls SDL_SetVideoMode again for software rendering. Discard old
surface pointers. Release textures before switching modes, then resolve
functions and recreate textures after each new GL context.

## Driver observations

- With Classic 29.1 and Wazp3D the depth test worked. The driver
  returned zero for depth and double buffering. SDL reports these
  attributes as unavailable when Classic returns zero.
- For coloured triangles with vertex arrays, use a texture as shown
  in the example. A constant colour alone gave white on Wazp3D.
- QuarkTex NG 1.2 beta 2 reported 24 depth bits and no double buffer.
  The visible frame lagged by one swap in both display modes. The
  first swap left the background visible in the RGB sequence test.
- These observations are from WinUAE 6.0.2 x64, 68060 with FPU,
  16 MiB JIT and Picasso96. Physical hardware remains untested.

## Using AHI

Configure AHI unit 0. Start at low volume. AHI uses signed 8-bit or
signed big-endian 16-bit samples. Pass NULL for the obtained spec if
you want SDL to convert your PCM samples. Keep callback data alive
until SDL_CloseAudio returns. Release SDL_LockAudio before closing.

## Experimental software gamma

Keep gamma at 1.0 in production games. A custom true-colour ramp makes
the CPU correct every updated pixel on every presentation, even when
the application sets the ramp only once. Use custom ramps for testing.
Software gamma is unavailable with page flipping.

[Development blog](https://druid-of-hacra.github.io/devlog/sdl12-rtg-r10/) | [WinUAE validation](https://github.com/DrUiD-of-HaCra/SDL12-RTG/tree/1.2.14-shared-r10/validation/2026-12-21-r10)

## SHA-256

    0ec052f86a341f1fb6c4a3d2499d5957b73c41d2998265d549ac710415bde963  SDL12-RTG_lib.lha
    26ad2a514ac0b70f795cc43a9a72264dc1f3dca0d47449317be9a1091d4d7e0d  SDL12-RTG_lib.readme
    008f3a873d57ec99df51bac7d6e40c865dc9a743b0afd07d39a60205555a0b6f  SDL12RTG.library
