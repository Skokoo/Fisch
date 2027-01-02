
;    Copyright (C) 2026 Skokoo

;    This program is free software: you can redistribute it and/or modify
;    it under the terms of the GNU General Public License as published by
;    the Free Software Foundation, either version 3 of the License, or
;    (at your option) any later version.

;    This program is distributed in the hope that it will be useful,
;    but WITHOUT ANY WARRANTY; without even the implied warranty of
;    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
;    GNU General Public License for more details.

;    You should have received a copy of the GNU General Public License
;    along with this program.  If not, see <https://www.gnu.org/licenses/>.

bits 16
org 0x7C00

kaddr equ 0x100000
dma   equ 0x514

; creating a bootloader? yah, i’m interested.
start:
    cli
    xor ax, ax
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov sp, 0x7C00

    ; goodbye 1981, im not interested
    in al, 0x92
    or al, 2
    out 0x92, al

    mov edi, 0x1000
    mov cr3, edi
    xor eax, eax
    mov ecx, 2048
    rep stosd

    mov dword [0x1000], 0x2003
    mov dword [0x2000], 0x00000083
    mov dword [0x2008], 0x40000083
    mov dword [0x2010], 0x80000083
    mov dword [0x2018], 0xC0000083

    mov eax, 0x620
    mov cr4, eax

    mov ecx, 0xC0000080
    rdmsr
    or ah, 1
    wrmsr

    lgdt [gdtdesc]
    mov eax, 0x80000003
    mov cr0, eax
    jmp 0x08:lmode

bits 64
default rel
lmode:
    xor ax, ax
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov rsp, 0x90000

    xor eax, eax
    mov dx, dma
    out dx, eax
    lea eax, [dmadir]
    bswap eax
    add dx, 4
    out dx, eax

    mov ecx, [abs 0x8000]
    bswap ecx
    mov rsi, 0x8004
find:
    cmp dword [rsi + 8], 0x2F74706F
    je load
    add rsi, 64
    loop find
    hlt

load:
    lea rdi, [dmakern]
    mov ax, [rsi + 4]
    mov [rdi], ax
    mov eax, [rsi]
    mov [rdi + 4], eax

    mov eax, edi
    bswap eax
    out dx, eax

    mov al, 0x35
    out 0x70, al
    in al, 0x71
    movzx edx, al
    shl edx, 8
    mov al, 0x34
    out 0x70, al
    in al, 0x71
    mov dl, al
    shl edx, 6
    add edx, 15360

    mov rdi, 0x9000
    mov rax, 0x0000028000000001
    mov [rdi], rax
    mov [rdi + 8], edx

    mov eax, kaddr
    jmp rax

align 8
dmadir:
    dd 0x0A001900, 0x00080000, 0, 0x00800000
dmakern:
    dd 0x0A000000, 0, 0, 0x00001000

gdt:
    dq 0, 0x00209A0000000000
gdtdesc:
    dw 15
    dd gdt

times 510 - ($ - $$) db 0
dw 0xAA55

