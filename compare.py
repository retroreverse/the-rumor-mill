"""Compare a built DLL with the original, whole file and NE segment by segment.

    python3 -I compare.py [SPERM.DLL | SPERMSDK.DLL]    exit 0 only if `cmp -s` finds the files identical

The original is extracted again from the vendor archive.  "blanked" counts differing bytes with every relocated
field zeroed in both files, because the stored bytes of such a field are only links in a relocation chain.
"""
import hashlib, subprocess, sys, tempfile, zipfile
from pathlib import Path

sys.dont_write_bytecode = True
HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE / 'tools'))
from ne import NE

BUILT = HERE / (sys.argv[1] if len(sys.argv) > 1 else 'SPERM.DLL')
ARCHIVE = Path.home().joinpath('Claude/ibw/bbs/software/MAJORBBS-WORLDGROUP/2 Modules/Chat & Teleconference/'
               'The Rumor Mill/The Rumor Mill 1.1 DOS.zip')
SHA = 'dcaeb9e599eea06befd28c3a03f6a79e999e6c627ece345e0752eccc6fcb0679'


def blank(image, seg):
    data = bytearray(seg['data'])
    for r in image.rels:
        if r['seg'] == seg['n']:
            data[r['off']:r['off'] + NE.WIDTH[r['type']]] = bytes(NE.WIDTH[r['type']])
    return data


def differing(a, b):
    return sum(x != y for x, y in zip(a, b)) + abs(len(a) - len(b))


def relocations(image, number):
    return {(r['off'], r['type'], r['add'], r['target']) for r in image.rels if r['seg'] == number}


def segments(ref, new):
    first = ref.segs[0]['start']
    print(f'header and NE tables: {differing(ref.b[:first], new.b[:first])} of {first} bytes differ; names '
          f'{ref.names == new.names}, modules {ref.mods == new.mods}, entries {ref.entries == new.entries}')
    print(f'whole file: {differing(ref.b, new.b)} bytes differ')
    print('seg kind  size(ref/new)  raw  blanked  relocs(ref/new)  sites-and-targets')
    for a, b in zip(ref.segs, new.segs, strict=True):
        x, y = relocations(ref, a['n']), relocations(new, b['n'])
        print(f"{a['n']:3} {'code' if a['code'] else 'data'} {a['size']:6}/{b['size']:<6} "
              f"{differing(a['data'], b['data']):4} {differing(blank(ref, a), blank(new, b)):8}  "
              f"{a['nrel']:6}/{b['nrel']:<6}  {'equal' if x == y else f'-{len(x - y)} +{len(y - x)}'} ({len(x)})")


def main():
    built = BUILT.read_bytes()
    with zipfile.ZipFile(ARCHIVE) as archive:
        data = archive.read('SPERM.DLL')
    assert hashlib.sha256(data).hexdigest() == SHA, 'reference DLL changed'
    with tempfile.TemporaryDirectory(prefix='rumor-') as folder:
        ref = Path(folder) / 'SPERM.DLL'
        ref.write_bytes(data)
        status = subprocess.run(['cmp', '-s', str(BUILT), str(ref)]).returncode
        print(f'built     {len(built)} bytes  sha256 {hashlib.sha256(built).hexdigest()}')
        print(f'original  {len(data)} bytes  sha256 {SHA}')
        print(f'cmp -s exit {status}')
        segments(NE(ref), NE(BUILT))
    return status


if __name__ == '__main__':
    sys.exit(main())
