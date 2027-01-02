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

#include "apic.h"

lc u8 apicids[maxcores];
lc u32 cpucount = 0;

lc int checksumok(const u8 *p, u32 len)
{
      u8 s = 0;
      for (u32 i = 0; i < len; i++) s += p[i];
      return s == 0;
}

lc void parsemadt(uptr hdr)
{
      u32 tlen = *(u32 *)(hdr + 4);
      if (*(u32 *)hdr == madtsig && checksumok((u8 *)hdr, tlen))
      {
            apicbase     = *(u32 *)(hdr + 36);
            apiceoiptr   = (volatile u32 *)(uptr)(apicbase + apiceoioff);
            apictinitptr = (volatile u32 *)(uptr)(apicbase + apictinitoff);
            u8 *p = (u8 *)(hdr + 44), *end = (u8 *)(hdr + tlen);
            while (p < end && p[1] >= 2)
            {
                  if (p[0] == 0 && cpucount < maxcores && (p[4] & 1u))
                        apicids[cpucount++] = p[3];
                  p += p[1];
            }
      }
}

lc void findcpus(void)
{
      u8 *rsdp = (u8 *)0;
      for (uptr a = rsdpscanstart; a < rsdpscanend; a += 16)
      {
            if (*(u32 *)a == rsdpsiglo && *(u32 *)(a + 4) == rsdpsighi && checksumok((u8 *)a, 20))
            {
                  rsdp = (u8 *)a;
                  break;
            }
      }
      if (!rsdp)
      {
            apicids[0] = 0;
            cpucount = 1;
            return;
      }

      if (rsdp[15] >= 2 && checksumok(rsdp, 36))
            scansdt(u64, *(u64 *)(rsdp + 24), 3);
      else
            scansdt(u32, *(u32 *)(rsdp + 16), 2);

      if (cpucount == 0)
      {
            apicids[0] = 0;
            cpucount = 1;
      }
}

