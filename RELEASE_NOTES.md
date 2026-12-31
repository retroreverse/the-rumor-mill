# Release Notes — The Rumor Mill (`SPERM.DLL`) — Worldgroup 3.x NT Port

## What's Fixed / New in This Release

- **New Worldgroup 3.x NT Port:** Added native 32-bit Worldgroup 3.x NT build (`SPERM.DLL`, 16,384 bytes) compiled with Borland C++ 5.0 (`BCC32` + `TLINK32`, exporting `_init__sperm`) and freshly compiled `SPERMMSG.MCV` message catalog.
- **Worldgroup 3.x Teleconference (`GALTELE.DLL`) Integration:** Updated teleconference talking state (`TLCTALK = -2`, matching `GALTELE.DLL`'s `TLC_STT_INTLC`) and replaced legacy `GALETL.DLL` `tlclst`/`ptrtile` direct memory access with runtime dynamic resolution of `GALTELE.DLL`'s C API (`_tlcChannelGetFirst`, `_tlcChannelGetNext`, `_tlcUserInChannel`) in `nt/wg3_compat.c` (with graceful same-module fallback).
- **256-Channel Safety:** Replaced direct `user[othusn]` indexing with `usroff(othusn)` and `uacoff()` under `#ifdef GCWINNT`, and replaced Phar Lap `pltile()`/`MK_FP()` selector allocation with flat 32-bit `alcmem()` allocation.
- **Btrieve / DFA Record Compatibility:** Preserved exact packed `SPERM.DAT` Btrieve record layout (`struct rumor` = 399 bytes, with 16-bit `short date` at `+0x3C` matching Key 2's 2-byte integer key and `short time` at `+0x3E`) via `#pragma pack(push, 1)` and a compile-time size assertion under `#ifdef GCWINNT`. Replaced Phar Lap real-mode `INT 7Bh` Btrieve owner-open in `SRC/RMREG.C` with `dfaOpen(filnam, reclen, actcode)` and mapped legacy Btrieve calls (`setbtv`/`rstbtv`/`clsbtv`/`insbtv`/`updbtv`/`delbtv`/`cntrbtv`/`qeqbtv`/`qnxbtv`/`gcrbtv`/`acqbtv`/`alobtv`) to Worldgroup 3.x DFA APIs in `nt/wg3_compat.c`.
- **Unified Single-Source Tree:** All NT changes are guarded by `#ifdef GCWINNT` in `SRC/RM.C` and `SRC/RMREG.C`; the DOS build remains 100% byte-identical (`cmp -s` exit 0 against original `SPERM.DLL`, 16,533 bytes, with `--sdk-irq`).

## Built-vs-Copied Asset Manifest (`the-rumor-mill-nt-port-nt.zip`)

| File | Source | Description |
|---|---|---|
| `SPERM.DLL` | **Built from source** | Worldgroup 3.x NT 32-bit PE DLL (`BCC32` 5.0 + `TLINK32`, exports `_init__sperm`) |
| `SPERMMSG.MCV` | **Built from `SPERMMSG.MSG`** | Compiled Worldgroup 3.x NT message catalog (via `WGSMSX.EXE`) |
| `SPERMMSG.MSG` | Copied from original v1.1 archive (`The Rumor Mill 1.1 DOS.zip`) | Editable message & rumor command configuration source |
| `SPERM.MDF` | Copied from original v1.1 archive (`The Rumor Mill 1.1 DOS.zip`) | Module Definition File (`Requires: GALETL`, satisfied by `GALTELE.MDF`) |
| `SPERM.DAT` | Copied from original v1.1 archive (`The Rumor Mill 1.1 DOS.zip`) | Virgin Btrieve database (400-byte records, 3 keys) |
| `SPERM.NEW` | Copied from original v1.1 archive (`The Rumor Mill 1.1 DOS.zip`) | Virgin backup Btrieve database template |
| `SPERMSYS.DOC` | Copied from original v1.1 archive (`The Rumor Mill 1.1 DOS.zip`) | Original Starphire Technologies Group v1.1 sysop documentation |
| `FILE_ID.DIZ` | Copied from original v1.1 archive (`The Rumor Mill 1.1 DOS.zip`) | Original archive description |
| `RELEASE_NOTES.md` | **Authored for this release** | Port changelog, manifest, and sysop installation instructions |

## Sysop Installation

1. Back up your existing `SPERM.DLL`, `SPERMMSG.MSG`/`SPERMMSG.MCV`, and `SPERM.DAT` files (if upgrading).
2. Unzip `the-rumor-mill-nt-port-nt.zip` into your Worldgroup 3.x NT server directory (e.g., `C:\WGSERV`).
3. Ensure Worldgroup Teleconference (`GALTELE`) is installed and enabled (`GALTELE.MDF` satisfies `Requires: GALETL`).
4. Run Worldgroup Configuration (`CNF`) to review `SPERMMSG` options (`REGNUM`, `RMKEY`, `MAXDAYS`, `TELCON`, and rumor commands `RUMOR1`–`RUMOR5`), add The Rumor Mill to your menu tree if desired, and restart the BBS.
5. To reproduce the original unmodified DOS shipping binary, run `python3 orig_build.py --sdk-irq` or check out the frozen `byte-exact` tag in this Git repository.
