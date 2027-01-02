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

struct packed gpuhdr  { u32 type, flags; u64 fence; u32 ctx, ring; };
struct packed gpurect { u32 x, y, w, h; };
struct packed gpur2d  { struct gpuhdr hdr; u32 res, fmt, w, h; };
struct packed gpubak  { struct gpuhdr hdr; u32 res, nr; u64 addr; u32 len, pad; };
struct packed gpuscn  { struct gpuhdr hdr; struct gpurect r; u32 sid, res; };
struct packed gpuxfr  { struct gpuhdr hdr; struct gpurect r; u64 off; u32 res, pad; };
struct packed gpufls  { struct gpuhdr hdr; struct gpurect r; u32 res, pad; };
struct packed gpudisp { struct gpuhdr hdr; struct { struct gpurect r; u32 en, fl; } pm[16]; };

struct packed gpucpos { u32 sid, x, y, pad; };
struct packed gpucmd_c
{
      struct gpuhdr hdr;
      struct gpucpos pos;
      u32 res, hx, hy, pad;
};

struct packed gpucfg_s
{
      u32 dfs, df, drfs, drf;
      u16 mc, nq;
      u8  st, cg;
      u16 qs, qz, qmsx, qe, qno;
      u64 qdsc, qa, qu;
};

lc struct virtqueue gpuq  align(4096);
lc struct virtqueue gpucq align(4096);
lc volatile struct gpucfg_s *gpucfg = 0;
lc volatile u16 *gpunotify  = 0;
lc volatile u16 *gpucnotify = 0;
lc u32 gpunotify_mult = 0u;
lc u16 gpuq_mask = 63u, gpuq_lastused = 0u, gpuq_avail = 0u, gpupending = 0u;
lc u16 gpucq_mask = 63u, gpucq_lastused = 0u, gpucq_avail = 0u, gpucpending = 0u;
lc u8  gpucur_state = 0xFFu;
lc u32 gpubatch_n = 0u;

lc u32 gpucurbuf[2][64][64] align(4096);
lc struct gpucmd_c gpucurcmd align(64);
lc struct gpuhdr   gpucurrsp align(64);

/* obvious */
lc struct
{
      struct gpuxfr xfr[gpubmax];
      struct gpufls fls[gpubmax];
      struct gpuhdr rsp[gpubmax << 1];
} gpubatch align(64);

lc union
{
      struct gpuhdr getd;
      struct gpur2d r2d;
      struct gpubak bak;
      struct gpuscn scn;
      struct gpuxfr xfr;
} gpucmd align(64);

lc struct gpudisp gpudisp align(64);

si u8 gpupci8(u8 b, u8 s, u8 o)
{
      return (u8)(pciread32(b, s, 0u, o & 0xFCu) >> ((o & 3u) << 3));
}

si u64 gpupcibar(u8 b, u8 s, u8 bar)
{
      u8 o = 0x10u + (bar << 2);
      u32 l = pciread32(b, s, 0u, o);
      u64 a = (u64)(l & 0xFFFFFFF0u);
      if (((l >> 1) & 3u) == 2u) a |= ((u64)pciread32(b, s, 0u, o + 4u) << 32);
      return a;
}

si void gpudrain(void)
{
      if (likely(!gpupending)) return;
      u16 t = (u16)(gpuq_lastused + gpupending);
      while (*(volatile u16 *)&gpuq.used.idx != t) cpupause();
      gpuq_lastused = t;
      gpupending = 0u;
}

si void gpusubmit(const void *c, u32 cl, void *r, u32 rl)
{
      gpudrain();
      u16 d0 = 60u & gpuq_mask, d1 = 61u & gpuq_mask;
      gpuq.desc[d0] = (struct vqdesc){ .addr = (u64)c, .len = cl, .flags = 1u,          .next = d1 };
      gpuq.desc[d1] = (struct vqdesc){ .addr = (u64)r, .len = rl, .flags = vqdescwrite, .next = 0u };
      gpuq.avail.ring[gpuq_avail & gpuq_mask] = d0;
      asmv("sfence" ::: "memory");
      gpuq.avail.idx = ++gpuq_avail;
      *gpunotify = 0u;
      gpupending = 1u;
      gpudrain();
}

