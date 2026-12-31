"""Build SPERM.DLL (The Rumor Mill 1.1, Major BBS DOS) from SRC/ and compare it with the original.

    python3 -I build.py             SPERM.DLL: no inline assembler; equivalent, but not byte-identical (exit 1)
    python3 -I build.py --sdk-irq   SPERMSDK.DLL: byte-identical (exit 0)

--sdk-irq compiles DosBlockIntr() and DosUnblockIntr() from the text of the developer kit's PLSTUFF.C, which has them as
inline assembler, instead of linking SRC/RMIRQ.ASM.  See HANDOFF.md.

Deletes ref/ and its own object directory and DLL first.  Borland C++ 3.1 (BCC, TASM, TLINK 5.1) and the developer kit's BBSMSX run under
headless DOSBox Staging with the kits mounted read-only.  TLINK's output is the DLL; nothing changes it afterwards.
"""
import hashlib, os, re, shutil, subprocess, sys, zipfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
SDKIRQ = '--sdk-irq' in sys.argv[1:]
SRC, REF = HERE / 'SRC', HERE / 'ref'
OBJ, DLL = (HERE / 'obj-sdk', HERE / 'SPERMSDK.DLL') if SDKIRQ else (HERE / 'obj', HERE / 'SPERM.DLL')
KITS = Path(os.environ.get('RETRO_WORKSPACE', '.')) / 'research/mbbs-62-td/toolchain'
ENTPACK = Path(os.environ.get('RETRO_WORKSPACE', '.')) / 'research/entpack-620/ref/s622/INSTALLC'
MOUNTS = {
    'b': KITS / 'BC31',     # Borland C++ 3.1: BCC, TASM, TLINK 5.1
    'p': KITS / 'RUN286',   # Phar Lap 286|DOS-Extender SDK
    's': KITS / 'kit',      # The Major BBS 6.2x developer kit
    'e': ENTPACK,           # Entertainment Edition source kit: GALETL.LIB
}
TOOLS = {
    KITS / 'BC31/BIN/BCC.EXE': '87c6dfbad817eeca31c069043f08063f7122663e51932ad089e6d1c563450d3b',
    KITS / 'BC31/BIN/TASM.EXE': '80534cd6a1e2c2b4376ae3f21954c6dbfa77a6998d5e0bf8b8bee6153f3174ea',
    KITS / 'BC31/BIN/TLINK.EXE': 'ab8b8b96c1bde5ff6f56c8be2c3b928d21ead7430e72b01e3b22f1fa179ad006',
    KITS / 'RUN286/BC3/LIB/C0PHDLL.OBJ': '6a22aed8ab9307d0263e6b9bcf8e42afc1505c6c0e9d7c04192f6e5bf95c4141',
    KITS / 'RUN286/BC3/LIB/PHAPI.LIB': '9a3858381611d55bbdcafa8e3fdb797a759badfca3e0e367dc41cfa618c0ff1c',
    KITS / 'kit/DLIB/GALIMP.LIB': 'f2dbdf67b221abf554a60ee40af86c8bb641edf60a808f9ecf0ab9ef79690e28',
    KITS / 'kit/DLIB/GSBLIMP.LIB': 'b2d1d7eba42bd060915081db0b826319768f5d003ae807fa6f7b3bd3b3d42701',
    KITS / 'kit/BBSMSX.EXE': 'dec916da1c16a9a57257e068870604518af8cfaa58c7b2611ac7da32d880474f',
    KITS / 'kit/SRC/MAKDLL.CFG': '2015ef81620e2844a6579e6bb5040f6142fef2e36e1ab0c5c2eeb4e1952cfb24',
    KITS / 'kit/SRC/PLSTUFF.C': 'd89931f2e08e574bb33001382bdc484ed6837ad5141c9ac51244f94b38fa488b',
    ENTPACK / 'GALETL.LIB': 'ee7380a364e23f2a8fbd03b8e2bf4763bcf01b815ab0b580e9a9c8bca5416912',
}
ARCHIVE = Path.home().joinpath('Claude/ibw/bbs/software/MAJORBBS-WORLDGROUP/2 Modules/Chat & Teleconference/'
               'The Rumor Mill/The Rumor Mill 1.1 DOS.zip')
REFSHA = 'dcaeb9e599eea06befd28c3a03f6a79e999e6c627ece345e0752eccc6fcb0679'
CONF = ('[sdl]\noutput=surface\n[dosbox]\nmemsize=32\n[cpu]\ncore=normal\ncpu_cycles=max\n'
        '[mixer]\nnosound=true\n')


def digest(data):
    return hashlib.sha256(data).hexdigest()


def crlf(path, lines):
    path.write_bytes(('\r\n'.join(lines) + '\r\n').encode('ascii'))


def check_inputs():
    """The toolchain is the expected one; SRC/ has no assembler and no code or data written as raw bytes."""
    for path, sha in TOOLS.items():
        assert digest(path.read_bytes()) == sha, f'{path.name} is not the expected file'
    for path in sorted(SRC.iterdir()):
        text = path.read_text('ascii')
        assert not re.search(r'\b(asm|_asm|__asm|__emit__|_[ABCD][XHL]|_[SD]I)\b', text), f'{path.name}: assembler'
        assert not re.search(r'(\\x[0-9a-fA-F]{2}){3}', text), f'{path.name}: raw bytes in a string'
        assert not re.search(r'(0x[0-9a-fA-F]+[uUlL]*\s*,\s*){2}0x', text), f'{path.name}: raw bytes in a table'
        assert not re.search(r'\b(unk|bss|loc|sub|pad|byte|word|dword)_', text), f'{path.name}: placeholder name'


