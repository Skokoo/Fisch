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

#include "state.h"

si u64 rdtsc64(void)
{
      u32 lo, hi;
      asmv("rdtsc" : "=a"(lo), "=d"(hi));
      return ((u64)hi << 32) | (u64)lo;
}

si u64 pack2px(u32 c)
{
      return ((u64)c << 32) | (u64)c;
}

si void vbe(u16 idx, u16 val)
{
      outw(vbeioport, idx);
      outw(vbedataport, val);
}

si s32 clampi(s32 v, s32 lo, s32 hi)
{
      v -= lo;
      v &= ~(v >> 31);
      v += lo;
      s32 d = hi - v;
      v += d & (d >> 31);
      return v;
}

si u32 swarblend(u32 dst, u32 src, u32 alpha)
{
      u32 ia = 256u - alpha;
      u32 rb = (((dst & swarrb32) * ia) + ((src & swarrb32) * alpha)) >> 8;
      u32 ag = (((dst & swarag32) * ia) + ((src & swarag32) * alpha)) >> 8;
      return (rb & swarrb32) | (ag & swarag32);
}
/* mixes transparent colors for 2 pixels at the exact same time :D */
si u64 swarblend2(u64 dst2, u64 src2, u64 alpha)
{
      u64 ia = 256ull - alpha;
      u64 rb = (((dst2 & swarrb64) * ia) + ((src2 & swarrb64) * alpha)) >> 8;
      u64 g  = (((dst2 & swarg64)  * ia) + ((src2 & swarg64)  * alpha)) >> 8;
      return (rb & swarrb64) | (g & swarg64);
}

si void repmov64(void *dst, const void *src, u64 qwords)
{
      asmv("rep movsq" : "+D"(dst), "+S"(src), "+c"(qwords) :: "memory");
}

si void repsto64(void *dst, u64 val, u64 qwords)
{
      asmv("rep stosq" : "+D"(dst), "+c"(qwords) : "a"(val) : "memory");
}

si void gboot(void)
{
      if (likely(gbooted)) return;
      gbooted = 1u;

      for (u32 y = 0u; y < gfxh; y++)
      {
            u32 r = 9u  + (u32)(((u64)(y * 14u) * wallrcp768) >> 32);
            u32 g = 13u + (u32)(((u64)(y * 20u) * wallrcp768) >> 32);
            u32 b = 24u + (u32)(((u64)(y * 38u) * wallrcp768) >> 32);
            wallscan[y] = pack2px((r << 16) | (g << 8) | b);
      }

      u64 fg2 = pack2px(clkfg), bg2 = pack2px(clkbg);
      for (u32 b = 0u; b < 256u; b++)
            for (u32 q = 0u; q < 4u; q++)
                  gmask[b][q] = (((b >> (q << 1)) & 1u) ? 0xFFFFFFFFULL : 0ULL) |
                                (((b >> ((q << 1) + 1u)) & 1u) ? 0xFFFFFFFF00000000ULL : 0ULL);

      for (u32 c = 0u; c < clkglyphs; c++)
      {
            u64 gl = clkfont[c];
            for (u32 r = 0u; r < 8u; r++)
            {
                  u8 bits = (u8)(gl >> (r << 3));
                  for (u32 q = 0u; q < 4u; q++)
                  {
                        u64 m = gmask[bits][q];
                        clklut[c][r][q] = (bg2 & ~m) | (fg2 & m);
                  }
            }
      }
}
