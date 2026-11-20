#include "io.h"

void proga_main() {
    write_chars("proga starting");

    // Compute primes
    long limit = 10000000;
    long prime_count = 0;   // some overflow happening. lol

    for (long n = 2; n < limit; n++) {
        int is_prime = 1;
        for (long d = 2; d * d <= n; d++) {
            if (n % d == 0) {
                is_prime = 0;
                break;
            }
        }
        if (is_prime) {
            write_chars("program a found another prime");
            prime_count++;
        }
    }

    write_chars("proga completed");
}
