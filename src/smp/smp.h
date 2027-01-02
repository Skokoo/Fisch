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
    along with this program.  If not, see <https://gnu.org>.
*/

#pragma once

/* 
    i actually doesn't like programming that much!
    nah.
    carry on.

    anyways look!
    • timer slice speed : adjust timerquantum in cool.h
    • core              : change maxcores, maxtasks (32), and stacksize in cool.h
    • core pinnin       : pass target core id to spawn(entry, core)
    • bsp scheduling    : call apictimer. asmv("sti"). on core 0 after startsched() so bsp joins in
*/

#include "sync.h"
#include "desc.h"
#include "paging.h"
#include "apic.h"
#include "acpi.h"
#include "sched.h"
#include "payphone.h"

