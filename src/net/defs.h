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

#define bswap16(x)       __builtin_bswap16(x)
#define pcicfgaddr(b,s,f,o) ((1u << 31) | ((u32)(b) << 16) | ((u32)(s) << 11) | ((u32)(f) << 8) | ((o) & 0xFCu))
#define vionotify(q)     outw(netiobase + vioqnotify, (q))
#define viostatus(v)     outb(netiobase + viodevstatus, (v))
#define viosetq(q, addr) do { outw(netiobase + vioqselect, (q)); outl(netiobase + vioqaddr, (u32)((uptr)(addr) >> 12)); } while (0)

/* swaps two adjacent numbers (like src/dst ip or ports) in one reg rotation instead of using a tmp var */
#define mkswap(n, t, s) si void swap##n(void *p) { t v; __builtin_memcpy(&v, p, sizeof(t)); v = (v >> (s)) | (v << (s)); __builtin_memcpy(p, &v, sizeof(t)); }
mkswap(ip64, u64, 32)
mkswap(port32, u32, 16)
#undef mkswap

#define macset48(dst, m48) do { \
      u64 _c = (load64(dst) & ~macmask48) | ((m48) & macmask48); \
      __builtin_memcpy((dst), &_c, sizeof(u64)); \
} while (0)

/* overwrites the 6byte dst, src (mac), and 2byte ipv4 ethertype all at once using two 64bit copies */
#define ethreplyip4(eth) do { \
      u64 _sm = load64((eth)->src) & macmask48; \
      __builtin_memcpy((eth)->dst, &_sm, sizeof(u64)); \
      __builtin_memcpy((eth)->src, &netmacip4q, sizeof(u64)); \
} while (0)

#define arpreply(rxid, frame, len) do { \
      if ((len) >= sizeof(struct ethhdr) + sizeof(struct arppkt)) \
      { \
            struct ethhdr *_e = (struct ethhdr *)(frame); \
            struct arppkt *_a = (struct arppkt *)((frame) + sizeof(*_e)); \
            if (_a->oper == bswap16(1u) && _a->tpa == netip) \
            { \
                  u64 _sm = load64(_e->src) & macmask48; \
                  macset48(_e->dst, _sm); \
                  macset48(_e->src, netmacip4q); \
                  _a->oper = bswap16(2u); \
                  macset48(_a->tha, _sm); \
                  _a->tpa = _a->spa; \
                  macset48(_a->sha, netmacip4q); \
                  _a->spa = netip; \
                  txreflect((rxid), vionethdrlen + sizeof(*_e) + sizeof(*_a)); \
            } \
      } \
} while (0)

struct packed ethhdr
{
      u8  dst[6];
      u8  src[6];
      u16 type;
};

struct packed arppkt
{
      u16 htype;
      u16 ptype;
      u8  hlen;
      u8  plen;
      u16 oper;
      u8  sha[6];
      u32 spa;
      u8  tha[6];
      u32 tpa;
};

struct packed ip4hdr
{
      u8  verihl;
      u8  tos;
      u16 totlen;
      u16 id;
      u16 fragoff;
      u8  ttl;
      u8  proto;
      u16 csum;
      u32 src;
      u32 dst;
};

struct packed icmphdr
{
      u8  type;
      u8  code;
      u16 csum;
      u16 id;
      u16 seq;
};

struct packed udphdr
{
      u16 srcport;
      u16 dstport;
      u16 len;
      u16 csum;
};

struct packed fischpkt
{
      u64 magic;
      u64 seq;
      u64 payload0;
      u64 payload1;
};

