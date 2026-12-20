/* Temporary 16-bit public screen for the private WinUAE profile. */
#define main standard_bench
#include "../../tests/surface-bench.c"
#undef main
#include <proto/intuition.h>

// Run only the 16-bit window rows and restore the previous public screen.
int main( int argc, char **argv )
{
    struct IntuitionBase *IntuitionBase = (struct IntuitionBase *)OpenLibrary( "intuition.library", 39 );
    struct Library *CyberGfxBase = OpenLibrary( "cybergraphics.library", 40 );
    char previous[MAXPUBSCREENNAME + 1] = { 0 };
    if ( !IntuitionBase || !CyberGfxBase )
    {
        return 10;
    }
    int check = argc > 1 && !strcmp( argv[1], "--check" );
    int reverse = argc > 1 && !strcmp( argv[1], "--reverse" );
    GetDefaultPubScreen( previous );
    struct TagItem prefs[] = {
        { CYBRBIDTG_NominalWidth, 800 }, { CYBRBIDTG_NominalHeight, 600 },
        { CYBRBIDTG_Depth, 16 }, { TAG_DONE, 0 }
    };
    ULONG id = BestCModeIDTagList( prefs );
    struct TagItem tags[] = {
        { SA_DisplayID, id }, { SA_Depth, 16 }, { SA_Title, (ULONG)"RTG16 Test" },
        { SA_PubName, (ULONG)"SDL_BENCH_16" }, { SA_Quiet, TRUE }, { TAG_DONE, 0 }
    };
    struct Screen *pub = OpenScreenTagList( NULL, tags );
    int ok = 0;
    if ( pub && PubScreenStatus( pub, 0 ) )
    {
        SetDefaultPubScreen( "SDL_BENCH_16" );
        struct Screen *test = LockPubScreen( NULL );
        ok = test == pub && pub->Width >= 640 && pub->Height >= 480 &&
             GetCyberMapAttr( pub->RastPort.BitMap, CYBRMATTR_DEPTH ) == 16;
        if ( test )
        {
            UnlockPubScreen( NULL, test );
        }
        for ( int size = 0; ok && size < 2; ++size )
        {
            for ( int first = 0; ok && first < 2; ++first )
            {
                ok = run_mode( CyberGfxBase, size ? 640 : 320, size ? 480 : 256,
                               16, 0, first ^ reverse, check );
            }
        }
        SetDefaultPubScreen( previous[0] ? previous : NULL );
        PubScreenStatus( pub, PSNF_PRIVATE );
    }
    if ( pub )
    {
        CloseScreen( pub );
    }
    CloseLibrary( CyberGfxBase );
    CloseLibrary( (struct Library *)IntuitionBase );
    puts( ok ? "PASS surface benchmark" : "FAIL public screen" );
    return ok ? 0 : 10;
}