/* commits all queued batch rectangles in a single football kick */
lc void gpuflush_kick(void)
{
      if (unlikely(!gpubatch_n || !gpucfg)) return;
      u32 n = gpubatch_n;
      gpubatch_n = 0u;

      for (u32 i = 0u; i < n; i++)
      {
            u16 b = (u16)(i << 2);
            gpuq.avail.ring[gpuq_avail & gpuq_mask]        = b;
            gpuq.avail.ring[(gpuq_avail + 1u) & gpuq_mask] = (u16)(b + 2u);
            gpuq_avail += 2u;
      }
      asmv("sfence" ::: "memory");
      gpuq.avail.idx = gpuq_avail;
      *gpunotify = 0u;
      gpupending = (u16)(n << 1);
      gpudrain();
}

lc void gpuflush_queue(u32 x, u32 y, u32 w, u32 h)
{
      if (unlikely(!gpucfg || !w || !h || x >= gfxw || y >= gfxh)) return;
      if (x + w > gfxw) w = gfxw - x;
      if (y + h > gfxh) h = gfxh - y;

      if (unlikely(gpubatch_n >= gpubmax)) gpuflush_kick();
      if (gpubatch_n == 0u) gpudrain();

      u32 i = gpubatch_n++;
      gpubatch.xfr[i].r   = (struct gpurect){ x, y, w, h };
      gpubatch.xfr[i].off = ((u64)y * gfxw + (u64)x) << 2;
      gpubatch.fls[i].r   = (struct gpurect){ x, y, w, h };
}

lc void gpuflushrect(u32 x, u32 y, u32 w, u32 h)
{
      gpuflush_queue(x, y, w, h);
      gpuflush_kick();
}

lc void gpucursormove(u32 x, u32 y, u8 btn)
{
      if (unlikely(!gpucfg || !gpucnotify)) return;
      if (gpucpending)
      {
            u16 t = (u16)(gpucq_lastused + gpucpending);
            while (*(volatile u16 *)&gpucq.used.idx != t) cpupause();
            gpucq_lastused = t;
            gpucpending = 0u;
      }
      int m = (btn != gpucur_state);
      gpucur_state = btn;

      gpucurcmd.hdr = (struct gpuhdr){ .type = m ? 0x0300u : 0x0301u };
      gpucurcmd.pos = (struct gpucpos){ 0u, x, y, 0u };
      gpucurcmd.res = m ? (btn ? gpucact : gpucnrm) : 0u;
      gpucurcmd.hx  = 0u;
      gpucurcmd.hy  = 0u;

      gpucq.avail.ring[gpucq_avail & gpucq_mask] = 0u;
      asmv("sfence" ::: "memory");
      gpucq.avail.idx = ++gpucq_avail;
      *gpucnotify = 1u;
      gpucpending = 1u;
}

si void gpubakecursor(u32 idx, u32 id, u32 col)
{
      memset8(gpucurbuf[idx], 0, sizeof(gpucurbuf[idx]));
      u32 p[4] = { 0u, 0xFF000000u | (u32)curcedge, 0xFF000000u | col, 0u };
      for (u32 r = 0u; r < curh; r++)
      {
            u32 b = curshape[r];
            for (u32 c = 0u; c < 12u; c++)
            {
                  u32 v = (b >> (c << 1)) & 3u;
                  if (v) gpucurbuf[idx][r][c] = p[v];
            }
      }

      memset8(&gpucmd, 0, sizeof(gpucmd));
      gpucmd.r2d = (struct gpur2d){ .hdr = { .type = 0x0101u }, .res = id, .fmt = gpubgra, .w = 64u, .h = 64u };
      gpusubmit(&gpucmd.r2d, sizeof(gpucmd.r2d), &gpubatch.rsp[0], sizeof(gpubatch.rsp[0]));

      memset8(&gpucmd, 0, sizeof(gpucmd));
      gpucmd.bak = (struct gpubak){ .hdr = { .type = 0x0106u }, .res = id, .nr = 1u, .addr = (u64)gpucurbuf[idx], .len = sizeof(gpucurbuf[idx]) };
      gpusubmit(&gpucmd.bak, sizeof(gpucmd.bak), &gpubatch.rsp[0], sizeof(gpubatch.rsp[0]));

      memset8(&gpucmd, 0, sizeof(gpucmd));
      gpucmd.xfr = (struct gpuxfr){ .hdr = { .type = 0x0105u }, .r = { 0u, 0u, 64u, 64u }, .off = 0ull, .res = id };
      gpusubmit(&gpucmd.xfr, sizeof(gpucmd.xfr), &gpubatch.rsp[0], sizeof(gpubatch.rsp[0]));
}

