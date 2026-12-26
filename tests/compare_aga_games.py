"""Verify the AGA game runs and report uncapped game-loop throughput."""
import csv
from pathlib import Path
import re
import sys


# Require the measured CPU, JIT setting, chipset and speed from the running instance.
def settings( folder, cpu ):
    lines = (folder / 'emulator.txt').read_text( ).splitlines( )
    fields = {line.split( )[1]:lines[i+1].strip( ) for i,line in enumerate( lines )
              if line.strip( ).endswith( '=> 200' )}
    expected = dict( cpu_model=cpu, cpu_speed='max', cachesize='0', chipset='aga' )
    if not expected.items( ) <= fields.items( ) or fields.get( 'gfxcard_size', '0' ) != '0':
        raise ValueError( f'Wrong emulator configuration in {folder}' )
    if fields.get( 'fpu_model', '0' ) != ('0' if cpu == '68020' else '68060'):
        raise ValueError( f'Wrong FPU in {folder}' )


# Pair each single-page result with its double-buffered run.
def game_rows( folder, name, cpu ):
    lines = (folder / (name+'.log')).read_text( ).splitlines( )
    if len( lines ) != 5 or lines[-1] != 'PASS AGA game':
        raise ValueError( f'Incomplete {name} in {folder}' )
    pattern = r'(\d+)x(\d+) pages=(\d+) pitch=(\d+) frames=48 ms=(\d+) digest=([0-9a-fA-F]{8}) ok=1'
    for i, line in enumerate( lines[:-1] ):
        match = re.fullmatch( pattern, line )
        if not match:
            raise ValueError( line )
        w, h, pages, pitch, ms = map( int, match.groups( )[:5] )
        digest = match[6]
        scale = 1 + i // 2
        if (w,h,pages,pitch) != (320*scale,200*scale,1+i%2,320*scale) or ms <= 0:
            raise ValueError( line )
        if pages == 1:
            reference = digest
        elif digest != reference:
            raise ValueError( f'Frame mismatch for {name} at {w}x{h}' )
        yield [cpu,name,w,h,pages,48,ms,round( ms / 48, 3 ),round( 48000 / ms, 2 ),digest]


# Keep the raw logs and derived table usable independently of the build machine.
def compare( root ):
    rows = []
    for cpu, suffix in (('68060',''),('68020','-Soft')):
        folder = root / ('classic-AGA'+suffix+'-Games')
        settings( folder, cpu )
        for name in ('snake','gravity'):
            rows.extend( game_rows( folder, name, cpu ) )
    writer = csv.writer( sys.stdout, lineterminator='\n' )
    writer.writerow( ['cpu','game','width','height','pages','frames','ms','ms_per_frame','fps_uncapped','digest'] )
    writer.writerows( rows )


if __name__ == '__main__':
    compare( Path( sys.argv[1] ) if len( sys.argv ) > 1 else Path( __file__ ).parent / 'results' )
