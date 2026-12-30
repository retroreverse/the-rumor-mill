"""List the functions of SPERM.DLL whose instructions differ from the original (jump targets ignored).

    python3 -I tools/fdiff.py [-v] [--sdk-irq]
"""
import difflib, re, sys
from pathlib import Path
sys.dont_write_bytecode = True
HERE = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(HERE / 'tools'))
import disasm

SDK = '--sdk-irq' in sys.argv
OBJ, DLL = ('obj-sdk', 'SPERMSDK.DLL') if SDK else ('obj', 'SPERM.DLL')


def functions(path, seg, starts):
    out = {s: [] for s in starts}
    for addr, raw, text, refs in disasm.listing(path, seg):
        owner = [s for s in starts if s <= addr]
        if not owner:
            continue
        text = re.sub(r'\s+', ' ', text)
        if re.match(r'(j\w+|call|loop) 0x[0-9a-f]+$', text):
            text = text.split()[0]
        refs = [re.sub(r'INT ([12]):.*', r'INT \1', r) for r in refs]
        out[owner[-1]].append((addr, f'{text} {" ".join(refs)}'.strip()))
    return out


def map_starts(path, seg):
    lines = Path(path).read_text('cp437').split('Publics by Value')[1].splitlines()
    rows = [re.match(rf'\s*{seg:04X}:([0-9A-F]{{4}})\s+(?:idle\s+)?(\w+)', line, re.I) for line in lines]
    return [(int(m[1], 16), m[2]) for m in rows if m and (seg == 2 or int(m[1], 16) >= 0x1a8)]


def main():
    status = 0
    for seg, names in ((1, ['RM.C']), (2, ['RMREG.C', 'RMIRQ.ASM'])):
        new = map_starts(HERE / OBJ / 'SPERM.MAP', seg)
        source = ''.join((HERE / 'SRC' / n).read_text() for n in names)
        ref = [int(x, 16) for x in re.findall(rf'Original address: {seg:04}:([0-9A-F]{{4}})', source)]
        a = functions(HERE / 'ref/SPERM.DLL', seg, ref)
        b = functions(HERE / DLL, seg, [n for n, _ in new])
        for r, (n, label) in zip(ref, new, strict=True):
            tx, ty = [t for _, t in a[r]], [t for _, t in b[n]]
            print(f'{seg}:{r:04X} {seg}:{n:04X} {label:12} {"same" if tx == ty else "DIFFERS"}')
            status |= tx != ty
            if tx != ty and '-v' in sys.argv:
                for op, i, j, k, l in difflib.SequenceMatcher(None, tx, ty, autojunk=False).get_opcodes():
                    if op != 'equal':
                        for q in a[r][i:j]: print('   - %04x %s' % q)
                        for q in b[n][k:l]: print('   + %04x %s' % q)
                        print('   ..')
    return int(status)


if __name__ == '__main__':
    sys.exit(main())
