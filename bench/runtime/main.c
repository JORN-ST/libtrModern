#define _POSIX_C_SOURCE 200809L
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "libtrModern/model_generated.h"

typedef uint64_t (*reader)(unsigned, const uint32_t *);
uint64_t run_c(unsigned, const uint32_t *);
uint64_t run_cpp(unsigned, const uint32_t *);
static uint32_t order[TRM_PARAM_COUNT];

static uint64_t ns(clockid_t id) {
    struct timespec t;
    if (clock_gettime(id, &t)) abort();
    return (uint64_t)t.tv_sec * 1000000000 + t.tv_nsec;
}

int main(void) {
    reader functions[] = {
#ifdef WITH_C
        run_c,
#endif
#ifdef WITH_CPP
        run_cpp,
#endif
    };
    const unsigned readers = sizeof functions / sizeof functions[0];
    uint32_t seed = 42;
    for (unsigned i = 0; i < TRM_PARAM_COUNT; ++i) order[i] = i;
    for (unsigned i = TRM_PARAM_COUNT - 1; i; --i) {
        seed = 1664525u * seed + 1013904223u;
        unsigned j = seed % (i + 1);
        uint32_t tmp = order[i];
        order[i] = order[j];
        order[j] = tmp;
    }
    for (unsigned k = 0; k < readers; ++k)
        if (!functions[k](3, order)) return 2;
    const unsigned repeats[] = {2048, 512, 512, 16};
    for (unsigned test = 0; test < 4; ++test) {
        uint64_t sum = 0;
        for (unsigned k = 0; k < readers; ++k)
            for (int w = 0; w < 4; ++w) sum += functions[k](test, order);
        uint64_t wall = ns(CLOCK_MONOTONIC), cpu = ns(CLOCK_PROCESS_CPUTIME_ID);
        for (unsigned n = 0; n < repeats[test]; ++n)
            for (unsigned k = 0; k < readers; ++k) sum += functions[k](test, order);
        cpu = ns(CLOCK_PROCESS_CPUTIME_ID) - cpu;
        wall = ns(CLOCK_MONOTONIC) - wall;
        printf("%u %u %" PRIu64 " %" PRIu64 " %" PRIu64 "\n", test,
               TRM_PARAM_COUNT * repeats[test] * readers, cpu, wall, sum);
    }
    fflush(stdout);
    return getchar() == 'x' ? 0 : 3;
}
