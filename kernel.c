#include "kernel.h"
#include "sbi.h"
#include "strings.h"
#include "shell.h"
#include "O5.h"
#include "processes.h"

usize kernel_id_hart = 0;
usize kernel_ptr_dtb = 0;

pcb_t process_list[5];
u32 crnt_pid;

// defined in kernel.ld
extern u8 _prog_a_start[], _prog_a_end[];
extern u8 _prog_b_start[], _prog_b_end[];

void proga_main();
void progb_main();

program_t prog_a = { _prog_a_start, _prog_a_end, (u32) proga_main };
program_t prog_b = { _prog_b_start, _prog_b_end, (u32) progb_main };

void interrupts_enable();
void interrupts_timer_enable();
u64 timer_get();

void user_init(u32 pc, u32 sp, u32 ra);
void program_frame();


void kernel_msg(char *str_nt) {
    isize len = chars_len(str_nt);
    sbi_debug_console_write(len, (u32) str_nt, 0);
}

void kernel_msg_hex(char *label, u32 value) {
    char buf[16];
    u32_to_chars_fmt(value, buf, sizeof buf, FMT_SHOW_HEX);
    kernel_msg(label);
    kernel_msg(buf);
}

void kernel_fault(u32 scause, u32 sepc, u32 stval) {
    kernel_msg_hex("\n[kernel:fault] scause=", scause);
    kernel_msg_hex(" sepc=", sepc);
    kernel_msg_hex(" stval=", stval);
    kernel_msg("\n");
    sbi_system_reset(SBI_SRST_TYPE_SHUTDOWN, SBI_SRST_REASON_NONE);
}

void kernel_msg_bstr(BStr *bstr) {
    sbi_debug_console_write(bstr->len, (u32) bstr->bytes, 0);
}


void kernel_init_msg() {
	kernel_msg("\n");
	kernel_msg(O5_NAME " '" O5_EDITION "'");
	kernel_msg(" (" O5_VERSION ")\n");
	kernel_msg("\n");

    const isize cbuf_len = 256;
    char cbuf[cbuf_len];
    kernel_msg("  id_hart = ");
    i32_to_chars(kernel_id_hart, cbuf, cbuf_len);
    kernel_msg(cbuf);
    kernel_msg("\n");

    kernel_msg("  ptr_dtb = ");
    u32_to_chars_fmt(kernel_ptr_dtb, cbuf, cbuf_len, FMT_SHOW_HEX | FMT_SHOW_SEP4 | FMT_SHOW_SIGN );
    kernel_msg(cbuf);
    kernel_msg("\n");
    kernel_msg("\n");
}

void kernel_init_processes() {
    for (int i = 0; i < 5; i++) {
        program_t* p;
        if (i < 3) {
            p = &prog_a;
        }
        else {
            p = &prog_b;
        }
        process_list[i] = proc_create_and_ready(p, SLOT_BASE + (i * SLOT_SIZE));
    }
}

void kernel_start_processes() {
    pcb_t* p = &process_list[0];
    p->state = EXE;
    crnt_pid = 0;
    kernel_msg("Starting processes now\n");
    user_init(p->ctx.pc, p->ctx.regs[2], p->ctx.regs[1]);
}

void context_switch() {
    crnt_pid= crnt_pid < 5 ? ++crnt_pid : 0;
}

void kernel_init_interrupts() {

    kernel_msg("enable interrupts\n");
    interrupts_enable();

    u64 dt = 0x00100000; // about a second
    u64 t0 = timer_get();
    u64 t1 = t0 + 3*dt;

    sbi_set_timer(t1);
    // interrupts_timer_enable();
}


// note: executed in USER MODE
void user_init_frame() {
    user_shell();
    o5_fini();

    // no-return
}


void kernel_init() {

    kernel_init_msg();
    kernel_init_processes();
    kernel_init_interrupts();
    kernel_start_processes();

    // no-return
}

u64 kernel_timeout_n = 0;

void kernel_timeout() {
    // kernel_msg("\n[kernel:timeout]\n");
    kernel_timeout_n += 1;

    u64 dt = 0x00100000; // about a second
    u64 t0 = timer_get();
    u64 t1 = t0 + 3*dt;

    sbi_set_timer(t1);
    interrupts_timer_enable();
}


o5ret_t kernel_scall_pexit() {
    process_list[crnt_pid].state = EXIT;
    context_switch();
}

o5ret_t kernel_scall_read(u32 port, u32 num_bytes, u8 *ptr_bytes) {
    // kernel_msg("[kernel_scall_read]\n");
    sbiret_t sbiret = sbi_debug_console_read(num_bytes, (u32) ptr_bytes, 0);
    o5ret_t ret = { .status = sbiret.error, .value = sbiret.value };
    return ret;
}

o5ret_t kernel_scall_write(u32 port, u32 num_bytes, u8 *ptr_bytes) {
    // kernel_msg("[kernel:scall_write]\n");
    sbi_debug_console_write(num_bytes, (u32) ptr_bytes, 0);
    o5ret_t ret = { .status = O5_SUCCESS, .value = 42 };
    return ret;
}

o5ret_t kernel_scall_info() {
    kernel_msg("[kernel:scall_info]\n");
    kernel_msg("  Note: We are in S-mode now.\n");
    kernel_msg("  \n");
    o5ret_t ret = { .status = O5_SUCCESS, .value = 0 };
    return ret;
}

void kernel_scall_fini() {
    kernel_msg("[kernel:scall_fini] SHUTDOWN\n");
    sbi_system_reset(SBI_SRST_TYPE_SHUTDOWN, SBI_SRST_REASON_NONE);
    // no-return
}

