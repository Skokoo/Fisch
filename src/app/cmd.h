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

/*
    speech
*/
struct fsnode
{
      char name[16];
      u32  size;
      u32  used;
};

lc u8            fssec[4096] align(4096);
lc struct fsnode fsdir[fsmax] align(64);
lc u8            fsdata[fsmax][fsblk] align(64);
lc u8            fsready = 0u, editmode = 0u, editslot = 0u, editsaved = 0u;
lc u32           editlen = 0u, editvr = 0u, editvc = 0u;

si void qcopy(void *dst, const void *src, u32 qwords)
{
      u64 *d = (u64 *)dst;
      const u64 *s = (const u64 *)src;
      for (u32 i = 0u; i < qwords; i++) d[i] = s[i];
}

si void nvmelba(u64 lba, int write)
{
      if (!mmio || !actq) return;
      struct ring *q = &ioq[0];
      u16 s = q->sqt;
      q->sq[s] = (struct sqe){
            .opc   = write ? 0x01u : 0x02u,
            .cid   = s,
            .nsid  = 1u,
            .prp1  = (u64)(uptr)fssec,
            .cdw10 = (u32)(lba & 0xFFFFFFFFull),
            .cdw11 = (u32)(lba >> 32),
            .cdw12 = 0u
      };
      q->sqt = (s + 1u) & qm;
      asmv("sfence" ::: "memory");
      *q->sqdb = q->sqt;

      for (u32 spin = 0u; spin < 2000000u; spin++)
      {
            u16 st = *(volatile u16 *)&q->cq[q->cqh].status;
            if ((st & 1u) == q->cqp)
            {
                  asmv("lfence" ::: "memory");
                  if (!(q->cqh = (q->cqh + 1u) & qm)) q->cqp ^= 1u;
                  *q->cqdb = q->cqh;
                  return;
            }
            cpupause();
      }
}

si void fsyncdir(void)
{
      if (!mmio || !actq) return;
      repsto64(fssec, 0ull, 512u);
      *(u32 *)fssec = fsmagic;
      qcopy(fssec + 16u, fsdir, sizeof(fsdir) >> 3);
      nvmelba(0ull, 1);
}

si void fsboot(void)
{
      if (likely(fsready)) return;
      fsready = 1u;

      if (mmio && actq)
      {
            nvmelba(0ull, 0);
            if (*(u32 *)fssec == fsmagic)
            {
                  qcopy(fsdir, fssec + 16u, sizeof(fsdir) >> 3);
                  for (u32 i = 0u; i < fsmax; i++)
                  {
                        if (!fsdir[i].used) continue;
                        nvmelba((u64)(i + 1u), 0);
                        qcopy(fsdata[i], fssec, fsblk >> 3);
                  }
                  return;
            }
      }

      for (u32 i = 0u; i < fsmax; i++)
      {
            fsdir[i].used = 0u;
            fsdir[i].size = 0u;
            fsdir[i].name[0] = 0;
      }

      const char *fn = "readme.txt";
      const char *fc = "hello fish eater!\nmy name is skokoo, u?";
      for (u32 i = 0u; fn[i]; i++) fsdir[0].name[i] = fn[i];
      fsdir[0].name[10] = 0;
      u32 len = 0u;
      while (fc[len]) { fsdata[0][len] = (u8)fc[len]; len++; }
      fsdir[0].size = len;
      fsdir[0].used = 1u;

      fsyncdir();
      if (mmio && actq)
      {
            qcopy(fssec, fsdata[0], fsblk >> 3);
            nvmelba(1ull, 1);
      }
}

si int fseq(const char *a, const char *b)
{
      u32 i = 0u;
      while (a[i] && b[i]) { if (a[i] != b[i]) return 0; i++; }
      return a[i] == b[i];
}

si s32 fsfind(const char *name)
{
      for (u32 i = 0u; i < fsmax; i++)
            if (fsdir[i].used && fseq(fsdir[i].name, name)) return (s32)i;
      return -1;
}

si s32 fsopenornew(const char *name)
{
      s32 idx = fsfind(name);
      if (idx >= 0) return idx;
      for (u32 i = 0u; i < fsmax; i++)
      {
            if (!fsdir[i].used)
            {
                  u32 k = 0u;
                  while (name[k] && k < 15u) { fsdir[i].name[k] = name[k]; k++; }
                  fsdir[i].name[k] = 0;
                  fsdir[i].size = 0u;
                  fsdir[i].used = 1u;
                  repsto64(fsdata[i], 0ull, fsblk >> 3);
                  return (s32)i;
            }
      }
      return -1;
}

si void editreflow(void)
{
      torg = 0u;
      for (u32 r = 0u; r < termrows; r++) wipe(r);

      u32 vr = 0u, vc = 0u;
      const u8 *buf = fsdata[editslot];
      for (u32 i = 0u; i < editlen && vr < editrows; i++)
      {
            u8 ch = buf[i];
            if (ch == '\n')
            {
                  vr++;
                  vc = 0u;
                  continue;
            }
            if (vc < termcols)
                  tnext[vr][vc++] = &gatlas[0][ch & 0x7Fu][0][0];
            if (vc >= termcols)
            {
                  vr++;
                  vc = 0u;
            }
      }
      editvr = vr;
      editvc = vc;
      if (vr < editrows && vc < termcols)
            tnext[vr][vc] = &gatlas[1]['_'][0][0];

      for (u32 r = 0u; r < termrows; r++) commit(r, 0);
      tflush();
}

si void editclrsaved(int dir)
{
      if (!editsaved) return;
      editsaved = 0u;
      wipe(termrows - 1u);
      commit(termrows - 1u, dir);
      if (!dir) tflush();
}

