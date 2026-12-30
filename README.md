# The Rumor Mill (`SPERM.DLL`)

Unified MajorBBS / Worldgroup source repository (DOS + NT + support utilities).

## Status Summary

| Field | Value |
|---|---|
| **Module / Game** | The Rumor Mill |
| **DLL / Binary ID(s)** | `SPERM.DLL` |
| **Version(s)** | 1.1 |
| **DOS Platform** | Yes (BC++ 3.1 NE16) |
| **NT Platform** | No |
| **DOS Byte-Exact** | Whole-DLL Exact (with `--sdk-irq`; 102B reloc diff without) |
| **NT Byte-Exact** | N/A |
| **Humanization** | Full |
| **Source Unification** | Single-platform clean repository |
| **Support Utilities** | None |

## Follow-Up Sweep Notes

- Byte-exact requires `--sdk-irq` (10 lines of Galacticomm inline asm); default build differs by 102 bytes of relocation bookkeeping.

## Build & Verification

```bash
python3 build.py                 # build & verify all targets (DOS, NT, utils)
python3 build.py --target dos    # DOS only (or BUILD_TARGET=dos)
python3 build.py --target nt     # NT only  (or BUILD_TARGET=nt)
python3 build.py --target utils  # support utilities only
```

Original per-target handoff and recovery notes are preserved in `dos/`, `nt/`, `utils/`, or `docs/`.

## Known Original Bugs & DOS/NT Divergences (For Future Light-Patch Pass)

> Kept verbatim in this repository to preserve byte-exactness (`cmp -s` exit 0). Planned for cleanup in a future light-patch branch.

- **DOS→NT uppercase type macros / search-and-replace artifacts:** Uses `INT, ULONG` (often from lazy DOS 16-bit `int`/`long` → NT Win32 search-and-replace porting).

