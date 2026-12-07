#include "io.h"
#include "O5.h"

#define ROUNDS 8
#define SPIN   60000000

void progb_main() {
    char tick_str[] = "prB id0 Tick\n";
    char start_str[] = "prB id0 Start\n";
    char end_str[] = "prB id0 End\n";

    u32 pid = o5_pid();

    tick_str[6] = '0' + pid;
    start_str[6] = '0' +  pid;
    end_str[6] = '0' + pid;
    
    write_chars(start_str);
    for (int r = 0; r < ROUNDS; r++) {
        for (volatile int i = 0; i < SPIN; i++) {}
        write_chars(tick_str);
        o5_yield();
    }
    write_chars(end_str);
}