si int editpush(char ch)
{
      if (editlen + 1u >= fsblk) return 0;
      fsdata[editslot][editlen++] = (u8)ch;
      if (editsaved) editclrsaved(1);

      if (ch == '\n' || editvc + 1u >= termcols)
      {
            editreflow();
            return 0;
      }

      if (editvr < editrows)
      {
            tnext[editvr][editvc] = &gatlas[0][(u8)ch & 0x7Fu][0][0];
            editvc++;
            if (editvc < termcols)
                  tnext[editvr][editvc] = &gatlas[1]['_'][0][0];
            commit(editvr, 1);
            return 1;
      }
      return 0;
}

si int editpop(void)
{
      if (!editlen) return 0;
      u8 prev = fsdata[editslot][--editlen];
      if (editsaved) editclrsaved(1);

      if (prev == '\n' || editvc == 0u || editvr >= editrows)
      {
            editreflow();
            return 0;
      }

      if (editvc < termcols)
            tnext[editvr][editvc] = &gatlas[0][0][0][0];
      editvc--;
      tnext[editvr][editvc] = &gatlas[1]['_'][0][0];
      commit(editvr, 1);
      return 1;
}

si void editopen(const char *name)
{
      s32 idx = fsopenornew(name);
      if (idx < 0) { puterr("full"); return; }
      editslot  = (u8)idx;
      editlen   = fsdir[idx].size;
      editsaved = 0u;
      if (editlen >= fsblk) editlen = fsblk - 1u;
      editmode = 1u;
      editreflow();
}

si void editsave(void)
{
      fsdir[editslot].size = editlen;
      fsyncdir();
      if (mmio && actq)
      {
            qcopy(fssec, fsdata[editslot], fsblk >> 3);
            nvmelba((u64)(editslot + 1u), 1);
      }
      editsaved = 1u;
      const char *msg = "(saved)";
      wipe(termrows - 1u);
      for (u32 i = 0u; msg[i]; i++)
            tnext[termrows - 1u][i] = &gatlas[3][(u8)msg[i] & 0x7Fu][0][0];
      commit(termrows - 1u, 1);
      if (likely(vram != 0)) asmv("sfence" ::: "memory");
}

si void editexit(void)
{
      editmode  = 0u;
      editsaved = 0u;
      for (u32 r = 0u; r < termrows; r++) { wipe(r); commit(r, 0); }
      trow = torg = 0u;
      cmdlen = 0u;
      prompt();
      commit(trow, 0);
      tflush();
}

si void cmdexec(void)
{
      fsboot();
      cmdline[cmdlen] = 0;
      u32 pr = rphys(trow);
      wipe(pr);
      const u64 **row = tnext[pr];
      row[0] = &gatlas[1]['>'][0][0];
      for (u32 i = 0u; i < cmdlen && (i + 2u) < termcols; i++)
            row[i + 2u] = &gatlas[0][(u8)cmdline[i] & 0x7Fu][0][0];
      commit(trow, 0);
      nl();

      u32 sig = *(const u32 *)cmdline;

      if ((sig & 0x00FFFFFFu) == say && (cmdlen == 3u || cmdline[3] == ' '))
      {
            puts((cmdlen > 4u) ? &cmdline[4] : "");
      }
      else if (cmdlen == 5u && sig == clea && cmdline[4] == 'r')
      {
            for (u32 r = 0u; r < termrows; r++) { wipe(r); commit(r, 0); }
            trow = torg = 0u;
      }
      else if (cmdlen == 2u && (sig & 0xFFFFu) == ls)
      {
            u32 found = 0u;
            for (u32 i = 0u; i < fsmax; i++)
            {
                  if (!fsdir[i].used) continue;
                  found++;
                  u32 p = appstr(linebuf, 0u, fsdir[i].name);
                  p = appstr(linebuf, p, "  (");
                  p = appu64(linebuf, p, fsdir[i].size);
                  appstr(linebuf, p, " B)");
                  putacc(linebuf);
            }
            if (!found) puts("(empty)");
      }
      else if ((sig & 0x00FFFFFFu) == see && cmdlen > 4u && cmdline[3] == ' ')
      {
            s32 idx = fsfind(&cmdline[4]);
            if (idx < 0) puterr("file not found");
            else
            {
                  const u8 *buf = fsdata[idx];
                  u32 sz = fsdir[idx].size, p = 0u;
                  for (u32 i = 0u; i < sz; i++)
                  {
                        if (buf[i] == '\n' || p + 1u >= termcols)
                        {
                              linebuf[p] = 0;
                              puts(linebuf);
                              p = 0u;
                              if (buf[i] == '\n') continue;
                        }
                        linebuf[p++] = (char)buf[i];
                  }
                  if (p > 0u || sz == 0u)
                  {
                        linebuf[p] = 0;
                        puts(linebuf);
                  }
            }
      }
      else if (sig == edit && cmdlen > 5u && cmdline[4] == ' ')
      {
            editopen(&cmdline[5]);
            return;
      }
      else if ((sig & 0xFFFFu) == rm && cmdlen > 3u && cmdline[2] == ' ')
      {
            s32 idx = fsfind(&cmdline[3]);
            if (idx < 0) puterr("file not found");
            else
            {
                  fsdir[idx].used = 0u;
                  fsdir[idx].size = 0u;
                  fsyncdir();
                  putok("removed");
            }
      }

      else if (cmdlen > 0u)
      {
            puterr("unknown command");
      }

      cmdlen = 0u;
      prompt();
      commit(trow, 0);
      tflush();
}

