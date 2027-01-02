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

struct gdtentry
{
      u16 limitlo, baselo;
      u8 basemid, access, gran, basehi;
} packed;

struct gdtptr
{
      u16 limit;
      u64 base;
} packed;

struct idtentry
{
      u16 offsetlo, selector;
      u8 ist, type;
      u16 offsetmid;
      u32 offsethi, zero;
} packed;

struct idtptr
{
      u16 limit;
      u64 base;
} packed;

lc struct gdtentry gdt[3] align(16);
lc struct gdtptr gp;
lc struct idtentry idt[256] align(16);
lc struct idtptr idtp;

lc void gdtinit(void)
{
      gdt[0] = (struct gdtentry){0, 0, 0, 0, 0, 0};
      gdt[1] = (struct gdtentry){0xFFFF, 0, 0, 0x9A, 0x20, 0};
      gdt[2] = (struct gdtentry){0xFFFF, 0, 0, 0x92, 0x00, 0};
      gp.limit = sizeof(gdt) - 1;
      gp.base = (u64)(uptr)gdt;

      __asm__ volatile(
            "lgdt %0\n"
            "pushq $0x08\n"
            "leaq 1f(%%rip), %%rax\n"
            "pushq %%rax\n"
            "lretq\n"
            "1: mov $0x10, %%ax\n"
            "mov %%ax, %%ds; mov %%ax, %%es; mov %%ax, %%fs; mov %%ax, %%gs; mov %%ax, %%ss\n"
            :: "m"(gp) : "rax", "memory"
      );
}

lc void idtset(u8 num, u64 handler)
{
      idt[num] = (struct idtentry){
            .offsetlo  = (u16)(handler & 0xFFFFu),
            .selector  = 0x08,
            .type      = 0x8E,
            .offsetmid = (u16)((handler >> 16) & 0xFFFFu),
            .offsethi  = (u32)((handler >> 32) & 0xFFFFFFFFu),
      };
}

extern void irqtimerstub(void);
extern void isrignorestub(void);

__asm__(
      ".global isrignorestub\n isrignorestub: iretq\n"
      ".global irqtimerstub\n  irqtimerstub:\n"
      regsfwd(pushr)
      "movq %rsp, %rdi; call schedtick; movq %rax, %rsp;"
      regsrev(popr)
      "iretq\n"
);

lc void idtinit(void)
{
      outb(0x21, 0xFF);
      outb(0xA1, 0xFF);
      for (u32 i = 0; i < 256u; i++) idtset((u8)i, (u64)(uptr)isrignorestub);
      idtset(32, (u64)(uptr)irqtimerstub);

      idtp.limit = sizeof(idt) - 1;
      idtp.base = (u64)(uptr)idt;
      __asm__ volatile("lidt %0" :: "m"(idtp));
}

