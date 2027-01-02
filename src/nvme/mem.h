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

si void ntfill(void * restrict dst, u64 val, u64 bytes)
{
      u64 *p = (u64 *)dst;
      for (u64 i = 0, n = bytes >> 3; i < n; i += 8)
            asmv("movntiq %[v],0(%[p]); movntiq %[v],8(%[p]); movntiq %[v],16(%[p]); movntiq %[v],24(%[p]);"
                 "movntiq %[v],32(%[p]); movntiq %[v],40(%[p]); movntiq %[v],48(%[p]); movntiq %[v],56(%[p]);"
                 :: [p]"r"(&p[i]), [v]"r"(val) : "memory");
      asmv("sfence" ::: "memory");
}

si void ntcopy(void * restrict dst, const void * restrict src, u64 bytes)
{
      u64 *d = (u64 *)dst;
      const u64 *s = (const u64 *)src;
      for (u64 i = 0, n = bytes >> 3; i < n; i += 8) {
            __builtin_prefetch(&s[i + 32], 0, 0);
            asmv("movntiq %[a],0(%[d]); movntiq %[b],8(%[d]); movntiq %[c],16(%[d]); movntiq %[e],24(%[d]);"
                 "movntiq %[f],32(%[d]); movntiq %[g],40(%[d]); movntiq %[h],48(%[d]); movntiq %[k],56(%[d]);"
                 :: [d]"r"(&d[i]), [a]"r"(s[i]), [b]"r"(s[i+1]), [c]"r"(s[i+2]), [e]"r"(s[i+3]),
                    [f]"r"(s[i+4]), [g]"r"(s[i+5]), [h]"r"(s[i+6]), [k]"r"(s[i+7]) : "memory");
      }
      asmv("sfence" ::: "memory");
}
