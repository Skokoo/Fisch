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

/* SILLY CODE HERE */

struct pntrun
{
      u16 row, col, len, pad;
      u32 off;
};

lc u8  pntopen = 0u, pntdrawing = 0u, pnteraser = 0u, pnttool = 0u, pntsel = 0u, pntmoving = 0u;
lc u32 pntcolor = 0x38BDF8U, pntbrush = 2u, pntnruns = 0u;
lc s32 pntlastx = -1, pntlasty = -1, pntstartx = -1, pntstarty = -1;
lc s32 pntsx0 = 0, pntsy0 = 0, pntsx1 = 0, pntsy1 = 0, pntmvx = 0, pntmvy = 0;
lc s32 pntbx0 = 0, pntby0 = 0, pntbx1 = -1, pntby1 = -1;

lc u64 pntxor[pntcanvh][pntcanvw >> 1] align(64);
lc u32 pntclip[pntcanvw * pntcanvh] align(64);
lc struct pntrun pntruns[pntmaxruns] align(64);
lc u32 pntq[pntcanvw * pntcanvh] align(64);

lc const u32 pntpal[pntncols] = {
      0xF8FAFCU, 0x94A3B8U, 0x475569U,
      0x38BDF8U, 0x818CF8U, 0xC084FCU,
      0x34D399U, 0x2DD4BFU, 0xA3E635U,
      0xFBBF24U, 0xFB923CU, 0xFB7185U
};

lc const u16 pntglyph[10][16] = {
      { 0x0000u, 0x000Cu, 0x001Eu, 0x003Eu, 0x007Cu, 0x00F8u, 0x01F0u, 0x03E0u,
        0x07C0u, 0x0F80u, 0x1F00u, 0x1E00u, 0x3C00u, 0x3800u, 0x3000u, 0x0000u },
      { 0x0000u, 0x0006u, 0x000Eu, 0x001Cu, 0x0038u, 0x0070u, 0x00E0u, 0x01C0u,
        0x0380u, 0x0700u, 0x0E00u, 0x1C00u, 0x3800u, 0x7000u, 0x6000u, 0x0000u },
      { 0x0000u, 0x0000u, 0x3FFCu, 0x3FFCu, 0x300Cu, 0x300Cu, 0x300Cu, 0x300Cu,
        0x300Cu, 0x300Cu, 0x300Cu, 0x300Cu, 0x3FFCu, 0x3FFCu, 0x0000u, 0x0000u },
      { 0x0000u, 0x03C0u, 0x0FF0u, 0x1C38u, 0x381Cu, 0x300Cu, 0x6006u, 0x6006u,
        0x6006u, 0x6006u, 0x300Cu, 0x381Cu, 0x1C38u, 0x0FF0u, 0x03C0u, 0x0000u },
      { 0x0000u, 0x0180u, 0x0180u, 0x03C0u, 0x0240u, 0x0660u, 0x0420u, 0x0C30u,
        0x0810u, 0x1818u, 0x1008u, 0x300Cu, 0x2004u, 0x7FFEu, 0x7FFEu, 0x0000u },
      { 0x0000u, 0x0180u, 0x03C0u, 0x0660u, 0x0C30u, 0x1818u, 0x300Cu, 0x6006u,
        0x6006u, 0x300Cu, 0x1818u, 0x0C30u, 0x0660u, 0x03C0u, 0x0180u, 0x0000u },
      { 0x0000u, 0x0300u, 0x0780u, 0x0CC0u, 0x1860u, 0x3030u, 0x6018u, 0x7FFCu,
        0x3FF8u, 0x1FF2u, 0x0FE6u, 0x07C6u, 0x0386u, 0x0104u, 0x0000u, 0x0000u },
      { 0x0000u, 0x0180u, 0x03C0u, 0x07E0u, 0x0180u, 0x1188u, 0x318Cu, 0x7FFEu,
        0x7FFEu, 0x318Cu, 0x1188u, 0x0180u, 0x07E0u, 0x03C0u, 0x0180u, 0x0000u },
      { 0x0000u, 0x0000u, 0x01E0u, 0x03F0u, 0x07F8u, 0x0FFCu, 0x1FF8u, 0x3FF0u,
        0x7CE0u, 0x78C0u, 0x7180u, 0x7F00u, 0x3E00u, 0x0000u, 0x0000u, 0x0000u },
      { 0x0000u, 0x03C0u, 0x1FF8u, 0x1FF8u, 0x0000u, 0x0FF0u, 0x0DB0u, 0x0DB0u,
        0x0DB0u, 0x0DB0u, 0x0DB0u, 0x0DB0u, 0x0FF0u, 0x07E0u, 0x0000u, 0x0000u }
};

