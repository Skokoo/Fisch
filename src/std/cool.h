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

/* since when */

typedef __UINT8_TYPE__   u8;
typedef __UINT16_TYPE__  u16;
typedef __UINT32_TYPE__  u32;
typedef __INT32_TYPE__   s32;
typedef __UINT64_TYPE__  u64;
typedef __UINTPTR_TYPE__ uptr;
typedef __INT64_TYPE__ s64;                                                  typedef __INT32_TYPE__ s32;                                              

typedef __builtin_va_list va_list;
#define va_start __builtin_va_start
#define va_arg   __builtin_va_arg
#define va_end   __builtin_va_end

#define likely(x)   __builtin_expect(!!(x), 1)
#define unlikely(x) __builtin_expect(!!(x), 0)
#define asmv(...)   __asm__ volatile(__VA_ARGS__)

#define _cat(a, b) a##b
#define cat(a, b)  _cat(a, b)

#include "magic.h"

#define mkload(n, t) si t load##n(const void *ptr) { t val; __builtin_memcpy(&val, ptr, sizeof(t)); return val; }
mkload(16, u16)
mkload(64, u64)
#undef mkload

#define mkout(sfx, t) si void out##sfx(u16 port, t val) { asmv("out" #sfx " %0, %1" :: "a"(val), "Nd"(port)); }
mkout(b, u8)
mkout(w, u16)
mkout(l, u32)
#undef mkout

#define mkin(sfx, t) si t in##sfx(u16 port) { t val; asmv("in" #sfx " %1, %0" : "=a"(val) : "Nd"(port)); return val; }
mkin(b, u8)
mkin(w, u16)
mkin(l, u32)
#undef mkin

#define mknt(n, sfx, t) si void ntstore##n(volatile t *dst, t val) { asmv("movnti" sfx " %1, %0" : "=m"(*dst) : "r"(val) : "memory"); }
mknt(32, "",  u32)
mknt(64, "q", u64)
#undef mknt

si u64 rdmsr(u32 msr) { u32 low, high; asmv("rdmsr" : "=a"(low), "=d"(high) : "c"(msr)); return ((u64)high << 32) | low; }
si void wrmsr(u32 msr, u64 val) { asmv("wrmsr" :: "a"((u32)val), "d"((u32)(val >> 32)), "c"(msr)); }

si u64 irqsave(void) { u64 flags; asmv("pushfq; popq %0; cli" : "=r"(flags) :: "memory"); return flags; }
si void irqrest(u64 flags) { asmv("pushq %0; popfq" :: "r"(flags) : "memory", "cc"); }

#define irq0()  irqsave()
#define irq1(f) irqrest(f)

#define irqguard() \
      for (u64 cat(_flags, __LINE__) = irqsave(), cat(_done, __LINE__) = 0; \
           !cat(_done, __LINE__); \
           irqrest(cat(_flags, __LINE__)), cat(_done, __LINE__) = 1)

si void memcpy8(void *dst, const void *src, u64 count) { asmv("rep movsb" : "+D"(dst), "+S"(src), "+c"(count) :: "memory"); }
si void memset8(void *dst, u8 val, u64 count) { asmv("rep stosb" : "+D"(dst), "+c"(count) : "a"(val) : "memory"); }
si void memcpy32(void *dst, const void *src, u64 count) { asmv("rep movsl" : "+D"(dst), "+S"(src), "+c"(count) :: "memory"); }
si void memset32(volatile void *dst, u32 val, u64 count) { asmv("rep stosl" : "+D"(dst), "+c"(count) : "a"(val) : "memory"); }

typedef struct packed
{
      u32 flags, mem_lower, mem_upper, boot_device, cmdline;
      u32 mods_count, mods_addr, syms[4], mmap_length, mmap_addr;
} mbinfo;

typedef struct packed
{
      u32 size;
      u64 addr, len;
      u32 type;
} mbmmap;

pure
si u64 ramb(const mbinfo * restrict mb)
{
      if (!mb) return 0;
      if (!(mb->flags & mbflagmmap))
            return (mb->flags & mbflagmem) ? (((u64)mb->mem_lower + mb->mem_upper) >> 10) : 0;

      u64 totalbytes = 0;
      for (uptr cur = mb->mmap_addr, end = cur + mb->mmap_length; cur < end;)
      {
            const mbmmap *entry = (const mbmmap *)cur;
            if (entry->type == mbmmapavail) totalbytes += entry->len;
            cur += entry->size + 4u;
      }
      return totalbytes >> 20;
}
