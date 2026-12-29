"""Recheck the archived WinUAE integer and AGA measurements."""

import csv
import re
from pathlib import Path
from statistics import median

ROOT = Path( __file__ ).resolve( ).parent
E_CLOCK = 709379
CLOCKS = { "50": 50000000, "x8": 28375160, "pal8": 28375160 }
MODES = [ "320x200", "320x240", "320x256", "640x256", "640x400", "640x480", "640x512" ]
BASE = [ "control", "divu.w", "divs.w", "mulu.w", "muls.w", "divu.l", "divs.l", "mulu.l", "muls.l" ]
SHIFT = [ f"{op}.l.{kind}" for op in ("asl", "asr", "lsl", "lsr", "rol", "ror", "roxl", "roxr")
          for kind in ("imm", "reg") ]
TARGET = {
    "68040": [ 1, 27, 27, 14, 16, 44, 44, 20, 20, 3, 4, 2, 3, 2, 3, 2, 3, 3, 4, 3, 4, 5, 6, 5, 6 ],
    "68060": [ 1, 22, 22, 2, 2, 38, 38, 2, 2 ] + [ 1 ] * 16,
}


# Check live IPC readings and ensure each build uses consistent binary hashes.
def check_config( folder, build, cpu, clock, hashes ):
    config = (folder / "emulator.txt").read_text( )
    flags = dict( re.findall( r"CFG (\w+) => 200\n([^\n]+)", config ) )
    assert flags["cpu_model"] == cpu and flags["cpu_speed"] == "real"
    assert flags["chipset"] == "aga" and "MMU=0, JIT=0. ~cycle-exact" in config
    assert flags.get( "cpu_multiplier", "0" ) == ("8" if clock == "x8" else "0")
    assert flags.get( "cpu_frequency", "0" ) == ("0" if clock == "x8" else str( CLOCKS[clock] ))
    for key in ("cpu_cycle_exact", "cpu_memory_cycle_exact", "cpu_data_cache", "blitter_cycle_exact"):
        assert flags[key] == "true", (folder, key)
    for line in (folder / "SHA256SUMS.txt").read_text( ).splitlines( ):
        digest, name = line.split( )
        key = build if name == "winuae64.exe" else name
        assert re.fullmatch( "[A-F0-9]{64}", digest )
        assert hashes.setdefault( key, digest ) == digest, (folder, name)


# Subtract the matching control and normalize to a one-clock ADDQ.
def integer_rows( folder, build, cpu, clock, names ):
    log = (folder / "cache.log").read_text( )
    assert log.strip( ).endswith( "PASS integer timing" )
    assert log.count( "EClock ticks" ) == 3 * len( names )
    for index, name in enumerate( names ):
        pattern = "^" + re.escape( name ) + r": (\d+) EClock ticks at 709379 Hz$"
        ticks = [ int( value ) for value in re.findall( pattern, log, re.M ) ]
        assert len( ticks ) == 3 and min( ticks ) > 0
        ms = median( ticks ) * 1000 / E_CLOCK
        if index == 0:
            control = ms
        cycles = 1 + (ms-control) * CLOCKS[clock] / 200000000
        target = TARGET[cpu][index]
        if build == "shifts" or (build == "integer" and name in BASE):
            assert abs( cycles - target ) < max( 0.25, 0.04 * target ), (folder, name, cycles)
        yield [ build, cpu, clock, name, round( ms, 5 ), round( cycles, 4 ) ]


# Recalculate the median of five SDL_Flip calls for every AGA mode.
def flip_rows( folder, build, cpu ):
    log = (folder / "C2PBench.log").read_text( )
    assert "FAIL" not in log and log.strip( ).endswith( "PASS C2P" )
    assert "\nHZ 709379\n" in log
    samples = re.findall( r"^TIME (\d+) (\d+) SDL_Flip ((?:\d+ ){4}\d+)$", log, re.M )
    assert [ w + "x" + h for w, h, ticks in samples ] == MODES
    for width, height, ticks in samples:
        ms = median( map( int, ticks.split( ) ) ) * 1000 / E_CLOCK
        yield [ build, cpu, width, height, round( ms, 4 ) ]


# Verify all profiles and compare regenerated rows with the archived CSVs.
def main( ):
    if not __debug__:
        raise RuntimeError( "Run Python without -O" )
    hashes = {}
    suites = {
        "integer-results": { "muldiv": ["x8", "50"], "integer": ["x8", "50", "pal8"] },
        "shift-results": { "integer": ["x8"], "shifts": ["x8", "50"] },
        "shift-repeat": { "shifts": ["x8"] },
        "shift-c2p": { "integer": ["50"], "shifts": ["50"] },
    }
    for suite, profiles in suites.items( ):
        root = ROOT / suite
        rows = []
        for build, clocks in profiles.items( ):
            for cpu in (["68060"] if suite == "shift-repeat" else ["68040", "68060"]):
                for clock in clocks:
                    folder = root / build / f"{cpu}-{clock}"
                    check_config( folder, build, cpu, clock, hashes )
                    if suite == "shift-c2p":
                        rows.extend( flip_rows( folder, build, cpu ) )
                    else:
                        names = BASE if suite == "integer-results" else BASE + SHIFT
                        rows.extend( integer_rows( folder, build, cpu, clock, names ) )
        with (root / "comparison.csv").open( newline="" ) as stream:
            archived = list( csv.reader( stream ) )[1:]
        assert archived == [ list( map( str, row ) ) for row in rows ], suite
        print( "PASS", suite, len( rows ), "rows" )


if __name__ == "__main__":
    main( )