lc void paintdrawicon(void)
{
      for (u32 row = 0u; row < iconh; row++)
      {
            u32 in = 0u, ea = 0u;
            if (row < iconrad) { u16 v = arc14[row]; in = v & 0xFFu; ea = v >> 8; }
            else if (row >= iconh - iconrad) { u16 v = arc14[iconh - 1u - row]; in = v & 0xFFu; ea = v >> 8; }
            u32 sx = pnticonx + in, sw = iconw - (in << 1), *p = &backbuf[pnticony + row][sx];
            for (u32 col = 0u; col < sw; col++) p[col] = swarblend(p[col], iconbg, 215u);
            u32 bc = (row < iconrad) ? iconbtop : iconbbot;
            if (row == 0u || row == iconh - 1u) for (u32 col = 0u; col < sw; col++) p[col] = swarblend(p[col], bc, 175u);
            else { p[0] = swarblend(p[0], bc, 165u); p[sw - 1u] = swarblend(p[sw - 1u], bc, 165u); }
            if (ea && in) { u32 a = (ea * 175u) >> 8; p[-1] = swarblend(p[-1], bc, a); p[sw] = swarblend(p[sw], bc, a); }
      }
      gfxdirtyrect(pnticonx, pnticony, iconw, iconh);
      for (u32 r = 0u; r < 16u; r++)
      {
            u16 row = pntglyph[0][r];
            u32 py = pnticony + 12u + (r << 1);
            for (u32 c = 0u; c < 16u; c++)
                  if (row & (1u << (15u - c)))
                  {
                        u32 px = pnticonx + 12u + (c << 1);
                        backbuf[py][px] = backbuf[py][px + 1u] = backbuf[py + 1u][px] = backbuf[py + 1u][px + 1u] = termacc;
                  }
      }
      gfxtext_trans(pnticonx + 8u, pnticony + iconh + 8u, "Paint", termfg);
}

si void paintxor_bound(s32 x0, s32 y0, s32 x1, s32 y1, s32 pad)
{
      if (x0 > x1) { s32 t = x0; x0 = x1; x1 = t; }
      if (y0 > y1) { s32 t = y0; y0 = y1; y1 = t; }
      x0 = clampi(x0 - pad, (s32)pntcanvx, (s32)(pntcanvx + pntcanvw - 1u));
      y0 = clampi(y0 - pad, (s32)pntcanvy, (s32)(pntcanvy + pntcanvh - 1u));
      x1 = clampi(x1 + pad, (s32)pntcanvx, (s32)(pntcanvx + pntcanvw - 1u));
      y1 = clampi(y1 + pad, (s32)pntcanvy, (s32)(pntcanvy + pntcanvh - 1u));
      if (pntbx1 < pntbx0) { pntbx0 = x0; pntby0 = y0; pntbx1 = x1; pntby1 = y1; }
      else
      {
            if (x0 < pntbx0) pntbx0 = x0;
            if (y0 < pntby0) pntby0 = y0;
            if (x1 > pntbx1) pntbx1 = x1;
            if (y1 > pntby1) pntby1 = y1;
      }
}

si void paintxor_put(u32 x, u32 y, u32 col)
{
      u32 old = backbuf[y][x];
      backbuf[y][x] = col;
      ((u32 *)pntxor[y - pntcanvy])[x - pntcanvx] ^= (old ^ col);
}

si void paintxor_undo(void)
{
      if (pntbx1 < pntbx0 || pntby1 < pntby0) return;
      u32 x0 = (u32)pntbx0 & ~1u;
      u32 x1 = ((u32)pntbx1 + 2u) & ~1u;
      if (x0 < pntcanvx) x0 = pntcanvx;
      if (x1 > pntcanvx + pntcanvw) x1 = pntcanvx + pntcanvw;

      u32 qw = (x1 - x0) >> 1;
      u32 qx = (x0 - pntcanvx) >> 1;

      for (s32 y = pntby0; y <= pntby1; y++)
      {
            u64 * restrict b2 = (u64 *)&backbuf[y][x0];
            u64 * restrict x2 = &pntxor[(u32)y - pntcanvy][qx];
            u32 i = 0u;
            for (; i + 4u <= qw; i += 4u)
            {
                  u64 d0 = x2[i], d1 = x2[i + 1u], d2 = x2[i + 2u], d3 = x2[i + 3u];
                  b2[i]      ^= d0; x2[i]      = 0ull;
                  b2[i + 1u] ^= d1; x2[i + 1u] = 0ull;
                  b2[i + 2u] ^= d2; x2[i + 2u] = 0ull;
                  b2[i + 3u] ^= d3; x2[i + 3u] = 0ull;
            }
            for (; i < qw; i++) { b2[i] ^= x2[i]; x2[i] = 0ull; }
      }
      gfxdirtyrect(x0, (u32)pntby0, x1 - x0, (u32)(pntby1 - pntby0 + 1));
      pntbx1 = -1;
}

