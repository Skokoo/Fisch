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

/*
    so, why did I name it "terminal" instead of "command guy"?
    actually, "command guy" is a pretty good idea, ahaha :D
    carry on.
*/

lc const u64 *tnext[termrows][termcols] align(64);
lc const u64 *tcurr[termrows][termcols] align(64);
lc u64        gatlas[4][128][8][4] align(64);
lc char       cmdline[termcols] align(64);
lc char       linebuf[termcols] align(64);

lc u32 cmdlen = 0u, trow = 0u, torg = 0u, rdirty = 0u;
lc u8  kshift = 0u, kctrl = 0u, ke0 = 0u, termopen = 0u, prevbtn = 0u, vmready = 0u, pwropen = 0u;

lc const u16 arc14[iconrad] = {
      0x9009u, 0x4007u, 0xB005u, 0x7004u, 0x6003u, 0x8002u, 0xC001u,
      0x3001u, 0xC000u, 0x7000u, 0x3000u, 0x1000u, 0x0000u, 0x0000u
};

lc const u64 termfont[96] align(64) = {
      0x0000000000000000ULL, 0x0018180018183C18ULL, 0x0000000000246666ULL, 0x0024247E247E2424ULL,
      0x00183E603C067C18ULL, 0x0062640810264600ULL, 0x0036495620503800ULL, 0x0000000000081018ULL,
      0x0020100808081020ULL, 0x0008102020201008ULL, 0x000024187E182400ULL, 0x000018187E181800ULL,
      0x0010081818000000ULL, 0x000000007E000000ULL, 0x0018180000000000ULL, 0x0040201008040200ULL,
      0x003C666E7666663CULL, 0x007E181818183818ULL, 0x007E060C1830663CULL, 0x003C66603860663CULL,
      0x0030307E32343830ULL, 0x003C66603E06067EULL, 0x003C66663E06063CULL, 0x000C0C183060607EULL,
      0x003C66663C66663CULL, 0x003C66607C66663CULL, 0x0018180000181800ULL, 0x0010081818001818ULL,
      0x006030180C183060ULL, 0x00007E00007E0000ULL, 0x00060C1830180C06ULL, 0x001800180C06663CULL,
      0x003C606E6A6E663CULL, 0x0066667E66663C18ULL, 0x003E66663E66663EULL, 0x003C66060606663CULL,
      0x001E36666666361EULL, 0x007E06061E06067EULL, 0x000606061E06067EULL, 0x007C66667606663CULL,
      0x006666667E666666ULL, 0x003C18181818183CULL, 0x003C6666606060F0ULL, 0x0066361E0E1E3666ULL,
      0x007E060606060606ULL, 0x006363636B7F7763ULL, 0x006666767E6E6666ULL, 0x003C66666666663CULL,
      0x000606063E66663EULL, 0x006C36666666663CULL, 0x0066361E3E66663EULL, 0x003C66603C06663CULL,
      0x001818181818187EULL, 0x003C666666666666ULL, 0x00183C6666666666ULL, 0x0063777F6B636363ULL,
      0x0066663C183C6666ULL, 0x001818183C666666ULL, 0x007E060C1830607EULL, 0x003C0C0C0C0C0C3CULL,
      0x0040201008040200ULL, 0x003C30303030303CULL, 0x000000000063361CULL, 0xFF00000000000000ULL,
      0x000000000010080CULL, 0x007C667C603C0000ULL, 0x003E66663E060606ULL, 0x003C6606663C0000ULL,
      0x007C66667C606060ULL, 0x003C067E663C0000ULL, 0x000C0C0C3E0C6C38ULL, 0x003E607C667C0000ULL,
      0x006666663E060606ULL, 0x003C1818181C0018ULL, 0x003C666060607000ULL, 0x0066361E36660606ULL,
      0x003C18181818181CULL, 0x006B6B7F7F360000ULL, 0x00666666663E0000ULL, 0x003C6666663C0000ULL,
      0x0006063E66663E00ULL, 0x0060607C66667C00ULL, 0x00060606663E0000ULL, 0x003E603C067C0000ULL,
      0x00386C0C0C3E0C0CULL, 0x007C666666660000ULL, 0x00183C6666660000ULL, 0x00367F7F6B630000ULL,
      0x00663C183C660000ULL, 0x003E607C66660000ULL, 0x007E0C18307E0000ULL, 0x007018180E181870ULL,
      0x0018181800181818ULL, 0x000E18187018180EULL, 0x000000000000324CULL, 0x00007E4242241800ULL
};

