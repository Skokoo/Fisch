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
    along with this program.  If not, see <https://gnu.org>.
*/

#pragma once

/* it so much FUN watching this OS growing */

#include "draw.h"
#include "cursor.h"
#include "clock.h"
#include "gpu.h"

lc volatile u32 gfxjob_active align(64) = 0u;
lc volatile u32 gfxjob_done   align(64) = 0u;
lc volatile u32 gfxjob_gen    align(64) = 0u;
lc u64 gfxsnapmask[tilewords] align(64);

/* no temp streaming 32x32 tile blit with 2row hw prefetch */
si void gfxblit_tile_vram(u32 tid, u32 * restrict fb)
{
      u32 tx = (tid & (tilecols - 1u)) << tileshift;
      u32 ty = (tid >> tileshift)      << tileshift;
      u32 st = gfxw >> 1;

      const u64 *s = (const u64 *)&backbuf[ty][tx];
      u64 *d       = (u64 *)&fb[ty * gfxw + tx];

      for (u32 r = 0u; r < tilesize; r++, s += st, d += st)
      {
            __builtin_prefetch(s + (st << 1), 0, 0);
            asmv("movntiq %[a],0(%[d]);  movntiq %[b],8(%[d]);  movntiq %[c],16(%[d]); movntiq %[e],24(%[d]);"
                 "movntiq %[f],32(%[d]); movntiq %[g],40(%[d]); movntiq %[h],48(%[d]); movntiq %[k],56(%[d]);"
                 :: [d]"r"(d), [a]"r"(s[0]), [b]"r"(s[1]), [c]"r"(s[2]), [e]"r"(s[3]),
                    [f]"r"(s[4]), [g]"r"(s[5]), [h]"r"(s[6]), [k]"r"(s[7]) : "memory");

            asmv("movntiq %[a],64(%[d]); movntiq %[b],72(%[d]); movntiq %[c],80(%[d]); movntiq %[e],88(%[d]);"
                 "movntiq %[f],96(%[d]); movntiq %[g],104(%[d]);movntiq %[h],112(%[d]);movntiq %[k],120(%[d]);"
                 :: [d]"r"(d), [a]"r"(s[8]), [b]"r"(s[9]), [c]"r"(s[10]),[e]"r"(s[11]),
                    [f]"r"(s[12]),[g]"r"(s[13]),[h]"r"(s[14]),[k]"r"(s[15]) : "memory");
      }
}

/* read the name */
si void gfxsteal_vram(u32 * restrict fb)
{
      for (u32 w = 0u; w < tilewords; w++)
      {
            u64 bits = axchg(&gfxsnapmask[w], 0ull, ACQUIRE);
            while (bits)
            {
                  u32 bit = (u32)__builtin_ctzll(bits);
                  bits &= bits - 1ull;
                  gfxblit_tile_vram((w << 6) + bit, fb);
            }
      }
      asmv("sfence" ::: "memory");
}

lc void gfxworker(void)
{
      u32 lastgen = 0u;
      for (;;)
      {
            u32 gen = aload(&gfxjob_gen, ACQUIRE);
            if (gen != lastgen)
            {
                  lastgen = gen;
                  if (likely(vram != 0)) gfxsteal_vram(vram);
                  aadd(&gfxjob_done, 1u, RELEASE);
            }
            cpupause();
      }
}

lc void gfxflush(void)
{
      if (likely(gpucfg != 0))
      {
            u32 minx = gfxw, miny = gfxh, maxx = 0u, maxy = 0u;
            for (u32 w = 0u; w < tilewords; w++)
            {
                  u64 bits = axchg(&dirtymask[w], 0ull, ACQUIRE);
                  while (bits)
                  {
                        u32 bit = (u32)__builtin_ctzll(bits);
                        bits &= bits - 1ull;
                        u32 tid = (w << 6) + bit;
                        u32 tx  = (tid & (tilecols - 1u)) << tileshift;
                        u32 ty  = (tid >> tileshift)      << tileshift;
                        if (tx < minx) minx = tx;
                        if (ty < miny) miny = ty;
                        if (tx + tilesize > maxx) maxx = tx + tilesize;
                        if (ty + tilesize > maxy) maxy = ty + tilesize;
                  }
            }
            if (maxx > minx && maxy > miny)
                  gpuflushrect(minx, miny, maxx - minx, maxy - miny);
            return;
      }

      u32 * restrict fb = vram;
      if (unlikely(!fb)) return;

      u32 any = 0u;
      for (u32 w = 0u; w < tilewords; w++)
      {
            u64 bits = axchg(&dirtymask[w], 0ull, ACQUIRE);
            gfxsnapmask[w] = bits;
            if (bits) any = 1u;
      }
      if (unlikely(!any)) return;

      u32 workers = (cpucount > 1u && gfxjob_active) ? (cpucount - 1u) : 0u;
      if (workers)
      {
            astore(&gfxjob_done, 0u, RELAXED);
            aadd(&gfxjob_gen, 1u, RELEASE);
      }

      gfxsteal_vram(fb);

      if (workers)
            while (aload(&gfxjob_done, ACQUIRE) < workers) cpupause();
}

lc void gfxsetpatwc(void)
{
      u32 lo, hi;
      asmv("rdmsr" : "=a"(lo), "=d"(hi) : "c"(patmsr));
      lo = (lo & patwcmask) | patwcval;
      asmv("wrmsr" :: "a"(lo), "d"(hi), "c"(patmsr) : "memory");
}

lc int gfxinit(void)
{
      gboot();

      if (!gpuinit())
      {
            u64 bar0 = 0;
            for (u16 b = 0u; b < 256u && !bar0; b++)
                  for (u8 s = 0u; s < 32u; s++)
                  {
                        u32 id = pciread32((u8)b, s, 0, 0x00u);
                        if ((id & 0xFFFFu) != 0xFFFFu && (pciread32((u8)b, s, 0, 0x08u) >> 24) == pcivgacls)
                        {
                              u32 cmd = pciread32((u8)b, s, 0, 0x04u);
                              pciwrite32((u8)b, s, 0, 0x04u, cmd | 0x06u);
                              bar0 = pciread32((u8)b, s, 0, 0x10u) & 0xFFFFFFF0ULL;
                              break;
                        }
                  }

            if (!bar0) return 0;

            gfxsetpatwc();
            vbe(vbedispi, 0x0000u);
            vbe(vbexres,  (u16)gfxw);
            vbe(vbeyres,  (u16)gfxh);
            vbe(vbebpp,   32u);
            vbe(vbedispi, vbeenlfb);

            for (u64 off = 0; off < fbmapsz; off += page2mb)
                  smpmap2mb(bar0 + off, 0x08ull);

            vram = (u32 *)(uptr)bar0;

            if (cpucount > 1u && !gfxjob_active)
            {
                  gfxjob_active = 1u;
                  for (u32 c = 1u; c < cpucount; c++) spawn(gfxworker, c);
            }
      }

      gfxwallpaper();
      gfxfish(gfxw >> 1, tbary >> 1, fishtint, fishalpha);
      gfxtaskbar();
      gfxflush();
      gfxclocktick();
      mouseinit();
      gfxcursorshow();
      return 1;
}
