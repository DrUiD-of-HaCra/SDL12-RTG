/* Fullscreen Amiga AGA driver for SDL 1.2. LGPL-2.1-or-later. */
#include "SDL_config.h"
#include <graphics/gfxbase.h>
#include <graphics/clip.h>
#include <proto/dos.h>
#include <graphics/modeid.h>
#include <intuition/screens.h>
#include "SDL_video.h"
#include "SDL_cgxvideo.h"
#include "../../events/SDL_events_c.h"
#undef current_w
#undef current_h

// Convert a tightly packed full frame to eight independent AGA planes.
extern void SDL_AGAKalms( int pixels, const Uint8 *src, struct BitMap *bitmap );

static SDL_Rect pal_modes[] = {
    { 0, 0, 640, 512 }, { 0, 0, 640, 480 }, { 0, 0, 640, 400 },
    { 0, 0, 640, 256 }, { 0, 0, 320, 256 }, { 0, 0, 320, 240 }, { 0, 0, 320, 200 }
};
static SDL_Rect ntsc_modes[] = {
    { 0, 0, 640, 400 }, { 0, 0, 640, 200 }, { 0, 0, 320, 200 }
};

// Require Lisa and the V40 chunky-to-planar graphics function.
static int AGA_Available( void )
{
    struct GfxBase *gfx = (struct GfxBase *)OpenLibrary( "graphics.library", 40 );
    if ( !gfx )
    {
        return 0;
    }
    int available = (gfx->ChipRevBits0 & GFXF_AA_LISA) != 0;
    CloseLibrary( (struct Library *)gfx );
    return available;
}

// Build a list for the current video standard without opening CGX or P96.
static int AGA_Init( _THIS, SDL_PixelFormat *format )
{
    IntuitionBase = (struct IntuitionBase *)OpenLibrary( "intuition.library", 39 );
    GfxBase = (struct GfxBase *)OpenLibrary( "graphics.library", 40 );
    if ( !IntuitionBase || !GfxBase )
    {
        SDL_SetError( "AGA requires Intuition V39 and graphics.library V40" );
        return -1;
    }
    int pal = GfxBase->DisplayFlags & PAL;
    SDL_Rect *modes = pal ? pal_modes : ntsc_modes;
    int count = pal ? SDL_arraysize( pal_modes ) : SDL_arraysize( ntsc_modes );
    SDL_modelist = SDL_calloc( count + 1, sizeof( *SDL_modelist ) );
    SDL_BlankCursor = AllocMem( 16, MEMF_CHIP | MEMF_CLEAR );
    if ( !SDL_modelist || !SDL_BlankCursor )
    {
        SDL_OutOfMemory( );
        return -1;
    }
    for ( int i = 0; i < count; ++i )
    {
        SDL_modelist[i] = modes + i;
    }
    format->BitsPerPixel = 8;
    this->info.current_w = 320;
    this->info.current_h = pal ? 256 : 200;
    this->hidden->depth = 8;
    char setting[16];
    this->hidden->aga_system_c2p = GetVar( "SDL_AMIGA_C2P", setting, sizeof( setting ), 0 ) > 0 &&
                                   !SDL_strcasecmp( setting, "system" );
    return 0;
}

// SDL can convert other application depths through its software shadow surface.
static SDL_Rect **AGA_ListModes( _THIS, SDL_PixelFormat *format, Uint32 flags )
{
    if ( !(flags & SDL_FULLSCREEN) || (flags & SDL_OPENGL) || format->BitsPerPixel != 8 )
    {
        return NULL;
    }
    return SDL_modelist;
}

// Close the native window before relinquishing its private screen.
static void AGA_CloseScreen( _THIS )
{
    if ( SDL_Window )
    {
        CloseWindow( SDL_Window );
        SDL_Window = NULL;
        _sdl_windowaddr = 0;
    }
    if ( SDL_Display )
    {
        CloseScreen( SDL_Display );
        SDL_Display = NULL;
    }
    currently_fullscreen = 0;
}