lc const char kmaplo[128] = {
      0,  27, '1','2','3','4','5','6','7','8','9','0','-','=','\b',
      '\t','q','w','e','r','t','y','u','i','o','p','[',']','\n',
      0,  'a','s','d','f','g','h','j','k','l',';','\'','`',
      0,  '\\','z','x','c','v','b','n','m',',','.','/', 0,
      '*', 0, ' ', 0
};

lc const char kmaphi[128] = {
      0,  27, '!','@','#','$','%','^','&','*','(',')','_','+','\b',
      '\t','Q','W','E','R','T','Y','U','I','O','P','{','}','\n',
      0,  'A','S','D','F','G','H','J','K','L',':','"','~',
      0,  '|','Z','X','C','V','B','N','M','<','>','?', 0,
      '*', 0, ' ', 0
};

#define pwrbtnx    (gfxw - 48u)
#define pwrbtny    (tbary + 6u)
#define pwrbtnw    34u
#define pwrbtnw2   108u
#define pwrbtnh    30u
#define pwrmenux   (gfxw - pwrbtnw2 - 14u)
#define pwrmenuy   (tbary - 62u)
#define pwrmenuh   56u

lc u32 pwrsave[pwrmenuh][pwrbtnw2] align(64);
lc u32 pwrmenu[pwrmenuh][pwrbtnw2] align(64);
lc const u16 pwrglyph[14] = {
      0x0180u, 0x0180u, 0x0180u, 0x0DB0u, 0x1998u, 0x318Cu, 0x318Cu,
      0x300Cu, 0x300Cu, 0x300Cu, 0x1818u, 0x0FF0u, 0x03C0u, 0x0000u
};

/* expands 2bit -> 64 2 pixel */
si u64 mask2px(u32 bits, u32 q)
{
      u64 p = (u64)((bits >> (q << 1)) & 3u);
      return (((p & 1ull) | ((p & 2ull) << 31)) * 0xFFFFFFFFULL);
}

si void tboot(void)
{
      if (likely(vmready)) return;
      vmready = 1u;
      u64 pal[4] = { pack2px(termfg), pack2px(termacc), pack2px(termerr), pack2px(termok) };
      u64 bg2 = pack2px(termbg);

      for (u32 c = 0u; c < 128u; c++)
      {
            u64 g = ((u32)(c - 32u) < 96u) ? termfont[c - 32u] : 0ull;
            for (u32 r = 0u; r < 8u; r++)
            {
                  u32 bits = (u32)(u8)(g >> (r << 3));
                  for (u32 q = 0u; q < 4u; q++)
                  {
                        u64 m = mask2px(bits, q), b = bg2 & ~m;
                        gatlas[0][c][r][q] = b | (pal[0] & m);
                        gatlas[1][c][r][q] = b | (pal[1] & m);
                        gatlas[2][c][r][q] = b | (pal[2] & m);
                        gatlas[3][c][r][q] = b | (pal[3] & m);
                  }
            }
      }
}

si u32 rphys(u32 vr)
{
      u32 i = torg + vr;
      return (i >= termrows) ? (i - termrows) : i;
}

si void blit(u32 c, u32 vr, const u64 * restrict g, int dir)
{
      u32 px = termgx + (c << 3), py = termgy + (vr * termrowh);
      u32 * restrict bp = &backbuf[py][px];

      if (dir && likely(vram != 0))
      {
            u32 * restrict vp = &vram[py * gfxw + px];
            for (u32 r = 0u; r < 8u; r++, bp += gfxw, vp += gfxw, g += 4)
            {
                  u64 a = g[0], b = g[1], d = g[2], e = g[3];
                  u64 *b64 = (u64 *)bp;
                  b64[0] = a; b64[1] = b; b64[2] = d; b64[3] = e;
                  asmv("movntiq %[a],0(%[v]); movntiq %[b],8(%[v]); movntiq %[d],16(%[v]); movntiq %[e],24(%[v]);"
                       :: [v]"r"(vp), [a]"r"(a), [b]"r"(b), [d]"r"(d), [e]"r"(e) : "memory");
            }
            return;
      }

      for (u32 r = 0u; r < 8u; r++, bp += gfxw, g += 4)
      {
            u64 *b64 = (u64 *)bp;
            b64[0] = g[0]; b64[1] = g[1]; b64[2] = g[2]; b64[3] = g[3];
      }
      if (dir && likely(gpucfg != 0)) gpuflushrect(px, py, 8u, 8u);
}