si void paintxor_arm(void)
{
      if (pntbx1 >= pntbx0) paintxor_undo();
}

si void paintcompile_clip(s32 x0, s32 y0, s32 w, s32 h)
{
      u32 off = 0u;
      pntnruns = 0u;
      for (s32 r = 0; r < h; r++)
      {
            u32 * restrict row = &backbuf[y0 + r][x0];
            s32 c = 0;
            while (c < w)
            {
                  while (c < w && row[c] == pntbg) c++;
                  if (c >= w) break;
                  s32 s = c;
                  while (c < w && row[c] != pntbg) c++;
                  u32 len = (u32)(c - s);
                  if (pntnruns < pntmaxruns)
                  {
                        pntruns[pntnruns++] = (struct pntrun){ (u16)r, (u16)s, (u16)len, 0u, off };
                        if (len >= 2u) repmov64(&pntclip[off], &row[s], len >> 1);
                        if (len & 1u) pntclip[off + len - 1u] = row[s + (s32)len - 1];
                        off += len;
                  }
            }
            gfxspan64(row, pntbg2, (u32)w);
      }
      gfxdirtyrect((u32)x0, (u32)y0, (u32)w, (u32)h);
      pntbx1 = -1;
}

si void paintblit_rle(s32 nx0, s32 ny0, s32 w, s32 h, int logged)
{
      if (logged)
      {
            paintxor_bound(nx0, ny0, nx0 + w - 1, ny0 + h - 1, 0);
            for (u32 i = 0u, n = pntnruns; i < n; i++)
            {
                  struct pntrun rn = pntruns[i];
                  u32 y = (u32)(ny0 + (s32)rn.row), x = (u32)(nx0 + (s32)rn.col);
                  const u32 * restrict src = &pntclip[rn.off];
                  for (u32 k = 0u, len = rn.len; k < len; k++) paintxor_put(x + k, y, src[k]);
            }
      }
      else
      {
            for (u32 i = 0u, n = pntnruns; i < n; i++)
            {
                  struct pntrun rn = pntruns[i];
                  u32 * restrict dst = &backbuf[ny0 + (s32)rn.row][nx0 + (s32)rn.col];
                  const u32 * restrict src = &pntclip[rn.off];
                  u32 len = rn.len;
                  if (len >= 2u) repmov64(dst, src, len >> 1);
                  if (len & 1u) dst[len - 1u] = src[len - 1u];
            }
      }
      gfxdirtyrect((u32)nx0, (u32)ny0, (u32)w, (u32)h);
}

si void paintcommit_sel(void)
{
      if (pntsel) { paintxor_undo(); pntsel = pntmoving = 0u; pntnruns = 0u; }
}

si void paintmarquee(s32 x0, s32 y0, s32 x1, s32 y1)
{
      if (x0 > x1) { s32 t = x0; x0 = x1; x1 = t; }
      if (y0 > y1) { s32 t = y0; y0 = y1; y1 = t; }
      paintxor_bound(x0, y0, x1, y1, 0);
      for (s32 x = x0; x <= x1; x++)
      {
            u32 c = (x & 4) ? 0xF8FAFCU : 0x38BDF8U;
            paintxor_put((u32)x, (u32)y0, c);
            paintxor_put((u32)x, (u32)y1, c);
      }
      for (s32 y = y0; y <= y1; y++)
      {
            u32 c = (y & 4) ? 0xF8FAFCU : 0x38BDF8U;
            paintxor_put((u32)x0, (u32)y, c);
            paintxor_put((u32)x1, (u32)y, c);
      }
      gfxdirtyrect((u32)x0, (u32)y0, (u32)(x1 - x0 + 1), (u32)(y1 - y0 + 1));
}

