# The Rumor Mill 1.1 for The Major BBS (DOS): HANDOFF (2026-12-23)

**Status: byte-identical only with `--sdk-irq`, which compiles ten lines of Galacticomm's inline assembler.**
The default build has no inline assembler and differs in 102 bytes, all of them relocation bookkeeping.

| Command | Output | Result |
|---|---|---|
| `python3 -I build.py --sdk-irq` | `SPERMSDK.DLL`, `obj-sdk/` | 16,533 bytes, `cmp -s` exit 0, SHA-256 `dcaeb9e5...fcb0679`, the original's |
| `python3 -I build.py` | `SPERM.DLL`, `obj/` | 16,533 bytes, `cmp -s` exit 1, SHA-256 `a49da009...35ba0eb` |

Each deletes `ref/` and its own output first, rebuilds, and runs `compare.py`. `tools/fdiff.py [-v] [--sdk-irq]` compares
function by function: 24 of 24 the same, at the same addresses, in both builds.

## Decision needed

`DosBlockIntr()` and `DosUnblockIntr()` (0002:0BD4, 0002:0BE6) use `in al,21h` and `out 21h,al`. Borland C++ 3.1 loads DX for
every port access, so no C source gives them. In the SDK's `PLSTUFF.C` they are inline assembler, and the author copied
them into this source file.

- **Default:** they are in `SRC/RMIRQ.ASM`. The instructions are the same, but the object is separate, so TLINK writes its two
  relocation records last instead of first, and marks them additive. That is 4 bytes in segment 2 and 98 in its relocation
  table. Sites and targets are the same, and the added value is 0, so the loaded image is the same.
- **`--sdk-irq`:** `build.py` takes the two functions, unchanged, from the kit's `PLSTUFF.C`, and `RMREG.C` includes them.
  `SRC/` still has no inline assembler, but the compiler's input does. If "zero inline assembler" covers that too, this build
  does not qualify.

Tried without success: `RMIRQ.ASM` in a segment of its own, linked first (TLINK then does not translate the calls to it).

## Reference

`The Rumor Mill 1.1 DOS.zip`, `SPERM.DLL` of 1994-09-07 15:14. The archive is only read.

## Toolchain

`build.py` checks the hash of every tool except the headers. All run in headless DOSBox Staging, from read-only mounts.

- Borland C++ 3.1 `BCC`, `TLINK` 5.1, `TASM` 3.1 (for `RMIRQ.ASM` only).
- The Major BBS 6.2x developer kit: headers, `BBSMSX` (makes `SPERMMSG.H`), `GALIMP`, `GSBLIMP`.
- Galacticomm's `GALETL.LIB`, from the Entertainment Edition 6.22 source kit (`research/entpack-620/ref/s622/INSTALLC`).
  Only `_TLCLST` (ordinal 37) is used.
- Phar Lap 286: the stock `BC3\LIB\C0PHDLL.OBJ` and `PHAPI.LIB`. No reconstructed start-up object is needed.
- Flags, the kit's unchanged `MAKDLL.CFG`: `-2 -P-c -d -mh! -h -Tt -O -DTSC_C -DPHARLAP -K -c -Ob -Oe -Os -k- -Ol -Op -g255`
  and its warning switches. No compiler warnings.
- Link: `C0PHDLL RM RMREG [RMIRQ]`, libraries `PHAPI GALETL GALIMP GSBLIMP`, `/m /Twd /s /n`, `SPERM.DEF`.

No post-link step.

## Source

- `RM.C` (12 functions; code segment 1, data 3): the module.
- `RMREG.C`, `RMREG.H` (10 functions; code segment 2, data 4): activation and test drive, with a copy of the Btrieve open
  routines of the kit's `PLBTVSTF.C`, because the data file has an owner name.
- `RMIRQ.ASM`: see above. `SPERM.DEF`: the released DLL has the teleconference's name and description, `GALETL`.

Names come from the export, the message file and the SDK where they exist there; the others are descriptive. Identical bytes
do not prove identical source.

Forms the match depends on:

- the uninitialised globals are in the reverse of their order in memory;
- `shwreg`: an empty `default` after the last case;
- `rumstt`: the first test of each search is negated, with the loop first and "found" in the `else`;
- `owner`: ten bytes, so the text has an explicit second terminator.

TLINK, not TASM, makes the `nop / push cs / call` sequences in segment 2.

## Found in the original, and kept

- `rumstt`, search by user-id: the "found" variable is not cleared first, as it is in the other two searches.
- The rumor commands work only for users whose substate in the teleconference is 1.
- `rumcmd` returns the first message number of the rumor, and the messages of a rumor must stay five apart.

## Before sharing

`RM.C` and `RMREG.C` hold the vendor's activation check and product number. `obj/`, `obj-sdk/` and `ref/` hold vendor files.
Keep this folder out of the clean-room repositories.

Not done: the DLL was not run on a BBS. Nothing outside this directory was changed, and nothing was committed.
