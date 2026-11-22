#pragma once
#include "common.h"

#define SLOT_BASE   0x81000000u
#define SLOT_SIZE   0x00100000u // 1 MiB allocation per process

typedef enum { INIT, READY, EXE, WAIT, EXIT } proc_state_t;

typedef struct {
  u32 regs[32];
  u32 pc;
} context_t;

typedef struct {
  proc_state_t state;
  context_t ctx;
  u32 base;
  u32 bound;
} pcb_t;

typedef struct {    // on drive
    u8  *start;
    u8  *end;
    u32  entry;
} program_t;


pcb_t proc_create_and_ready(program_t *prog, u32 base);

void copy_bytes(u8 *dst, u8 *src, u32 n);

void proc_exit();