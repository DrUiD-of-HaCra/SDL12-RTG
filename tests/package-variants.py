"""Build local SDL 1.2.15-RTG r15 test archives for classic 68k and AMMX."""
from hashlib import sha256
from pathlib import Path
from runpy import run_path
from zipfile import ZIP_DEFLATED, ZipFile

ROOT = Path( __file__ ).resolve( ).parents[1]
BUILD = ROOT / "build"
SOURCES = run_path( str( ROOT / "tests/package-classic.py" ) )["sources"]


# Select matching static, shared, import and optional MiniGL archives.
def variants( names ):
    for label in names:
        for folder, suffix in (("FPU", ""), ("Soft", "-soft")):
            target = "68" + label + suffix
            if label == "AMMX":
                target = "68020" + suffix + "-ammx"
            shared = BUILD / ("shared-" + target)
            resident = shared / "SDL12RTG.library"
            if b"$VER: SDL12RTG.library 1.16 " not in resident.read_bytes( ):
                raise ValueError( f"Unexpected resident version in {resident}" )
            yield f"{folder}/SDL12RTG_{label}.library", resident
            yield f"{folder}/libSDL_{label}.a", BUILD / f"libSDL-{target}.a"
            yield f"{folder}/libSDL12RTG_{label}.a", shared / "libSDL12RTG.a"
            yield f"{folder}/libGL_{label}.a", BUILD / f"minigl-{target}/libGL.a"


# Read back every entry and verify the manifest against its original file.
def package( kind, names ):
    archive = BUILD / f"SDL12-RTG-r15-{kind}.zip"
    entries = dict( variants( names ) )
    if len( entries ) != 8 * len( names ):
        raise ValueError( "Missing variant" )
    for source in SOURCES( ):
        entries["Source/" + source.relative_to( ROOT ).as_posix( )] = source
    for name in ("package-classic.py", "package-variants.py", "build-variants.ps1", "variants-readme.txt"):
        entries["Source/tests/" + name] = ROOT / "tests" / name
    entries["README.txt"] = ROOT / "tests/variants-readme.txt"
    entries["COPYING"] = ROOT / "COPYING"
    manifest = {}
    temporary = archive.with_suffix( ".zip.tmp" )
    with ZipFile( temporary, "w", compression=ZIP_DEFLATED ) as output:
        for name, path in sorted( entries.items( ) ):
            data = path.read_bytes( )
            if name.endswith( ".a" ) and not data.startswith( bytes.fromhex( "000003e7" ) ):
                raise ValueError( path )
            output.writestr( name, data )
            manifest[name] = sha256( data ).hexdigest( )
        output.writestr( "SHA256SUMS.txt", "".join( f"{digest}  {name}\n" for name, digest in manifest.items( ) ) )
    with ZipFile( temporary ) as packed:
        if len( packed.namelist( ) ) != len( entries ) + 1:
            raise ValueError( "Unexpected entry count" )
        for line in packed.read( "SHA256SUMS.txt" ).decode( ).splitlines( ):
            digest, name = line.split( "  ", 1 )
            if sha256( packed.read( name ) ).hexdigest( ) != digest or packed.read( name ) != entries[name].read_bytes( ):
                raise ValueError( name )
    temporary.replace( archive )
    print( archive.name, len( manifest ), sha256( archive.read_bytes( ) ).hexdigest( ) )


if __name__ == "__main__":
    package( "CPU", ("020", "030", "040", "060") )
    package( "AMMX", ("AMMX",) )

