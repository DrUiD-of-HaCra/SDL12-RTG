"""Validate native benchmark output and report observations, not speed guarantees."""

import csv
import hashlib
import json
import math
from pathlib import Path

ROOT = Path( __file__ ).resolve( ).parents[1]
RESULTS = ROOT / 'tests/results'
EXPECTED = {
    'XRGB-to-RGBX',
    'RGBX-to-XRGB',
    'XRGB-to-BGRX',
    'RGBX-to-XBGR',
    'XRGB-copy',
    '32-to-565',
    'colorkey-32',
    'per-pixel-alpha',
    'surface-alpha',
}

# Load the recorded measurements for a benchmark run.
def read( kind ):
    log = (RESULTS/f'{kind}.log').read_text( )
    assert 'PASS: SDL tests completed' in log and 'FAIL' not in log, log
    if ( kind == 'fork' ):
        assert 'PASS 1910 regression cases' in log, log
    rows = list( csv.DictReader( (RESULTS/f'{kind}.csv').open( newline='' ) ) )
    assert len( rows ) == len( EXPECTED ) and {r['test'] for r in rows} == EXPECTED
    for r in rows:
        seconds, ms = float( r['seconds'] ), float( r['ms_per_blit'] )
        assert math.isfinite( seconds ) and seconds >= 0.4
        assert math.isfinite( ms ) and ms > 0 and int( r['iterations'] ) > 0
        assert abs( ms - seconds * 1000 / int( r['iterations'] ) ) < 0.00001
    return {r['test']: r for r in rows}


baseline, fork = read( 'baseline' ), read( 'fork' )
rows = []
for name, old in baseline.items( ):
    new = fork[name]
    assert old['checksum'] == new['checksum'], f'{name}: pixel checksum differs'
    before, after = float( old['ms_per_blit'] ), float( new['ms_per_blit'] )
    rows.append(
        dict( test=name, baseline_ms=before, fork_ms=after, speedup=before / after, checksum=new['checksum'] )
    )
    print( f'{name:18} {before:9.3f} -> {after:9.3f} ms  {before/after:6.2f}x' )
hashes = {
    str( p.relative_to( ROOT ) ): hashlib.sha256( p.read_bytes( ) ).hexdigest( )
    for p in [
        ROOT / 'build/baseline/libSDL.a',
        ROOT / 'libSDL.a',
        ROOT / 'tests/bin/SDLTests-baseline',
        ROOT / 'tests/bin/SDLTests-fork',
    ]
}
profile = ROOT.parents[1] / 'dev/sdl-fork-machine/SDL-Fork.uae'
settings = {}
if profile.exists( ):
    for line in profile.read_text( encoding='latin1' ).splitlines( ):
        key, _, value = line.partition( '=' )
        settings[key] = value
cpu = settings.get( 'cpu_model', 'unknown' )
jit = settings.get( 'cachesize', 'unknown' )
report = dict(
    environment=f'WinUAE {cpu}, JIT {jit} KiB, host wall time, 640x480 RAM surfaces',
    target='68020 + FPU; GCC16; O2; nix20',
    correctness_cases=1910,
    checksums_match=True,
    measurements=rows,
    sha256=hashes,
)
(RESULTS/'comparison.json').write_text( json.dumps( report, indent=2 ) + '\n' )
print( 'PASS: regression log, nine measurements and all pixel checksums validated' )
