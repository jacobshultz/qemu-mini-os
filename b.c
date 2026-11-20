#include "io.h"

void progb_main() {
    write_chars("progb started");
    long y = 0;
    while (y < 10000) {
        long res = 10000000 / 333 % 21312332;
        while (y < 10000) {
            if (y % (y/4)) {
                write_chars("program b in progress");
            }
            res = 10000000 / 333 % 21312332;
            res = 12312839423 % 234234;
            y++;
        }
    }

    write_chars("program b completed");
}