si void paintflood(s32 sx, s32 sy, u32 fillcol)
{
      u32 x = (u32)(sx - (s32)pntcanvx), y = (u32)(sy - (s32)pntcanvy);
      if (x >= pntcanvw || y >= pntcanvh) return;
      u32 target = backbuf[pntcanvy + y][pntcanvx + x];
      if (target == fillcol) return;

      u64 fill2 = pack2px(fillcol), targ2 = pack2px(target);
      u32 head = 0u, tail = 0u, cap = pntcanvw * pntcanvh;
      pntq[tail++] = (y << 16) | x;
      u32 minx = x, maxx = x, miny = y, maxy = y;

      while (head < tail)
      {
            u32 cur = pntq[head++], cx = cur & 0xFFFFu, cy = cur >> 16;
            u32 * restrict row = &backbuf[pntcanvy + cy][pntcanvx];
            if (row[cx] != target) continue;

            u32 lx = cx, rx = cx;
            while (lx >= 2u && *(u64 *)&row[lx - 2u] == targ2) lx -= 2u;
            if (lx > 0u && row[lx - 1u] == target) lx--;
            while (rx + 2u < pntcanvw && *(u64 *)&row[rx + 1u] == targ2) rx += 2u;
            if (rx + 1u < pntcanvw && row[rx + 1u] == target) rx++;

            if (lx < minx) minx = lx;
            if (rx > maxx) maxx = rx;
            if (cy < miny) miny = cy;
            if (cy > maxy) maxy = cy;

            gfxspan64(&row[lx], fill2, rx - lx + 1u);

            for (s32 dy = -1; dy <= 1; dy += 2)
            {
                  u32 ny = cy + (u32)dy;
                  if (ny >= pntcanvh) continue;
                  u32 * restrict adj = &backbuf[pntcanvy + ny][pntcanvx];
                  for (u32 i = lx, inspan = 0u; i <= rx; i++)
                  {
                        if (adj[i] == target) { if (!inspan && tail < cap) { pntq[tail++] = (ny << 16) | i; inspan = 1u; } }
                        else inspan = 0u;
                  }
            }
      }
      gfxdirtyrect(pntcanvx + minx, pntcanvy + miny, maxx - minx + 1u, maxy - miny + 1u);
}

si void paintdrawbtn(u32 x, u32 y, u32 w, u32 h, u32 gidx, u32 active, u32 tint)
{
      gfxrect(x - 1u, y - 1u, w + 2u, h + 2u, active ? 0xF8FAFCU : shbdr);
      gfxrect(x, y, w, h, active ? 0x1E293BU : shbtnbg);
      u32 ox = x + ((w - 16u) >> 1), oy = y + ((h - 16u) >> 1), fg = active ? tint : shbtnfg;
      for (u32 r = 0u; r < 16u; r++)
      {
            u16 row = pntglyph[gidx][r];
            for (u32 c = 0u; c < 16u; c++)
                  if (row & (1u << (15u - c))) backbuf[oy + r][ox + c] = fg;
      }
      gfxdirtyrect(ox, oy, 16u, 16u);
}

si void paintdrawsidebar(void)
{
      gfxrect(pntsidex, pntsidey, pntsidew, pntsideh, 0x131A26U);
      gfxrect(pntsidex, pntsidey, pntsidew, 1u, shbdr);
      gfxrect(pntsidex, pntsidey + pntsideh - 1u, pntsidew, 1u, shbdr);
      gfxrect(pntsidex, pntsidey, 1u, pntsideh, shbdr);
      gfxrect(pntsidex + pntsidew - 1u, pntsidey, 1u, pntsideh, shbdr);

      gfxtext(pntsidex + 10u, pntsidey + 8u, "Colors", termfg, 0x131A26U);
      gfxrect(pntsidex + 86u, pntsidey + 7u, 18u, 10u, pntcolor);

      u32 cy0 = pntsidey + 24u;
      for (u32 i = 0u; i < pntncols; i++)
      {
            u32 bx = pntsidex + 12u + ((i % 3u) * 32u), by = cy0 + ((i / 3u) * 28u);
            gfxrect(bx - 2u, by - 2u, 28u, 24u, (!pnteraser && pntpal[i] == pntcolor) ? 0xF8FAFCU : shbdr);
            gfxrect(bx, by, 24u, 20u, pntpal[i]);
      }

      u32 div1 = cy0 + 116u;
      gfxrect(pntsidex + 10u, div1, pntsidew - 20u, 1u, shbdr);
      gfxtext(pntsidex + 10u, div1 + 8u, "Shapes", termfg, 0x131A26U);

      u32 sy0 = div1 + 24u;
      for (u32 t = 0u; t < 6u; t++)
            paintdrawbtn(pntsidex + 12u + ((t & 1u) * 48u), sy0 + ((t >> 1) * 34u), 42u, 28u, t, (!pnteraser && pnttool == t), pntcolor);

      u32 div2 = sy0 + 106u;
      gfxrect(pntsidex + 10u, div2, pntsidew - 20u, 1u, shbdr);
      gfxtext(pntsidex + 10u, div2 + 8u, "Tools", termfg, 0x131A26U);

      u32 ty0 = div2 + 24u;
      paintdrawbtn(pntsidex + 12u, ty0,       42u, 28u, 6u, (!pnteraser && pnttool == 6u), pntcolor);
      paintdrawbtn(pntsidex + 60u, ty0,       42u, 28u, 7u, (!pnteraser && pnttool == 7u), 0x38BDF8U);
      paintdrawbtn(pntsidex + 12u, ty0 + 34u, 42u, 28u, 8u, pnteraser, 0xFB7185U);
      paintdrawbtn(pntsidex + 60u, ty0 + 34u, 42u, 28u, 9u, 0u, 0xF8FAFCU);
}