/* 2 cells -> 1 16x8 flush */
si void putpair_dir(u32 c, const u64 *g0, const u64 *g1)
{
      u32 pr = rphys(trow);
      tnext[pr][c]      = tcurr[trow][c]      = g0;
      tnext[pr][c + 1u] = tcurr[trow][c + 1u] = g1;
      blit(c, trow, g0, (gpucfg == 0));
      blit(c + 1u, trow, g1, (gpucfg == 0));
      if (likely(gpucfg != 0))
            gpuflushrect(termgx + (c << 3), termgy + (trow * termrowh), 16u, 8u);
}

si void commit(u32 vr, int dir)
{
      u32 pr = rphys(vr), chg = 0u;
      const u64 ** restrict nx = tnext[pr];
      const u64 ** restrict cr = tcurr[vr];
      for (u32 c = 0u; c < termcols; c++)
      {
            const u64 *g = nx[c];
            if (unlikely(g != cr[c])) { cr[c] = g; blit(c, vr, g, dir); chg = 1u; }
      }
      if (!dir && chg) rdirty |= (1u << vr);
}

si void wipe(u32 pr)
{
      repsto64(tnext[pr], (u64)&gatlas[0][0][0][0], termcols);
}

si void tflush(void)
{
      if (!rdirty) return;
      u32 f = (u32)__builtin_ctz(rdirty), l = 31u - (u32)__builtin_clz(rdirty);
      rdirty = 0u;
      u32 y0 = termgy + (f * termrowh), h = ((l - f) * termrowh) + 10u;
      int hit = ((u32)(curx + 16 - (s32)termgx) < ((termcols << 3) + 32u)) &
                ((u32)(cury + 16 - (s32)y0) < (h + 32u));
      if (unlikely(hit)) cursor_hide_nofence();
      gfxdirtyrect(termgx, y0, termcols << 3, h);
      gfxflush();
      if (unlikely(hit)) gfxcursorshow();
}

si void prompt(void)
{
      u32 pr = rphys(trow);
      const u64 **row = tnext[pr];
      const u64 *blank = &gatlas[0][0][0][0];
      row[0] = &gatlas[1]['>'][0][0];
      row[1] = blank;
      for (u32 i = 0u; i < cmdlen && (i + 2u) < termcols; i++)
            row[i + 2u] = &gatlas[0][(u8)cmdline[i] & 0x7Fu][0][0];
      if ((cmdlen + 2u) < termcols)
            row[cmdlen + 2u] = &gatlas[1]['_'][0][0];
      for (u32 c = cmdlen + 3u; c < termcols; c++)
            row[c] = blank;
}

si void nl(void)
{
      if (trow + 1u < termrows) { trow++; return; }
      torg = (torg + 1u >= termrows) ? 0u : (torg + 1u);
      wipe(rphys(termrows - 1u));
      for (u32 r = 0u; r < termrows; r++) commit(r, 0);
}

si void putpal(const char *s, u32 pal)
{
      u32 pr = rphys(trow);
      wipe(pr);
      const u64 **row = tnext[pr];
      for (u32 c = 0u; c < termcols && s[c]; c++)
            row[c] = &gatlas[pal][(u8)s[c] & 0x7Fu][0][0];
      commit(trow, 0);
      nl();
}

si void puts(const char *s)   { putpal(s, 0u); }
si void putacc(const char *s) { putpal(s, 1u); }
si void puterr(const char *s) { putpal(s, 2u); }
si void putok(const char *s)  { putpal(s, 3u); }

si u32 appstr(char *dst, u32 pos, const char *s)
{
      while (*s && pos + 1u < termcols) dst[pos++] = *s++;
      dst[pos] = 0;
      return pos;
}

si u32 appu64(char *dst, u32 pos, u64 v)
{
      char tmp[24];
      u32 n = 0u;
      do { tmp[n++] = (char)('0' + (v % 10ull)); v /= 10ull; } while (v);
      while (n && pos + 1u < termcols) dst[pos++] = tmp[--n];
      dst[pos] = 0;
      return pos;
}

