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

/* splits the screen into 32x32 tiles and marks which ones changed so we dont redraw the whole screen */
si void gfxdirtyrect(u32 x, u32 y, u32 w, u32 h)
{
      if (unlikely(!w || !h || x >= gfxw || y >= gfxh)) return;
      u32 x1 = (x + w - 1u) < gfxw ? (x + w - 1u) : (gfxw - 1u);
      u32 y1 = (y + h - 1u) < gfxh ? (y + h - 1u) : (gfxh - 1u);

      u32 tx0 = x >> tileshift, tx1 = x1 >> tileshift;
      u32 ty0 = y >> tileshift, ty1 = y1 >> tileshift;

      u32 span = tx1 - tx0 + 1u;
      u32 rowbits = (span == tilecols) ? 0xFFFFFFFFu : (((1u << span) - 1u) << tx0);

      for (u32 ty = ty0; ty <= ty1; ty++)
      {
            u32 bitoff = ty << tileshift;
            aor(&dirtymask[bitoff >> 6], (u64)rowbits << (bitoff & 63u), RELEASE);
      }
}

si void gfxspan64(u32 * restrict dst, u64 c2, u32 npx)
{
      repsto64(dst, c2, npx >> 1);
      if (npx & 1u) dst[npx - 1u] = (u32)c2;
}

lc void gfxrect(u32 x, u32 y, u32 w, u32 h, u32 color)
{
      if (unlikely(x >= gfxw || y >= gfxh || !w || !h)) return;
      if (x + w > gfxw) w = gfxw - x;
      if (y + h > gfxh) h = gfxh - y;

      u64 c2 = pack2px(color);
      u32 *row = &backbuf[y][x];
      for (u32 r = 0u; r < h; r++, row += gfxw)
            gfxspan64(row, c2, w);

      gfxdirtyrect(x, y, w, h);
}

lc void gfxglass(u32 x, u32 y, u32 w, u32 h, u32 tint, u32 alpha, u32 topglow)
{
      if (unlikely(x >= gfxw || y >= gfxh || !w || !h)) return;
      if (x + w > gfxw) w = gfxw - x;
      if (y + h > gfxh) h = gfxh - y;

      u64 tint2 = pack2px(tint), a64 = (u64)alpha;
      u32 pairs = w >> 1, rem = w & 1u;

      for (u32 row = y; row < y + h; row++)
      {
            u64 * restrict p2 = (u64 *)&backbuf[row][x];
            u32 i = 0u;
            for (; (i + 8u) <= pairs; i += 8u)
            {
                  p2[i]     = swarblend2(p2[i],     tint2, a64);
                  p2[i + 1] = swarblend2(p2[i + 1], tint2, a64);
                  p2[i + 2] = swarblend2(p2[i + 2], tint2, a64);
                  p2[i + 3] = swarblend2(p2[i + 3], tint2, a64);
                  p2[i + 4] = swarblend2(p2[i + 4], tint2, a64);
                  p2[i + 5] = swarblend2(p2[i + 5], tint2, a64);
                  p2[i + 6] = swarblend2(p2[i + 6], tint2, a64);
                  p2[i + 7] = swarblend2(p2[i + 7], tint2, a64);
            }
            for (; i < pairs; i++) p2[i] = swarblend2(p2[i], tint2, a64);
            if (rem) backbuf[row][x + w - 1u] = swarblend(backbuf[row][x + w - 1u], tint, alpha);
      }

      gfxspan64(&backbuf[y][x], pack2px(topglow), w);
      gfxdirtyrect(x, y, w, h);
}

/* takes a snapshot of wallpaper + THE FISCH + ah ysh. future redraws thing. */
lc void gfxwallpaper(void)
{
      gboot();
      if (likely(hasbase))
      {
            repmov64(backbuf, basebuf, (gfxw * gfxh) >> 1);
            gfxdirtyrect(0u, 0u, gfxw, gfxh);
            return;
      }
      for (u32 y = 0u; y < gfxh; y++)
            repsto64(&backbuf[y][0], wallscan[y], gfxw >> 1);
      gfxdirtyrect(0u, 0u, gfxw, gfxh);
}

