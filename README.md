# JokelaOS

A bare-metal x86 kernel written from scratch. No forks, no libc, no shortcuts.

Pure C and NASM assembly targeting i686 (32-bit x86), running under QEMU. Every line — from the Multiboot header to the network stack — is original. ~2,800 lines of source across 43 files.

## What It Does

```
==============================
  JokelaOS v0.2
==============================

[ok] GDT loaded (ring 0 + ring 3 + TSS)
[ok] IDT loaded, PIC remapped
[ok] Multiboot confirmed
[ok] Bump allocator ready
[ok] RTL8139 ready, MAC=52:54:00:12:34:56, IRQ=11
[ok] PMM: 31269 free frames (122 MB)
[ok] Paging enabled (128 MB identity-mapped)
[ok] PIT timer @ 1000 Hz
[ok] Keyboard + serial input ready

JokelaOS is alive.

login: root
password: ****
root$ ping 10.1.1.1
[ping] Pinging 10.1.1.1...
  64 bytes from 10.1.1.1: seq=1 time=4 ms
  64 bytes from 10.1.1.1: seq=2 time=2 ms
root$ ps
  PID  STATE
    0  RUNNING
    1  READY
root$ mem
Heap used: 8832 bytes
PMM free:  31267 frames (122 MB)
```

## Features

### Boot and CPU (v0.1)
- Multiboot v1 entry (GRUB-compatible, QEMU `-kernel` direct load)
- GDT with flat 4 GB segments: kernel (Ring 0) and user (Ring 3) code/data + TSS
- IDT with 256 entries: CPU exceptions (0-31), hardware IRQs (32-47), syscall trap gate (0x80)
- PIC remapped (master to 32-39, slave to 40-47)
- PIT timer at 1000 Hz

### Memory Management (v0.1 + v0.2)
- Bump allocator for permanent kernel structures (GDT, IDT, page tables, ramfs)
- Bitmap physical memory manager (PMM): 1 bit per 4 KB frame, up to 256 MB
- x86 paging: 128 MB identity-mapped, per-page mapping with PG_USER for Ring 3

### Network Stack (v0.1)
- PCI enumeration and RTL8139 driver (TX ring, RX ring buffer, IRQ-driven)
- Ethernet frame demux by EtherType
- ARP: table + request/reply
- IPv4: routing, header checksum
- ICMP: echo reply + outgoing ping with RTT measurement
- Hardcoded IP: 10.0.2.15/24, gateway 10.0.2.2 (QEMU SLIRP defaults)

### Processes and User Mode (v0.2)
- Up to 16 processes with preemptive round-robin scheduling (10 ms quantum)
- Ring 3 user mode via iret-based entry
- Context switching (callee-saved registers, TSS kernel stack update)
- Flat binary program loader with PMM-allocated code and stack pages
- int 0x80 syscall interface: exit, write, getpid, read

### I/O and Shell (v0.2)
- COM1 serial console (115200 baud, 8N1) with serial_printf()
- PS/2 keyboard driver (IRQ 1, US QWERTY, shift support)
- Serial RX interrupt (IRQ 4) injected into keyboard buffer
- RAM filesystem (up to 32 files, in-memory)
- User authentication (login/password)
- Interactive shell: help, ls, run, ps, mem, ping, uptime, whoami, logout

## Architecture

JokelaOS is a **monolithic kernel**. All subsystems — memory management, scheduling, drivers, the network stack, the shell — run in Ring 0 in a single address space.

```
User Mode (Ring 3)
  |-- User processes: flat binaries loaded from ramfs
       |-- Syscalls via int 0x80 (exit, write, getpid, read)
       |-- 4 KB user stack (PMM-allocated)
       +-- 4 KB kernel stack (for interrupt/syscall handling)

Kernel Mode (Ring 0)
  |-- Scheduler: preemptive round-robin (PIT IRQ, 10 ms)
  |-- Memory: bump allocator -> bitmap PMM -> paging (identity-mapped)
  |-- I/O: serial (COM1), PS/2 keyboard
  |-- Network: RTL8139 -> Ethernet -> ARP -> IPv4 -> ICMP
  |-- Filesystem: ramfs (in-memory, up to 32 files)
  +-- Shell: login, command interpreter

Hardware
  |-- GDT: null, kcode, kdata, ucode, udata, TSS
  |-- IDT: exceptions, IRQs, syscall trap gate (DPL 3)
  |-- PIC: remapped, IRQ masking
  +-- Paging: CR3 -> page directory -> page tables (4 KB pages)
```

