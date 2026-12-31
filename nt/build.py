#!/usr/bin/env python3
"""Cross-platform Worldgroup 3.x NT build (SPERM.DLL) using Borland C++ 5.0 (BCC32 + TLINK32)."""
import os
import shutil
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
SRC = ROOT / 'SRC'
OBJ = HERE / 'obj'
OUT = HERE / 'out'
PREFIX = HERE / '.wine'

DEDOS = Path(os.environ.get('RETRO_WORKSPACE', '.')).resolve()
BC = Path(os.environ.get('BC5', DEDOS / 'research/nt-gsbl/toolchain/BC5'))
WG3_INC = Path(os.environ.get('WG3_INC', DEDOS / 'reconstructions/unified-mbbs-repos/global-chatter/nt/vendor/inc'))
SDK_LIB = Path(os.environ.get('WG3_LIB', DEDOS / 'research/elwynor-rebuilds/ezeglobs/build/nt-sdk'))

SOURCES = ['RM.C', 'RMREG.C']
DLL_NAME = 'SPERM.DLL'
DEF_FILE = HERE / 'SPERM.DEF'
CFLAGS = ['-c', '-3', '-Od', '-k-', '-a4', '-K', '-w-', '-DGCWINNT',
          '-DBTVFILE=DFAFILE', '-DMSGFILE=HMCVFILE',
          '-Dfar=', '-D_far=', '-D__far=', '-Dnear=', '-Dhuge=']


def win(path):
    return 'Z:' + str(Path(path).resolve()).replace('/', '\\')


def wine_env(tmpdir=None):
    env = dict(
        os.environ,
        DISPLAY='',
        SDL_VIDEODRIVER='dummy',
        SDL_AUDIODRIVER='dummy',
        WINEDEBUG='-all',
        WINEDLLOVERRIDES='winemenubuilder.exe=d;winedbg.exe=d',
        TZ='UTC',
        WINEPREFIX=str(PREFIX),
    )
    if tmpdir is not None:
        w = win(tmpdir)
        env['TMP'] = w
        env['TEMP'] = w
    return env


def ensure_prefix():
    PREFIX.mkdir(parents=True, exist_ok=True)
    if not (PREFIX / 'system.reg').exists():
        res = subprocess.run(
            ['wineboot', '-u'],
            cwd=HERE,
            env=wine_env(),
            text=True,
            errors='replace',
            stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT,
            timeout=120,
        )
        if res.returncode:
            raise RuntimeError(f'wineboot failed:\n{res.stdout[-1200:]}')


def run_bcc32(src_paths, inc_dirs):
    rsp = OBJ / 'BCC32.RSP'
    rsp.write_text(
        ' '.join(CFLAGS)
        + ' -I' + ';'.join(map(win, inc_dirs))
        + ' -n' + win(OBJ) + '\n'
        + '\n'.join(win(s) for s in src_paths) + '\n'
    )
    res = subprocess.run(
        ['wine', str(BC / 'BIN/BCC32.EXE'), '@' + win(rsp)],
        cwd=OBJ,
        env=wine_env(OBJ),
        text=True,
        errors='replace',
        stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT,
        timeout=300,
    )
    (OBJ / 'BCC32.LOG').write_text(res.stdout)
    if res.returncode or 'Error ' in res.stdout:
        errors = [ln for ln in res.stdout.splitlines() if ln.startswith('Error')]
        raise RuntimeError(f'BCC32 failed ({len(errors)} errors):\n' + '\n'.join(errors[:40]) + '\n' + res.stdout[-1500:])
    print(f'BCC32 exit 0 ({len(src_paths)} sources)')


def run_tlink32(objs, libs, out_dll):
    rsp = OBJ / 'LINK.RSP'
    rsp.write_text(
        '-V3.10 -Tpd -ap -m -s -L' + win(BC / 'LIB') + ' '
        + '+'.join(map(win, objs)) + ','
        + win(out_dll) + ','
        + win(OUT / (Path(DLL_NAME).stem + '.MAP')) + ','
        + '+'.join(map(win, libs)) + ','
        + win(DEF_FILE) + '\n'
    )
    res = subprocess.run(
        ['wine', str(BC / 'BIN/TLINK32.EXE'), '@' + win(rsp)],
        cwd=HERE,
        env=wine_env(OBJ),
        text=True,
        errors='replace',
        stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT,
        timeout=180,
    )
    (OBJ / 'TLINK32.LOG').write_text(res.stdout)
    if res.returncode or not out_dll.exists():
        raise RuntimeError(f'TLINK32 failed (exit {res.returncode}):\n{res.stdout[-3000:]}')
    print(f'TLINK32 exit 0 (warnings: {res.stdout.count("Warning:")})')


def main():
    for d in (OBJ, OUT):
        if d.exists():
            shutil.rmtree(d)
        d.mkdir(parents=True)
    ensure_prefix()

    inc_dirs = [HERE, SRC, WG3_INC, BC / 'INCLUDE']
    src_paths = [SRC / s for s in SOURCES] + [HERE / 'wg3_compat.c']
    run_bcc32(src_paths, inc_dirs)

    libs = [
        BC / 'LIB/CW32MTI.LIB',
        BC / 'LIB/IMPORT32.LIB',
        SDK_LIB / 'wgserver.lib',
        SDK_LIB / 'galgsbl.lib',
        SDK_LIB / 'galme.lib',
    ]
    objs = (
        [BC / 'LIB/C0D32.OBJ']
        + [OBJ / (Path(s).stem + '.obj') for s in SOURCES]
        + [OBJ / 'wg3_compat.obj']
    )
    out_dll = OUT / DLL_NAME
    run_tlink32(objs, libs, out_dll)
    print(f'BUILT NT DLL: {out_dll} ({out_dll.stat().st_size} bytes)')
    return 0


if __name__ == '__main__':
    sys.exit(main())
