"""Rebuild the SDL 1.2 public API inventory from the Amiga archives and test logs."""
from collections import Counter
from pathlib import Path
import os
import re
import subprocess
import tempfile

ROOT = Path( __file__ ).resolve( ).parents[1]
os.chdir( ROOT )
TOOLS = Path( os.environ.get( "AMIGA_DEV_ROOT", "C:/Ami/dev" ) ) / "toolchain/bin"
CC = [ str( TOOLS / "m68k-amigaos-gcc.exe" ), "-mcpu=68020", "-mhard-float", "-mcrt=nix20",
       "-std=gnu99", "-O2", "-D_HAVE_STDINT_H", "-Iinclude", "-Iinclude/SDL" ]
LOGS = Path( "tests/results" )
GL = Path( "validation/2026-12-21-r11/minigl-Warp" )


# Read the compiler or binutils output without depending on the Windows locale.
def output( args, source = None ):
    return subprocess.check_output( args, input = source ).decode( "latin1" )


# Match external references or definitions, excluding local symbols.
def symbols( path, kinds ):
    text = output( [ str( TOOLS / "m68k-amigaos-nm.exe" ), "-g", str( path ) ] )
    return set( re.findall( r"\b[" + kinds + r"] _?(SDL_\w+)\b", text ) )


# Keep conditional declarations in the inventory, counting duplicate names once.
def declarations( ):
    names = {}
    for header in sorted( Path( "include/SDL" ).glob( "*.h" ) ):
        text = re.sub( r"/\*.*?\*/", "", header.read_text( "latin1" ), flags = re.S )
        for name in re.findall( r"\bSDLCALL\s+(SDL_\w+)\s*\(", text ):
            names[name] = header.name
    return names


# Compile each client as an object to eliminate comments and disabled branches.
def references( kind, aliases ):
    refs = {}
    clients = ("cd-audio api-audit api-macros migration ahi classic-api grab-iconv joystick page-flip rtg-blit "
               "rtg-modes stretch surface-bench thread-timer window-updates yuv minigl minigl-cube").split()
    clients.append( "sdl-tests" if kind == "static" else "shared-client" )
    with tempfile.TemporaryDirectory( dir = "build" ) as tmp:
        obj = Path( tmp ) / "client.o"
        for client in clients:
            logs = [ LOGS / f"{client}-{kind}.log" ]
            flags = []
            if client in ( "api-audit", "migration", "joystick" ):
                flags.append( "-DNO_AMIGADEBUG" )
                if kind == "static" and client != "joystick":
                    flags.append( "-DTEST_INTERNAL" )
            if client == "cd-audio":
                logs = [ Path( "build/cdda" ) / f"{mode}-{kind}.log"
                         for mode in ( "disabled", "empty", "audio", "mixed" ) ]
            if client == "sdl-tests":
                logs = [ LOGS / "fork.log" ]
            if client == "shared-client":
                logs = [ LOGS / "shared.log" ]
            if client.startswith( "minigl" ):
                modes = [ "cube" ] if client == "minigl-cube" else [ "blit", "opengl", "input", "cycles" ]
                logs = [ GL / f"{kind}-{mode}.log" for mode in modes ]
            for log in logs:
                text = log.read_text( "latin1" ).strip()
                if not re.search( r"(?m)^PASS\b[^\n]*\Z", text ) or re.search( r"(?m)^FAIL\b", text ):
                    raise ValueError( log )
            subprocess.run( CC + flags + [ "-c", f"tests/{client}.c", "-o", str( obj ) ], check = True )
            if client == "api-macros":
                source = Path( "tests/api-macros.c" ).read_text( )
                calls = set( re.findall( r"\b(SDL_\w+)\s*\(", source ) )
                if aliases - calls:
                    raise ValueError( sorted( aliases - calls ) )
                for name in aliases:
                    refs[name] = [ client ]
            for name in symbols( obj, "U" ):
                refs.setdefault( name, [] ).append( client )
    return refs


# Classify known limitations separately from missing test evidence.
def classify( name, header, binding, clients ):
    if header == "SDL_main.h":
        return "N/A"
    if name in ( "SDL_CDEject", "SDL_KillThread", "SDL_SetGamma", "SDL_SetGammaRamp", "SDL_GL_SwapBuffers" ):
        return "partial"
    if binding == "macro":
        return "macro"
    if all( name in refs for refs in clients ):
        return "both"
    if any( name in refs for refs in clients ):
        return "one"
    return "uncovered"


# Fail if a portable declaration is missing from either Amiga archive.
def main( ):
    names = declarations( )
    source = b"#include <SDL.h>\n#include <SDL_syswm.h>\n#include <SDL_main.h>\n#include <SDL_loadso.h>\n"
    macros = set( re.findall( r"(?m)^#define (SDL_\w+)", output( CC + [ "-E", "-dM", "-x", "c", "-" ], source ) ) )
    libraries = [ symbols( path, "TDBR" ) for path in ( "libSDL.a", "build/shared-68020/libSDL12RTG.a" ) ]
    aliases = (set( names ) & macros) - set.union( *libraries )
    clients = [ references( kind, aliases ) for kind in ( "static", "shared" ) ]
    rows = [ "| Header | Function | Binding | Status | Static clients | Shared clients |",
             "|---|---|---|---|---|---|" ]
    counts = Counter( )
    for name, header in sorted( names.items(), key = lambda item: (item[1], item[0]) ):
        if all( name in lib for lib in libraries ):
            binding = "symbol"
        elif name in macros:
            binding = "macro"
        elif header == "SDL_main.h":
            binding = "foreign"
        else:
            raise ValueError( name )
        status = classify( name, header, binding, clients )
        counts[status] += 1
        static, shared = [ ", ".join( refs.get( name, [] ) ) or "-" for refs in clients ]
        rows.append( f"| {header} | `{name}` | {binding} | {status} | {static} | {shared} |" )
    if len( names ) != 234 or counts["one"] or counts["uncovered"]:
        raise ValueError( (len( names ), counts) )
    print( len( names ), counts )
    report = [ "# SDL 1.2.15-RTG public API", "", "[Scope and limitations](SDL-API-audit.md)", "",
               ", ".join( f"{key} = {counts[key]}" for key in sorted( counts ) ), "" ] + rows
    Path( "docs/SDL-API-matrix.md" ).write_bytes( ("\n".join( report ) + "\n").encode( ) )


if __name__ == "__main__":
    main( )
