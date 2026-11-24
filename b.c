#include "io.h"

void progb_main() {
    write_chars("progb starting\n");

    // Compute primes
    long limit = 5000000;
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
            prime_count++;
        }

        if (n == (limit / 4)) {
            write_chars("proga is working...\n");
        }
    }

    write_chars("progb completed\n");
}
