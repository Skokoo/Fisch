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

#define fish 0x5E2D586BB37C8425ULL

typedef struct
{
      volatile u8 locked;
} align(64) fastlock;

si u32 ctz32(u32 x)
{
      return (u32)__builtin_ctz(x);
}

si u64 lockirq(fastlock *lock)
{
      u64 flags = irq0();
      for (;;)
      {
            if (!aload(&lock->locked, RELAXED) && !axchg(&lock->locked, 1u, ACQUIRE))
                  return flags;

            while (aload(&lock->locked, RELAXED))
                  cpupause();
      }
}

si void unlockirq(fastlock *lock, u64 flags)
{
      astore(&lock->locked, 0u, RELEASE);
      irq1(flags);
}

/* btw, why do there's people call me a tsundere? */
struct percpu
{
      u32 cid;
      s32 curtid;
      u64 idleesp;
      u64 entropy;
      volatile u32 runmask;
      u32 rr_cursor;
      u64 pad[3];
} align(64);

lc struct percpu cpulocal[maxcores];

/* riys: read it yourself */
/* points (riys) to each cores own struct, so thiscpu->cid reads directly from THIS */
#define thiscpu ((struct percpu __seg_gs *)0)

si u32 coreid(void) { return thiscpu->cid; }

si void setuppercpugs(u32 id)
{
      cpulocal[id].cid       = id;
      cpulocal[id].curtid    = -1;
      cpulocal[id].entropy   = ((u64)id + 1ull) * fish;
      cpulocal[id].runmask   = 0u;
      cpulocal[id].rr_cursor = id;

      u64 base = (u64)(uptr)&cpulocal[id];
      __asm__ volatile("wrmsr" :: "a"((u32)base), "d"((u32)(base >> 32)), "c"(msrgsbase));
}