## Project Layout

```
JokelaOS/
|-- Makefile
|-- linker.ld
+-- src/
    |-- boot/
    |   |-- boot.asm        # Multiboot entry, stack setup
    |   |-- isr.asm         # ISR/IRQ stubs (NASM macros)
    |   +-- switch.asm      # Context switch (save/restore ESP)
    |-- kernel/
    |   |-- kmain.c         # Kernel entry point, init sequence
    |   |-- gdt.c/h         # GDT + TSS setup
    |   |-- idt.c/h         # IDT, PIC remap, exception/IRQ dispatch
    |   |-- mem.c/h         # Bump allocator (kmalloc)
    |   |-- pmm.c/h         # Bitmap physical memory manager
    |   |-- paging.c/h      # Page directory/tables, CR3, invlpg
    |   |-- proc.c/h        # Process table, scheduling, context switch
    |   |-- syscall.c/h     # int 0x80 dispatcher
    |   |-- loader.c/h      # Flat binary -> user process
    |   |-- serial.c/h      # COM1 UART (TX polling, RX interrupt)
    |   |-- keyboard.c/h    # PS/2 keyboard (IRQ 1, scancode to ASCII)
    |   |-- timer.c/h       # PIT (1000 Hz, tick counter, wait)
    |   |-- ramfs.c/h       # In-memory file system
    |   |-- shell.c/h       # Interactive command interpreter
    |   |-- user.c/h        # User authentication
    |   +-- io.h            # inb/outb/inw/outw/inl/outl
    |-- drivers/
    |   |-- pci.c/h         # PCI config space enumeration
    |   +-- rtl8139.c/h     # RTL8139 NIC driver
    +-- net/
        |-- net.c/h         # Network init, IP helpers
        |-- ethernet.c/h    # Ethernet frame TX/RX, demux
        |-- arp.c/h         # ARP table, request/reply
        |-- ipv4.c/h        # IPv4 TX/RX, routing, checksum
        +-- icmp.c/h        # ICMP echo request/reply, ping
```

## Building

### Prerequisites

**macOS (Homebrew):**
```bash
brew install i686-elf-gcc i686-elf-binutils nasm qemu
```

**Linux (Debian/Ubuntu):**
```bash
# Cross-compiler (build or install i686-elf-gcc toolchain)
sudo apt install nasm qemu-system-x86
```

The cross-compiler must be `i686-elf-gcc` and `i686-elf-ld` — a host GCC will not work.

### Build and Run

```bash
make          # Build -> build/jokelaos.bin (~40 KB)
make run      # Build + run in QEMU with serial on stdio
make clean    # Remove build artifacts
```

QEMU runs with:
- `-kernel build/jokelaos.bin` — direct Multiboot load (no bootloader image needed)
- `-serial stdio` — serial console on host terminal
- `-display none` — headless (all output is serial)
- `-device rtl8139,netdev=net0` — emulated NIC
- `-netdev user,id=net0` — SLIRP user-mode networking

### Default Credentials

| User | Password |
|------|----------|
| root | root |
| guest | guest |

These are hardcoded in kmain.c. This is a toy — don't expect real security.

## Constraints

- Pure C (gnu11) + NASM assembly — no C++, no Rust
- No external libraries, no libc, no POSIX
- No forks of existing kernels
- Serial (COM1) is the only console
- RTL8139 is the only network driver
- Tested exclusively under QEMU (qemu-system-i386)

## Syscall Interface

Syscalls use int 0x80 with arguments in registers:

| EAX | Name | EBX | ECX | EDX | Returns |
|-----|------|-----|-----|-----|---------|
| 0 | exit | status | — | — | — |
| 1 | write | fd (1=stdout) | buffer | length | bytes written |
| 2 | getpid | — | — | — | PID |
| 3 | read | fd (0=stdin) | buffer | length | bytes read |

This is **not** a Linux-compatible ABI. The register convention (EAX/EBX/ECX/EDX) is borrowed from Linux i386, but syscall numbers and semantics are custom.

## Not a UNIX

JokelaOS borrows int 0x80 and the concept of fd 0/1 from Linux, but it is not a UNIX:

- No fork(), exec(), open(), close(), wait()
- No signals, pipes, or sockets
- No file descriptor table — fd 0 is the keyboard buffer, fd 1 is the serial port
- No parent/child process relationships
- No per-process address spaces (shared identity map)
- Flat binaries, not ELF

## License

BSD 3-Clause. See [LICENSE](LICENSE).
