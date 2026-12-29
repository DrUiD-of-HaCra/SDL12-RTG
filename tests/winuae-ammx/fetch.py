"""Fetch only the pinned inputs used by the private WinUAE build."""
from hashlib import sha256
from pathlib import Path
import shutil
import subprocess
import urllib.request
from zipfile import ZipFile

root = Path( __file__ ).resolve( ).parents[2] / "build/uae-ammx"
mirror = "https://download.abime.net/winuae/files/b/"
archives = {
    mirror + "aros.rom.cpp.zip": "c5a3b3db2bb7db95b309064af7928b1d50bc765297a1781ba31fba199cc3043a",
    mirror + "winuaeinclibs.zip": "81eac66cf9aa4a86bf5147ba7f127c8f63d78c828be5dc77b185ef29ccfb3052",
    "https://www.nasm.us/pub/nasm/releasebuilds/2.16.03/win64/nasm-2.16.03-win64.zip":
        "3ee4782247bcb874378d02f7eab4e294a84d3d15f3f6ee2de2f47a46aa7226e6",
}


# Keep the clone and the original archives available for offline rebuilds.
def prepare( ):
    root.mkdir( parents=True, exist_ok=True )
    if not (root / "src").exists( ):
        subprocess.run( ["git", "clone", "--branch", "6020", "--depth", "1",
                         "https://github.com/tonioni/WinUAE.git", str( root / "src" )], check=True )
    for url, digest in archives.items( ):
        path = root / url.split( "/" )[-1]
        if not path.exists( ):
            with urllib.request.urlopen( url, timeout=90 ) as response, path.open( "xb" ) as target:
                shutil.copyfileobj( response, target )
        if sha256( path.read_bytes( ) ).hexdigest( ) != digest:
            raise ValueError( f"Unexpected SHA-256 for {path}" )
        with ZipFile( path ) as archive:
            archive.extractall( root / "deps" )


if __name__ == "__main__":
    prepare( )
