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

/* trust me, nobody else is using 64mb right here */

struct packed sqe
{
      u8 opc, flags; u16 cid; u32 nsid;
      u64 rsvd1, mptr, prp1, prp2;
      u32 cdw10, cdw11, cdw12, cdw13, cdw14, cdw15;
};

struct packed cqe {
      u32 dw0, dw1;
      u16 sqh, sqid, cid, status;
};

struct ring {
      u16 sqt, cqh, inf;
      u8  cqp, qid;
      volatile u32 *sqdb, *cqdb;
      struct sqe *sq;
      struct cqe *cq;
      u8 *arena;
      u64 pad[2];
} align(64);

lc struct sqe asq[16] align(4096);
lc struct cqe acq[16] align(4096);
lc struct sqe isq[maxq][qd] align(4096);
lc struct cqe icq[maxq][qd] align(4096);
lc u64 prp[maxq][qd][spg] align(4096);
lc u8  idb[4096] align(4096);

lc struct ring admq, ioq[maxq];
lc volatile u8 *mmio = 0;
lc u32 dstrd = 0, lbaf = 512, lbash = 9, actq = 0;
lc u64 maxlba = 0;

