#!/usr/bin/env bash
set -e

mkdir -p wow

target="kernel.c"

nasm -f bin fischboot.asm -o wow/boot.bin
nasm -f elf64 entry.asm -o wow/entry.o

INCS="-I../use -I.. $(find ../src -type d -exec printf -- '-I%s ' {} +)"
gcc -O1 --target=x86_64-pc-none-elf -ffreestanding -fno-pic -fno-builtin -fno-common -mgeneral-regs-only $INCS -c ../"$target" -o wow/kernel.o

./fischld wow.fld wow/kernel.img wow/entry.o wow/kernel.o
truncate -s +64K wow/kernel.img

qemu-system-x86_64 -smp 4 -m 512M \
  -drive format=raw,file=wow/boot.bin \
  -fw_cfg name=opt/kernel,file=wow/kernel.img \
  -drive file=nvme.img,if=none,id=nvm,format=raw \
  -device nvme,serial=fisch01,drive=nvm \
  -netdev user,id=n0,hostfwd=udp::9999-:9999 \
  -device virtio-net-pci,netdev=n0,disable-modern=on \
  -vga none -device virtio-gpu-pci