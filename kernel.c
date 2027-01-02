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

#include "src/std/cool.h" // bro
#include "src/smp/smp.h" // #include <smp>
#include "src/net/net.h" // #include <net>
#include "src/nvme/nvme.h" // #include <storage>
#include "src/gfx/gfx.h" // #include <gfx>
// .h? COOL
#include "src/app/terminal.h"

/* "i hope you at the time of your life" they said */
/* me exhausted lol */
void kernel_main(const mbinfo * restrict mb)
{
      (void)mb;
      smpinit();
      init();
      netinit(0x0F02000Au);

      if (!gfxinit())
            for (;;) asmv("hlt");

      termdesktop();

      for (;;)
      {
            termpoll();
            gfxclocktick();
            cpupause();
      }
}
