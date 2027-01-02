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
#include "vq.h"

/* no copy */
si void txreflect(u32 rxid, u32 totallen)
{
      u16 txslot = txavailidx & vqmask;
      u64 rxphys = rxq.desc[rxid].addr;
      u64 meta   = (u64)totallen;

      rxq.desc[rxid].addr   = txq.desc[txslot].addr;
      txq.desc[txslot].addr = rxphys;
      __builtin_memcpy(&txq.desc[txslot].len, &meta, sizeof(u64));

      txavailidx++;
      txpending++;
}

si void netprocess(u32 rxid, u8 *rawbuf, u32 totallen)
{
      u32 len   = totallen - vionethdrlen;
      u8 *frame = rawbuf + vionethdrlen;

      if (unlikely(len < sizeof(struct ethhdr) + sizeof(struct ip4hdr)))
      {
            if (((struct ethhdr *)frame)->type == ethtypearp)
                  arpreply(rxid, frame, len);
            return;
      }

      struct ethhdr *eth = (struct ethhdr *)frame;
      struct ip4hdr *ip  = (struct ip4hdr *)(frame + sizeof(*eth));

      /* "is it ipv4?" and "is it for my ip?" in a uh bitwise "xoror" */
      if (unlikely(((eth->type ^ ethtypeip4) | (ip->dst ^ netip)) != 0u))
      {
            if (eth->type == ethtypearp)
                  arpreply(rxid, frame, len);
            return;
      }

      u32 iphlen = (ip->verihl & 0x0Fu) << 2;
      if (likely(ip->proto == ipprotoudp))
      {
            if (unlikely(len < sizeof(struct ethhdr) + iphlen + sizeof(struct udphdr) + sizeof(struct fischpkt))) return;
            struct udphdr   *udp = (struct udphdr *)((u8 *)ip + iphlen);
            struct fischpkt *pkt = (struct fischpkt *)((u8 *)udp + sizeof(*udp));

            u64 seq = pkt->seq;
            if (likely(pkt->magic == (fish ^ (seq * fish))))
            {
                  netrxpackets++;

                  ethreplyip4(eth);
                  swapip64(&ip->src);
                  swapport32(&udp->srcport);
                  udp->csum = 0;

                  u64 nextseq   = seq + 1ull;
                  pkt->magic    = fish ^ (nextseq * fish);
                  pkt->seq      = nextseq;
                  pkt->payload0 ^= fish;
                  pkt->payload1 += 1ull;

                  txreflect(rxid, totallen);
            }
            return;
      }

      if (ip->proto == ipprotoicmp && len >= sizeof(struct ethhdr) + iphlen + sizeof(struct icmphdr))
      {
            struct icmphdr *icmp = (struct icmphdr *)((u8 *)ip + iphlen);
            if (icmp->type == 8u)
            {
                  ethreplyip4(eth);
                  swapip64(&ip->src);
                  /* add 8 instead of resumming */
                  icmp->type = 0u;
                  u32 csum   = (u32)icmp->csum + 0x0008u;
                  icmp->csum = (u16)((csum & 0xFFFFu) + (csum >> 16));

                  txreflect(rxid, totallen);
            }
      }
}

si void netpoll(void)
{
      u16 usedidx = *(volatile u16 *)&rxq.used.idx;
      if (likely(rxlastused == usedidx)) return;

      u16 availidx = rxq.avail.idx;
      do
      {
            u16 idx = rxlastused & vqmask;
            u32 id  = rxq.used.ring[idx].id;
            u32 len = rxq.used.ring[idx].len;

            if (likely(len > vionethdrlen))
                  netprocess(id, (u8 *)(uptr)rxq.desc[id].addr, len);

            rxq.avail.ring[availidx & vqmask] = (u16)id;
            availidx++;
            rxlastused++;
      } while (rxlastused != usedidx);

      asmv("sfence" ::: "memory");
      rxq.avail.idx = availidx;

      if (likely(txpending))
      {
            txq.avail.idx = txavailidx;
            vionotify(1u);
            txpending = 0;
      }
}

