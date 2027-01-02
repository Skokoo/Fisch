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
    "hello!!" welcome to the super cool magic spellbook •ヮ•
    papaparapaparapap-
    Anyways, leave the phosphorescent hexadecimal sequences untouched, or you maybe risk triggering a unwanted infuriating failure.
*/

// vga
#define vgaaddr 0xB8000ull
#define vgafontaddr 0xA0000ull
#define vgabufmask 0x7FFFu
#define vgarowmask 0x7F00u
#define vgacolmask 0xFFu
#define vgalinebytes 0xA0u
#define vgarowstep 0x100u
#define vgacols 80u
#define vgarows 25u
#define vgarowwrap 0x7Fu
#define vgaclrwords 0x2000u
#define vgarowwords 40u

// vga
#define defattr16 0x0F00u
#define defattr32 0x0F000F00u
#define defattr64 0x0F000F000F000F00ull
#define blankcell32 0x0F200F20u
#define dacpal 0x3F220F39u

// 64 bit thing
#define mb3   0xFF000000FF000000ull
#define mb2   0x00FF000000FF0000ull
#define mb1   0x0000FF000000FF00ull
#define mb0   0x000000FF000000FFull
#define mnhi  0x00F000F000F000F0ull
#define mnlo  0x000F000F000F000Full

// vga
#define vgaportseq 0x3C4u
#define vgaportdacw 0x3C8u
#define vgaportdacd 0x3C9u
#define vgaportgc 0x3CEu
#define vgaportcrtc 0x3D4u

#define crtcstart 0x0C0Du
#define crtccursor 0x0E0Fu
#define crtcstride 0x4013u
#define crtcmaxscan 0x0F09u

#define fontseqon 0x07040402u
#define fontgcon 0x040600050204ull
#define fontseqoff 0x03040302u
#define fontgcoff 0x0E0610050004ull

// cpu
#define msrpat 0x277u
#define patwcmask 0xFF00ull
#define patwcval 0x0100ull
#define cpuidpatbit 0x10000u
#define pgmask 0xFFFu
#define pglim2 0xFFEu
#define pglim8 0xFF8u
#define pglim32 0xFE0u

// general thing
#define swar7f 0x7F7F7F7F7F7F7F7Full
#define swar80 0x8080808080808080ull
#define swar60 0x6060606060606060ull
#define swar7b 0x7B7B7B7B7B7B7B7Bull
#define swar30 0x3030303030303030ull
#define swar76 0x7676767676767676ull
#define swar01 0x0101010101010101ull

#define div10mul 0x667u
#define div10shf 14
#define div100mul 0x147Bu
#define div100shf 19
#define div1000mul 0x83126E98ull
#define div1000shf 41
#define pack2dmul 0x09FFu
#define ansi2dmul 0x0A01u
#define sphashmul 0x2Fu
#define sphashshf 5

// multiboot
#define mbflagmem 0x01u
#define mbflagmmap 0x40u
#define mbmmapavail 1u

#define qd          64u
#define qm          (qd - 1u)
#define spg         512u
#define sb          (spg * 4096ull)
#define ab          ((u64)qd * sb)
#define abase       0x04000000ull

// smp
#define msrapicbase 0x1Bu
#define msrefer 0xC0000080u
#define msrgsbase 0xC0000101u
#define apicdefbase 0xFEE00000ull
#define apiceoioff 0xB0ull
#define apictinitoff 0x380ull
#define ipiinit 0x000C4500u
#define ipisipi 0x000C4600u
#define timerquantum 10000u
#define pagemask4k (~0xFFFull)
#define pagemask2m (~0x1FFFFFull)
#define rsdpscanstart 0xE0000ull
#define rsdpscanend 0x100000ull
#define rsdpsiglo 0x20445352u
#define rsdpsighi 0x20525450u
#define madtsig 0x43495041u
#define apspintimeout 5000000u
#define maxcores      16u
#define maxtasks      32u
#define stacksize     4096u
#define trampaddr     0x8000u

#define apicid        0x020u
#define apictpr       0x080u
#define apiceoi       0x0B0u
#define apicsvr       0x0F0u
#define apicicrlo     0x300u
#define apicicrhi     0x310u
#define apictimerreg  0x320u
#define apictimerinit 0x380u
#define apictimerdiv  0x3E0ul

#define aload(p, ord) __atomic_load_n((p), __ATOMIC_##ord)
#define astore(p, v, ord) __atomic_store_n((p), (v), __ATOMIC_##ord)
#define aor(p, v, ord) __atomic_fetch_or((p), (v), __ATOMIC_##ord)
#define aadd(p, v, ord) __atomic_fetch_add((p), (v), __ATOMIC_##ord)
#define axchg(p, v, ord) __atomic_exchange_n((p), (v), __ATOMIC_##ord)
#define acas(p, exp, des)                                                      \
  __atomic_compare_exchange_n((p), (exp), (des), 1, __ATOMIC_ACQ_REL,          \
                              __ATOMIC_ACQUIRE)

