"""Verify the r15 CPU and AMMX logs against the archived manifests."""

import csv
import json
import re
from hashlib import sha256
from pathlib import Path
from runpy import run_path
from zipfile import ZipFile

HERE = Path( __file__ ).resolve( ).parent
ROOT = HERE.parents[1]
REFERENCE = run_path( str( ROOT / "tests/winuae-ammx/verify-blits.py" ) )


# Return the recorded binary hashes, allowing for upper-case host output.
def hashes( path ):
    result = {}
    for line in path.read_text( ).splitlines( ):
        digest, name = line.split( "  ", 1 )
        result[name] = digest.lower( )
    return result


# Check the archived manifests and any locally available copies of the kits.
def check_kit( kind ):
    name = f"SDL12-RTG-r15-{kind}.zip"
    entries = hashes( HERE / f"{kind}-files.txt" )
    kit = ROOT / "build" / name
    if kit.exists( ):
        assert sha256( kit.read_bytes( ) ).hexdigest( ) == hashes( HERE / "SHA256SUMS.txt" )[name]
        with ZipFile( kit ) as archive:
            assert set( archive.namelist( ) ) == set( entries ) | {"SHA256SUMS.txt"}
            for file, digest in entries.items( ):
                assert sha256( archive.read( file ) ).hexdigest( ) == digest, file
    return entries


# Check all static and shared workloads and the resident installed under its ABI name.
def check_clients( ):
    kits = { kind: check_kit( kind ) for kind in ("CPU", "AMMX") }
    blits = []
    for label in ("020", "030", "040", "060", "AMMX"):
        ammx = label == "AMMX"
        cpu = "68060" if ammx else "68" + label
        kit = kits["AMMX" if ammx else "CPU"]
        for mode, folder in (("soft", "Soft"), ("hard", "FPU")):
            fpu = "0" if mode == "soft" else ("68882" if cpu < "68040" else cpu)
            for test in (["blits", "pixels"] if ammx else ["blits"]):
                case = HERE / "runs" / f"{label}-{mode}-{test}"
                cfg = (case / "emulator.txt").read_text( )
                assert f"CPU={cpu}, FPU={fpu}" in cfg and "MMU=0, JIT=0" in cfg
                resident = hashes( case / "SHA256SUMS.txt" )["SDL12RTG.library"]
                assert resident == kit[f"{folder}/SDL12RTG_{label}.library"]
                if ammx:
                    assert (case / "probe.log").read_text( ).strip( ).endswith( "PASS AMMX guest" )
                if test == "blits":
                    blits.append( case )
                for link in ("static", "shared"):
                    log = (case / f"{link}.log").read_text( )
                    assert f"attn080={int( ammx )}" in log and log.strip( ).endswith( "PASS " + test )
                    if test == "blits":
                        stride = (case / f"stride-{link}.log").read_text( )
                        assert "PASS RGB565 byte pitches" in stride and "FAIL" not in stride
                    else:
                        assert "PASS 48 fills" in log and "65536 colors" in log
    REFERENCE["verify"]( blits )


# Compare the general SoftFloat 020 binary across CE CPU profiles.
def check_ce( ):
    results = []
    expected = {}
    for version, cpus in (("r14", ["68040-50", "68060-50"]),
                          ("final", ["68020-14", "68030-50", "68040-50", "68060-50"])):
        for cpu in cpus:
            case = HERE / "ce" / version / cpu
            cfg = (case / "emulator.txt").read_text( )
            assert "MMU=0, JIT=0" in cfg and "CPU=" + cpu[:5] in cfg
            assert "CFG cpu_frequency => 200\n" + cpu[6:] + "000000" in cfg
            assert "CFG cpu_cycle_exact => 200\ntrue" in cfg
            log = (case / "blits.log").read_text( )
            assert "PASS 480 guarded blits" in log and log.strip( ).endswith( "PASS blits" )
            rows = re.findall( r"^RAM (\d+)x(\d+) (\w+) frames=4 ms=(\d+) hash=([a-f0-9]+)$", log, re.M )
            assert len( rows ) == 12
            for w, h, op, ms, checksum in rows:
                key = (int( w ), int( h ), op)
                if key not in expected:
                    expected[key] = REFERENCE["digest"]( *key )
                assert expected[key] == checksum
                results.append( [version, cpu, "RAM", op, w, h, 4, ms] )
            stride = (case / "stride.log").read_text( )
            assert ("FAIL byte=" if version == "r14" else "PASS RGB565 byte pitches") in stride
            aga = (case / "aga.log").read_text( )
            assert "PASS tiles and gaps" in aga and aga.strip( ).endswith( "PASS AGA" )
            updates = re.findall( r"update x=(\d+) w=(\d+) h=(\d+) calls=(\d+) ms=(\d+)", aga )
            assert len( updates ) == 5
            for x, w, h, calls, ms in updates:
                op = "20 tiles" if w == "16" else "x=" + x
                results.append( [version, cpu, "AGA", op, 320 if w == "16" else w, h, calls, ms] )
    with (HERE / "comparison.csv").open( "w", newline="" ) as output:
        writer = csv.writer( output, lineterminator="\n" )
        writer.writerow( ["version", "profile", "target", "operation", "width", "height", "calls", "total_ms"] )
        writer.writerows( results )
    print( "PASS CE", len( results ), "measurements" )


# Check the drop-in replacement with existing r14 programs and new shared clients.
def check_compatibility( ):
    manifest = hashes( HERE / "CPU-files.txt" )
    for profile, folder in (("68020-14", "Soft"), ("68060-50", "FPU")):
        case = HERE / "ce/shared" / profile
        label = profile[2:5]
        binaries = hashes( case / "SHA256SUMS.txt" )
        old = hashes( HERE.parent / "2026-12-26-r14/archives/shared.sha256" )
        prefix = "Soft/" if folder == "Soft" else ""
        assert binaries["aga-r14"] == old[prefix + "Examples/aga-check"]
        assert binaries["SDL12RTG.library"] == manifest[f"{folder}/SDL12RTG_{label}.library"]
        archive = f"libSDL12RTG_{label}.a"
        assert binaries[archive] == manifest[f"{folder}/{archive}"]
        for log in ("old.log", "new.log"):
            text = (case / log).read_text( )
            assert text.strip( ).endswith( "PASS AGA" ) and "FAIL" not in text
        assert "PASS tiles and gaps" in (case / "new.log").read_text( )
    print( "PASS r14 and r15 shared AGA clients" )


if __name__ == "__main__":
    if not __debug__:
        raise RuntimeError( "Run without -O" )
    report = json.loads( (HERE / "rtg/comparison.json").read_text( ) )
    assert report["checksums_match"] and report["correctness_cases"] == 1910
    check_clients( )
    check_ce( )
    check_compatibility( )
