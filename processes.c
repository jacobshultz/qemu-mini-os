#include "processes.h"
#include "strings.h"
#include "kernel.h"
#include "O5.h"

pcb_t proc_create_and_ready(program_t *prog, u32 base) {
    u32 start = (u32) prog->start;
    u32 size  = (u32) (prog->end - prog->start);

    pcb_t new;
    new.state = INIT;
    new.base = base;
    new.bound = base + SLOT_SIZE;
    for (u32 i = 0; i < 32; i++) {
        new.ctx.regs[i] = 0;
    }

    // // cpy program into the slot
    // copy_bytes((u8*)base, prog->start, size);
    // // build starting ctx
    // new.ctx.pc = base + (prog->entry) - start;  // main lbl of proc in mem
    // new.ctx.regs[1] = (u32) proc_exit;  // return address; on completion call exit-er code
    // new.ctx.regs[2] = new.bound;    // stack ptr

    // build starting ctx
    new.ctx.pc = prog->entry;
    new.ctx.regs[1] = (u32) proc_exit;
    new.ctx.regs[2] = new.bound;
    new.state = READY;

    return new;
}

void copy_bytes(u8 *dst, u8 *src, u32 n) {
    for (u32 i = 0; i < n; i++) {
        dst[i] = src[i];
    }
}

void proc_exit() {
    o5_exit();
    while(1);
}