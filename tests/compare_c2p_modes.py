"""Validate live WinUAE settings, then compare full-frame AGA presentation times."""
import csv
from pathlib import Path
from statistics import median
import sys

PROFILES = ( (68020, 14), (68030, 33), (68030, 50), (68040, 25), (68040, 50),
             (68060, 50), (68060, 66), (68060, 100) )
MODES = ( (320, 200), (320, 240), (320, 256), (640, 256),
          (640, 400), (640, 480), (640, 512) )


# Require a real readback of the requested clock and CPU configuration.
def settings( path, cpu, mhz ):
    lines = path.read_text( ).splitlines( )
    actual = { line.split( )[1]: lines[i + 1].strip( ) for i, line in enumerate( lines )
               if line.strip( ).endswith( "=> 200" ) }
    expected = dict( cpu_model=str( cpu ), cpu_frequency=str( mhz * 1000000 ),
                     cpu_speed="real", cachesize="0", cpu_cycle_exact="true",
                     cpu_memory_cycle_exact="true", blitter_cycle_exact="true", chipset="aga" )
    if not expected.items( ) <= actual.items( ) or actual.get( "cpu_multiplier", "0" ) != "0":
        raise ValueError( f"Unexpected configuration in {path} {actual}" )


# Read a complete log and convert its EClock intervals into milliseconds.
def samples( directory, phase ):
    lines = (directory / "C2PBench.log").read_text( ).splitlines( )
    if not lines or lines[-1] != "PASS C2P" or any( "FAIL" in line for line in lines ):
        raise ValueError( f"Failed test in {directory}" )
    hz, = [ int( line.split( )[1] ) for line in lines if line.startswith( "HZ " ) ]
    probe = [ int( line.split( )[1] ) for line in lines if line.startswith( "PROBE " ) ]
    modes = [ tuple( map( int, line.split( )[1:3] ) ) for line in lines if line.startswith( "MODE " ) ]
    if tuple( modes ) != MODES or len( probe ) != 5 or min( probe ) <= 0 or hz <= 0:
        raise ValueError( f"Invalid clock or modes in {directory}" )
    result = {}
    for line in lines:
        if line.startswith( "TIME " ):
            _, w, h, method, *raw = line.split( )
            key = (int( w ), int( h ), method)
            if key in result or len( raw ) != 5 or min( map( int, raw ) ) <= 0:
                raise ValueError( line )
            result[key] = [ 1000 * int( ticks ) / hz for ticks in raw ]
    methods = ( "SDL_Flip", "bm", "bm_040" ) if phase == "before" else ( "SDL_Flip", )
    if set( result ) != { (w, h, name) for w, h in MODES for name in methods }:
        raise ValueError( f"Missing samples in {directory}" )
    return 1000 * median( probe ) / hz, result


# Keep before and after independent and reject changed clients within one phase.
def compare( root, phases ):
    writer = csv.writer( sys.stdout, lineterminator="\n" )
    labels = [ "cpu", "configured_mhz", "width", "height", "probe_ms", "flip_before_ms",
               "bm_ms", "bm_040_ms", "bm_fps", "flip_before_over_bm" ]
    if "after" in phases:
        labels += [ "probe_after_ms", "flip_after_ms", "flip_after_fps", "speedup",
                    "flip_after_min_ms", "flip_after_max_ms" ]
    writer.writerow( labels )
    manifests = {}
    for cpu, mhz in PROFILES:
        data = {}
        for phase in phases:
            directory = root / f"classic-C2P-{cpu}-{mhz}-{phase}"
            manifest = (directory / "SHA256SUMS.txt").read_text( ).splitlines( )
            if manifest != manifests.setdefault( phase, manifest ) or len( manifest ) != 7:
                raise ValueError( f"Mismatched build in {directory}" )
            if phase == "after" and (manifest[:5] != manifests["before"][:5] or
                                     manifest[5] == manifests["before"][5] or
                                     manifest[6] == manifests["before"][6]):
                raise ValueError( "Expected identical test code and distinct archives and binaries" )
            settings( directory / "emulator.txt", cpu, mhz )
            data[phase] = samples( directory, phase )
        for w, h in MODES:
            probe, old = data["before"]
            base, bm, tuned = (median( old[w, h, name] ) for name in ( "SDL_Flip", "bm", "bm_040" ))
            vals = [ probe, base, bm, tuned, 1000 / bm, base / bm ]
            if "after" in data:
                probe, new = data["after"]
                times = new[w, h, "SDL_Flip"]
                final = median( times )
                vals += [ probe, final, 1000 / final, base / final, min( times ), max( times ) ]
            writer.writerow( [ cpu, mhz, w, h, *(f"{value:.4f}" for value in vals) ] )


if __name__ == "__main__":
    root = Path( sys.argv[1] ) if len( sys.argv ) > 1 else Path( __file__ ).parent / "results"
    compare( root, ("before",) if "--before" in sys.argv else ("before", "after") )
