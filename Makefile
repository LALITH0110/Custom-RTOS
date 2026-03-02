PREFIX  = /usr/local/bin/riscv64-elf
CC      = $(PREFIX)-gcc
AS      = $(PREFIX)-gcc
LD      = $(PREFIX)-gcc
OBJCOPY = $(PREFIX)-objcopy
OBJDUMP = $(PREFIX)-objdump

ARCH    = -march=rv32ima_zicsr_zifencei -mabi=ilp32
CFLAGS  = $(ARCH) -mcmodel=medlow -ffreestanding -nostdlib -nostartfiles \
          -Wall -Wextra -O2 -g -Iinclude
ASFLAGS = $(ARCH) -g
LDFLAGS = $(ARCH) -nostdlib -nostartfiles -T linker.ld -lgcc

QEMU    = qemu-system-riscv32
QFLAGS  = -machine virt -bios none -nographic -smp 1 -m 128M

# Sources
ASM_SRCS = src/boot.S src/trap.S
C_SRCS   = src/main.c src/uart.c src/timer.c src/task.c src/scheduler.c \
           src/mutex.c src/semaphore.c src/queue.c src/pmp.c src/syscall.c \
           apps/demo.c

OBJS = $(ASM_SRCS:.S=.o) $(C_SRCS:.c=.o)
TARGET = rtos.elf

all: $(TARGET)

$(TARGET): $(OBJS) linker.ld
	$(LD) $(LDFLAGS) -o $@ $(OBJS)
	$(OBJDUMP) -d $@ > rtos.lst

%.o: %.S
	$(AS) $(ASFLAGS) -c -o $@ $<

%.o: %.c
	$(CC) $(CFLAGS) -c -o $@ $<

run: $(TARGET)
	$(QEMU) $(QFLAGS) -kernel $(TARGET)

debug: $(TARGET)
	$(QEMU) $(QFLAGS) -kernel $(TARGET) -s -S &
	$(PREFIX)-gdb $(TARGET) -x tools/debug.gdb

clean:
	rm -f $(OBJS) $(TARGET) rtos.lst

.PHONY: all run debug clean
