#!/bin/bash
set -e
cd "$(dirname "$0")/.."
make
qemu-system-riscv32 -machine virt -bios none -nographic -smp 1 -m 128M -kernel rtos.elf