#include "cmd.h"

lc void paintdrawicon(void);
lc int paintmouse(int mx, int my, u8 btn, u8 clk);

si void gfxtext(u32 x, u32 y, const char *s, u32 fg, u32 bg)
{
      u32 cx = x;
      u64 f2 = pack2px(fg), b2 = pack2px(bg);
      while (*s)
      {
            u8 c = (u8)*s++;
            if (cx + 8u > gfxw || y + 8u > gfxh) break;
            u64 g = ((u32)(c - 32u) < 96u) ? termfont[c - 32u] : 0ull;
            for (u32 r = 0u; r < 8u; r++)
                  swarglyph8((u64 *)&backbuf[y + r][cx], (u8)(g >> (r << 3)), f2, b2);
            cx += 8u;
      }
      if (cx > x) gfxdirtyrect(x, y, cx - x, 8u);
}

si void gfxtext_trans(u32 x, u32 y, const char *s, u32 fg)
{
      u32 cx = x;
      u64 f2 = pack2px(fg);
      while (*s)
      {
            u8 c = (u8)*s++;
            if (cx + 8u > gfxw || y + 8u > gfxh) break;
            u64 g = ((u32)(c - 32u) < 96u) ? termfont[c - 32u] : 0ull;
            for (u32 r = 0u; r < 8u; r++)
            {
                  u32 bits = (u32)(u8)(g >> (r << 3));
                  u64 *d = (u64 *)&backbuf[y + r][cx];
                  for (u32 q = 0u; q < 4u; q++)
                  {
                        u64 m = mask2px(bits, q);
                        d[q] = (d[q] & ~m) | (f2 & m);
                  }
            }
            cx += 8u;
      }
      if (cx > x) gfxdirtyrect(x, y, cx - x, 8u);
}

si void bigch(u32 x, u32 y, char ch, u32 fg)
{
      u64 g = termfont[(u8)ch - 32u];
      for (u32 r = 0u; r < 8u; r++)
      {
            u8 bits = (u8)(g >> (r << 3));
            u32 py = y + (r << 1);
            for (u32 b = 0u; b < 8u; b++)
                  if (bits & (1u << b))
                  {
                        u32 px = x + (b << 1);
                        backbuf[py][px] = backbuf[py][px + 1u] = backbuf[py + 1u][px] = backbuf[py + 1u][px + 1u] = fg;
                  }
      }
      gfxdirtyrect(x, y, 16u, 16u);
}

lc void termdrawicon(void)
{
      for (u32 row = 0u; row < iconh; row++)
      {
            u32 in = 0u, ea = 0u;
            if (row < iconrad) { u16 v = arc14[row]; in = v & 0xFFu; ea = v >> 8; }
            else if (row >= iconh - iconrad) { u16 v = arc14[iconh - 1u - row]; in = v & 0xFFu; ea = v >> 8; }

            u32 sx = iconx + in, sw = iconw - (in << 1), *p = &backbuf[icony + row][sx];
            for (u32 col = 0u; col < sw; col++) p[col] = swarblend(p[col], iconbg, 215u);

            u32 bc = (row < iconrad) ? iconbtop : iconbbot;
            if (row == 0u || row == iconh - 1u)
                  for (u32 col = 0u; col < sw; col++) p[col] = swarblend(p[col], bc, 175u);
            else
            {
                  p[0]       = swarblend(p[0], bc, 165u);
                  p[sw - 1u] = swarblend(p[sw - 1u], bc, 165u);
            }
            if (ea && in)
            {
                  u32 a = (ea * 175u) >> 8;
                  p[-1] = swarblend(p[-1], bc, a);
                  p[sw] = swarblend(p[sw], bc, a);
            }
      }
      gfxdirtyrect(iconx, icony, iconw, iconh);
      bigch(iconx + 12u, icony + 20u, '>', termacc);
      bigch(iconx + 28u, icony + 20u, '_', termfg);
      gfxtext_trans(iconx - 4u, icony + iconh + 8u, "Terminal", termfg);
}

