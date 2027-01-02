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

/* so far, i got annoyed by this thing :D */
/* why didn't i just go to.. idk. instead of making this? */
/* get ready to see some hyper cute, "kawaii" code! */

lc u32 * restrict vram = 0;
lc u32 backbuf[gfxh][gfxw] align(64);
lc u32 basebuf[gfxh][gfxw] align(64);
lc volatile u64 dirtymask[tilewords] align(64);

lc u64 wallscan[gfxh] align(64);
lc u64 gmask[256][4] align(64);
lc u64 clklut[clkglyphs][8][4] align(64);
lc u64 curmask[curh][curpacks] align(64);
lc u64 curfg[2][curh][curpacks] align(64);

lc u64 fishrun[fishmaxrun] align(64);
lc u32 fishcnt = 0u, fishcx = 0u, fishcy = 0u, fishal = 0u;

lc s32 curx = (s32)(gfxw >> 1), cury = (s32)(gfxh >> 1), oldcurx = -1, oldcury = -1;
lc u8  curbtn = 0, mpkt[3], mpktidx = 0, lastsec = 0xFFu, gbooted = 0u, hasbase = 0u;
lc u64 nextrtctsc = 0;
lc u8  prevgidx[clknchars] = { 0xFFu, 0xFFu, 0xFFu, 0xFFu, 0xFFu, 0xFFu, 0xFFu, 0xFFu };

/* 16x16 cursor squished into 2 bits per pixel (0=clear, 1=black outline, 2=white/blue fill)! */
lc const u32 curshape[curh] = {
      0x00000001u, 0x00000005u, 0x00000019u, 0x00000069u,
      0x000001A9u, 0x000006A9u, 0x00001AA9u, 0x00006AA9u,
      0x0001AAA9u, 0x0006AAA9u, 0x001AAAA9u, 0x00056AA9u,
      0x00019AA9u, 0x00066699u, 0x00018185u, 0x00006060u
};

lc const u64 clkfont[clkglyphs] align(64) = {
      0x3C66666E7666663CULL, 0x7E18181818183818ULL, 0x7E060C183060663CULL,
      0x3C6660386060663CULL, 0x30307E3234383030ULL, 0x3C66603E0606667EULL,
      0x3C66663E0606663CULL, 0x0C0C18306060607EULL, 0x3C66663C6666663CULL,
      0x3C66607C6666663CULL, 0x0018180000181800ULL
};

