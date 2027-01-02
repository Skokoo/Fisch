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

/* it so much FUN watching this OS growing */

/* 
   and hey, if you want to boost the gfx, 
   i suggest focusing on init.h, 
   optimizing things here will yield 
   a really significant jump in performance 
   lolll 
*/

#include "draw.h"
#include "cursor.h"
#include "clock.h"
#include "gpu.h"

lc volatile u32 gfxjob_active align(64) = 0u;
lc volatile u32 gfxjob_done   align(64) = 0u;
lc volatile u32 gfxjob_gen    align(64) = 0u;
lc volatile u32 gfxjob_word   align(64) = 0u;
lc u64 gfxsnapmask[tilewords] align(64);

/* pushes a long horizontal row of tiles so memory writes stay cool and don't get chopped up */
si void gfxblit_span_vram(u32 x0, u32 y0, u32 w_px, u32 * restrict fb)
{
      u32 st = gfxw >> 1;
      u32 qwords = w_px >> 1;

      const u64 *s = (const u64 *)&backbuf[y0][x0];
      u64 *d       = (u64 *)&fb[y0 * gfxw + x0];

      for (u32 r = 0u; r < tilesize; r++, s += st, d += st)
      {
            __builtin_prefetch(s + (st << 1), 0, 0);
            __builtin_prefetch(s + (st * 3u), 0, 0);

            const u64 *sr = s;
            u64 *dr       = d;
            u32 q         = qwords;

            while (q >= 16u)
            {
                  asmv("movntiq %[a],0(%[d]);  movntiq %[b],8(%[d]);  movntiq %[c],16(%[d]); movntiq %[e],24(%[d]);"
                       "movntiq %[f],32(%[d]); movntiq %[g],40(%[d]); movntiq %[h],48(%[d]); movntiq %[k],56(%[d]);"
                       :: [d]"r"(dr), [a]"r"(sr[0]), [b]"r"(sr[1]), [c]"r"(sr[2]), [e]"r"(sr[3]),
                          [f]"r"(sr[4]), [g]"r"(sr[5]), [h]"r"(sr[6]), [k]"r"(sr[7]) : "memory");

                  asmv("movntiq %[a],64(%[d]); movntiq %[b],72(%[d]); movntiq %[c],80(%[d]); movntiq %[e],88(%[d]);"
                       "movntiq %[f],96(%[d]); movntiq %[g],104(%[d]);movntiq %[h],112(%[d]);movntiq %[k],120(%[d]);"
                       :: [d]"r"(dr), [a]"r"(sr[8]), [b]"r"(sr[9]), [c]"r"(sr[10]),[e]"r"(sr[11]),
                          [f]"r"(sr[12]),[g]"r"(sr[13]),[h]"r"(sr[14]),[k]"r"(sr[15]) : "memory");

                  sr += 16u;
                  dr += 16u;
                  q  -= 16u;
            }
      }
}

/* grabs 64 b chunks of tiles in one atomic fetch_add and merges neighboring tiles together */
si void gfxsteal_vram(u32 * restrict fb)
{
      for (;;)
      {
            u32 w = aadd(&gfxjob_word, 1u, RELAXED);
            if (w >= tilewords) break;

            u64 bits = gfxsnapmask[w];
            u32 cur_y = ~0u, rx0 = 0u, rx1 = 0u;

            while (bits)
            {
                  u32 bit = (u32)__builtin_ctzll(bits);
                  bits &= bits - 1ull;
                  u32 tid = (w << 6) + bit;
                  u32 tx  = (tid & (tilecols - 1u)) << tileshift;
                  u32 ty  = (tid >> tileshift)      << tileshift;

                  if (ty == cur_y && tx == rx1)
                  {
                        rx1 += tilesize;
                  }
                  else
                  {
                        if (cur_y != ~0u)
                              gfxblit_span_vram(rx0, cur_y, rx1 - rx0, fb);
                        cur_y = ty;
                        rx0   = tx;
                        rx1   = tx + tilesize;
                  }
            }
            if (cur_y != ~0u)
                  gfxblit_span_vram(rx0, cur_y, rx1 - rx0, fb);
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
            u32 cur_y0 = ~0u, cur_y1 = 0u, rx0 = 0u, rx1 = 0u;
            u32 row_y = ~0u, row_x0 = 0u, row_x1 = 0u;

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

                        if (ty == row_y && tx == row_x1)
                        {
                              row_x1 += tilesize;
                        }
                        else
                        {
                              if (row_y != ~0u)
                              {
                                    if (cur_y0 != ~0u && row_y == cur_y1 && row_x0 == rx0 && row_x1 == rx1)
                                    {
                                          cur_y1 += tilesize;
                                    }
                                    else
                                    {
                                          if (cur_y0 != ~0u)
                                                gpuflush_queue(rx0, cur_y0, rx1 - rx0, cur_y1 - cur_y0);
                                          cur_y0 = row_y;
                                          cur_y1 = row_y + tilesize;
                                          rx0    = row_x0;
                                          rx1    = row_x1;
                                    }
                              }
                              row_y  = ty;
                              row_x0 = tx;
                              row_x1 = tx + tilesize;
                        }
                  }
            }

            if (row_y != ~0u)
            {
                  if (cur_y0 != ~0u && row_y == cur_y1 && row_x0 == rx0 && row_x1 == rx1)
                  {
                        cur_y1 += tilesize;
                  }
                  else
                  {
                        if (cur_y0 != ~0u)
                              gpuflush_queue(rx0, cur_y0, rx1 - rx0, cur_y1 - cur_y0);
                        cur_y0 = row_y;
                        cur_y1 = row_y + tilesize;
                        rx0    = row_x0;
                        rx1    = row_x1;
                  }
            }

            if (cur_y0 != ~0u)
            {
                  gpuflush_queue(rx0, cur_y0, rx1 - rx0, cur_y1 - cur_y0);
                  gpuflush_kick();
            }
            return;
      }

      u32 * restrict fb = vram;
      if (unlikely(!fb)) return;

      u32 dirty_tiles = 0u;
      for (u32 w = 0u; w < tilewords; w++)
      {
            u64 bits = axchg(&dirtymask[w], 0ull, ACQUIRE);
            gfxsnapmask[w] = bits;
            dirty_tiles += (u32)__builtin_popcountll(bits);
      }
      if (unlikely(!dirty_tiles)) return;

      astore(&gfxjob_word, 0u, RELAXED);

      u32 workers = (cpucount > 1u && gfxjob_active && dirty_tiles > 6u) ? (cpucount - 1u) : 0u;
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