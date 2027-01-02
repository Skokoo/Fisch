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

#include "wowie.h"
#include "cursor.h"

si void swarglyph8(u64 * restrict dst4, u8 bits, u64 fg2, u64 bg2)
{
      gboot();
      const u64 *m = gmask[bits];
      dst4[0] = (bg2 & ~m[0]) | (fg2 & m[0]);
      dst4[1] = (bg2 & ~m[1]) | (fg2 & m[1]);
      dst4[2] = (bg2 & ~m[2]) | (fg2 & m[2]);
      dst4[3] = (bg2 & ~m[3]) | (fg2 & m[3]);
}

si u8 rtcread(u8 reg)
{
      outb(rtcidx, reg);
      return inb(rtcdata);
}

lc void gfxclocktick(void)
{
      if (unlikely(!vram && !gpucfg)) return;
      gboot();

      u64 now = rdtsc64();
      if (likely(now < nextrtctsc)) return;
      nextrtctsc = now + clkpollcy;

      if (rtcread(rtcstata) & rtcuip) return;

      u8 sec = rtcread(rtcsec);
      if (likely(sec == lastsec)) return;

      u8 min = rtcread(rtcmin), hr = rtcread(rtchr), regb = rtcread(rtcstatb);
      lastsec = sec;

      if (!(regb & rtcbin))
      {
            sec = ((sec >> 4) * 10u) + (sec & 0x0Fu);
            min = ((min >> 4) * 10u) + (min & 0x0Fu);
            hr  = (((hr & 0x70u) >> 4) * 10u) + (hr & 0x0Fu);
      }

      u8 gidx[clknchars] = {
            (u8)(hr / 10u), (u8)(hr % 10u), clkcolon,
            (u8)(min / 10u), (u8)(min % 10u), clkcolon,
            (u8)(sec / 10u), (u8)(sec % 10u)
      };

      int overlap = ((u32)(oldcurx + (s32)curw) < (clkx + (clknchars << 3) + curw)) &
                    ((u32)(oldcury + (s32)curh - (s32)clky) < (curh + 16u));
      if (unlikely(overlap)) cursor_hide_nofence();

      for (u32 ch = 0u; ch < clknchars; ch++)
      {
            if (gidx[ch] == prevgidx[ch]) continue;
            prevgidx[ch] = gidx[ch];

            const u64 (*gl)[4] = clklut[gidx[ch]];
            u32 gx = clkx + (ch << 3);

            for (u32 r = 0u; r < 8u; r++)
            {
                  u64 *brow = (u64 *)&backbuf[clky + r][gx];
                  u64 *vrow = (u64 *)&vram[(clky + r) * gfxw + gx];
                  u64 a = gl[r][0], b = gl[r][1], c = gl[r][2], e = gl[r][3];
                  brow[0] = a; brow[1] = b; brow[2] = c; brow[3] = e;
                  if (likely(vram != 0))
                        asmv("movntiq %[a],0(%[d]); movntiq %[b],8(%[d]); movntiq %[c],16(%[d]); movntiq %[e],24(%[d]);"
                             :: [d]"r"(vrow), [a]"r"(a), [b]"r"(b), [c]"r"(c), [e]"r"(e) : "memory");
            }
      }

      if (likely(gpucfg != 0)) gpuflushrect(clkx, clky, clknchars << 3, 8u);
      if (unlikely(overlap)) gfxcursorshow();
      else if (likely(vram != 0)) asmv("sfence" ::: "memory");
}

