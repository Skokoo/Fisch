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

#ifndef NET_H
#define NET_H

/* Hey, uh, what does "net" mean? */

/*
    hello! i’m making this while listening to Japanese music. 
    i think i have a wish to go to Japan, lol :D
    but i cant for now
    carry on.

    • node ip address    : pass desired network-order ipv4 to netinit(ipaddr)
    • ring & buffer size : adjust vqsize, vqmask, and netbufsize in cool.h
    • custom udp magic   : edit struct fischpkt and the fish ^ (seq * fish) check inside netprocess()
    • stats / telemetry  : read netrxpackets for total authenticated fisch udp packets reflected
*/

#include "defs.h"
#include "vq.h"
#include "proto.h"
#include "init.h"

#endif
