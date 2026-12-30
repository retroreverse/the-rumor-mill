@echo off
path B:\BIN;S:
S:\BBSMSX SPERMMSG -o. > MSX.LOG
if not exist SPERMMSG.H goto end
B:\BIN\BCC @S:\SRC\MAKDLL.CFG @INC.CFG RM.C > RM.LOG
if errorlevel 1 goto end
B:\BIN\BCC @S:\SRC\MAKDLL.CFG @INC.CFG -DSDKIRQ RMREG.C > RMREG.LOG
if errorlevel 1 goto end
B:\BIN\TASM RMIRQ.ASM; > RMIRQ.LOG
if errorlevel 1 goto end
B:\BIN\TLINK @BUILD.LNK > TLINK.LOG
if errorlevel 1 goto end
echo ok > DONE
:end