si void frame(u32 cx, u32 cy, u32 cw, u32 ch, u32 alpha)
{
      gfxglass(cx, cy, cw, ch, shbg, alpha, shglow);
      gfxrect(cx, cy + ch - 1u, cw, 1u, shbdr);
      gfxrect(cx, cy + 1u, 1u, ch - 2u, shbdr);
      gfxrect(cx + cw - 1u, cy + 1u, 1u, ch - 2u, shbdr);
      gfxglass(cx + 1u, cy + 1u, cw - 2u, 30u, shtbar, 220u, shtglow);
}

lc void pwrdraw(void)
{
      gfxglass(pwrbtnx, pwrbtny, pwrbtnw, pwrbtnh, shbdr, 220u, shglow);
      u32 ox = pwrbtnx + 10u, oy = pwrbtny + 8u;
      for (u32 r = 0u; r < 14u; r++)
      {
            u16 row = pwrglyph[r];
            for (u32 c = 0u; c < 14u; c++)
                  if (row & (1u << (13u - c))) backbuf[oy + r][ox + c] = termfg;
      }
      gfxdirtyrect(ox, oy, 14u, 14u);
}

si void pwrshowmenu(void)
{
      cursor_hide_nofence();
      for (u32 r = 0u; r < pwrmenuh; r++)
            qcopy(pwrsave[r], &backbuf[pwrmenuy + r][pwrmenux], pwrbtnw2 >> 1);

      gfxglass(pwrmenux, pwrmenuy, pwrbtnw2, pwrmenuh, shbg, 238u, shglow);
      gfxrect(pwrmenux, pwrmenuy + 27u, pwrbtnw2, 1u, shbdr);
      gfxtext_trans(pwrmenux + 16u, pwrmenuy + 10u, "Restart", termfg);
      gfxtext_trans(pwrmenux + 16u, pwrmenuy + 37u, "Shutdown", termfg);

      for (u32 r = 0u; r < pwrmenuh; r++)
      {
            qcopy(pwrmenu[r], &backbuf[pwrmenuy + r][pwrmenux], pwrbtnw2 >> 1);
            qcopy(&backbuf[pwrmenuy + r][pwrmenux], pwrsave[r], pwrbtnw2 >> 1);
      }

      for (u32 step = 1u; step <= 8u; step++)
      {
            u32 h = (pwrmenuh * step) >> 3, y0 = pwrmenuy + pwrmenuh - h;
            for (u32 r = 0u; r < h; r++)
                  qcopy(&backbuf[y0 + r][pwrmenux], pwrmenu[r], pwrbtnw2 >> 1);
            gfxdirtyrect(pwrmenux, y0, pwrbtnw2, h);
            gfxflush();
            if (step < 8u) { u64 end = rdtsc64() + (animdelay * 3ULL); while (rdtsc64() < end) cpupause(); }
      }
      gfxcursorshow();
}

si void pwrhidemenu(void)
{
      cursor_hide_nofence();
      for (u32 step = 7u; step >= 1u; step--)
      {
            u32 h = (pwrmenuh * step) >> 3, y0 = pwrmenuy + pwrmenuh - h;
            for (u32 r = 0u; r < pwrmenuh - h; r++)
                  qcopy(&backbuf[pwrmenuy + r][pwrmenux], pwrsave[r], pwrbtnw2 >> 1);
            for (u32 r = 0u; r < h; r++)
                  qcopy(&backbuf[y0 + r][pwrmenux], pwrmenu[r], pwrbtnw2 >> 1);
            gfxdirtyrect(pwrmenux, pwrmenuy, pwrbtnw2, pwrmenuh);
            gfxflush();
            u64 end = rdtsc64() + (animdelay * 3ULL);
            while (rdtsc64() < end) cpupause();
      }
      for (u32 r = 0u; r < pwrmenuh; r++)
            qcopy(&backbuf[pwrmenuy + r][pwrmenux], pwrsave[r], pwrbtnw2 >> 1);
      gfxdirtyrect(pwrmenux, pwrmenuy, pwrbtnw2, pwrmenuh);
      gfxflush();
      gfxcursorshow();
}

