#include <stdio.h>
#include <time.h>
#include "libtrModern/trmodern.h"
int main(void) {
    struct timespec a, b;
    clock_gettime(CLOCK_MONOTONIC, &a);
    volatile const char *v = 0;
    for (int i = 0; i < 1000000; i++) v = trmodern_version();
    clock_gettime(CLOCK_MONOTONIC, &b);
    double ns = ((b.tv_sec - a.tv_sec) * 1e9 + (b.tv_nsec - a.tv_nsec)) / 1e6;
    printf("bench_session: %.2f ns/op (%s)\n", ns, v);
    return 0;
}
