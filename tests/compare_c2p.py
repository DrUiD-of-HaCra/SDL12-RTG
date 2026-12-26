"""Check matched C2P runs and emit per-frame EClock timings as CSV."""

import csv
from pathlib import Path
import statistics
import sys


# Reject partial runs, duplicated rounds and mismatched emulation settings.
def timings( directory, cpu ):
    settings = (directory / "emulator.txt").read_text( ).splitlines( )
    for key, value in ( ("cpu_model", cpu), ("cachesize", "0") ):
        index = next( i for i, line in enumerate( settings ) if line.strip( ) == f"CFG {key} => 200" )
        if settings[index + 1].strip( ) != value:
            raise ValueError( f"Unexpected {key} in {directory}" )
    lines = (directory / "C2PBench.log").read_text( ).splitlines( )
    if not lines or lines[-1] != "PASS C2P" or any( "FAIL" in line for line in lines ):
        raise ValueError( f"Incomplete run in {directory}" )
    hz, = [ int( line.split( )[1] ) for line in lines if line.startswith( "HZ " ) ]
    methods = [ "gen", "030", "030_2", "040", "bm", "bm_040" ]
    targets = { "screen": [ "SDL_Flip", "WriteChunkyPixels", "bm", "bm_040" ],
                "fast": methods, "chip": methods + [ "copy" ] }
    data = { (h, target, method): {} for h in ( 200, 256 )
             for target in targets for method in targets[target] }
    for line in lines:
        if line.startswith( "TIME " ):
            _, height, name, target, series, count, ticks = line.split( )
            samples = data[int( height ), target, name]
            if series in samples or int( count ) <= 0 or int( ticks ) <= 0:
                raise ValueError( line )
            samples[series] = 1000 * int( ticks ) / (hz * int( count ))
    for key, samples in data.items( ):
        if set( samples ) != set( "12345" ):
            raise ValueError( f"Missing rounds for {key} in {directory}" )
        values = samples.values( )
        yield (cpu, *key, *(f"{fn( values ):.4f}" for fn in ( statistics.median, min, max )))


# Compare only the same sources and executable across CPU profiles.
def main( root ):
    writer = csv.writer( sys.stdout, lineterminator="\n" )
    writer.writerow( [ "cpu", "height", "target", "method", "median_ms", "min_ms", "max_ms" ] )
    manifest = None
    for cpu in ( "68020", "68030", "68040", "68060" ):
        directory = root / f"classic-C2P-{cpu}"
        current = (directory / "SHA256SUMS.txt").read_text( )
        if manifest is not None and current != manifest:
            raise ValueError( f"Different binaries for {cpu}" )
        manifest = current
        writer.writerows( timings( directory, cpu ) )


if __name__ == "__main__":
    main( Path( sys.argv[1] ) if len( sys.argv ) > 1 else Path( __file__ ).parent / "results" )