si void paintdot_ex(s32 cx, s32 cy, u32 col, u64 c2, s32 r, int logged)
{
      s32 x0 = cx - r, y0 = cy - r, x1 = cx + r, y1 = cy + r;
      if (x0 < (s32)pntcanvx) x0 = (s32)pntcanvx;
      if (y0 < (s32)pntcanvy) y0 = (s32)pntcanvy;
      if (x1 >= (s32)(pntcanvx + pntcanvw)) x1 = (s32)(pntcanvx + pntcanvw - 1u);
      if (y1 >= (s32)(pntcanvy + pntcanvh)) y1 = (s32)(pntcanvy + pntcanvh - 1u);
      if (x1 < x0 || y1 < y0) return;

      if (unlikely(logged))
      {
            for (s32 y = y0; y <= y1; y++)
                  for (s32 x = x0; x <= x1; x++)
                        paintxor_put((u32)x, (u32)y, col);
            return;
      }

      if (likely(r == 2 && (x1 - x0) == 4 && (y1 - y0) == 4))
      {
            u32 *p = &backbuf[y0][x0];
            for (u32 k = 0u; k < 5u; k++, p += gfxw) { *(u64 *)p = c2; *(u64 *)(p + 2) = c2; p[4] = col; }
            return;
      }
      u32 w = (u32)(x1 - x0 + 1), *row = &backbuf[y0][x0];
      for (s32 y = y0; y <= y1; y++, row += gfxw) gfxspan64(row, c2, w);
}

si void paintline_ex(s32 x0, s32 y0, s32 x1, s32 y1, u32 col, int logged)
{
      s32 r = (s32)(pnteraser ? (pntbrush + 3u) : pntbrush);
      u64 c2 = pack2px(col);

      if (logged) paintxor_bound(x0, y0, x1, y1, r);
      s32 bx0 = clampi(((x0 < x1) ? x0 : x1) - r, (s32)pntcanvx, (s32)(pntcanvx + pntcanvw - 1u));
      s32 by0 = clampi(((y0 < y1) ? y0 : y1) - r, (s32)pntcanvy, (s32)(pntcanvy + pntcanvh - 1u));
      s32 bx1 = clampi(((x0 > x1) ? x0 : x1) + r, (s32)pntcanvx, (s32)(pntcanvx + pntcanvw - 1u));
      s32 by1 = clampi(((y0 > y1) ? y0 : y1) + r, (s32)pntcanvy, (s32)(pntcanvy + pntcanvh - 1u));
      if (bx1 >= bx0 && by1 >= by0)
            gfxdirtyrect((u32)bx0, (u32)by0, (u32)(bx1 - bx0 + 1), (u32)(by1 - by0 + 1));

      s32 dx = (x1 > x0) ? (x1 - x0) : (x0 - x1), sx = (x0 < x1) ? 1 : -1;
      s32 dy = (y1 > y0) ? (y0 - y1) : (y1 - y0), sy = (y0 < y1) ? 1 : -1;
      s32 err = dx + dy;
      for (;;)
      {
            paintdot_ex(x0, y0, col, c2, r, logged);
            if (x0 == x1 && y0 == y1) break;
            s32 e2 = err << 1;
            if (e2 >= dy) { err += dy; x0 += sx; }
            if (e2 <= dx) { err += dx; y0 += sy; }
      }
}

