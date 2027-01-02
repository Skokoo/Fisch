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

#include "wakeme.h"
#include "sync.h"
#include "desc.h"
#include "paging.h"
#include "apic.h"
#include "acpi.h"
#include "sched.h"

struct packed trampdata
{
      u64 magic;
      u32 slot;
      u32 pml4;
      u64 stacks;
      u64 entry;
};

lc volatile u32 cpusonline align(64) = 1;
u8 apstacks[maxcores][4096] align(64);

void apentry(void)
{
      __asm__ volatile("lgdt %0; lidt %1" :: "m"(gp), "m"(idtp));
      apicon();

      u32 myid = aadd(&cpusonline, 1, SEQ_CST);
      setuppercpugs(myid);

      while (!aload(&schedactive, ACQUIRE))
            cpupause();

      apictimer(timerquantum);
      __asm__ volatile("sti");
      for (;;) cpuhlt();
}

lc void smpinit(void)
{
      gdtinit();
      idtinit();
      setuppercpugs(0);

      smpmap2mb(trampaddr, 0);
      findcpus();
      smpmap2mb(apicbase, 0x10ull);
      apicon();
      /* coffee the 16bit trampoline to 0x8000, stamps in [], and voom long name pulses to wake sleepy thing */
      if (cpucount > 1)
      {
            u64 cr3;
            __asm__ volatile("mov %%cr3, %0" : "=r"(cr3));

            u32 trampsize = (u32)((uptr)wakemeend - (uptr)wakeme);
            memcpy8((void *)(uptr)trampaddr, (const void *)(uptr)wakeme, trampsize);

            u8 *tbase = (u8 *)(uptr)trampaddr;
            *(volatile struct trampdata *)(tbase + trampsize - sizeof(struct trampdata)) =
                  (struct trampdata){ fish, 1u, (u32)cr3, (u64)(uptr)apstacks, (u64)(uptr)apentry };

            __asm__ volatile("" ::: "memory");

            while (apicread(apicicrlo) & (1u << 12)) cpupause();
            apicwrite(apicicrhi, 0);
            apicwrite(apicicrlo, ipiinit);
            pitdelay(10);

            for (u32 a = 0; a < 2u && aload(&cpusonline, ACQUIRE) < cpucount; a++)
            {
                  while (apicread(apicicrlo) & (1u << 12)) cpupause();
                  apicwrite(apicicrhi, 0);
                  apicwrite(apicicrlo, ipisipi | (trampaddr >> 12));
                  pitdelay(1);
            }

            for (u32 t = 0; t < apspintimeout && aload(&cpusonline, ACQUIRE) < cpucount; t++)
                  cpupause();
      }
}

