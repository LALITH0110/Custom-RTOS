#!/bin/bash
set -e
CC=/usr/local/bin/riscv64-elf-gcc
OD=/usr/local/bin/riscv64-elf-objdump

ARCH="-march=rv32ima_zicsr_zifencei -mabi=ilp32"
CFLAGS="-mcmodel=medlow -ffreestanding -nostdlib -nostartfiles -Wall -O2 -g -Iinclude"

echo "Compiling..."
$CC $ARCH -g                   -c -o src/boot.o      src/boot.S
$CC $ARCH -g                   -c -o src/trap.o      src/trap.S
$CC $ARCH $CFLAGS              -c -o src/main.o      src/main.c
$CC $ARCH $CFLAGS              -c -o src/uart.o      src/uart.c
$CC $ARCH $CFLAGS              -c -o src/timer.o     src/timer.c
$CC $ARCH $CFLAGS              -c -o src/task.o      src/task.c
$CC $ARCH $CFLAGS              -c -o src/scheduler.o src/scheduler.c
$CC $ARCH $CFLAGS              -c -o src/mutex.o     src/mutex.c
$CC $ARCH $CFLAGS              -c -o src/semaphore.o src/semaphore.c
$CC $ARCH $CFLAGS              -c -o src/queue.o     src/queue.c
$CC $ARCH $CFLAGS              -c -o src/pmp.o       src/pmp.c
$CC $ARCH $CFLAGS              -c -o src/syscall.o   src/syscall.c
$CC $ARCH $CFLAGS              -c -o apps/demo.o     apps/demo.c

echo "Linking..."
$CC $ARCH -nostdlib -nostartfiles -T linker.ld -lgcc -o rtos.elf \
    src/boot.o src/trap.o src/main.o src/uart.o src/timer.o src/task.o \
    src/scheduler.o src/mutex.o src/semaphore.o src/queue.o src/pmp.o \
    src/syscall.o apps/demo.o

$OD -d rtos.elf > rtos.lst
echo "Build OK: rtos.elf"
