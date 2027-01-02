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

lc int adm(u8 opc, u32 nsid, u64 prp1, u32 cdw10, u32 cdw11)
{
      u16 s = admq.sqt;
      admq.sq[s] = (struct sqe){ .opc=opc, .cid=s, .nsid=nsid, .prp1=prp1, .cdw10=cdw10, .cdw11=cdw11 };
      admq.sqt = (s + 1u) & 15u;
      asmv("sfence" ::: "memory");
      *admq.sqdb = admq.sqt;

      for (;;) {
            u16 st = *(volatile u16 *)&admq.cq[admq.cqh].status;
            if ((st & 1u) == admq.cqp) {
                  asmv("lfence" ::: "memory");
                  if (!(admq.cqh = (admq.cqh + 1u) & 15u)) admq.cqp ^= 1u;
                  *admq.cqdb = admq.cqh;
                  return (st >> 1) == 0;
            }
            asmv("pause");
      }
}

lc int init(void)
{
      u64 bar0 = 0;
      for (u16 b = 0; b < 256u && !bar0; b++)
            for (u8 s = 0; s < 32u; s++) {
                  u32 id = pciread32((u8)b, s, 0, 0x00u);
                  if ((id & 0xFFFFu) != 0xFFFFu && (pciread32((u8)b, s, 0, 0x08u) >> 8) == 0x010802u) {
                        pciwrite32((u8)b, s, 0, 0x04u, (pciread32((u8)b, s, 0, 0x04u) | 0x06u) & ~(1u << 10));
                        bar0 = ((u64)pciread32((u8)b, s, 0, 0x14u) << 32) | (pciread32((u8)b, s, 0, 0x10u) & ~0x0FULL);
                        break;
                  }
            }
      if (!bar0) return 0;

      smpmap2mb(bar0, 0x10ull);
      mmio  = (volatile u8 *)(uptr)bar0;
      dstrd = (u32)((*(volatile u64 *)mmio >> 32) & 0x0Fu);

      if (*(volatile u32 *)(mmio + 0x14u) & 1u) {
            *(volatile u32 *)(mmio + 0x14u) = 0u;
            while (*(volatile u32 *)(mmio + 0x1Cu) & 1u) asmv("pause");
      }

      memset8(asq, 0, sizeof(asq));
      memset8(acq, 0, sizeof(acq));
      *(volatile u32 *)(mmio + 0x24u) = (15u << 16) | 15u;
      *(volatile u64 *)(mmio + 0x28u) = (u64)(uptr)asq;
      *(volatile u64 *)(mmio + 0x30u) = (u64)(uptr)acq;

      admq = (struct ring){
            .sq = asq, .cq = acq, .cqp = 1,
            .sqdb = (volatile u32 *)(mmio + 0x1000u),
            .cqdb = (volatile u32 *)(mmio + 0x1000u + (4u << dstrd))
      };

      *(volatile u32 *)(mmio + 0x14u) = (6u << 16) | (4u << 20) | 1u;
      while (!(*(volatile u32 *)(mmio + 0x1Cu) & 1u)) asmv("pause");

      memset8(idb, 0, 4096);
      if (!adm(0x06u, 1u, (u64)(uptr)idb, 0u, 0u)) return 0;

      maxlba = *(u64 *)idb;
      u8 lbapow  = (u8)((*(u32 *)(idb + 128 + ((idb[26] & 0x0Fu) * 4u)) >> 16) & 0xFFu);
      lbash  = (lbapow >= 9u) ? lbapow : 9u;
      lbaf   = 1u << lbash;

      u32 qcnt = (cpucount > 0 && cpucount <= maxq) ? cpucount : 1u;
      for (u64 off = 0; off < (u64)qcnt * ab; off += 0x200000ULL)
            smpmap2mb(abase + off, 0ull);

      u32 created = 0;
      for (u32 q = 0; q < qcnt; q++) {
            u16 qid = (u16)(q + 1u);
            u64 arena = abase + ((u64)q * ab);
            memset8(icq[q], 0, sizeof(icq[q]));
            memset8(isq[q], 0, sizeof(isq[q]));

            for (u32 s = 0; s < qd; s++) {
                  u64 base = arena + ((u64)s * sb);
                  isq[q][s] = (struct sqe){
                        .nsid = 1u, .cid = (u16)s, .prp1 = base, .prp2 = (u64)(uptr)prp[q][s]
                  };
                  for (u32 p = 0; p < spg - 1u; p++)
                        prp[q][s][p] = base + ((u64)(p + 1u) << 12);
            }

            if (!adm(0x05u, 0u, (u64)(uptr)icq[q], ((qd - 1u) << 16) | qid, 1u)) break;
            if (!adm(0x01u, 0u, (u64)(uptr)isq[q], ((qd - 1u) << 16) | qid, ((u32)qid << 16) | 1u)) break;

            ioq[q] = (struct ring){
                  .cqp = 1, .qid = (u8)qid, .sq = isq[q], .cq = icq[q], .arena = (u8 *)(uptr)arena,
                  .sqdb = (volatile u32 *)(mmio + 0x1000u + ((2u * qid) * (4u << dstrd))),
                  .cqdb = (volatile u32 *)(mmio + 0x1000u + ((2u * qid + 1u) * (4u << dstrd)))
            };
            created++;
      }

      actq = created;
      return created > 0;
}

