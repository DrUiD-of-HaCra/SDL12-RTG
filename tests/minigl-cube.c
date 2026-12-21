// Textured MiniGL cube and frame benchmark for SDL12-RTG. LGPL-2.1-or-later.
#include <SDL/SDL.h>
#include <SDL/SDL_opengl.h>
#include <stdio.h>
#include <string.h>

// Four enamel tiles per row with a dark bevel and a bright upper edge.
static GLuint make_texture( void )
{
    static Uint32 pixels[64 * 64];
    GLuint texture = 0;
    for ( int y = 0; y < 64; ++y )
    {
        for ( int x = 0; x < 64; ++x )
        {
            int u = x % 16;
            int v = y % 16;
            Uint32 color = ((x^y)&16) ? 0x36c8c0ff : 0xf6a44cff;
            if ( !u || !v || u == 15 || v == 15 )
            {
                color = 0x20344aff;
            }
            else if ( u == 1 || v == 1 )
            {
                color = 0xfff0ccff;
            }
            pixels[y*64+x] = color;
        }
    }
    glGenTextures( 1, &texture );
    glBindTexture( GL_TEXTURE_2D, texture );
    glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST );
    glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST );
    glTexImage2D( GL_TEXTURE_2D, 0, GL_RGBA, 64, 64, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels );
    return texture;
}

// Use a fixed perspective and shade each face separately.
static void draw_cube( GLfloat angle )
{
    static const int faces[6][4] = {
        { 4, 5, 7, 6 }, { 1, 0, 2, 3 }, { 0, 4, 6, 2 },
        { 5, 1, 3, 7 }, { 6, 7, 3, 2 }, { 0, 1, 5, 4 }
    };
    static const GLfloat shade[] = { 1, .9f, .65f, .75f, .95f, .55f };
    glClear( GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT );
    glPushMatrix( );
    glTranslatef( 0, 0, -5 );
    glRotatef( angle * .7f, 1, 0, 0 );
    glRotatef( angle, 0, 1, 0 );
    for ( int i = 0; i < 6; ++i )
    {
        glColor3f( shade[i], shade[i], shade[i] );
        glBegin( GL_TRIANGLE_FAN );
        for ( int j = 0; j < 4; ++j )
        {
            int v = faces[i][j];
            glTexCoord2f( j == 1 || j == 2, j < 2 );
            glVertex3f( (v&1) ? 1 : -1, (v&2) ? 1 : -1, (v&4) ? 1 : -1 );
        }
        glEnd( );
    }
    glPopMatrix( );
}

// Exclude setup and pixel readback from timed frames.
static int run_cube( int benchmark )
{
    SDL_GL_SetAttribute( SDL_GL_DEPTH_SIZE, 16 );
    SDL_GL_SetAttribute( SDL_GL_DOUBLEBUFFER, 1 );
    if ( !SDL_SetVideoMode( 320, 200, 16, SDL_OPENGL ) || SDL_MiniGL_Bind( ) )
    {
        return 0;
    }
    SDL_WM_SetCaption( "SDL12-RTG  /  MiniGL cube", NULL );
    glViewport( 0, 0, 320, 200 );
    glMatrixMode( GL_PROJECTION );
    glLoadIdentity( );
    glFrustum( -.8, .8, -.5, .5, 1, 20 );
    glMatrixMode( GL_MODELVIEW );
    glLoadIdentity( );
    glEnable( GL_DEPTH_TEST );
    glDepthFunc( GL_LESS );
    glEnable( GL_TEXTURE_2D );
    glClearColor( 0, 0, 0, 1 );
    GLuint texture = make_texture( );
    draw_cube( 0 );
    SDL_GL_SwapBuffers( );
    draw_cube( 0 );
    GLubyte tile[4] = { 0 }, corner[4] = { 0 };
    glReadPixels( 170, 110, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, tile );
    glReadPixels( 8, 8, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, corner );
    SDL_GL_SwapBuffers( );
    printf( "tile=%u,%u,%u corner=%u,%u,%u\n", tile[0], tile[1], tile[2], corner[0], corner[1], corner[2] );
    int ok = texture && tile[1] > 80 && !corner[0] && !corner[1] && !corner[2];
    Uint32 start = SDL_GetTicks( ), swaps = 0, draws = 0;
    int frames = 0;
    int quit = 0;
    while ( !quit && (!benchmark || frames < 180) )
    {
        SDL_Event event;
        while ( SDL_PollEvent( &event ) )
        {
            if ( event.type == SDL_QUIT || (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_ESCAPE) )
            {
                quit = 1;
            }
        }
        Uint32 before = SDL_GetTicks( );
        draw_cube( benchmark ? frames * 2.0f : (before-start) * .06f );
        Uint32 swap = SDL_GetTicks( );
        SDL_GL_SwapBuffers( );
        draws += swap - before;
        swaps += SDL_GetTicks( ) - swap;
        ++frames;
    }
    Uint32 elapsed = SDL_GetTicks( ) - start;
    GLenum error = glGetError( );
    printf( "frames=%d draw_ms=%lu swap_ms=%lu total_ms=%lu glError=%x\n",
            frames, (unsigned long)draws, (unsigned long)swaps, (unsigned long)elapsed, error );
    glDeleteTextures( 1, &texture );
    return ok && !error && (!benchmark || (frames == 180 && elapsed));
}

// Run interactively until Escape, or time one full Y rotation with "bench".
int main( int argc, char **argv )
{
    int ok = !SDL_Init( SDL_INIT_VIDEO | SDL_INIT_TIMER ) && run_cube( argc > 1 && !strcmp( argv[1], "bench" ) );
    if ( !ok )
    {
        printf( "SDL error=%s\n", SDL_GetError( ) );
    }
    SDL_Quit( );
    puts( ok ? "PASS" : "FAIL" );
    return !ok;
}