si void paintcircle_ex(s32 cx, s32 cy, s32 rx, s32 ry, u32 col, int logged)
{
      s32 dx = rx - cx, dy = ry - cy, d2 = dx * dx + dy * dy, rad = 0;
      while ((rad + 1) * (rad + 1) <= d2) rad++;

      s32 r = (s32)pntbrush;
      u64 c2 = pack2px(col);
      if (logged) paintxor_bound(cx - rad, cy - rad, cx + rad, cy + rad, r);

      s32 bx0 = clampi(cx - rad - r, (s32)pntcanvx, (s32)(pntcanvx + pntcanvw - 1u));
      s32 by0 = clampi(cy - rad - r, (s32)pntcanvy, (s32)(pntcanvy + pntcanvh - 1u));
      s32 bx1 = clampi(cx + rad + r, (s32)pntcanvx, (s32)(pntcanvx + pntcanvw - 1u));
      s32 by1 = clampi(cy + rad + r, (s32)pntcanvy, (s32)(pntcanvy + pntcanvh - 1u));
      if (bx1 >= bx0 && by1 >= by0)
            gfxdirtyrect((u32)bx0, (u32)by0, (u32)(bx1 - bx0 + 1), (u32)(by1 - by0 + 1));

      s32 x = rad, y = 0, err = 1 - rad;
      while (x >= y)
      {
            paintdot_ex(cx + x, cy + y, col, c2, r, logged); paintdot_ex(cx + y, cy + x, col, c2, r, logged);
            paintdot_ex(cx - y, cy + x, col, c2, r, logged); paintdot_ex(cx - x, cy + y, col, c2, r, logged);
            paintdot_ex(cx - x, cy - y, col, c2, r, logged); paintdot_ex(cx - y, cy - x, col, c2, r, logged);
            paintdot_ex(cx + y, cy - x, col, c2, r, logged); paintdot_ex(cx + x, cy - y, col, c2, r, logged);
            y++;
            err += (err < 0) ? ((y << 1) + 1) : (((y - --x) << 1) + 1);
      }
}

si void paintshape_ex(u8 tool, s32 x0, s32 y0, s32 x1, s32 y1, u32 col, int logged)
{
      if (tool == 1u) paintline_ex(x0, y0, x1, y1, col, logged);
      else if (tool == 2u) { paintline_ex(x0, y0, x1, y0, col, logged); paintline_ex(x1, y0, x1, y1, col, logged); paintline_ex(x1, y1, x0, y1, col, logged); paintline_ex(x0, y1, x0, y0, col, logged); }
      else if (tool == 3u) paintcircle_ex(x0, y0, x1, y1, col, logged);
      else if (tool == 4u) { s32 top = (x0 + x1) >> 1; paintline_ex(top, y0, x0, y1, col, logged); paintline_ex(top, y0, x1, y1, col, logged); paintline_ex(x0, y1, x1, y1, col, logged); }
      else if (tool == 5u) { s32 mx = (x0 + x1) >> 1, my = (y0 + y1) >> 1; paintline_ex(mx, y0, x1, my, col, logged); paintline_ex(x1, my, mx, y1, col, logged); paintline_ex(mx, y1, x0, my, col, logged); paintline_ex(x0, my, mx, y0, col, logged); }
}

lc void paintshow(void)
{
      if (pntopen) return;
      if (termopen) termopen = 0u;
      pntopen = 1u; pntdrawing = pntsel = pntmoving = 0u; pntnruns = 0u; pntbx1 = -1;
      pntlastx = pntlasty = pntstartx = pntstarty = -1;
      repsto64(pntxor, 0ull, pntcanvh * (pntcanvw >> 1));
      cursor_hide_nofence();
      base();
      lastsec = 0xFFu;
      for (u32 i = 0u; i < 8u; i++) prevgidx[i] = 0xFFu;
      nextrtctsc = 0ull;

      u32 mx = pntx + (pntw >> 1), my = pnty + (pnth >> 1);
      for (u32 s = 1u; s <= 10u; s++)
      {
            u32 cw = 180u + (((pntw - 180u) * s * 205u) >> 11);
            u32 ch = 120u + (((pnth - 120u) * s * 205u) >> 11);
            frame(mx - (cw >> 1), my - (ch >> 1), cw, ch, 195u);
            gfxflush();
            u64 end = rdtsc64() + (animdelay * 2ULL);
            while (rdtsc64() < end) cpupause();
      }

      frame(pntx, pnty, pntw, pnth, 215u);
      gfxrect(pntx + 8u, pnty + 6u, 22u, 20u, shbtnbg);
      gfxtext(pntx + 15u, pnty + 12u, "x", shbtnfg, shbtnbg);
      gfxtext_trans(pntx + 38u, pnty + 12u, "SillyPaint", termfg);
      paintdrawsidebar();
      gfxrect(pntcanvx, pntcanvy, pntcanvw, pntcanvh, pntbg);
      gfxflush();
      gfxclocktick();
      gfxcursorshow();
}

