# Mini OS in the QEMU Environment

A small 32-bit RISC-V operating system for QEMU. It loads two programs from a fake hard drive, runs them as 5 user-mode processes with round-robin scheduling, and powers off when they all finish.

Final project for Operating Systems, Fall 2026.

## Tools Needed

- `riscv64-unknown-elf-gcc`, `riscv64-unknown-elf-as`, `riscv64-unknown-elf-ld` (kernel)
- `riscv64-linux-gnu-gcc` (OpenSBI)
- `qemu-system-riscv32`
- `git`, `make`

## Build and Run

```sh
make opensbi   # once: clone and build 32-bit OpenSBI -> fw_dynamic32.bin
make run       # build the kernel (O5) and boot it in QEMU
```

`make run` runs:

```sh
qemu-system-riscv32 -machine virt -nographic -kernel O5 -bios fw_dynamic32.bin
```

QEMU closes on its own when all processes finish. To quit early, press `Ctrl-A`, then `X`.

Other targets: `make` (build only), `make clean`, `make opensbi-clean`.

## Boot Sequence

1. OpenSBI starts in M-mode and jumps to `_start` in S-mode at `0x80100000`.
2. `_start` saves the hart ID and DTB address, sets up the trap and kernel stacks, and calls `kernel_init`.
3. `kernel_init` prints a banner, creates 5 processes, sets the trap vector, and starts the 100 ms timer.
4. PID 0 starts in U-mode. From here, timer interrupts and system calls switch between processes.
5. When the last process exits, the kernel powers off.

## Features

### 1. Programs (`a.c`, `b.c`)

- Two compute-bound programs: `proga_main` (A) and `progb_main` (B).
- No global variables. No input. All data is on the stack in the main function.
- Each program prints `Start`, then repeats `ROUNDS` times: busy-loop `SPIN` times, print `Tick`, yield. Then it prints `End` and returns.
- Output lines look like `prA id0 Tick` or `prB id3 End`. The digit is the PID.
- Returning from main runs `proc_exit`, which calls `exit()`.

### 2. Memory Layout (`kernel.ld`)

QEMU `virt` has 128 MiB of RAM at `0x80000000`. The upper 64 MiB (`0x84000000`–`0x88000000`) is the hard drive.

| Address | Contents |
|---|---|
| `0x80000000` | OpenSBI firmware |
| `0x80100000` | Kernel `.text`, `.data`, `.bss`, `.rodata` |
| `0x80400000` | Top of trap stack (grows down) |
| `0x80800000` | Top of kernel stack (grows down) |
| `0x81000000`–`0x81500000` | Process stacks, 1 MiB per PID |
| `0x84000000` | Hard drive: program A (`.text` + `.rodata`) |
| `0x84100000` | Hard drive: program B (`.text` + `.rodata`) |

Both program addresses are fixed and 4 KiB aligned. The symbols `_prog_a_start`, `_prog_a_end`, `_prog_b_start`, and `_prog_b_end` mark where each program sits.

### 3. Processes (`processes.c`, `processes.h`, `kernel.c`)

- At boot the kernel creates 5 processes from the 2 programs. PIDs 0–1 run A. PIDs 2–4 run B.
- Structs:
  - `program_t`: a program on the drive (`start`, `end`, `entry`).
  - `pcb_t`: process state, saved context, and memory slot (`base`, `bound`).
  - `context_t`: all 32 registers plus `pc`.
- States: `INIT`, `READY`, `EXE`, `WAIT`, `EXIT`.
- Each process gets a 1 MiB slot at `0x81000000 + PID * 1 MiB`. Its stack starts at the top of the slot.
- Processes run in U-mode. The kernel runs in S-mode.

### 4. Pre-emption (`boot.s`, `kernel.c`)

- The timer fires every 1,000,000 ticks, set with `sbi_set_timer`. The QEMU `virt` timer runs at 10 MHz, so this is 100 ms.
- `stvec` uses vectored mode. Entry 5 (supervisor timer) jumps to `handle_timer_interrupt`.
- On each tick the handler:
  1. Swaps to the trap stack using `sscratch`.
  2. Saves all registers and `sepc` into the current PCB.
  3. Picks the next `READY` process (round-robin) and re-arms the timer.
  4. Calls `context_switch`, which loads that process's registers and runs `sret`.

### 5. System Calls (`O5.c`, `O5.h`, `boot.s`, `kernel.c`)

User code calls the `o5_*` wrappers. Each one runs `ecall` with the call number in the low 16 bits of `a7` and the magic value `0x0805` in the high 16 bits. The trap handler uses the magic to tell O5 calls apart from raw SBI calls. Arguments go in `a0`–`a2`. Results come back in `a0`/`a1` as `o5ret_t { status, value }`.

| Call | Number | What it does |
|---|---|---|
| `o5_pid()` | `0x03` | Returns the current PID. |
| `o5_exit()` | `0x02` | Marks the process `EXIT` and switches to the next one. Powers off if none are left. |
| `o5_yield()` | `0x04` | Ends the time slice early. Sets the timer to fire now, so the switch happens as soon as the call returns. |
| `o5_write(port, n, buf)` | `0x1B` | Writes `n` bytes to the SBI debug console. Synchronous: interrupts stay off until it finishes, so one write is never split by another process. `port` is ignored. |
| `o5_fini()` | `0x01` | Powers off the machine (SBI system reset). |
| `o5_read(port, n, buf)` | `0x1A` | Reads from the SBI debug console. Not used by the demo. |
| `o5_info()` | `0x2A` | Prints a kernel info message. Not used by the demo. |

The first four are the required calls. The rest are extra.

Other traps:

- A U-mode `ecall` without the magic is passed to OpenSBI only if it is a debug console (DBCN) call. Others are ignored.
- Any other exception prints `scause`, `sepc`, and `stval`, then powers off.

### 6. Demo and Shutdown (`a.c`, `b.c`, `kernel.c`)

Run time is set by `#define`s at the top of each program:

| File | `ROUNDS` | `SPIN` |
|---|---|---|
| `a.c` | 8 | 99,999,990 |
| `b.c` | 8 | 60,000,000 |

`SPIN` sets how much work happens between ticks. `ROUNDS` sets how many ticks each process prints. Target: the full run ends in under 1 minute.

When the last process exits, no process is `READY`. The kernel prints `[kernel:scall_fini] SHUTDOWN` and powers off with the SBI system reset call.

## Files

| File | Purpose |
|---|---|
| `boot.s` | Entry point, stacks, trap vector, trap handlers, context switch, `ecall` stubs |
| `kernel.c` | Startup, process table, scheduler, system call handlers, shutdown |
| `processes.c/.h` | Process structs and process creation |
| `a.c`, `b.c` | Programs A and B |
| `O5.c/.h` | User-side system call wrappers |
| `io.c/.h` | `write_chars` and console input helpers |
| `sbi.c/.h` | SBI calls: console, timer, system reset |
| `strings.c/.h` | String and number helpers, plus `memcpy` for GCC |
| `kernel.ld` | Linker script and memory layout |
| `shell.c/.h` | Shell from an earlier assignment. Compiled in, never called. |
| `kernel.h`, `common.h`, `types.h` | Version strings and integer types |
| `Makefile` | Build, run, and OpenSBI targets |