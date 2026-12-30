; RMIRQ.ASM - Mask and unmask the interrupts of the master 8259.
;
; DosBlockIntr() and DosUnblockIntr() of the developer kit's PLSTUFF.C,
; where they are inline assembler.  Borland C++ 3.1 reads and writes
; ports through DX only, so C cannot give these instructions.

        .286p

PICMASK equ     21h                     ; mask register of the master 8259
ALLIRQS equ     0FFh                    ; every interrupt masked

RMREG_DATA segment word public 'FAR_DATA'
        extrn   _ownseg:word            ; RMREG.C's data: its first word
        extrn   _oldimsk:word           ;   and the interrupt mask
RMREG_DATA ends

RMREG_TEXT segment byte public 'CODE'
        assume  cs:RMREG_TEXT,ds:RMREG_DATA

; void DosBlockIntr(void): mask all interrupts, remember the mask
; Original address: 0002:0BD4
        public  _DosBlockIntr
_DosBlockIntr proc far
        push    ds
        mov     ax,seg _ownseg
        mov     ds,ax
        cli
        in      al,PICMASK
        mov     _oldimsk,ax
        mov     al,ALLIRQS
        out     PICMASK,al
        pop     ds
        ret
_DosBlockIntr endp

; void DosUnblockIntr(void): restore the mask
; Original address: 0002:0BE6
        public  _DosUnblockIntr
_DosUnblockIntr proc far
        push    ds
        mov     ax,seg _ownseg
        mov     ds,ax
        mov     ax,_oldimsk
        out     PICMASK,al
        sti
        pop     ds
        ret
_DosUnblockIntr endp

RMREG_TEXT ends
        end
