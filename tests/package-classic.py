"""Assemble a local hardware test kit with matching binaries and source."""
from argparse import ArgumentParser
from hashlib import sha256
from pathlib import Path
from zipfile import ZIP_DEFLATED, ZipFile

ROOT = Path( __file__ ).resolve( ).parents[1]
CLIENTS = ( 'accelerator', 'blits', 'pixels', 'window-updates', 'rtg-modes', 'ahi', 'aga' )


# Collect the two independent toolchain outputs and check the resident pair.
def binaries( ammx=False ):
    for kind, suffix, folder in ( ('hard', '', 'FPU'), ('soft', '-soft', 'Soft') ):
        if ammx:
            kind += '-ammx'
            suffix += '-ammx'
            folder = 'AMMX/' + folder
        directory = ROOT / 'tests' / 'bin' / ('classic-' + kind)
        shared = ROOT / 'build' / ('shared-68020' + suffix)
        for client in CLIENTS:
            for linkage in ( 'static', 'shared' ):
                name = client + '-' + linkage
                yield directory / name, folder + '/' + name
        library = shared / 'SDL12RTG.library'
        if library.read_bytes( ) != (directory / library.name).read_bytes( ):
            raise ValueError( 'Rebuild classic clients for ' + kind )
        yield library, folder + '/SDL12RTG.library'
        yield shared / 'libSDL12RTG.a', folder + '/libSDL12RTG.a'
        yield ROOT / 'build' / ('libSDL-68020' + suffix + '.a'), folder + '/libSDL.a'


# Include only the library and test sources, excluding generated objects and logs.
def sources( ):
    for filename in ( 'COPYING', 'CREDITS', 'Makefile', 'Makefile.windows', 'Build.cmd', 'build.ps1' ):
        yield ROOT / filename
    for ext in ( '*.c', '*.h', '*.s' ):
        yield from ROOT.glob( ext )
    for directory in ( 'audio', 'cpuinfo', 'events', 'file', 'include', 'joystick',
                       'shared', 'stdlib', 'thread', 'timer', 'video' ):
        for path in (ROOT / directory).rglob( '*' ):
            if path.suffix.lower( ) in ( '.c', '.h', '.s', '.asm', '.def', '.in', '.inc' ) or path.name.endswith( '-LICENSE.txt' ):
                yield path
    for client in CLIENTS:
        yield ROOT / 'tests' / (client + '.c')


# Verify every packed file by reading its contents back from the ZIP.
def package( ammx ):
    output = ROOT / 'build' / ('SDL12-Accelerators-test.zip' if ammx else 'SDL12-Classic-test.zip')
    files = list( binaries( ) )
    if ammx:
        files += list( binaries( True ) )
    files += [(p, 'Source/' + p.relative_to( ROOT ).as_posix( )) for p in sources( )]
    files.append( (ROOT / 'tests' / 'classic-readme.txt', 'README.txt') )
    sums = {}
    with ZipFile( output, 'w', compression=ZIP_DEFLATED ) as archive:
        for path, name in files:
            data = path.read_bytes( )
            archive.writestr( name, data )
            sums[name] = sha256( data ).hexdigest( )
        archive.writestr( 'SHA256SUMS.txt', ''.join( f'{v}  {k}\n' for k, v in sums.items( ) ) )
    with ZipFile( output ) as archive:
        for name, digest in sums.items( ):
            if sha256( archive.read( name ) ).hexdigest( ) != digest:
                raise ValueError( name )
    print( output, sha256( output.read_bytes( ) ).hexdigest( ) )


if __name__ == '__main__':
    parser = ArgumentParser( )
    parser.add_argument( '--ammx', action='store_true', help='Include separate 68080 AMMX builds' )
    package( parser.parse_args( ).ammx )