lc int pwrclick(int mx, int my)
{
      if (mx >= (s32)pwrbtnx && mx < (s32)(pwrbtnx + pwrbtnw) &&
          my >= (s32)pwrbtny && my < (s32)(pwrbtny + pwrbtnh))
      {
            pwropen ^= 1u;
            if (pwropen) pwrshowmenu(); else pwrhidemenu();
            return 1;
      }
      if (!pwropen) return 0;
      if (mx >= (s32)pwrmenux && mx < (s32)(pwrmenux + pwrbtnw2) &&
          my >= (s32)pwrmenuy && my < (s32)(pwrmenuy + pwrmenuh))
      {
            if (my < (s32)(pwrmenuy + 28u)) { outb(0x64u, 0xFEu); for (;;) cpuhlt(); }
            outw(0x604u, 0x2000u); outw(0xB004u, 0x2000u);
            for (;;) cpuhlt();
      }
      pwropen = 0u;
      pwrhidemenu();
      return 1;
}

lc void base(void)
{
      gfxwallpaper();
      gfxfish(gfxw >> 1, (gfxh - 42u) >> 1, termacc, 36u);
      gfxtaskbar();
      termdrawicon();
      paintdrawicon();
      pwrdraw();
}

lc void termdesktop(void)
{
      tboot();
      fsboot();
      cursor_hide_nofence();
      base();
      lastsec = 0xFFu;
      for (u32 i = 0u; i < 8u; i++) prevgidx[i] = 0xFFu;
      nextrtctsc = 0ull;
      gfxflush();
      gfxclocktick();
      gfxcursorshow();
}

lc void termshow(void)
{
      if (termopen) return;
      tboot();
      fsboot();
      termopen = 1u;
      editmode = 0u;
      cursor_hide_nofence();
      base();
      lastsec = 0xFFu;
      for (u32 i = 0u; i < 8u; i++) prevgidx[i] = 0xFFu;
      nextrtctsc = 0ull;

      u32 mx = termx + (termw >> 1), my = termy + (termh >> 1);
      for (u32 s = 1u; s <= 10u; s++)
      {
            u32 cw = 180u + (((termw - 180u) * s * 205u) >> 11);
            u32 ch = 120u + (((termh - 120u) * s * 205u) >> 11);
            frame(mx - (cw >> 1), my - (ch >> 1), cw, ch, 195u);
            gfxflush();
            u64 end = rdtsc64() + (animdelay * 2ULL);
            while (rdtsc64() < end) cpupause();
      }

      frame(termx, termy, termw, termh, 215u);
      gfxrect(termx + 8u, termy + 6u, 22u, 20u, shbtnbg);
      gfxtext(termx + 15u, termy + 12u, "x", shbtnfg, shbtnbg);
      gfxtext_trans(termx + 38u, termy + 12u, "Terminal", termfg);
      gfxrect(termx + 10u, termy + 36u, termw - 20u, termh - 46u, termbg);

      repsto64(tnext, (u64)&gatlas[0][0][0][0], termrows * termcols);
      repsto64(tcurr, (u64)&gatlas[0][0][0][0], termrows * termcols);

      cmdlen = trow = torg = rdirty = 0u;
      puts("Welcome, fish eater");
      prompt();
      commit(trow, 0);
      rdirty = 0u;

      gfxflush();
      gfxclocktick();
      gfxcursorshow();
}

lc void termclose(void)
{
      if (!termopen) return;
      termopen = 0u;
      editmode = 0u;
      cursor_hide_nofence();
      u32 x0 = termx & ~1u, qw = ((termw + 1u) & ~1u) >> 1;
      for (u32 r = termy; r < termy + termh; r++)
            repmov64(&backbuf[r][x0], &basebuf[r][x0], qw);
      gfxdirtyrect(x0, termy, qw << 1, termh);
      termdrawicon();
      paintdrawicon();
      gfxflush();
      gfxcursorshow();
}