// storage
enum { maxq = 16u };
#define qd          64u
#define spg         512u
#define sb          (spg * 4096ull)
#define ab          ((u64)qd * sb)
#define abase       0x04000000ull


// net
#define pciaddrport     0xCF8u                                                     
#define pcidataport     0xCFCu
#define virtiovendor    0x1AF4u
#define virtionetdev    0x1000u
                                                                                    #define vqsize          256u
#define vqmask          (vqsize - 1u)                                              
#define vqdescwrite     2u                                                     
#define vqavailnoint    1u
#define netbufsize      1536u
#define vionethdrlen    10u

#define viodevfeatures  0x00u
#define viogstfeatures  0x04u
#define vioqaddr        0x08u
#define vioqsize        0x0Cu                                                      
#define vioqselect      0x0Eu
#define vioqnotify      0x10u                                                      
#define viodevstatus    0x12u
#define viomacoffset    0x14u

#define viostatusack    0x01u
#define viostatusdrv    0x02u
#define viostatusok     0x04u                                                      
#define viofmac         (1u << 5)
#define viofanylayout   (1u << 27)

#define ethtypearp      0x0608u
#define ethtypeip4      0x0008u                                   
#define ipprotoicmp     1u                                                         
#define ipprotoudp      17u
#define macmask48       0x0000FFFFFFFFFFFFULL

// GFX
#define gfxw        1024u
#define gfxh        768u
#define tileshift   5u
#define tilesize    (1u << tileshift)
#define tilecols    (gfxw >> tileshift)
#define tilerows    (gfxh >> tileshift)
#define tilewords   ((tilecols * tilerows) >> 6)
#define vbeioport   0x01CEu
#define vbedataport 0x01CFu

#define tbarh       42u
#define tbary       (gfxh - tbarh)
#define tbartint    0x000F172Au
#define tbaralpha   200u
#define tbarglow    0x00334155u

#define clkx        18u
#define clky        (gfxh - 25u)
#define clkfg       0x00E2E8F0u
#define clkbg       0x000F172Au
#define clkcolon    10u
#define clknchars   8u
#define clkglyphs   11u
#define clkpollcy   45000000ULL

#define curw        16u
#define curh        16u
#define curpacks    6u
#define curcedge    0x00090D16ULL
#define curcnorm    0x00F8FAFCULL
#define curcact     0x0038BDF8ULL

#define fishmaxrun  4096u
#define fishlx      192
#define fishrx      115
#define fishry      72
#define fishw       308u
#define fishh       145u
#define fishtint    0x007DD3FCu
#define fishalpha   36u
#define fishrcp650  6607642ULL
#define fishrcp110  39045158ULL
#define fishrcp70   61356676ULL
#define fishrcp44   97612894ULL
#define wallrcp768  5592406ULL

#define swarrb32    0x00FF00FFu
#define swarag32    0x0000FF00u
#define swarrb64    0x00FF00FF00FF00FFULL
#define swarg64     0x0000FF000000FF00ULL

#define ps2data     0x60u
#define ps2stat     0x64u
#define ps2obf      0x01u
#define ps2ibf      0x02u
#define ps2aux      0x20u
#define ps2waitmax  100000u

#define rtcidx      0x70u
#define rtcdata     0x71u
#define rtcsec      0x00u
#define rtcmin      0x02u
#define rtchr       0x04u
#define rtcstata    0x0Au
#define rtcstatb    0x0Bu
#define rtcuip      0x80u
#define rtcbin      0x04u

#define patmsr      0x277u
#define patwcmask   0xFFFF00FFu
#define patwcval    0x00000100u
#define pcivgacls   0x03u
#define vbedispi    4u
#define vbexres     1u
#define vbeyres     2u
#define vbebpp      3u
#define vbeenlfb    0x0041u
#define fbmapsz     (4ull * 1024 * 1024)
#define page2mb     (2ull * 1024 * 1024)

// gpu

#define gpudev   0x1050u
#define gpubgrx  2u
#define gpubgra  1u
#define gpures   1u
#define gpucnrm  2u
#define gpucact  3u
#define gpucap1  1u
#define gpucap2  2u
#define gpubmax  16u

// paint
#define pnticonx   iconx
#define pnticony   (icony + iconh + 34u)