/* calculates the fish curves only once and saves them as short horizontal lines */
si void compilefish(u32 cx, u32 cy, u32 alpha)
{
      if (likely(fishcnt && fishcx == cx && fishcy == cy && fishal == alpha)) return;
      fishcx = cx; fishcy = cy; fishal = alpha; fishcnt = 0u;

      s32 x0 = (s32)cx - fishlx, x1 = (s32)cx + fishrx;

      for (s32 py = (s32)cy - fishry; py <= (s32)cy + fishry; py++)
      {
            if (py < 0 || py >= (s32)gfxh) continue;
            s32 dy = py - (s32)cy, sm = dy >> 31;
            u32 ay = (u32)((dy ^ sm) - sm), y2 = ay * ay;
            u32 off = (u32)py * gfxw;

            u32 runidx = 0u, runlen = 0u, runa = 0u;

            for (s32 px = x0; px <= x1; px++)
            {
                  u32 a = 0u;
                  if (px >= 0 && px < (s32)gfxw)
                  {
                        s32 dx = px - (s32)cx;
                        if (dx >= -130 && dx <= 106)
                        {
                              u32 t = (u32)(dx + 130);
                              u32 lim2 = (u32)(((u64)(t * t * (236u - t)) * fishrcp650) >> 32);
                              if (y2 <= lim2)
                              {
                                    s32 ex = dx - 56, ey = dy + 12;
                                    if ((ex * ex + ey * ey) > 56)
                                    {
                                          u32 diff = lim2 - y2;
                                          a = (diff < 110u) ? (u32)(((u64)(alpha * diff) * fishrcp110) >> 32) : alpha;
                                    }
                              }
                        }

                        if (dx >= -186 && dx <= -116)
                        {
                              u32 tx = (u32)(-116 - dx);
                              u32 outy = 6u + (u32)(((u64)(tx * 48u) * fishrcp70) >> 32);
                              u32 inny = (tx > 26u) ? (u32)(((u64)((tx - 26u) * 34u) * fishrcp44) >> 32) : 0u;
                              if (ay <= outy && ay >= inny)
                              {
                                    u32 e0 = outy - ay, e1 = ay - inny;
                                    u32 m = (e0 < e1) ? e0 : e1;
                                    u32 ta = (m < 2u) ? (alpha >> 1) : alpha;
                                    if (ta > a) a = ta;
                              }
                        }
                  }

                  if (a == runa && runlen > 0u)
                  {
                        runlen++;
                  }
                  else
                  {
                        if (runa && runlen && fishcnt < fishmaxrun)
                              fishrun[fishcnt++] = ((u64)runidx << 32) | ((u64)runlen << 8) | (u64)runa;
                        runidx = off + (u32)px;
                        runlen = (a > 0u) ? 1u : 0u;
                        runa   = a;
                  }
            }
            if (runa && runlen && fishcnt < fishmaxrun)
                  fishrun[fishcnt++] = ((u64)runidx << 32) | ((u64)runlen << 8) | (u64)runa;
      }
}

lc void gfxfish(u32 cx, u32 cy, u32 tint, u32 alpha)
{
      if (likely(hasbase && cx == (gfxw >> 1) && cy == (tbary >> 1))) return;
      compilefish(cx, cy, alpha);
      u32 * restrict fb = &backbuf[0][0];
      u64 tint2 = pack2px(tint);

      for (u32 i = 0u, n = fishcnt; i < n; i++)
      {
            u64 pk  = fishrun[i];
            u32 idx = (u32)(pk >> 32);
            u32 len = (u32)(pk >> 8) & 0xFFFFu;
            u32 a   = (u32)pk & 0xFFu;
            u32 *p  = &fb[idx];

            if ((idx & 1u) && len) { *p = swarblend(*p, tint, a); p++; len--; }
            u64 *p2 = (u64 *)p;
            u32 q = len >> 1;
            for (u32 k = 0u; k < q; k++) p2[k] = swarblend2(p2[k], tint2, (u64)a);
            if (len & 1u) p[len - 1u] = swarblend(p[len - 1u], tint, a);
      }
      gfxdirtyrect(cx - (u32)fishlx, cy - (u32)fishry, fishw, fishh);
}

lc void gfxtaskbar(void)
{
      if (likely(hasbase)) return;
      gfxglass(0u, tbary, gfxw, tbarh, tbartint, tbaralpha, tbarglow);
      repmov64(basebuf, backbuf, (gfxw * gfxh) >> 1);
      hasbase = 1u;
}

