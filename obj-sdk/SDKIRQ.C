void
DosBlockIntr(void)            /* Block all interrupts at 8259              */
{
asm  cli
asm  in   al,0x21
asm  mov  oldimsk,ax
asm  mov  al,0xFF
asm  out  0x21,al
}

void
DosUnblockIntr(void)          /* Unblock all interrupts at 8259            */
{
asm  mov  ax,oldimsk
asm  out  0x21,al
asm  sti
}
