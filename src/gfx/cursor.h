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

/* NOTHING SPECIAL HERE */

#include "wowie.h"

si void ps2wait(u8 mask, u8 val)
{
      for (u32 i = 0u; i < ps2waitmax; i++)
      {
            if ((inb(ps2stat) & mask) == val) return;
            cpupause();
      }
}

si void ps2cmd(u8 cmd)
{
      ps2wait(ps2ibf, 0u);
      outb(ps2stat, cmd);
}

si void ps2mwr(u8 val)
{
      ps2cmd(0xD4u);
      ps2wait(ps2ibf, 0u);
      outb(ps2data, val);
}

lc void bake_cursor(void)
{
      u64 pal0[4] = { 0ull, curcedge, curcnorm, 0ull };
      u64 pal1[4] = { 0ull, curcedge, curcact,  0ull };

      for (u32 r = 0u; r < curh; r++)
      {
            u32 bits = curshape[r];
            for (u32 k = 0u; k < curpacks; k++)
            {
                  u32 c0 = (bits >> (k << 2)) & 3u;
                  u32 c1 = (bits >> ((k << 2) + 2u)) & 3u;
                  u64 m0 = -(u64)(c0 != 0u) & 0xFFFFFFFFULL;
                  u64 m1 = -(u64)(c1 != 0u) << 32;
                  curmask[r][k]  = ~(m0 | m1);
                  curfg[0][r][k] = pal0[c0] | (pal0[c1] << 32);
                  curfg[1][r][k] = pal1[c0] | (pal1[c1] << 32);
            }
      }
}

lc void mouseinit(void)
{
      bake_cursor();
      while (inb(ps2stat) & ps2obf) (void)inb(ps2data);

      ps2cmd(0xA8u);
      ps2cmd(0x20u);
      ps2wait(ps2obf, ps2obf);
      u8 st = (inb(ps2data) & ~ps2ibf) & ~ps2aux;
      ps2cmd(0x60u);
      ps2wait(ps2ibf, 0u);
      outb(ps2data, st);

      ps2mwr(0xF6u); ps2wait(ps2obf, ps2obf); (void)inb(ps2data);
      ps2mwr(0xF3u); ps2wait(ps2obf, ps2obf); (void)inb(ps2data);
      ps2mwr(200u);  ps2wait(ps2obf, ps2obf); (void)inb(ps2data);
      ps2mwr(0xF4u); ps2wait(ps2obf, ps2obf); (void)inb(ps2data);
}

si void cursor_hide_nofence(void)
{
      if (unlikely(oldcurx < 0 || (!vram && !gpucfg))) return;
      u32 ox = (u32)oldcurx & ~1u, oy = (u32)oldcury;
      if (likely(gpucfg != 0)) { oldcurx = -1; return; }

      if (likely(ox <= gfxw - curw && oy <= gfxh - curh))
      {
            const u64 *s = (const u64 *)&backbuf[oy][ox];
            u64 *d       = (u64 *)&vram[oy * gfxw + ox];
            for (u32 r = 0u; r < curh; r++, s += (gfxw >> 1), d += (gfxw >> 1))
            {
                  asmv("movntiq %[a],0(%[d]);  movntiq %[b],8(%[d]);  movntiq %[c],16(%[d]); movntiq %[e],24(%[d]);"
                       "movntiq %[f],32(%[d]); movntiq %[g],40(%[d]); movntiq %[h],48(%[d]); movntiq %[k],56(%[d]);"
                       :: [d]"r"(d), [a]"r"(s[0]), [b]"r"(s[1]), [c]"r"(s[2]), [e]"r"(s[3]),
                          [f]"r"(s[4]), [g]"r"(s[5]), [h]"r"(s[6]), [k]"r"(s[7]) : "memory");
            }
      }
      else
      {
            for (u32 r = 0u; r < curh && (oy + r) < gfxh; r++)
                  for (u32 c = 0u; c < 14u && (ox + c) < gfxw; c++)
                        vram[(oy + r) * gfxw + ox + c] = backbuf[oy + r][ox + c];
      }
      oldcurx = -1;
}

lc void gfxcursorshow(void)
{
      if (unlikely(!vram && !gpucfg)) return;
      u32 nx = (u32)curx, ny = (u32)cury;
      oldcurx = curx; oldcury = cury;
      u32 btn = (curbtn != 0u);

      if (likely(gpucfg != 0)) { gpucursormove(nx, ny, (u8)btn); return; }

      if (likely(nx <= gfxw - curw && ny <= gfxh - curh && !(nx & 1u)))
      {
            const u64 *bg = (const u64 *)&backbuf[ny][nx];
            u64 *d        = (u64 *)&vram[ny * gfxw + nx];

            for (u32 r = 0u; r < curh; r++, bg += (gfxw >> 1), d += (gfxw >> 1))
            {
                  const u64 *m = curmask[r];
                  const u64 *f = curfg[btn][r];
                  asmv("movntiq %[a],0(%[d]);  movntiq %[b],8(%[d]);  movntiq %[c],16(%[d]); movntiq %[e],24(%[d]);"
                       "movntiq %[f],32(%[d]); movntiq %[g],40(%[d]); movntiq %[h],48(%[d]); movntiq %[k],56(%[d]);"
                       :: [d]"r"(d),
                          [a]"r"((bg[0] & m[0]) | f[0]), [b]"r"((bg[1] & m[1]) | f[1]),
                          [c]"r"((bg[2] & m[2]) | f[2]), [e]"r"((bg[3] & m[3]) | f[3]),
                          [f]"r"((bg[4] & m[4]) | f[4]), [g]"r"((bg[5] & m[5]) | f[5]),
                          [h]"r"(bg[6]), [k]"r"(bg[7]) : "memory");
            }
      }
      else
      {
            u32 pal[4] = { 0u, (u32)curcedge, btn ? (u32)curcact : (u32)curcnorm, 0u };
            for (u32 r = 0u; r < curh && (ny + r) < gfxh; r++)
            {
                  u32 bits = curshape[r];
                  for (u32 c = 0u; c < 12u && (nx + c) < gfxw; c++)
                  {
                        u32 px = (bits >> (c << 1)) & 3u;
                        u32 m  = -(u32)(px != 0u);
                        vram[(ny + r) * gfxw + nx + c] = (backbuf[ny + r][nx + c] & ~m) | (pal[px] & m);
                  }
            }
      }

      asmv("sfence" ::: "memory");
}

lc void gfxcursormove(void)
{
      cursor_hide_nofence();
      gfxcursorshow();
}

lc int mousepoll(void)
{
      int moved = 0;
      u8 st;

      while ((st = inb(ps2stat)) & ps2obf)
      {
            u8 b = inb(ps2data);
            if (!(st & ps2aux)) continue;

            if (!mpktidx && !(b & 0x08u)) continue;
            mpkt[mpktidx++] = b;

            if (mpktidx == 3u)
            {
                  mpktidx = 0u;
                  u8 fl = mpkt[0];
                  if (fl & 0xC0u) continue;

                  curbtn = fl & 0x07u;
                  curx = clampi(curx + (s32)mpkt[1] - ((fl & 0x10u) ? 256 : 0), 0, (s32)gfxw - 1);
                  cury = clampi(cury - ((s32)mpkt[2] - ((fl & 0x20u) ? 256 : 0)), 0, (s32)gfxh - 1);
                  moved = 1;
            }
      }
      return moved;
}