// Stage a replacement before discarding the previous mode.
static SDL_Surface *AGA_SetMode( _THIS, SDL_Surface *previous, int w, int h, int bpp, Uint32 flags )
{
    int pal = GfxBase->DisplayFlags & PAL;
    ULONG id = pal ? PAL_MONITOR_ID : NTSC_MONITOR_ID;
    if ( w > 320 )
    {
        id |= HIRES_KEY;
    }
    if ( h > (pal ? 256 : 200) )
    {
        id |= LORESLACE_KEY;
    }
    SDL_Surface *surface = SDL_CreateRGBSurface( SDL_SWSURFACE, w, h, 8, 0, 0, 0, 0 );
    if ( !surface )
    {
        return NULL;
    }
    struct Screen *display = OpenScreenTags( NULL, SA_DisplayID, id, SA_Depth, 8,
        SA_Width, SDL_max( w, 320 ), SA_Height, SDL_max( h, 200 ), SA_ShowTitle, FALSE,
        SA_Quiet, TRUE, SA_Draggable, FALSE, SA_Exclusive, TRUE, TAG_DONE );
    struct Window *window = NULL;
    if ( display && display->RastPort.BitMap->Depth == 8 )
    {
        window = OpenWindowTags( NULL, WA_CustomScreen, (ULONG)display,
            WA_Left, (display->Width-w) / 2, WA_Top, (display->Height-h) / 2,
            WA_Width, w, WA_Height, h,
            WA_Flags, WFLG_BORDERLESS | WFLG_RMBTRAP | WFLG_REPORTMOUSE | WFLG_ACTIVATE,
            WA_IDCMP, IDCMP_RAWKEY | IDCMP_MOUSEBUTTONS | IDCMP_MOUSEMOVE |
                      IDCMP_ACTIVEWINDOW | IDCMP_INACTIVEWINDOW, TAG_DONE );
    }
    if ( !window )
    {
        if ( display )
        {
            CloseScreen( display );
        }
        SDL_FreeSurface( surface );
        SDL_SetError( "Cannot open an 8-plane AGA display for %dx%d", w, h );
        return NULL;
    }
    SDL_Lock_EventThread( );
    SDL_AmigaLockWindow( );
    AGA_CloseScreen( this );
    SDL_Display = display;
    SDL_Window = window;
    _sdl_windowaddr = (ULONG)window;
    this->hidden->current_w = w;
    this->hidden->current_h = h;
    currently_fullscreen = 1;
    surface->flags |= SDL_FULLSCREEN | SDL_HWPALETTE;
    SDL_FreeSurface( previous );
    SDL_AmigaUnlockWindow( );
    SDL_Unlock_EventThread( );
    return surface;
}

// Change only the requested range of hardware palette entries.
static int AGA_SetColors( _THIS, int first, int count, SDL_Color *colors )
{
    ULONG table[3 * 256 + 2];
    if ( !SDL_Display || !colors || first < 0 || first >= 256 || count <= 0 || count > 256 - first )
    {
        return 0;
    }
    table[0] = (count<<16) | first;
    for ( int i = 0; i < count; ++i )
    {
        table[3 * i + 1] = colors[i].r * 0x01010101UL;
        table[3 * i + 2] = colors[i].g * 0x01010101UL;
        table[3 * i + 3] = colors[i].b * 0x01010101UL;
    }
    table[3 * count + 1] = 0;
    LoadRGB32( &SDL_Display->ViewPort, table );
    return 1;
}

