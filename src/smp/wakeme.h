/*
    Copyright (C) 2026 Skokoo

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.

    This program is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with this program.  If not, see <https://www.gnu.org/licenses/>.
*/

#pragma once

/*
    cpu thing, wake wake core
*/

#ifndef trampaddr
#define trampaddr 0x8000
#endif

#undef taddr
#define taddr(sym) "(" #sym " - wakeme)"

extern u8 wakemeend[];

/* so hyper "sugoi" code */
__attribute__((naked, used))
static void wakeme(void)
{
      __asm__ volatile(
            ".code16\n"
            "    cli\n"
            "    cld\n"
            "    mov %cs, %ax\n"
            "    mov %ax, %ds\n"
            "    mov $0x20, %eax\n"
            "    mov %eax, %cr4\n"
            "    movl " taddr(apdatapml4) ", %eax\n"
            "    mov %eax, %cr3\n"
            "    mov $0xC0000080, %ecx\n"
            "    xor %edx, %edx\n"
            "    mov $0x100, %eax\n"
            "    wrmsr\n"
            "    lgdt " taddr(apgdt) "\n"
            "    mov $0x80000001, %eax\n"
            "    mov %eax, %cr0\n"
            "    .byte 0x66, 0xEA\n"
            "    .long (0x8000 + (aplm64 - wakeme))\n"
            "    .word 0x08\n"
            ".code64\n"
            "aplm64:\n"
            "    xor %eax, %eax\n"
            "    mov %ax, %ss\n"
            "    mov %ax, %ds\n"
            "    mov %ax, %es\n"
            "    movabs $0x5E2D586BB37C8425, %rax\n"
            "    xorq apdatamagic(%rip), %rax\n"
            "    shlq $48, %rax\n"
            "    mov $1, %ecx\n"
            "    lock xaddl %ecx, apdataslot(%rip)\n"
            "    movq apdatastacks(%rip), %rdi\n"
            "    shlq $12, %rcx\n"
            "    leaq 4096(%rdi, %rcx), %rsp\n"
            "    orq %rax, %rsp\n"
            "    jmp *apdataentry(%rip)\n"
            "apgdt:\n"
            "    .word 15\n"
            "    .long (0x8000 + (apgdt - wakeme))\n"
            "    .word 0\n"
            "    .quad 0x00209A0000000000\n"
            "apdatamagic:  .quad 0\n"
            "apdataslot:   .long 0\n"
            "apdatapml4:   .long 0\n"
            "apdatastacks: .quad 0\n"
            "apdataentry:  .quad 0\n"
            ".global wakemeend\n"
            "wakemeend:\n"
      );
}
