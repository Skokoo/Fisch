bits 64
section .text.entry
extern kernel_main

global _start
_start:
    call kernel_main
.halt:
    hlt
    jmp .halt