// Only bypass graphics.library while the entire private window is visible.
static int AGA_PresentFull( _THIS, SDL_Surface *s, struct RastPort *rp )
{
    struct Layer *layer = rp->Layer;
    struct BitMap *bm = rp->BitMap;
    if ( this->hidden->aga_system_c2p || !layer || !bm || !s->pixels ||
         s->w <= 0 || s->h <= 0 || (s->w&31) || s->pitch != s->w ||
         s->format->BitsPerPixel != 8 || bm->Depth != 8 ||
         bm->BytesPerRow != s->w / 8 || bm->Rows < s->h ||
         bm != SDL_Display->RastPort.BitMap || SDL_Window->LeftEdge || SDL_Window->TopEdge )
    {
        return 0;
    }
    for ( int p = 0; p < 8; ++p )
    {
        if ( !bm->Planes[p] || bm->Planes[p] == (PLANEPTR)-1 )
        {
            return 0;
        }
    }
    LockLayerRom( layer );
    struct ClipRect *clip = layer->ClipRect;
    int visible = clip && !clip->Next && !clip->obscured &&
                  !clip->bounds.MinX && !clip->bounds.MinY &&
                  clip->bounds.MaxX == s->w - 1 && clip->bounds.MaxY == s->h - 1;
    if ( visible )
    {
        WaitBlit( );
        SDL_AGAKalms( s->w * s->h, s->pixels, bm );
    }
    UnlockLayerRom( layer );
    return visible;
}

// Clip in chunky coordinates before converting to inclusive RastPort endpoints.
static void AGA_Update( _THIS, int count, SDL_Rect *rects )
{
    SDL_Surface *s = this->screen;
    for ( int i = 0; i < count; ++i )
    {
        SDL_Rect *r = rects + i;
        int x = SDL_max( 0, r->x );
        int y = SDL_max( 0, r->y );
        int right = SDL_min( s->w, r->x + r->w );
        int bottom = SDL_min( s->h, r->y + r->h );
        if ( right > x && bottom > y )
        {
            Uint8 *src = (Uint8 *)s->pixels + y * s->pitch + x;
            struct RastPort *rp = SDL_Window->RPort;
            if ( !x && !y && right == s->w && bottom == s->h && AGA_PresentFull( this, s, rp ) )
            {
                continue;
            }
            // V40 can hang on a single pixel at the right edge of a plane word.
            if ( right - x == 1 || ((x&31) && (x>>5) == ((right-1)>>5)) )
            {
                for ( int row = y; row < bottom; ++row )
                {
                    Uint8 *line = (Uint8 *)s->pixels + row * s->pitch;
                    for ( int column = x; column < right; ++column )
                    {
                        SetAPen( rp, line[column] );
                        WritePixel( rp, column, row );
                    }
                }
            }
            else
            {
                WriteChunkyPixels( rp, x, y, right - 1, bottom - 1, src, s->pitch );
            }
        }
    }
}

// Release resources also on partial initialization failure.
static void AGA_Quit( _THIS )
{
    AGA_CloseScreen( this );
    SDL_free( SDL_modelist );
    if ( SDL_BlankCursor )
    {
        FreeMem( SDL_BlankCursor, 16 );
    }
    if ( GfxBase )
    {
        CloseLibrary( (struct Library *)GfxBase );
        GfxBase = NULL;
    }
    if ( IntuitionBase )
    {
        CloseLibrary( (struct Library *)IntuitionBase );
        IntuitionBase = NULL;
    }
}

// Use the same input path as the RTG driver with software video surfaces.
static SDL_VideoDevice *AGA_CreateDevice( int index )
{
    SDL_VideoDevice *device = Amiga_CreateDevice( );
    if ( device )
    {
        device->handles_any_size = 1;
        device->VideoInit = AGA_Init;
        device->ListModes = AGA_ListModes;
        device->SetVideoMode = AGA_SetMode;
        device->SetColors = AGA_SetColors;
        device->UpdateRects = AGA_Update;
        device->VideoQuit = AGA_Quit;
    }
    return device;
}

VideoBootStrap AGA_bootstrap = {
    "AGA", "AmigaOS AGA fullscreen", AGA_Available, AGA_CreateDevice
};
