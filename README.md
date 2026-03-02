<p align="center">
  <h1 align="center">Custom RTOS</h1>
  <p align="center">
    A preemptive, priority-based real-time operating system built from scratch for RISC-V
  </p>
  <p align="center">
    <a href="#features">Features</a> · <a href="#architecture">Architecture</a> · <a href="#getting-started">Get Started</a> · <a href="#roadmap">Roadmap</a>
  </p>
</p>

---

## Why This Exists

Most RTOS tutorials stop at blinking an LED. This one doesn't.

Custom RTOS is a ground-up implementation of a real-time kernel targeting RISC-V RV32, designed to demonstrate that the gap between "toy scheduler" and "real operating system" is smaller than most people think — if you get the fundamentals right.

The kernel implements preemptive multitasking, priority inheritance, IPC primitives, memory protection, and a clean syscall interface — all in ~1200 lines of C and assembly. No libraries. No dependencies. Just hardware and code.

---

## Features

### Core Kernel
- **Preemptive priority scheduler** — 8 priority levels with per-level FIFO ready queues, O(1) scheduling
- **Round-robin time slicing** — equal-priority tasks share CPU time via 100 Hz timer tick
- **16 concurrent tasks** — each with 4 KB stack, full context save/restore through trap frame
- **Cooperative yield** — tasks can voluntarily release CPU via `ecall`

### Synchronization
- **Mutexes with priority inheritance** — eliminates unbounded priority inversion; high-priority waiters boost the lock owner
- **Counting semaphores** — priority-ordered wait queues for producer/consumer patterns
- **Message queues** — 16-slot, 32-byte message passing built on mutex + semaphore composition; blocks on full/empty

### Hardware Abstraction
- **CLINT timer driver** — 10 MHz CLINT with configurable tick rate driving preemption
- **NS16550A UART driver** — polled serial output for kernel logging and debug
- **Physical Memory Protection (PMP)** — per-task stack isolation, kernel code/data protection, MMIO region guarding

### System Interface
```
SYS_YIELD         task_yield()        — cooperative context switch
SYS_MUTEX_LOCK    mutex_lock(m)       — acquire with priority inheritance
SYS_MUTEX_UNLOCK  mutex_unlock(m)     — release and wake next waiter
SYS_SEM_WAIT      sem_wait(s)         — decrement or block
SYS_SEM_POST      sem_post(s)         — increment or wake waiter
SYS_QUEUE_SEND    queue_send(q, msg)  — send message (blocks if full)
SYS_QUEUE_RECV    queue_recv(q, buf)  — receive message (blocks if empty)
SYS_EXIT          task_exit()         — terminate calling task
```

---

## Architecture

```
┌─────────────────────────────────────────────────────┐
│                    Applications                      │
│              (demo.c — 4 test scenarios)             │
├─────────────────────────────────────────────────────┤
│                   Syscall Layer                       │
│            ecall → trap_handler → dispatch            │
├──────────┬──────────┬──────────┬────────────────────┤
│  Mutex   │Semaphore │  Queue   │   Task Manager      │
│  (PI)    │(counting)│ (IPC)    │  create/exit/yield  │
├──────────┴──────────┴──────────┼────────────────────┤
│         Scheduler              │   Memory Protection  │
│   priority queues + RR         │   PMP configuration  │
├────────────────────────────────┴────────────────────┤
│              Hardware Abstraction                     │
│         UART · CLINT Timer · CSR Access              │
├─────────────────────────────────────────────────────┤
│              Boot & Trap Handling                     │
│         boot.S · trap.S · context save/restore       │
└─────────────────────────────────────────────────────┘
         RISC-V RV32IMA  ·  QEMU virt  ·  M-mode
```

### Memory Map

| Region | Address | Size | Access |
|--------|---------|------|--------|
| Kernel code | `0x80000000` | variable | RX |
| Kernel data/BSS | after code | variable | RW |
| Heap (reserved) | after BSS | 64 KB | — |
| Boot stack | top of heap | 16 KB | RW |
| Task stacks | in TCB | 4 KB each | RW (PMP isolated) |
| UART0 | `0x10000000` | 4 KB | RW (MMIO) |
| CLINT | `0x02000000` | 64 KB | RW (MMIO) |

---

## Getting Started

### Prerequisites

```bash
# RISC-V toolchain
brew install riscv-elf-gcc    # macOS
# or: apt install gcc-riscv64-unknown-elf  (Linux)

# QEMU
brew install qemu             # macOS
# or: apt install qemu-system-misc  (Linux)
```

### Build & Run

```bash
make          # build rtos.elf
make run      # launch in QEMU
make debug    # launch with GDB server on :1234
```

### Debug

```bash
# Terminal 1
make debug

# Terminal 2
riscv64-elf-gdb -x tools/debug.gdb
```

---

## Demo

The included `apps/demo.c` runs four scenarios back-to-back:

| Demo | What it proves |
|------|---------------|
| **Round-Robin** | 3 equal-priority tasks preempt each other every 10 ms |
| **Producer/Consumer** | 2 producers, 1 consumer exchanging messages through a queue — tests blocking semantics |
| **Priority Inversion** | Low-priority lock holder gets boosted when high-priority task blocks — priority inheritance in action |
| **PMP Fault** | Task writes to kernel text region → PMP violation → task killed, kernel continues |

---

## Project Structure

```
├── src/
│   ├── boot.S          # _start, BSS zeroing, jump to kernel_main
│   ├── trap.S          # trap entry, full context save/restore (32 regs)
│   ├── main.c          # kernel_main, trap_handler dispatch
│   ├── scheduler.c     # per-priority ready queues, schedule()
│   ├── task.c          # task_create, task_exit, idle task
│   ├── mutex.c         # mutex with priority inheritance
│   ├── semaphore.c     # counting semaphore
│   ├── queue.c         # message queue (mutex + semaphore)
│   ├── syscall.c       # ecall dispatcher
│   ├── uart.c          # NS16550A polling driver
│   ├── timer.c         # CLINT timer setup
│   └── pmp.c           # Physical Memory Protection config
├── include/            # public headers for all modules
├── apps/
│   └── demo.c          # feature demonstration scenarios
├── tools/
│   ├── run.sh          # build + run helper
│   └── debug.gdb       # GDB init script
├── linker.ld           # memory layout for QEMU virt
└── Makefile            # build system
```

---

## Roadmap

This is where the project is heading. Each phase builds on the last — the goal is to evolve from a single-core educational kernel into something you could actually deploy on real hardware.

### Phase 1 — Kernel Hardening *(current)*
- [x] Preemptive priority scheduler
- [x] Mutexes with priority inheritance
- [x] Counting semaphores
- [x] Message queues
- [x] PMP region configuration
- [ ] Dynamic PMP switching on context switch (true per-task memory isolation)
- [ ] Stack overflow detection via PMP guard pages
- [ ] Kernel panic handler with register dump

### Phase 2 — Dynamic Memory & Resource Management
- [ ] Heap allocator (first-fit or buddy system) using the reserved 64 KB region
- [ ] Dynamic task creation/destruction with heap-allocated stacks
- [ ] Resource cleanup on task exit (auto-release held mutexes, drain queues)
- [ ] Watchdog timer integration for task deadlock detection

### Phase 3 — I/O & Device Driver Framework
- [ ] Interrupt-driven UART (TX/RX with ring buffers)
- [ ] `printf`-style formatted output
- [ ] Generic IRQ registration and dispatch framework
- [ ] Block device abstraction (virtio-blk for QEMU)
- [ ] Shell over UART — interactive task spawning and status inspection

### Phase 4 — Advanced IPC & Scheduling
- [ ] Event flags / condition variables
- [ ] Mailboxes (fixed-size, zero-copy message passing)
- [ ] Deadline-aware scheduling (EDF or rate-monotonic)
- [ ] CPU usage tracking and per-task statistics
- [ ] Sleep/delay API with timer queue

### Phase 5 — User/Kernel Separation
- [ ] U-mode task execution (transition from M-mode only)
- [ ] Syscall ABI formalization
- [ ] Per-task page tables (if targeting Sv32 MMU platforms)
- [ ] Task loading from memory/flash image

### Phase 6 — Multi-Core (SMP)
- [ ] Per-hart scheduler with inter-processor interrupts (IPI)
- [ ] Spinlocks for cross-core synchronization
- [ ] Core-affinity and task migration
- [ ] Atomic operations for lock-free data structures

### Phase 7 — Real Hardware
- [ ] Port to physical RISC-V boards (e.g., SiFive HiFive, ESP32-C3, Longan Nano)
- [ ] Board support packages (BSP) with compile-time platform selection
- [ ] GPIO, SPI, I2C driver support
- [ ] Flash-resident kernel with bootloader

### Long-Term Vision
- [ ] POSIX-subset compatibility layer
- [ ] Networking stack (lwIP integration or minimal TCP/IP)
- [ ] Filesystem (FAT32 or littlefs)
- [ ] Secure boot and firmware update mechanism
- [ ] Rust userspace task support

---

## Design Principles

1. **Correctness over cleverness** — every critical section is explicitly protected, priority inheritance is implemented properly, trap frames are saved completely
2. **Static by default** — no dynamic allocation in the core kernel (yet); all structures are compile-time sized for predictability
3. **Minimal abstraction** — you can trace any operation from userspace `ecall` down to CSR writes; nothing is hidden behind layers of indirection
4. **Teach by building** — the codebase is meant to be read; each module is self-contained and well-commented

---

## Contributing

This is an active learning project. If you're interested in RTOS internals or RISC-V systems programming, contributions are welcome — especially for:

- Real hardware ports and BSPs
- New synchronization primitives
- Performance benchmarks and profiling
- Documentation and diagrams

---

## License

MIT

---

<p align="center">
  <sub>Built from the ground up. No HAL. No vendor SDK. Just registers and resolve.</sub>
</p>