lc void paintclose(void)
{
      if (!pntopen) return;
      pntopen = pntdrawing = pntsel = pntmoving = 0u; pntnruns = 0u;
      cursor_hide_nofence();
      u32 x0 = pntx & ~1u, qw = ((pntw + 1u) & ~1u) >> 1;
      for (u32 r = pnty; r < pnty + pnth; r++)
            repmov64(&backbuf[r][x0], &basebuf[r][x0], qw);
      gfxdirtyrect(x0, pnty, qw << 1, pnth);
      termdrawicon();
      paintdrawicon();
      gfxflush();
      gfxcursorshow();
}

lc int paintmouse(int mx, int my, u8 btn, u8 clk)
{
      if (!pntopen && !termopen && clk)
      {
            if (mx >= (s32)pnticonx && mx < (s32)(pnticonx + iconw) &&
                my >= (s32)pnticony && my < (s32)(pnticony + iconh + 18u)) { paintshow(); return 1; }
            return 0;
      }
      if (!pntopen) return 0;

      if (clk && mx >= (s32)(pntx + 8u) && mx < (s32)(pntx + 30u) &&
          my >= (s32)(pnty + 6u) && my < (s32)(pnty + 26u)) { paintclose(); return 1; }

      if (clk && mx >= (s32)pntsidex && mx < (s32)(pntsidex + pntsidew) &&
          my >= (s32)pntsidey && my < (s32)(pntsidey + pntsideh))
      {
            cursor_hide_nofence();
            paintcommit_sel();

            u32 cy0 = pntsidey + 24u;
            for (u32 i = 0u; i < pntncols; i++)
            {
                  u32 bx = pntsidex + 12u + ((i % 3u) * 32u), by = cy0 + ((i / 3u) * 28u);
                  if (mx >= (s32)bx && mx < (s32)(bx + 24u) && my >= (s32)by && my < (s32)(by + 20u))
                  { pntcolor = pntpal[i]; pnteraser = 0u; paintdrawsidebar(); gfxflush(); gfxcursorshow(); return 1; }
            }

            u32 sy0 = cy0 + 140u;
            for (u32 t = 0u; t < 6u; t++)
            {
                  u32 bx = pntsidex + 12u + ((t & 1u) * 48u), by = sy0 + ((t >> 1) * 34u);
                  if (mx >= (s32)bx && mx < (s32)(bx + 42u) && my >= (s32)by && my < (s32)(by + 28u))
                  { pnttool = (u8)t; pnteraser = 0u; paintdrawsidebar(); gfxflush(); gfxcursorshow(); return 1; }
            }

            u32 ty0 = sy0 + 130u;
            if (my >= (s32)ty0 && my < (s32)(ty0 + 28u))
            {
                  if (mx >= (s32)(pntsidex + 12u) && mx < (s32)(pntsidex + 54u)) { pnttool = 6u; pnteraser = 0u; }
                  else if (mx >= (s32)(pntsidex + 60u) && mx < (s32)(pntsidex + 102u)) { pnttool = 7u; pnteraser = 0u; }
            }
            else if (my >= (s32)(ty0 + 34u) && my < (s32)(ty0 + 62u))
            {
                  if (mx >= (s32)(pntsidex + 12u) && mx < (s32)(pntsidex + 54u)) pnteraser ^= 1u;
                  else if (mx >= (s32)(pntsidex + 60u) && mx < (s32)(pntsidex + 102u)) { pntbx1 = -1; gfxrect(pntcanvx, pntcanvy, pntcanvw, pntcanvh, pntbg); }
            }
            paintdrawsidebar(); gfxflush(); gfxcursorshow();
            return 1;
      }

      u8 lbtn = btn & 1u, rbtn = (btn >> 1) & 1u;
      int incanv = (mx >= (s32)pntcanvx && mx < (s32)(pntcanvx + pntcanvw) &&
                    my >= (s32)pntcanvy && my < (s32)(pntcanvy + pntcanvh));

      if ((lbtn || rbtn) && (incanv || pntdrawing))
      {
            s32 cx = clampi(mx, (s32)pntcanvx, (s32)(pntcanvx + pntcanvw - 1u));
            s32 cy = clampi(my, (s32)pntcanvy, (s32)(pntcanvy + pntcanvh - 1u));
            u32 col = (rbtn || pnteraser) ? pntbg : pntcolor;

            cursor_hide_nofence();

            if (!pnteraser && !rbtn && pnttool == 6u)
            {
                  if (clk) { paintcommit_sel(); paintflood(cx, cy, col); }
            }
            else if (!pnteraser && !rbtn && pnttool == 7u)
            {
                  if (!pntdrawing)
                  {
                        if (pntsel && cx >= pntsx0 && cx <= pntsx1 && cy >= pntsy0 && cy <= pntsy1)
                        { pntmoving = 1u; pntmvx = cx - pntsx0; pntmvy = cy - pntsy0; }
                        else
                        { paintcommit_sel(); paintxor_arm(); pntmoving = 0u; pntstartx = cx; pntstarty = cy; }
                        pntdrawing = 1u;
                  }

                  if (pntmoving)
                  {
                        s32 w = pntsx1 - pntsx0 + 1, h = pntsy1 - pntsy0 + 1;
                        s32 nx0 = clampi(cx - pntmvx, (s32)pntcanvx, (s32)(pntcanvx + pntcanvw) - w);
                        s32 ny0 = clampi(cy - pntmvy, (s32)pntcanvy, (s32)(pntcanvy + pntcanvh) - h);
                        paintxor_undo();
                        paintblit_rle(nx0, ny0, w, h, 1);
                        pntsx0 = nx0; pntsy0 = ny0; pntsx1 = nx0 + w - 1; pntsy1 = ny0 + h - 1;
                        paintmarquee(pntsx0, pntsy0, pntsx1, pntsy1);
                  }
                  else
                  {
                        paintxor_undo();
                        paintmarquee(pntstartx, pntstarty, cx, cy);
                  }
            }
            else if (!pnteraser && !rbtn && pnttool >= 1u && pnttool <= 5u)
            {
                  if (!pntdrawing) { paintcommit_sel(); paintxor_arm(); pntstartx = cx; pntstarty = cy; pntdrawing = 1u; }
                  else paintxor_undo();
                  paintshape_ex(pnttool, pntstartx, pntstarty, cx, cy, col, 1);
            }
            else
            {
                  if (!pntdrawing) paintcommit_sel();
                  if (pntdrawing && pntlastx >= 0) paintline_ex(pntlastx, pntlasty, cx, cy, col, 0);
                  else paintline_ex(cx, cy, cx, cy, col, 0);
                  pntdrawing = 1u;
                  pntlastx = cx; pntlasty = cy;
            }

            gfxflush(); gfxcursorshow();
            return 1;
      }
      else if (pntdrawing)
      {
            s32 cx = clampi(mx, (s32)pntcanvx, (s32)(pntcanvx + pntcanvw - 1u));
            s32 cy = clampi(my, (s32)pntcanvy, (s32)(pntcanvy + pntcanvh - 1u));

            if (!pnteraser && pnttool >= 1u && pnttool <= 5u)
            {
                  cursor_hide_nofence();
                  paintxor_undo();
                  paintshape_ex(pnttool, pntstartx, pntstarty, cx, cy, pntcolor, 0);
                  gfxflush(); gfxcursorshow();
            }
            else if (pnttool == 7u && pntmoving && !pnteraser)
            {
                  cursor_hide_nofence();
                  paintxor_undo();
                  s32 w = pntsx1 - pntsx0 + 1, h = pntsy1 - pntsy0 + 1;
                  paintblit_rle(pntsx0, pntsy0, w, h, 0);
                  paintmarquee(pntsx0, pntsy0, pntsx1, pntsy1);
                  gfxflush(); gfxcursorshow();
            }
            else if (pnttool == 7u && !pntmoving && !pnteraser)
            {
                  pntsx0 = (pntstartx < cx) ? pntstartx : cx;
                  pntsy0 = (pntstarty < cy) ? pntstarty : cy;
                  pntsx1 = (pntstartx > cx) ? pntstartx : cx;
                  pntsy1 = (pntstarty > cy) ? pntstarty : cy;

                  s32 w = pntsx1 - pntsx0 + 1, h = pntsy1 - pntsy0 + 1;
                  if (w >= 4 && h >= 4)
                  {
                        cursor_hide_nofence();
                        paintxor_undo();
                        paintcompile_clip(pntsx0, pntsy0, w, h);
                        pntsel = 1u;
                        paintmarquee(pntsx0, pntsy0, pntsx1, pntsy1);
                        gfxflush(); gfxcursorshow();
                  }
            }
            pntdrawing = pntmoving = 0u;
            pntlastx = pntlasty = pntstartx = pntstarty = -1;
      }
      return 0;
}

