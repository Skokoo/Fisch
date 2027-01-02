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

#include "defs.h"

si u32 reap(struct ring * restrict r)
{
      u16 head = r->cqh; u8 phase = r->cqp; u32 done = 0;
      struct cqe * restrict cq = r->cq;
      while ((*(volatile u16 *)&cq[head].status & 1u) == phase) {
            if (!(head = (head + 1u) & qm)) phase ^= 1u;
            done++;
      }
      if (likely(done)) {
            asmv("lfence" ::: "memory");
            r->cqh = head; r->cqp = phase; r->inf -= (u16)done;
            *r->cqdb = head;
      }
      return done;
}

lc void fire(u32 core, u8 opc, u64 lba, u32 mb)
{
      struct ring * restrict r = &ioq[core];
      u32 slots = mb >> 1, sec = sb >> lbash;
      if (slots > qd - 1u) slots = qd - 1u;

      u16 tail = r->sqt;
      struct sqe * restrict sq = r->sq;
      for (u32 i = 0; i < slots; i++, lba += sec, tail = (tail + 1u) & qm) {
            sq[tail].opc = opc; sq[tail].cdw10 = (u32)lba; sq[tail].cdw11 = (u32)(lba >> 32); sq[tail].cdw12 = sec - 1u;
      }
      r->sqt = tail; r->inf += (u16)slots;
      asmv("sfence" ::: "memory");
      *r->sqdb = tail;
}

si void wait(u32 core)
{
      struct ring * restrict r = &ioq[core];
      while (r->inf) if (!reap(r)) asmv("pause");
}

lc void blast(u32 core, u8 opc, u64 lba, u32 mb)
{
      struct ring * restrict r = &ioq[core];
      u32 rem = mb >> 1, sec = sb >> lbash;
      u16 tail = r->sqt, maxq = qd - 1u;
      struct sqe * restrict sq = r->sq;

      while (rem || r->inf) {
            u32 pushed = 0;
            while (rem && r->inf < maxq) {
                  sq[tail].opc = opc; sq[tail].cdw10 = (u32)lba; sq[tail].cdw11 = (u32)(lba >> 32); sq[tail].cdw12 = sec - 1u;
                  lba += sec; tail = (tail + 1u) & qm;
                  r->inf++; rem--; pushed++;
            }
            if (pushed) { r->sqt = tail; asmv("sfence" ::: "memory"); *r->sqdb = tail; }
            if (!reap(r)) asmv("pause");
      }
}

