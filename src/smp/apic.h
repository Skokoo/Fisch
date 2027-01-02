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

lc volatile u64 apicbase = apicdefbase;
lc volatile u32 *apiceoiptr   = (volatile u32 *)(apicdefbase + apiceoioff);
lc volatile u32 *apictinitptr = (volatile u32 *)(apicdefbase + apictinitoff);

si u32 apicread(u32 reg)
{
      return *(volatile u32 *)(uptr)(apicbase + reg);
}

si void apicwrite(u32 reg, u32 val)
{
      *(volatile u32 *)(uptr)(apicbase + reg) = val;
}

lc void apicon(void)
{
      u32 lo, hi;
      __asm__ volatile("rdmsr" : "=a"(lo), "=d"(hi) : "c"(msrapicbase));
      lo |= (1u << 11);
      __asm__ volatile("wrmsr" :: "a"(lo), "d"(hi), "c"(msrapicbase));
      apicwrite(apictpr, 0x00u);
      apicwrite(apicsvr, 0x1FFu);
}

lc void apictimer(u32 count)
{
      *apiceoiptr = 0;
      apicwrite(apictimerdiv, 0x03u);
      apicwrite(apictimerreg, 0x00020020u);
      *apictinitptr = count;
}

lc void pitdelay(u32 ms)
{
      while (ms--)
      {
            outb(0x61, (inb(0x61) & 0xFD) | 1);
            outb(0x43, 0xB2);
            outb(0x42, 0xA9);
            outb(0x42, 0x04);
            while (!(inb(0x61) & 0x20)) cpupause();
      }
}