#define pntw       800u
#define pnth       510u
#define pntx       ((gfxw - pntw) >> 1)
#define pnty       (((gfxh - 42u) - pnth) >> 1)

#define pntsidew   116u
#define pntsidex   (pntx + 10u)
#define pntsidey   (pnty + 38u)
#define pntsideh   (pnth - 48u)

#define pntcanvx   (pntsidex + pntsidew + 10u)
#define pntcanvy   pntsidey
#define pntcanvw   (pntw - pntsidew - 30u)
#define pntcanvh   pntsideh

#define pntbg      0x0F141EU
#define pntbg2     0x000F141E000F141EULL
#define pntncols   12u
#define pntmaxruns 32768u

// terminal guy
#define termw      620u
#define termh      380u
#define termx      ((gfxw - termw) >> 1)
#define termy      (((gfxh - 42u) - termh) >> 1)
#define termcols   72u
#define termrows   26u
#define termgx     (termx + 18u)
#define termgy     (termy + 44u)
#define termrowh   12u
#define termbg     0x000B111Eu
#define termfg     0x00E2E8F0u
#define termacc    0x0038BDF8u
#define termerr    0x00EF4444u
#define termok     0x0022C55Eu

#define iconx      36u
#define icony      34u
#define iconw      56u
#define iconh      56u
#define iconrad    14u
#define iconbg     0x001E293Bu
#define iconbtop   0x0064748Bu
#define iconbbot   0x00334155u

#define shbg       0x000F172Au
#define shbdr      0x001E293Bu
#define shglow     0x00475569u
#define shtbar     0x001E293Bu
#define shtglow    0x0064748Bu
#define shbtnbg    0x00EF4444u
#define shbtnfg    0x00FFFFFFu

#define ps2data    0x60u
#define ps2stat    0x64u
#define ps2obf     0x01u
#define ps2aux     0x20u
#define mpktack    0x08u
#define mpktovf    0xC0u
#define mpktxneg   0x10u
#define mpktyneg   0x20u

#define sce0       0xE0u
#define screl      0x80u
#define scesc      0x01u
#define scctrl     0x1Du
#define sclshf     0x2Au
#define scrshf     0x36u
#define sct        0x14u
#define scx        0x2Du
#define scs        0x1Fu
#define animdelay  9000000ULL


#define pwrbtnx    (gfxw - 48u)
#define pwrbtny    (tbary + 6u)
#define pwrbtnw    34u
#define pwrbtnw2   108u
#define pwrbtnh    30u
#define pwrmenux   (gfxw - pwrbtnw2 - 14u)
#define pwrmenuy   (tbary - 62u)
#define pwrmenuh   56u

// cmd
#define say     0x00796173u
#define clea    0x61656C63u
#define ls      0x0000736Cu
#define see     0x00656573u
#define edit    0x74696465u
#define rm      0x00006D72u

#define fsmax      16u
#define fsblk      512u
#define fsmagic    0x46495348u
#define editrows   (termrows - 1u)

/* idk */
// smp
#define cpupause()        __asm__ volatile("pause")
#define cpuhlt()          __asm__ volatile("hlt")
#define strh(x)           #x
#define str(x)            strh(x)
#define taddr(lbl)        "(" str(trampaddr) " + (" #lbl " - aptrampstart))"

#define regsfwd(x) x(rax) x(rbx) x(rcx) x(rdx) x(rsi) x(rdi) x(rbp) \
                   x(r8)  x(r9)  x(r10) x(r11) x(r12) x(r13) x(r14) x(r15)
#define regsrev(x) x(r15) x(r14) x(r13) x(r12) x(r11) x(r10) x(r9)  x(r8)  \
                   x(rbp) x(rdi) x(rsi) x(rdx) x(rcx) x(rbx) x(rax)
#define pushr(r)   "pushq %" #r ";"
#define popr(r)    "popq %"  #r ";"

#define scansdt(ptrtype, baseaddr, shift) do { \
      u64 sdt = (baseaddr); \
      smpmap2mb(sdt, 0); \
      u32 n = (*(u32 *)(uptr)(sdt + 4) - 36) >> (shift); \
      ptrtype *ptrs = (ptrtype *)(uptr)(sdt + 36); \
      for (u32 i = 0; i < n && !cpucount; i++) { \
            smpmap2mb(ptrs[i], 0); \
            parsemadt((uptr)ptrs[i]); \
      } \
} while (0)

// cool
#define si        static inline
#define lc        static
#define cold      __attribute__((cold, noinline))
#define noinl     __attribute__((noinline))
#define pure      __attribute__((pure))
#define packed    __attribute__((packed))
#define align(n)  __attribute__((aligned(n)))
#define restrict  __restrict__
