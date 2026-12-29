"""Verify the timed RAM outputs against independent big-endian pixel formulas."""
from pathlib import Path
import re
import sys

names = ("pack565", "swap", "key", "half", "pixel", "copy")


# Compute the result of four consecutive blits of one generated pixel.
def result( index, op ):
    key = 0x1234abcd
    p = (index << 24) | ((index*71 & 255) << 16) | ((index*37 & 255) << 8) | (255-index)
    if op == "key" and index % 4 != 3:
        p = key ^ (0, 1, 0x10000)[index%4]
    a, r, g, b = p.to_bytes( 4, "big" )
    if op == "pack565":
        return (((r>>3)<<11) | ((g>>2)<<5) | (b>>3)).to_bytes( 2, "big" )
    if op == "swap":
        return bytes( [b, g, r, 0] )
    if op == "copy":
        return p.to_bytes( 4, "big" )
    if op == "key":
        return b"\x65" * 4 if p == key else bytes( [r, g, b, 0] )
    alpha = 128 if op == "half" else a
    if not alpha:
        return b"\x65" * 4
    rgb = [101, 101, 101]
    for _ in range( 4 ):
        rgb = [(s*alpha + d*(256-alpha) + 255) // 256 for s, d in zip( (r, g, b), rgb )]
    return bytes( rgb + [0] )


# Include row gaps and the untouched second half of the 16-bit destination buffer.
def digest( width, height, op ):
    stride = width + 4
    pattern = b"".join( result( i, op ) for i in range( 256 ) ) * 4
    size = 2 if op == "pack565" else 4
    buf = bytearray( b"\x65" * (4*stride*height) )
    for y in range( height ):
        dest = y * stride * size
        start = (y*stride % 256) * size
        buf[dest:dest+width*size] = pattern[start:start+width*size]
    value = 2166136261
    for byte in buf:
        value = ((value^byte)*16777619) & 0xffffffff
    return f"{value:08x}"


# Reject partial, duplicate and mismatching results in any supplied run directory.
def verify( runs ):
    expected = {(f"{w}x{h}", op): digest( w, h, op )
                for w, h in ((320, 200), (640, 480)) for op in names}
    for run in runs:
        for kind in ("static", "shared"):
            path = Path( run ) / (kind + ".log")
            data = path.read_text( encoding="ascii" )
            rows = re.findall( r"^RAM (\d+x\d+) (\w+) frames=4 ms=\d+ hash=([0-9a-f]{8})$", data, re.M )
            if "PASS 480 guarded blits" not in data or not data.strip( ).endswith( "PASS blits" ):
                raise ValueError( f"Failed guest checks in {path}" )
            if len( rows ) != len( expected ) or {(w, op): h for w, op, h in rows} != expected:
                raise ValueError( f"RAM result mismatch in {path}" )
    print( f"PASS {len( runs ) * 2} clients, 12 independent RAM checksums each" )


if __name__ == "__main__":
    if len( sys.argv ) < 2:
        raise SystemExit( "Supply at least one blits result directory" )
    verify( sys.argv[1:] )
