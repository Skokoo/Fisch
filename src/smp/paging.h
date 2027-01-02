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

lc u64 smpextrapdpt[4][512] align(4096);
lc u64 smpextrapd[8][512] align(4096);
lc u32 smppdptused = 0;
lc u32 smppdused = 0;

lc void smpmap2mb(u64 physaddr, u64 flags)
{
      u64 cr3;
      __asm__ volatile("mov %%cr3, %0" : "=r"(cr3));
      u64 *pml4 = (u64 *)(uptr)(cr3 & pagemask4k);

      u64 pml4i = (physaddr >> 39) & 0x1FFu;
      u64 pdpti = (physaddr >> 30) & 0x1FFu;
      u64 pdi   = (physaddr >> 21) & 0x1FFu;

      if (!(pml4[pml4i] & 1ull))
      {
            if (smppdptused >= 4u) return;
            u64 *newpdpt = smpextrapdpt[smppdptused++];
            memset32(newpdpt, 0, 1024u);
            pml4[pml4i] = ((u64)(uptr)newpdpt) | 0x03ull;
      }
      u64 *pdpt = (u64 *)(uptr)(pml4[pml4i] & pagemask4k);

      if (!(pdpt[pdpti] & 1ull))
      {
            if (smppdused >= 8u) return;
            u64 *newpd = smpextrapd[smppdused++];
            memset32(newpd, 0, 1024u);
            pdpt[pdpti] = ((u64)(uptr)newpd) | 0x03ull;
      }
      else if (pdpt[pdpti] & (1ull << 7))
      {
            return;
      }

      u64 *pd = (u64 *)(uptr)(pdpt[pdpti] & pagemask4k);
      pd[pdi] = (physaddr & pagemask2m) | 0x83ull | flags;

      __asm__ volatile("mov %0, %%cr3" :: "r"(cr3) : "memory");
}
