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

struct packed vqdesc
{
      u64 addr;
      u32 len;
      u16 flags;
      u16 next;
};

struct packed vqavail
{
      u16 flags;
      u16 idx;
      u16 ring[vqsize];
};

struct packed vqusedel
{
      u32 id;
      u32 len;
};

struct packed vqused
{
      u16 flags;
      u16 idx;
      struct vqusedel ring[vqsize];
};

/* just wonder why :D */
struct align(4096) virtqueue
{
      struct vqdesc  desc[vqsize];
      struct vqavail avail;
      u8             pad[4096 - ((sizeof(struct vqdesc) * vqsize + sizeof(struct vqavail)) & 4095u)];
      struct vqused  used;
};

lc struct virtqueue rxq align(4096);
lc struct virtqueue txq align(4096);
lc u8 rxbufs[vqsize][netbufsize] align(64);
lc u8 txbufs[vqsize][netbufsize] align(64);

lc u16 netiobase    = 0;
lc u16 rxlastused   = 0;
lc u16 txavailidx   = 0;
lc u16 txpending    = 0;
lc u64 netmacip4q   = 0;
lc u32 netip        = 0;
lc u64 netrxpackets = 0;

