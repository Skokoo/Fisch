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

lc u32 pciread32(u8 bus, u8 slot, u8 func, u8 off)
{
      outl(pciaddrport, pcicfgaddr(bus, slot, func, off));
      return inl(pcidataport);
}

lc void pciwrite32(u8 bus, u8 slot, u8 func, u8 off, u32 val)
{
      outl(pciaddrport, pcicfgaddr(bus, slot, func, off));
      outl(pcidataport, val);
}

lc int netinit(u32 ipaddr)
{
      netip = ipaddr;

      for (u16 bus = 0; bus < 256u; bus++)
      {
            for (u8 slot = 0; slot < 32u; slot++)
            {
                  u32 id = pciread32((u8)bus, slot, 0, 0x00u);
                  if ((id & 0xFFFFu) == virtiovendor && ((id >> 16) == virtionetdev))
                  {
                        u32 cmd = pciread32((u8)bus, slot, 0, 0x04u);
                        pciwrite32((u8)bus, slot, 0, 0x04u, cmd | 0x05u);

                        u32 bar0 = pciread32((u8)bus, slot, 0, 0x10u);
                        if (bar0 & 1u)
                        {
                              netiobase = (u16)(bar0 & 0xFFFCu);
                              break;
                        }
                  }
            }
            if (netiobase) break;
      }

      if (!netiobase) return 0;

      viostatus(0u);
      viostatus(viostatusack | viostatusdrv);

      u32 features = inl(netiobase + viodevfeatures);
      outl(netiobase + viogstfeatures, features & (viofmac | viofanylayout));

      u8 mac[6];
      for (u32 i = 0; i < 6u; i++)
            mac[i] = inb(netiobase + viomacoffset + (u16)i);
      netmacip4q = (load64(mac) & macmask48) | ((u64)ethtypeip4 << 48);

      memset8(&rxq, 0, sizeof(rxq));
      memset8(&txq, 0, sizeof(txq));
      memset8(rxbufs, 0, sizeof(rxbufs));
      memset8(txbufs, 0, sizeof(txbufs));

      rxq.avail.flags = vqavailnoint;
      txq.avail.flags = vqavailnoint;

      for (u16 i = 0; i < vqsize; i++)
      {
            rxq.desc[i] = (struct vqdesc){
                  .addr  = (u64)(uptr)rxbufs[i],
                  .len   = netbufsize,
                  .flags = vqdescwrite,
                  .next  = 0,
            };
            rxq.avail.ring[i] = i;

            txq.desc[i] = (struct vqdesc){
                  .addr  = (u64)(uptr)txbufs[i],
                  .len   = 0u,
                  .flags = 0u,
                  .next  = 0u,
            };
            txq.avail.ring[i] = i;
      }

      viosetq(0u, &rxq);
      viosetq(1u, &txq);

      asmv("sfence" ::: "memory");
      rxq.avail.idx = vqsize;

      viostatus(viostatusack | viostatusdrv | viostatusok);
      vionotify(0u);
      return 1;
}

