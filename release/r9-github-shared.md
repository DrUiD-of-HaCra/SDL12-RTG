SDL12-RTG r9 adds optional MiniGL to the classic Amiga RTG driver. Try `Examples/minigl auto` to request OpenGL and fall back to software in the same process if it is unavailable.

**Shared library 1.10**

Quit clients using the old library and copy `Libs/SDL12RTG.library` to `LIBS:`. Restart the system if the previous version is still resident. Use the SDK and import archive from `SDL12-RTG_lib.lha` for new builds.

Both packages include source and sixteen AmigaShell examples. They target AmigaOS 3.x on a 68020 or later with FPU and CyberGraphX or Picasso96.

## Changes in r9

- SDL_OPENGL creates a MiniGL context in the SDL window or on a
  fullscreen RTG display.
- Software video works without MiniGL or Warp3D installed.
- SDL_GL_LoadLibrary opens the default driver or an explicit path.
- SDL_GL_GetProcAddress exposes 31 functions with standard GL signatures.
- The optional libGL.a lets clients call gl* functions directly after
  SDL_MiniGL_Bind has resolved their addresses.
- SDL_GL_SwapBuffers calls MiniGL once per frame without a CPU blit.
- Changing video modes destroys the context before closing its window.
- SDL_OPENGLBLIT is rejected with a diagnostic.
- SDL12RTG.library 1.10 preserves the r8 vector table.
- Examples/minigl demonstrates software, opengl and auto modes.

## Trying MiniGL

    Stack 1048576
    Examples/minigl software
    Examples/minigl opengl
    Examples/minigl auto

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

[Development blog](https://druid-of-hacra.github.io/devlog/sdl12-rtg-r9/) | [WinUAE validation](https://github.com/DrUiD-of-HaCra/SDL12-RTG/tree/1.2.14-shared-r9/validation/2026-12-21-r9)

## SHA-256

    829b013ce9ceaa16c0c1a5c5759cba7e60da0c238b2bf839f391716eaa14f099  SDL12-RTG_lib.lha
    7ad207598e8ebc90f7a7c782993e8cc8fa9c112fbc1bc7568704d3628d4e694b  SDL12-RTG_lib.readme
    416a7f1212a925d6fd45cec992115befff46898b34a885359723ec1b4c557a2f  SDL12RTG.library
