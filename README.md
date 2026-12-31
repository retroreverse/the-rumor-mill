# The Rumor Mill (`SPERM.DLL`)

Unified MajorBBS / Worldgroup source repository (DOS + NT + support utilities).

## Status Summary

| Field | Value |
|---|---|
| **Module / Game** | The Rumor Mill |
| **DLL / Binary ID(s)** | `SPERM.DLL` |
| **Version(s)** | 1.1 |
| **DOS Platform** | Yes (BC++ 3.1 NE16) |
| **NT Platform** | Yes (BC++ 5.0 PE32, `nt/`) |
| **DOS Byte-Exact** | Whole-DLL Exact (with `--sdk-irq`; 102B reloc diff without) |
| **NT Byte-Exact** | Source Port (no original NT binary existed) |
| **Humanization** | Full |
| **Source Unification** | Unified DOS + NT single-source tree (`#ifdef GCWINNT`) |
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

## Preservation & Rights Disclaimer

I claim **no ownership, copyright, or rights of any kind** over this software or this reconstructed source code. All rights remain with the original author(s) and rights holder(s).

This full decompilation is shared solely for historical preservation, education, bug fixing, and keeping decades-old software running on modern systems where the original source code is no longer publicly available. With modern LLMs, anyone can already decompile legacy binaries like this on their own—by sharing the finished reconstruction, I hope to save others from repeating the exact same compute-heavy experiments, wasting time, money, and electricity, and driving up power and GPU prices for everyone else.

- **If you are the original rights holder and lost your source code:** You are completely free to take this reconstruction and make it your own.
- **If you are the original rights holder and do not want this code hosted here:** Please contact me and I will gladly remove the reconstructed source code right away. If removed, I will replace it with a deterministic decompiler and script pipeline so that anyone who already owns an original binary can regenerate the code locally without needing an LLM—avoiding the wasted power, money, time, and hardware/energy cost of repeating the work.