lc void termpoll(void)
{
      u8 st;
      int vramhit = 0, curoff = 0;

      while ((st = inb(ps2stat)) & ps2obf)
      {
            u8 b = inb(ps2data);
            if (st & ps2aux)
            {
                  if (!mpktidx && !(b & mpktack)) continue;
                  mpkt[mpktidx++] = b;
                  if (mpktidx == 3u)
                  {
                        mpktidx = 0u;
                        u8 fl = mpkt[0];
                        if (fl & mpktovf) continue;
                        curbtn = fl & 0x07u;
                        curx = clampi(curx + (s32)mpkt[1] - ((fl & mpktxneg) ? 256 : 0), 0, (s32)gfxw - 1);
                        cury = clampi(cury - ((s32)mpkt[2] - ((fl & mpktyneg) ? 256 : 0)), 0, (s32)gfxh - 1);
                        gfxcursormove();
                        u8 clk = (curbtn & 1u) & ~(prevbtn & 1u);
                        prevbtn = curbtn;
                        if (paintmouse(curx, cury, curbtn, clk)) continue;
                        if (unlikely(clk))
                        {
                              if (pwrclick(curx, cury)) continue;
                              if (!termopen &&
                                  curx >= (s32)iconx && curx < (s32)(iconx + iconw) &&
                                  cury >= (s32)icony && cury < (s32)(icony + iconh + 18u))
                              {
                                    termshow();
                              }
                              else if (termopen &&
                                       curx >= (s32)(termx + 8u) && curx < (s32)(termx + 30u) &&
                                       cury >= (s32)(termy + 6u) && cury < (s32)(termy + 26u))
                              {
                                    termclose();
                              }
                        }
                  }
                  continue;
            }

            if (b == sce0) { ke0 = 1u; continue; }
            if (ke0)
            {
                  ke0 = 0u;
                  if (b == scctrl) kctrl = 1u;
                  else if (b == (scctrl | screl)) kctrl = 0u;
                  continue;
            }

            if (b == scctrl) { kctrl = 1u; continue; }
            if (b == (scctrl | screl)) { kctrl = 0u; continue; }
            if (b == sclshf || b == scrshf) { kshift = 1u; continue; }
            if (b == (sclshf | screl) || b == (scrshf | screl)) { kshift = 0u; continue; }
            if (b & screl) continue;

            if (kctrl && b == sct) { if (!termopen) termshow(); continue; }

            if (editmode && termopen)
            {
                  if ((kctrl && b == scx) || b == scesc)
                  {
                        if (curoff) { gfxcursorshow(); curoff = 0; }
                        editexit(); vramhit = 0; continue;
                  }
                  if (kctrl && b == scs)
                  {
                        if (curoff) { gfxcursorshow(); curoff = 0; }
                        editsave(); vramhit = 0; continue;
                  }
                  char ch = kshift ? kmaphi[b] : kmaplo[b];
                  if (!ch) continue;
                  u32 py = termgy + (editvr * termrowh);
                  if (!curoff && ((u32)(curx + 16 - (s32)(termgx + (editvc << 3))) < 48u) & ((u32)(cury + 16 - (s32)py) < 42u))
                  { cursor_hide_nofence(); curoff = 1; }
                  if (ch == '\b') { if (editpop()) vramhit = 1; }
                  else if (ch == '\n' || (u8)ch >= 32u) { if (editpush(ch)) vramhit = 1; }
                  continue;
            }

            if ((b == scesc || (kctrl && b == scx)) && termopen) { termclose(); continue; }
            if (!termopen) continue;

            char ch = kshift ? kmaphi[b] : kmaplo[b];
            if (!ch) continue;

            if (ch == '\n')
            {
                  if (curoff) { gfxcursorshow(); curoff = 0; }
                  cmdexec();
                  vramhit = 0;
            }
            else if (ch == '\b' && cmdlen > 0u)
            {
                  u32 py = termgy + (trow * termrowh);
                  if (!curoff && ((u32)(curx + 16 - (s32)(termgx + ((cmdlen + 1u) << 3))) < 48u) & ((u32)(cury + 16 - (s32)py) < 42u))
                  { cursor_hide_nofence(); curoff = 1; }
                  cmdlen--;
                  putpair_dir(cmdlen + 2u, &gatlas[1]['_'][0][0], &gatlas[0][0][0][0]);
                  vramhit = 1;
            }
            else if ((u8)ch >= 32u && cmdlen + 4u < termcols)
            {
                  u32 py = termgy + (trow * termrowh);
                  if (!curoff && ((u32)(curx + 16 - (s32)(termgx + ((cmdlen + 2u) << 3))) < 48u) & ((u32)(cury + 16 - (s32)py) < 42u))
                  { cursor_hide_nofence(); curoff = 1; }
                  cmdline[cmdlen] = ch;
                  putpair_dir(cmdlen + 2u, &gatlas[0][(u8)ch & 0x7Fu][0][0], &gatlas[1]['_'][0][0]);
                  cmdlen++;
                  vramhit = 1;
            }
      }

      if (vramhit)
      {
            if (likely(vram != 0)) asmv("sfence" ::: "memory");
            if (curoff) gfxcursorshow();
      }
}

#include "paint.h"