def references():
    """Fresh DLL and message file from the archive."""
    REF.mkdir()
    with zipfile.ZipFile(ARCHIVE) as archive:
        data = archive.read('SPERM.DLL')
        assert digest(data) == REFSHA, 'another SPERM.DLL'
        (REF / 'SPERM.DLL').write_bytes(data)
        (OBJ / 'SPERMMSG.MSG').write_bytes(archive.read('SPERMMSG.MSG'))


def sdk_irq():
    """The kit's DosBlockIntr() and DosUnblockIntr(), unchanged, for RMREG.C to include."""
    text = (KITS / 'kit/SRC/PLSTUFF.C').read_text('cp437')
    found = re.findall(r'^void\nDos(?:Block|Unblock)Intr\(void\).*?^\}\n', text, re.S | re.M)
    assert len(found) == 2, 'PLSTUFF.C: functions not found'
    crlf(OBJ / 'SDKIRQ.C', '\n'.join(found).splitlines())


def dosbox(batch, timeout=300):
    """Run a batch file in obj/ (drive C:); no window, no sound."""
    home = OBJ / 'home'
    home.mkdir()
    (home / 'dosbox.conf').write_text(CONF)
    env = dict(os.environ, SDL_VIDEODRIVER='dummy', SDL_AUDIODRIVER='dummy')
    env.pop('DISPLAY', None)
    env.pop('WAYLAND_DISPLAY', None)
    for kind in ('CONFIG', 'STATE', 'CACHE', 'DATA'):
        env[f'XDG_{kind}_HOME'] = str(home / kind.lower())
        (home / kind.lower()).mkdir()
    command = ['timeout', str(timeout), 'dosbox-staging', '-conf', str(home / 'dosbox.conf'), '-noprimaryconf']
    for drive, path in MOUNTS.items():
        command += ['-c', f'mount {drive} "{path}" -ro']
    command += ['-c', f'mount c "{OBJ}"', '-c', 'c:', '-c', batch, '-c', 'exit']
    with (OBJ / 'DOSBOX.LOG').open('w') as log:
        code = subprocess.run(command, env=env, stdin=subprocess.DEVNULL, stdout=log,
                              stderr=subprocess.STDOUT).returncode
    shutil.rmtree(home)
    return code


def build():
    for folder in (OBJ, REF):
        shutil.rmtree(folder, ignore_errors=True)
    DLL.unlink(missing_ok=True)
    OBJ.mkdir()
    references()
    for path in SRC.iterdir():
        crlf(OBJ / path.name, path.read_text('ascii').splitlines())
    if SDKIRQ:
        sdk_irq()
    crlf(OBJ / 'INC.CFG', [r'-IC:\;S:\SRC;P:\INC;B:\INCLUDE', '-nC:\\'])
    crlf(OBJ / 'BUILD.LNK', [r'P:\BC3\LIB\C0PHDLL +', 'RM +', *(['RMREG'] if SDKIRQ else ['RMREG +', 'RMIRQ']), 'SPERM.DLL', 'SPERM.MAP /m',
                             r'P:\BC3\LIB\PHAPI E:GALETL S:\DLIB\GALIMP S:\DLIB\GSBLIMP /Twd /s /n', 'SPERM.DEF'])
    compile_ = r'B:\BIN\BCC @S:\SRC\MAKDLL.CFG @INC.CFG '
    crlf(OBJ / 'RUN.BAT', ['@echo off', r'path B:\BIN;S:',
                           r'S:\BBSMSX SPERMMSG -o. > MSX.LOG', 'if not exist SPERMMSG.H goto end',
                           compile_ + 'RM.C > RM.LOG', 'if errorlevel 1 goto end',
                           compile_ + ('-DSDKIRQ ' if SDKIRQ else '') + 'RMREG.C > RMREG.LOG', 'if errorlevel 1 goto end',
                           r'B:\BIN\TASM RMIRQ.ASM; > RMIRQ.LOG', 'if errorlevel 1 goto end',
                           r'B:\BIN\TLINK @BUILD.LNK > TLINK.LOG', 'if errorlevel 1 goto end',
                           'echo ok > DONE', ':end'])
    code = dosbox('call RUN.BAT')
    for name in ('RM.LOG', 'RMREG.LOG', 'RMIRQ.LOG', 'TLINK.LOG'):
        if (OBJ / name).exists():
            for line in (OBJ / name).read_text('cp437').splitlines():
                if re.search(r'(Error|Fatal|Warning|Undefined|\*\*)', line):
                    print(line)
    if code or not (OBJ / 'DONE').exists():
        raise SystemExit(f'build failed (dosbox exit {code}); see {OBJ}')
    shutil.copyfile(OBJ / 'SPERM.DLL', DLL)


if __name__ == '__main__':
    check_inputs()
    build()
    sys.exit(subprocess.run([sys.executable, '-I', str(HERE / 'compare.py'), DLL.name]).returncode)
