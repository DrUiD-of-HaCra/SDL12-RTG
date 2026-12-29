"""Verify the independent clock probes and compare matched WinUAE C2P runs."""
import csv
from hashlib import sha256
from pathlib import Path
import re
from statistics import median
import sys

ROOT = Path( __file__ ).resolve( ).parent
if not (ROOT / 'compare_c2p_modes.py').exists( ):
    sys.path.insert( 0, str( ROOT.parents[1] / 'tests' ) )
from compare_c2p_modes import MODES, PROFILES, samples, settings

CASES = [f'{cpu}-{mhz}' for cpu, mhz in PROFILES] + ['68040-default', '68040-x8', '68040-pal8']
HZ = 709379
BUILD = ('stock', 'patched')


# Check active IPC settings, binary identities and every guest sample.
def read_run( root, variant, case ):
    path = root / variant / case
    cpu, speed = case.split( '-' )
    cfg = (path / 'emulator.txt').read_text( encoding='ascii' )
    live = {k: v for k, v in re.findall( r'CFG (\w+) => 200\n([^\n]+)', cfg )}
    if speed.isdigit( ):
        settings( path / 'emulator.txt', int( cpu ), int( speed ) )
    expected = dict( config_description='Amiga SDL FORK TEST Timing68k', cpu_model=cpu,
                     cpu_speed='real', cachesize='0', cpu_compatible='true',
                     cpu_cycle_exact='true', cpu_memory_cycle_exact='true',
                     blitter_cycle_exact='true', chipset='aga' )
    expected['cpu_data_cache'] = 'false' if cpu == '68020' else 'true'
    if speed == 'pal8':
        expected['cpu_frequency'] = '28375160'
    if speed == 'x8':
        expected['cpu_multiplier'] = '8'
    assert expected.items( ) <= live.items( ), (case, live)
    if speed in ('x8', 'default'):
        assert live.get( 'cpu_frequency', '0' ) == '0'
    if speed != 'x8':
        assert live.get( 'cpu_multiplier', '0' ) == '0'
    fpu = cpu if int( cpu ) >= 68040 else '0'
    assert f'CPU={cpu}, FPU={fpu}' in cfg and 'MMU=0, JIT=0.' in cfg
    manifest = (path / 'SHA256SUMS.txt').read_text( ).splitlines( )
    assert len( manifest ) == (2 if fpu == '0' else 3)
    identifiers = {leaf: digest for digest, leaf in (item.split( ) for item in manifest)}
    assert identifiers.keys( ) == ({'winuae64.exe', 'C2PBench'} | ({'Cache-Timing'} if fpu != '0' else set( )))
    assert 'HZ 709379' in (path / 'C2PBench.log').read_text( )
    probe, times = samples( path, 'after' )
    record = dict( add_ms=probe )
    if fpu != '0':
        cache = (path / 'cache.log').read_text( encoding='ascii' )
        for label, key in [('cache-only', 'cached_ms'), ('explicitly charged', 'divu_ms')]:
            values = [int( n ) for n in re.findall( rf'^{label} loop: (\d+) EClock ticks at {HZ} Hz$', cache, re.M )]
            assert len( values ) == 3 and min( values ) > 0
            record[key] = 1000 * median( values ) / HZ
    for w, h in MODES:
        record[f'flip_{w}x{h}_ms'] = median( times[w, h, 'SDL_Flip'] )
    return identifiers, record


# Compare the two emulators with a single set of Amiga executables.
def compare( root ):
    hashes = {}
    measurements = {}
    fields = ['add_ms', 'cached_ms', 'divu_ms'] + [f'flip_{w}x{h}_ms' for w, h in MODES]
    for variant in BUILD:
        for case in CASES:
            identifiers, record = read_run( root, variant, case )
            for leaf, digest in identifiers.items( ):
                name = variant + '/' + leaf if leaf == 'winuae64.exe' else leaf
                assert hashes.setdefault( name, digest ) == digest
            measurements[variant, case] = record
    assert hashes['stock/winuae64.exe'] != hashes['patched/winuae64.exe']
    if (root.parent / 'stock/winuae64.exe').exists( ):
        for name, digest in hashes.items( ):
            path = root.parent / (name if '/' in name else 'dh0/Timing/' + name)
            assert sha256( path.read_bytes( ) ).hexdigest( ).upper( ) == digest
    with (root / 'comparison.csv').open( 'w', newline='', encoding='ascii' ) as stream:
        writer = csv.writer( stream, lineterminator='\n' )
        writer.writerow( ['profile', 'build', *fields] )
        for case in CASES:
            for variant in BUILD:
                record = measurements[variant, case]
                writer.writerow( [case, variant, *[f'{record[f]:.4f}' if f in record else '' for f in fields]] )
                print( case, variant, *(f'{record[f]:.3f}' if f in record else '-' for f in fields[:4] + [fields[-2]]) )
    print( 'PASS', len( measurements ), 'runs with matched guest binaries and seven AGA modes each' )


if __name__ == '__main__':
    compare( Path( sys.argv[1] ) if len( sys.argv ) > 1 else ROOT )
