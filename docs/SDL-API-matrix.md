# SDL 1.2.15-RTG public API

[Scope and limitations](SDL-API-audit.md)

N/A = 4, both = 199, macro = 26, partial = 5

| Header | Function | Binding | Status | Static clients | Shared clients |
|---|---|---|---|---|---|
| SDL.h | `SDL_Init` | symbol | both | cd-audio, api-audit, migration, ahi, classic-api, grab-iconv, joystick, page-flip, rtg-blit, rtg-modes, stretch, surface-bench, thread-timer, window-updates, yuv, minigl, minigl-cube, sdl-tests | cd-audio, api-audit, migration, ahi, classic-api, grab-iconv, joystick, page-flip, rtg-blit, rtg-modes, stretch, surface-bench, thread-timer, window-updates, yuv, minigl, minigl-cube, shared-client |
| SDL.h | `SDL_InitSubSystem` | symbol | both | cd-audio, api-audit, joystick, thread-timer | cd-audio, api-audit, joystick, thread-timer |
| SDL.h | `SDL_Quit` | symbol | both | cd-audio, api-audit, migration, ahi, classic-api, grab-iconv, joystick, page-flip, rtg-blit, rtg-modes, stretch, surface-bench, thread-timer, window-updates, yuv, minigl, minigl-cube, sdl-tests | cd-audio, api-audit, migration, ahi, classic-api, grab-iconv, joystick, page-flip, rtg-blit, rtg-modes, stretch, surface-bench, thread-timer, window-updates, yuv, minigl, minigl-cube, shared-client |
| SDL.h | `SDL_QuitSubSystem` | symbol | both | cd-audio, api-audit, migration, grab-iconv, joystick, thread-timer | cd-audio, api-audit, migration, grab-iconv, joystick, thread-timer |
| SDL.h | `SDL_WasInit` | symbol | both | migration | migration |
| SDL_active.h | `SDL_GetAppState` | symbol | both | classic-api | classic-api |
| SDL_audio.h | `SDL_AudioDriverName` | symbol | both | ahi | ahi |
| SDL_audio.h | `SDL_AudioInit` | symbol | both | api-audit, ahi | api-audit, ahi |
| SDL_audio.h | `SDL_AudioQuit` | symbol | both | api-audit | api-audit |
| SDL_audio.h | `SDL_BuildAudioCVT` | symbol | both | ahi | ahi |
| SDL_audio.h | `SDL_CloseAudio` | symbol | both | ahi | ahi |
| SDL_audio.h | `SDL_ConvertAudio` | symbol | both | ahi | ahi |
| SDL_audio.h | `SDL_FreeWAV` | symbol | both | api-audit | api-audit |
| SDL_audio.h | `SDL_GetAudioStatus` | symbol | both | ahi | ahi |
| SDL_audio.h | `SDL_LoadWAV_RW` | symbol | both | api-audit | api-audit |
| SDL_audio.h | `SDL_LockAudio` | symbol | both | ahi | ahi |
| SDL_audio.h | `SDL_MixAudio` | symbol | both | api-audit | api-audit |
| SDL_audio.h | `SDL_OpenAudio` | symbol | both | migration, ahi, minigl | migration, ahi, minigl |
| SDL_audio.h | `SDL_PauseAudio` | symbol | both | migration, ahi, minigl | migration, ahi, minigl |
| SDL_audio.h | `SDL_UnlockAudio` | symbol | both | ahi | ahi |
| SDL_cdrom.h | `SDL_CDClose` | symbol | both | cd-audio, api-audit | cd-audio, api-audit |
| SDL_cdrom.h | `SDL_CDEject` | symbol | partial | cd-audio, api-audit | cd-audio, api-audit |
| SDL_cdrom.h | `SDL_CDName` | symbol | both | cd-audio, api-audit | cd-audio, api-audit |
| SDL_cdrom.h | `SDL_CDNumDrives` | symbol | both | cd-audio, api-audit | cd-audio, api-audit |
| SDL_cdrom.h | `SDL_CDOpen` | symbol | both | cd-audio, api-audit | cd-audio, api-audit |
| SDL_cdrom.h | `SDL_CDPause` | symbol | both | cd-audio, api-audit | cd-audio, api-audit |
| SDL_cdrom.h | `SDL_CDPlay` | symbol | both | cd-audio, api-audit | cd-audio, api-audit |
| SDL_cdrom.h | `SDL_CDPlayTracks` | symbol | both | cd-audio, api-audit | cd-audio, api-audit |
| SDL_cdrom.h | `SDL_CDResume` | symbol | both | cd-audio, api-audit | cd-audio, api-audit |
| SDL_cdrom.h | `SDL_CDStatus` | symbol | both | cd-audio, api-audit | cd-audio, api-audit |
| SDL_cdrom.h | `SDL_CDStop` | symbol | both | cd-audio, api-audit | cd-audio, api-audit |
| SDL_cpuinfo.h | `SDL_Has3DNow` | symbol | both | classic-api | classic-api |
| SDL_cpuinfo.h | `SDL_Has3DNowExt` | symbol | both | classic-api | classic-api |
| SDL_cpuinfo.h | `SDL_HasAltiVec` | symbol | both | classic-api | classic-api |
| SDL_cpuinfo.h | `SDL_HasMMX` | symbol | both | classic-api | classic-api |
| SDL_cpuinfo.h | `SDL_HasMMXExt` | symbol | both | classic-api | classic-api |
| SDL_cpuinfo.h | `SDL_HasRDTSC` | symbol | both | classic-api | classic-api |
| SDL_cpuinfo.h | `SDL_HasSSE` | symbol | both | classic-api | classic-api |
| SDL_cpuinfo.h | `SDL_HasSSE2` | symbol | both | classic-api | classic-api |
| SDL_error.h | `SDL_ClearError` | symbol | both | api-audit, ahi, classic-api, page-flip, rtg-modes, yuv, minigl | api-audit, ahi, classic-api, page-flip, rtg-modes, yuv, minigl |
| SDL_error.h | `SDL_Error` | symbol | both | api-audit | api-audit |
| SDL_error.h | `SDL_GetError` | symbol | both | cd-audio, api-audit, migration, ahi, classic-api, page-flip, rtg-blit, rtg-modes, surface-bench, thread-timer, yuv, minigl, minigl-cube, sdl-tests | cd-audio, api-audit, migration, ahi, classic-api, page-flip, rtg-blit, rtg-modes, surface-bench, thread-timer, yuv, minigl, minigl-cube, shared-client |
| SDL_error.h | `SDL_SetError` | symbol | both | thread-timer | thread-timer |
| SDL_events.h | `SDL_EventState` | symbol | both | classic-api | classic-api |
| SDL_events.h | `SDL_GetEventFilter` | symbol | both | api-audit | api-audit |
| SDL_events.h | `SDL_PeepEvents` | symbol | both | api-audit, migration | api-audit |
| SDL_events.h | `SDL_PollEvent` | symbol | both | classic-api, grab-iconv, minigl, minigl-cube, sdl-tests | classic-api, grab-iconv, minigl, minigl-cube |
| SDL_events.h | `SDL_PumpEvents` | symbol | both | classic-api, grab-iconv, rtg-modes | classic-api, grab-iconv, rtg-modes |
| SDL_events.h | `SDL_PushEvent` | symbol | both | api-audit | api-audit |
| SDL_events.h | `SDL_SetEventFilter` | symbol | both | api-audit | api-audit |
| SDL_events.h | `SDL_WaitEvent` | symbol | both | api-audit | api-audit |
| SDL_joystick.h | `SDL_JoystickClose` | symbol | both | joystick | joystick |
| SDL_joystick.h | `SDL_JoystickEventState` | symbol | both | joystick | joystick |
| SDL_joystick.h | `SDL_JoystickGetAxis` | symbol | both | joystick | joystick |
| SDL_joystick.h | `SDL_JoystickGetBall` | symbol | both | joystick | joystick |
| SDL_joystick.h | `SDL_JoystickGetButton` | symbol | both | joystick | joystick |
| SDL_joystick.h | `SDL_JoystickGetHat` | symbol | both | joystick | joystick |
| SDL_joystick.h | `SDL_JoystickIndex` | symbol | both | joystick | joystick |
| SDL_joystick.h | `SDL_JoystickName` | symbol | both | joystick | joystick |
| SDL_joystick.h | `SDL_JoystickNumAxes` | symbol | both | joystick | joystick |
| SDL_joystick.h | `SDL_JoystickNumBalls` | symbol | both | joystick | joystick |
| SDL_joystick.h | `SDL_JoystickNumButtons` | symbol | both | joystick | joystick |
| SDL_joystick.h | `SDL_JoystickNumHats` | symbol | both | joystick | joystick |
| SDL_joystick.h | `SDL_JoystickOpen` | symbol | both | joystick | joystick |
| SDL_joystick.h | `SDL_JoystickOpened` | symbol | both | joystick | joystick |
| SDL_joystick.h | `SDL_JoystickUpdate` | symbol | both | joystick | joystick |
| SDL_joystick.h | `SDL_NumJoysticks` | symbol | both | joystick | joystick |
| SDL_keyboard.h | `SDL_EnableKeyRepeat` | symbol | both | api-audit | api-audit |
| SDL_keyboard.h | `SDL_EnableUNICODE` | symbol | both | classic-api | classic-api |
| SDL_keyboard.h | `SDL_GetKeyName` | symbol | both | api-audit | api-audit |
| SDL_keyboard.h | `SDL_GetKeyRepeat` | symbol | both | api-audit | api-audit |
| SDL_keyboard.h | `SDL_GetKeyState` | symbol | both | api-audit | api-audit |
| SDL_keyboard.h | `SDL_GetModState` | symbol | both | api-audit | api-audit |
| SDL_keyboard.h | `SDL_SetModState` | symbol | both | api-audit | api-audit |
| SDL_loadso.h | `SDL_LoadFunction` | symbol | both | classic-api | classic-api |
| SDL_loadso.h | `SDL_LoadObject` | symbol | both | classic-api | classic-api |
| SDL_loadso.h | `SDL_UnloadObject` | symbol | both | classic-api | classic-api |
| SDL_main.h | `SDL_InitQuickDraw` | foreign | N/A | - | - |
| SDL_main.h | `SDL_RegisterApp` | foreign | N/A | - | - |
| SDL_main.h | `SDL_SetModuleHandle` | foreign | N/A | - | - |
| SDL_main.h | `SDL_UnregisterApp` | foreign | N/A | - | - |
| SDL_mouse.h | `SDL_CreateCursor` | symbol | both | classic-api | classic-api |
| SDL_mouse.h | `SDL_FreeCursor` | symbol | both | classic-api | classic-api |
| SDL_mouse.h | `SDL_GetCursor` | symbol | both | classic-api | classic-api |
| SDL_mouse.h | `SDL_GetMouseState` | symbol | both | migration, classic-api, grab-iconv | classic-api, grab-iconv |
| SDL_mouse.h | `SDL_GetRelativeMouseState` | symbol | both | grab-iconv | grab-iconv |
| SDL_mouse.h | `SDL_SetCursor` | symbol | both | classic-api | classic-api |
| SDL_mouse.h | `SDL_ShowCursor` | symbol | both | grab-iconv, page-flip, rtg-modes, surface-bench, window-updates, yuv | grab-iconv, page-flip, rtg-modes, surface-bench, window-updates, yuv |
| SDL_mouse.h | `SDL_WarpMouse` | symbol | both | classic-api, minigl | classic-api, minigl |
| SDL_mutex.h | `SDL_CondBroadcast` | symbol | both | thread-timer | thread-timer |
| SDL_mutex.h | `SDL_CondSignal` | symbol | both | thread-timer | thread-timer |
| SDL_mutex.h | `SDL_CondWait` | symbol | both | thread-timer | thread-timer |
| SDL_mutex.h | `SDL_CondWaitTimeout` | symbol | both | thread-timer | thread-timer |
| SDL_mutex.h | `SDL_CreateCond` | symbol | both | thread-timer | thread-timer |
| SDL_mutex.h | `SDL_CreateMutex` | symbol | both | thread-timer | thread-timer |
| SDL_mutex.h | `SDL_CreateSemaphore` | symbol | both | thread-timer | thread-timer |
| SDL_mutex.h | `SDL_DestroyCond` | symbol | both | thread-timer | thread-timer |
| SDL_mutex.h | `SDL_DestroyMutex` | symbol | both | thread-timer | thread-timer |
| SDL_mutex.h | `SDL_DestroySemaphore` | symbol | both | thread-timer | thread-timer |
| SDL_mutex.h | `SDL_SemPost` | symbol | both | thread-timer | thread-timer |
| SDL_mutex.h | `SDL_SemTryWait` | symbol | both | thread-timer | thread-timer |
| SDL_mutex.h | `SDL_SemValue` | symbol | both | thread-timer | thread-timer |
| SDL_mutex.h | `SDL_SemWait` | symbol | both | thread-timer | thread-timer |
| SDL_mutex.h | `SDL_SemWaitTimeout` | symbol | both | thread-timer | thread-timer |
| SDL_mutex.h | `SDL_mutexP` | symbol | both | thread-timer | thread-timer |
| SDL_mutex.h | `SDL_mutexV` | symbol | both | thread-timer | thread-timer |
| SDL_rwops.h | `SDL_AllocRW` | symbol | both | api-audit | api-audit |
| SDL_rwops.h | `SDL_FreeRW` | symbol | both | api-audit | api-audit |
| SDL_rwops.h | `SDL_RWFromConstMem` | symbol | both | api-audit | api-audit |
| SDL_rwops.h | `SDL_RWFromFP` | symbol | both | api-audit | api-audit |
| SDL_rwops.h | `SDL_RWFromFile` | symbol | both | api-audit | api-audit |
| SDL_rwops.h | `SDL_RWFromMem` | symbol | both | api-audit | api-audit |
| SDL_rwops.h | `SDL_ReadBE16` | symbol | both | api-audit | api-audit |
| SDL_rwops.h | `SDL_ReadBE32` | symbol | both | api-audit | api-audit |
| SDL_rwops.h | `SDL_ReadBE64` | symbol | both | api-audit | api-audit |
| SDL_rwops.h | `SDL_ReadLE16` | symbol | both | api-audit | api-audit |
| SDL_rwops.h | `SDL_ReadLE32` | symbol | both | api-audit | api-audit |
| SDL_rwops.h | `SDL_ReadLE64` | symbol | both | api-audit | api-audit |
| SDL_rwops.h | `SDL_WriteBE16` | symbol | both | api-audit | api-audit |
| SDL_rwops.h | `SDL_WriteBE32` | symbol | both | api-audit | api-audit |
| SDL_rwops.h | `SDL_WriteBE64` | symbol | both | api-audit | api-audit |
| SDL_rwops.h | `SDL_WriteLE16` | symbol | both | api-audit | api-audit |
| SDL_rwops.h | `SDL_WriteLE32` | symbol | both | api-audit | api-audit |
| SDL_rwops.h | `SDL_WriteLE64` | symbol | both | api-audit | api-audit |
| SDL_stdinc.h | `SDL_calloc` | macro | macro | api-macros | api-macros |
| SDL_stdinc.h | `SDL_free` | macro | macro | api-macros | api-macros |
| SDL_stdinc.h | `SDL_getenv` | macro | macro | api-macros | api-macros |
| SDL_stdinc.h | `SDL_iconv` | symbol | both | grab-iconv | grab-iconv |
| SDL_stdinc.h | `SDL_iconv_close` | symbol | both | grab-iconv | grab-iconv |
| SDL_stdinc.h | `SDL_iconv_open` | symbol | both | grab-iconv | grab-iconv |
| SDL_stdinc.h | `SDL_iconv_string` | symbol | both | grab-iconv | grab-iconv |
| SDL_stdinc.h | `SDL_lltoa` | symbol | both | classic-api | classic-api |
| SDL_stdinc.h | `SDL_ltoa` | symbol | both | classic-api | classic-api |
| SDL_stdinc.h | `SDL_malloc` | macro | macro | api-macros | api-macros |
| SDL_stdinc.h | `SDL_memcmp` | macro | macro | api-macros | api-macros |
| SDL_stdinc.h | `SDL_memcpy` | macro | macro | api-macros | api-macros |
| SDL_stdinc.h | `SDL_memset` | macro | macro | api-macros | api-macros |
| SDL_stdinc.h | `SDL_putenv` | macro | macro | api-macros | api-macros |
| SDL_stdinc.h | `SDL_qsort` | macro | macro | api-macros | api-macros |
| SDL_stdinc.h | `SDL_realloc` | macro | macro | api-macros | api-macros |
| SDL_stdinc.h | `SDL_revcpy` | macro | macro | api-macros | api-macros |
| SDL_stdinc.h | `SDL_snprintf` | macro | macro | api-macros | api-macros |
| SDL_stdinc.h | `SDL_sscanf` | macro | macro | api-macros | api-macros |
| SDL_stdinc.h | `SDL_strcasecmp` | macro | macro | api-macros | api-macros |
| SDL_stdinc.h | `SDL_strchr` | macro | macro | api-macros | api-macros |
| SDL_stdinc.h | `SDL_strcmp` | macro | macro | api-macros | api-macros |
| SDL_stdinc.h | `SDL_strdup` | macro | macro | api-macros | api-macros |
| SDL_stdinc.h | `SDL_strlcat` | macro | macro | api-macros | api-macros |
| SDL_stdinc.h | `SDL_strlcpy` | symbol | both | api-audit | api-audit |
| SDL_stdinc.h | `SDL_strlen` | macro | macro | api-macros | api-macros |
| SDL_stdinc.h | `SDL_strlwr` | symbol | both | classic-api | classic-api |
| SDL_stdinc.h | `SDL_strncasecmp` | symbol | both | api-audit | api-audit |
| SDL_stdinc.h | `SDL_strncmp` | macro | macro | api-macros | api-macros |
| SDL_stdinc.h | `SDL_strrchr` | macro | macro | api-macros | api-macros |
| SDL_stdinc.h | `SDL_strrev` | symbol | both | api-audit | api-audit |
| SDL_stdinc.h | `SDL_strstr` | macro | macro | api-macros | api-macros |
| SDL_stdinc.h | `SDL_strtod` | macro | macro | api-macros | api-macros |
| SDL_stdinc.h | `SDL_strtol` | macro | macro | api-macros | api-macros |
| SDL_stdinc.h | `SDL_strtoll` | macro | macro | api-macros | api-macros |
| SDL_stdinc.h | `SDL_strtoul` | symbol | both | api-audit | api-audit |
| SDL_stdinc.h | `SDL_strtoull` | symbol | both | api-audit | api-audit |
| SDL_stdinc.h | `SDL_strupr` | symbol | both | classic-api | classic-api |
| SDL_stdinc.h | `SDL_ulltoa` | symbol | both | classic-api | classic-api |
| SDL_stdinc.h | `SDL_ultoa` | symbol | both | classic-api | classic-api |
| SDL_stdinc.h | `SDL_vsnprintf` | macro | macro | api-macros | api-macros |
| SDL_syswm.h | `SDL_GetWMInfo` | symbol | both | migration, classic-api | migration, classic-api |
| SDL_thread.h | `SDL_CreateThread` | symbol | both | thread-timer | thread-timer |
| SDL_thread.h | `SDL_GetThreadID` | symbol | both | thread-timer | thread-timer |
| SDL_thread.h | `SDL_KillThread` | symbol | partial | thread-timer | thread-timer |
| SDL_thread.h | `SDL_ThreadID` | symbol | both | thread-timer | thread-timer |
| SDL_thread.h | `SDL_WaitThread` | symbol | both | thread-timer | thread-timer |
| SDL_timer.h | `SDL_AddTimer` | symbol | both | thread-timer | thread-timer |
| SDL_timer.h | `SDL_Delay` | symbol | both | cd-audio, migration, ahi, classic-api, grab-iconv, joystick, thread-timer, minigl, sdl-tests | cd-audio, migration, ahi, classic-api, grab-iconv, joystick, thread-timer, minigl |
| SDL_timer.h | `SDL_GetTicks` | symbol | both | migration, ahi, page-flip, rtg-blit, stretch, surface-bench, thread-timer, window-updates, minigl, minigl-cube | migration, ahi, page-flip, rtg-blit, stretch, surface-bench, thread-timer, window-updates, minigl, minigl-cube |
| SDL_timer.h | `SDL_RemoveTimer` | symbol | both | thread-timer | thread-timer |
| SDL_timer.h | `SDL_SetTimer` | symbol | both | thread-timer | thread-timer |
| SDL_version.h | `SDL_Linked_Version` | symbol | both | migration | migration |
| SDL_video.h | `SDL_ConvertSurface` | symbol | both | api-audit | api-audit |
| SDL_video.h | `SDL_CreateRGBSurface` | symbol | both | api-audit, migration, classic-api, rtg-blit, rtg-modes, stretch, surface-bench, window-updates, sdl-tests | api-audit, migration, classic-api, rtg-blit, rtg-modes, stretch, surface-bench, window-updates |
| SDL_video.h | `SDL_CreateRGBSurfaceFrom` | symbol | both | rtg-blit, stretch, sdl-tests | rtg-blit, stretch |
| SDL_video.h | `SDL_CreateYUVOverlay` | symbol | both | yuv | yuv |
| SDL_video.h | `SDL_DisplayFormat` | symbol | both | api-audit | api-audit |
| SDL_video.h | `SDL_DisplayFormatAlpha` | symbol | both | migration | migration |
| SDL_video.h | `SDL_DisplayYUVOverlay` | symbol | both | yuv | yuv |
| SDL_video.h | `SDL_FillRect` | symbol | both | api-audit, migration, classic-api, page-flip, rtg-modes, stretch, surface-bench, window-updates, yuv, minigl, sdl-tests | api-audit, migration, classic-api, page-flip, rtg-modes, stretch, surface-bench, window-updates, yuv, minigl, shared-client |
| SDL_video.h | `SDL_Flip` | symbol | both | classic-api, page-flip, rtg-modes, surface-bench, window-updates, yuv, minigl, sdl-tests | classic-api, page-flip, rtg-modes, surface-bench, window-updates, yuv, minigl, shared-client |
| SDL_video.h | `SDL_FreeSurface` | symbol | both | api-audit, migration, classic-api, rtg-blit, rtg-modes, stretch, surface-bench, window-updates, sdl-tests | api-audit, migration, classic-api, rtg-blit, rtg-modes, stretch, surface-bench, window-updates |
| SDL_video.h | `SDL_FreeYUVOverlay` | symbol | both | yuv | yuv |
| SDL_video.h | `SDL_GL_GetAttribute` | symbol | both | minigl | minigl |
| SDL_video.h | `SDL_GL_GetProcAddress` | symbol | both | minigl | minigl |
| SDL_video.h | `SDL_GL_LoadLibrary` | symbol | both | minigl | minigl |
| SDL_video.h | `SDL_GL_Lock` | symbol | both | minigl | minigl |
| SDL_video.h | `SDL_GL_SetAttribute` | symbol | both | minigl, minigl-cube | minigl, minigl-cube |
| SDL_video.h | `SDL_GL_SwapBuffers` | symbol | partial | minigl, minigl-cube | minigl, minigl-cube |
| SDL_video.h | `SDL_GL_Unlock` | symbol | both | minigl | minigl |
| SDL_video.h | `SDL_GL_UpdateRects` | symbol | both | minigl | minigl |
| SDL_video.h | `SDL_GetClipRect` | symbol | both | api-audit | api-audit |
| SDL_video.h | `SDL_GetGammaRamp` | symbol | both | classic-api | classic-api |
| SDL_video.h | `SDL_GetRGB` | symbol | both | api-audit, sdl-tests | api-audit |
| SDL_video.h | `SDL_GetRGBA` | symbol | both | api-audit, sdl-tests | api-audit |
| SDL_video.h | `SDL_GetVideoInfo` | symbol | both | rtg-blit, rtg-modes, surface-bench, sdl-tests | rtg-blit, rtg-modes, surface-bench |
| SDL_video.h | `SDL_GetVideoSurface` | symbol | both | classic-api, grab-iconv, rtg-modes, minigl, sdl-tests | classic-api, grab-iconv, rtg-modes, minigl |
| SDL_video.h | `SDL_ListModes` | symbol | both | api-audit | api-audit |
| SDL_video.h | `SDL_LoadBMP_RW` | symbol | both | api-audit | api-audit |
| SDL_video.h | `SDL_LockSurface` | symbol | both | classic-api, page-flip, rtg-modes, surface-bench | classic-api, page-flip, rtg-modes, surface-bench |
| SDL_video.h | `SDL_LockYUVOverlay` | symbol | both | yuv | yuv |
| SDL_video.h | `SDL_LowerBlit` | symbol | both | api-audit | api-audit |
| SDL_video.h | `SDL_MapRGB` | symbol | both | api-audit, classic-api, page-flip, rtg-blit, rtg-modes, surface-bench, window-updates, minigl, sdl-tests | api-audit, classic-api, page-flip, rtg-blit, rtg-modes, surface-bench, window-updates, minigl, shared-client |
| SDL_video.h | `SDL_MapRGBA` | symbol | both | api-audit, sdl-tests | api-audit |
| SDL_video.h | `SDL_SaveBMP_RW` | symbol | both | api-audit | api-audit |
| SDL_video.h | `SDL_SetAlpha` | symbol | both | rtg-blit, sdl-tests | rtg-blit |
| SDL_video.h | `SDL_SetClipRect` | symbol | both | api-audit, sdl-tests | api-audit |
| SDL_video.h | `SDL_SetColorKey` | symbol | both | rtg-blit, sdl-tests | rtg-blit |
| SDL_video.h | `SDL_SetColors` | symbol | both | rtg-blit, rtg-modes, window-updates | rtg-blit, rtg-modes, window-updates |
| SDL_video.h | `SDL_SetGamma` | symbol | partial | classic-api | classic-api |
| SDL_video.h | `SDL_SetGammaRamp` | symbol | partial | classic-api | classic-api |
| SDL_video.h | `SDL_SetPalette` | symbol | both | window-updates | window-updates |
| SDL_video.h | `SDL_SetVideoMode` | symbol | both | api-audit, migration, classic-api, grab-iconv, page-flip, rtg-blit, rtg-modes, surface-bench, window-updates, yuv, minigl, minigl-cube, sdl-tests | api-audit, migration, classic-api, grab-iconv, page-flip, rtg-blit, rtg-modes, surface-bench, window-updates, yuv, minigl, minigl-cube, shared-client |
| SDL_video.h | `SDL_SoftStretch` | symbol | both | stretch | stretch |
| SDL_video.h | `SDL_UnlockSurface` | symbol | both | classic-api, page-flip, rtg-modes, surface-bench | classic-api, page-flip, rtg-modes, surface-bench |
| SDL_video.h | `SDL_UnlockYUVOverlay` | symbol | both | yuv | yuv |
| SDL_video.h | `SDL_UpdateRect` | symbol | both | migration, classic-api, page-flip, rtg-blit, sdl-tests | migration, classic-api, page-flip, rtg-blit |
| SDL_video.h | `SDL_UpdateRects` | symbol | both | surface-bench, window-updates, minigl, sdl-tests | surface-bench, window-updates, minigl |
| SDL_video.h | `SDL_UpperBlit` | symbol | both | migration, rtg-blit, rtg-modes, surface-bench, window-updates, sdl-tests | migration, rtg-blit, rtg-modes, surface-bench, window-updates |
| SDL_video.h | `SDL_VideoDriverName` | symbol | both | api-audit | api-audit |
| SDL_video.h | `SDL_VideoInit` | symbol | both | api-audit | api-audit |
| SDL_video.h | `SDL_VideoModeOK` | symbol | both | api-audit | api-audit |
| SDL_video.h | `SDL_VideoQuit` | symbol | both | api-audit | api-audit |
| SDL_video.h | `SDL_WM_GetCaption` | symbol | both | api-audit | api-audit |
| SDL_video.h | `SDL_WM_GrabInput` | symbol | both | grab-iconv, rtg-modes | grab-iconv, rtg-modes |
| SDL_video.h | `SDL_WM_IconifyWindow` | symbol | both | classic-api | classic-api |
| SDL_video.h | `SDL_WM_SetCaption` | symbol | both | api-audit, minigl-cube, sdl-tests | api-audit, minigl-cube |
| SDL_video.h | `SDL_WM_SetIcon` | symbol | both | classic-api | classic-api |
| SDL_video.h | `SDL_WM_ToggleFullScreen` | symbol | both | rtg-modes | rtg-modes |