lc int gpuinit(void)
{
      u8 gb = 0u, gs = 0u;
      int ok = 0;

      for (u16 b = 0u; b < 256u && !ok; b++)
            for (u8 s = 0u; s < 32u; s++)
            {
                  u32 id = pciread32((u8)b, s, 0u, 0x00u);
                  if ((id & 0xFFFFu) == virtiovendor && (id >> 16) == gpudev)
                  {
                        pciwrite32((u8)b, s, 0u, 0x04u, pciread32((u8)b, s, 0u, 0x04u) | 0x06u);
                        gb = (u8)b; gs = s; ok = 1; break;
                  }
            }

      if (!ok) return 0;

      u8 c = gpupci8(gb, gs, 0x34u);
      u64 cp = 0ull, np = 0ull;

      while (c >= 0x40u)
      {
            if (gpupci8(gb, gs, c) == 0x09u)
            {
                  u8 t = gpupci8(gb, gs, c + 3u);
                  u64 a = gpupcibar(gb, gs, gpupci8(gb, gs, c + 4u));
                  u32 o = pciread32(gb, gs, 0u, c + 8u);
                  if (a)
                  {
                        smpmap2mb(a & ~0x1FFFFFull, 0x18ull);
                        smpmap2mb((a & ~0x1FFFFFull) + 0x200000ull, 0x18ull);
                        if (t == gpucap1) cp = a + o;
                        else if (t == gpucap2) { np = a + o; gpunotify_mult = pciread32(gb, gs, 0u, c + 16u); }
                  }
            }
            c = gpupci8(gb, gs, c + 1u);
      }

      if (!cp || !np) return 0;

      gpucfg = (volatile struct gpucfg_s *)cp;
      gpucfg->st = 0u;
      while (gpucfg->st != 0u) cpupause();
      gpucfg->st = viostatusack | viostatusdrv;

      gpucfg->drfs = 0u; gpucfg->drf = 0u;
      gpucfg->drfs = 1u; gpucfg->drf = 1u;
      gpucfg->st |= 0x08u;

      memset8(&gpuq, 0, sizeof(gpuq));
      memset8(&gpucq, 0, sizeof(gpucq));
      gpuq.avail.flags  = vqavailnoint;
      gpucq.avail.flags = vqavailnoint;

      gpucfg->qs = 0u;
      u16 m = gpucfg->qz;
      u16 q = (m && m < vqsize) ? m : vqsize;
      gpuq_mask = q - 1u;
      gpucfg->qz = q;
      gpucfg->qdsc = (u64)&gpuq.desc;
      gpucfg->qa = (u64)&gpuq.avail;
      gpucfg->qu = (u64)&gpuq.used;
      gpucfg->qe = 1u;
      gpunotify = (volatile u16 *)(np + (u64)gpucfg->qno * gpunotify_mult);

      gpucfg->qs = 1u;
      m = gpucfg->qz;
      q = (m && m < vqsize) ? m : vqsize;
      gpucq_mask = q - 1u;
      gpucfg->qz = q;
      gpucfg->qdsc = (u64)&gpucq.desc;
      gpucfg->qa = (u64)&gpucq.avail;
      gpucfg->qu = (u64)&gpucq.used;
      gpucfg->qe = 1u;
      gpucnotify = (volatile u16 *)(np + (u64)gpucfg->qno * gpunotify_mult);

      gpucfg->st |= viostatusok;
      asmv("sfence" ::: "memory");

      memset8(&gpucmd, 0, sizeof(gpucmd));
      gpucmd.getd = (struct gpuhdr){ .type = 0x0100u };
      gpusubmit(&gpucmd.getd, sizeof(gpucmd.getd), &gpudisp, sizeof(gpudisp));

      memset8(&gpucmd, 0, sizeof(gpucmd));
      gpucmd.r2d = (struct gpur2d){ .hdr = { .type = 0x0101u }, .res = gpures, .fmt = gpubgrx, .w = gfxw, .h = gfxh };
      gpusubmit(&gpucmd.r2d, sizeof(gpucmd.r2d), &gpubatch.rsp[0], sizeof(gpubatch.rsp[0]));

      memset8(&gpucmd, 0, sizeof(gpucmd));
      gpucmd.bak = (struct gpubak){ .hdr = { .type = 0x0106u }, .res = gpures, .nr = 1u, .addr = (u64)backbuf, .len = (u32)(gfxw * gfxh * 4u) };
      gpusubmit(&gpucmd.bak, sizeof(gpucmd.bak), &gpubatch.rsp[0], sizeof(gpubatch.rsp[0]));

      memset8(&gpucmd, 0, sizeof(gpucmd));
      gpucmd.scn = (struct gpuscn){ .hdr = { .type = 0x0103u }, .r = { 0u, 0u, gfxw, gfxh }, .sid = 0u, .res = gpures };
      gpusubmit(&gpucmd.scn, sizeof(gpucmd.scn), &gpubatch.rsp[0], sizeof(gpubatch.rsp[0]));

      gpubakecursor(0u, gpucnrm, (u32)curcnorm);
      gpubakecursor(1u, gpucact, (u32)curcact);

      /* ... 16 static batch slots once! */
      memset8(&gpubatch, 0, sizeof(gpubatch));
      for (u32 i = 0u; i < gpubmax; i++)
      {
            u16 b = (u16)(i << 2);
            gpubatch.xfr[i].hdr = (struct gpuhdr){ .type = 0x0105u };
            gpubatch.xfr[i].res = gpures;
            gpubatch.fls[i].hdr = (struct gpuhdr){ .type = 0x0104u };
            gpubatch.fls[i].res = gpures;

            gpuq.desc[b]      = (struct vqdesc){ .addr = (u64)&gpubatch.xfr[i],        .len = sizeof(gpubatch.xfr[i]), .flags = 1u,          .next = (u16)(b + 1u) };
            gpuq.desc[b + 1u] = (struct vqdesc){ .addr = (u64)&gpubatch.rsp[i << 1],   .len = sizeof(gpubatch.rsp[0]), .flags = vqdescwrite, .next = 0u };
            gpuq.desc[b + 2u] = (struct vqdesc){ .addr = (u64)&gpubatch.fls[i],        .len = sizeof(gpubatch.fls[i]), .flags = 1u,          .next = (u16)(b + 3u) };
            gpuq.desc[b + 3u] = (struct vqdesc){ .addr = (u64)&gpubatch.rsp[(i<<1)+1], .len = sizeof(gpubatch.rsp[0]), .flags = vqdescwrite, .next = 0u };
      }

      gpucq.desc[0] = (struct vqdesc){ .addr = (u64)&gpucurcmd, .len = sizeof(gpucurcmd), .flags = 1u,          .next = 1u };
      gpucq.desc[1] = (struct vqdesc){ .addr = (u64)&gpucurrsp, .len = sizeof(gpucurrsp), .flags = vqdescwrite, .next = 0u };

      gpucursormove((u32)curx, (u32)cury, 0u);
      return 1;
}

