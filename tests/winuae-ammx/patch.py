from pathlib import Path
import shutil
import subprocess

root = Path( __file__ ).resolve( ).parents[2] / "build/uae-ammx"
src = root / "src"
tag = "1bfce014bf802c31a1dd4d7ec04b4963bf0f72bf"


# Insert one hook into the pinned, unmodified translation unit.
def insert( data, anchor, replacement ):
    assert data.count( anchor ) == 1, anchor
    return data.replace( anchor, replacement )


# Adapt the 6.0.2 interpreter without touching the installed emulator.
def patch( ):
    head = subprocess.check_output( ["git", "-C", str( src ), "rev-parse", "HEAD"], text=True ).strip( )
    if head != tag:
        raise ValueError( "Expected WinUAE 6020" )
    original = subprocess.check_output( ["git", "-C", str( src ), "show", "HEAD:newcpu.cpp"] )
    reset = b"static void m68k_reset2(bool hardreset)\n{"
    trap = b"uae_u32 REGPARAM2 op_illg (uae_u32 opcode)\n{"
    end = b"\tin_m68k_go--;"
    data = insert( original, reset, b'#include "sdl_ammx.h"\n\n' + reset + b'\n    sdl_ammx_reset( );' )
    data = insert( data, trap, trap + b'\n    if ( sdl_ammx_execute( opcode ) )\n    {\n        return 4;\n    }' )
    data = insert( data, end, b'    sdl_ammx_report( );\n' + end )
    path = src / "newcpu.cpp"
    current = path.read_bytes( ).replace( b"\r\n", b"\n" )
    if current not in (original, data):
        raise ValueError( "Local edits to newcpu.cpp" )
    if current != data:
        path.write_bytes( data )
    shutil.copyfile( Path( __file__ ).with_name( "sdl_ammx.h" ), src / "sdl_ammx.h" )


if __name__ == "__main__":
    patch( )
