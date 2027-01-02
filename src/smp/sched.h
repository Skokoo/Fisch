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

#include "sync.h"
#include "apic.h"
#include "acpi.h"

struct taskslot
{
      u64 rsp;
      u64 canary;
      u32 homecore;
      u32 pad[11];
} align(64);

lc struct taskslot tasks[maxtasks];
lc u8 taskstacks[maxtasks][stacksize] align(64);

lc volatile u32 schedactive align(64) = 0;
lc volatile u32 taskcount align(64) = 0;

/* fake interrupt stack thing */
lc void spawn(void (*entry)(void), u32 core)
{
      u32 id = aadd(&taskcount, 1u, RELAXED);
      if (unlikely(id >= maxtasks)) return;

      u64 magic = fish ^ ((u64)id * fish);
      *(u64 *)(uptr)&taskstacks[id][0] = magic;

      u64 *sp = (u64 *)(uptr)(&taskstacks[id][stacksize]);
      *(--sp) = 0x10ull;
      *(--sp) = (u64)(uptr)&taskstacks[id][stacksize];
      *(--sp) = 0x202ull;
      *(--sp) = 0x08ull;
      *(--sp) = (u64)(uptr)entry;

      for (u32 i = 0; i < 15u; i++) *(--sp) = 0;

      u32 target = (core < cpucount) ? core : (id % (cpucount ? cpucount : 1u));
      tasks[id].rsp      = (u64)(uptr)sp;
      tasks[id].canary   = magic;
      tasks[id].homecore = target;

      aor(&cpulocal[target].runmask, (1u << id), RELEASE);
}

/* random spin and atomically claims a task using lock cmpxchg */
si s32 steal_from(volatile u32 *maskptr, u32 spin, u32 inject_bit)
{
      u32 pool = aload(maskptr, ACQUIRE);
      while (pool)
      {
            u32 rot  = (pool >> spin) | (pool << ((32u - spin) & 31u));
            u32 next = (ctz32(rot) + spin) & 31u;
            u32 bit  = 1u << next;
            u32 rep  = (pool & ~bit) | inject_bit;

            if (likely(acas(maskptr, &pool, rep)))
                  return (s32)next;
      }
      return -1;
}

u64 schedtick(u64 rsp)
{
      *apiceoiptr = 0;

      if (unlikely(!aload(&schedactive, RELAXED)))
            return rsp;

      u32 cid = thiscpu->cid;
      s32 cur = thiscpu->curtid;
      volatile u32 *mymask = &cpulocal[cid].runmask;

      u32 local = aload(mymask, RELAXED);
      u32 ncpus = cpucount;

      if (likely(cur >= 0 && local == 0u && ncpus <= 1u))
            return rsp;

      if (cur < 0)
      {
            thiscpu->idleesp = rsp;
      }
      else
      {
            if (unlikely(*(u64 *)(uptr)&taskstacks[cur][0] != tasks[cur].canary))
            {
                  for (;;) cpuhlt();
            }
            tasks[cur].rsp = rsp;
      }

      /* SplitMix64. */
      u32 tsc_lo;
      __asm__ volatile("rdtsc" : "=a"(tsc_lo) :: "edx");
      u64 mix = (thiscpu->entropy += fish) ^ ((u64)(u32)cur << 32) ^ tsc_lo;
      mix = (mix ^ (mix >> 30)) * fish;
      u32 spin = (u32)((mix ^ (mix >> 31)) >> 59);

      u32 inject = (cur >= 0) ? (1u << (u32)cur) : 0u;

      if (likely(local))
      {
            s32 next = steal_from(mymask, spin, inject);
            if (likely(next >= 0))
            {
                  thiscpu->curtid = next;
                  return tasks[next].rsp;
            }
      }

      if (ncpus > 1u)
      {
            u32 victim = (cid + 1u + (thiscpu->rr_cursor++ % (ncpus - 1u))) % ncpus;
            s32 stolen = steal_from(&cpulocal[victim].runmask, spin, 0u);
            if (stolen >= 0)
            {
                  if (inject) aor(mymask, inject, RELEASE);
                  thiscpu->curtid = stolen;
                  return tasks[stolen].rsp;
            }
      }

      return (cur >= 0) ? rsp : thiscpu->idleesp;
}

si void startsched(void)
{
      astore(&schedactive, 1, RELEASE);
}
