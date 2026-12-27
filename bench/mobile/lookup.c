#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <time.h>
#ifdef __cplusplus
#include "libtrModern/lookup.hpp"
#else
#include "libtrModern/lookup.h"
#endif

static size_t linear(const char* s, size_t n) {
  for (size_t i = 0; i < TRM_PARAM_COUNT; ++i)
    if (trm_params[i].path_length == n && !memcmp(s, trm_param_path(i), n)) return i;
  return SIZE_MAX;
}

static double now_us(void) {
  struct timespec ts;
  clock_gettime(CLOCK_MONOTONIC, &ts);
  return ts.tv_sec * 1e6 + ts.tv_nsec / 1e3;
}

int main(void) {
  for (int r = -4; r < 40; ++r) {
    for (int j = 0; j < 2; ++j) {
      int direct = (r + 4 + j) % 2;
      double start = now_us();
      for (size_t k = 0; k < TRM_PARAM_COUNT; ++k) {
        size_t id = (997 * k + r + 4) % TRM_PARAM_COUNT;
        const char* s = trm_param_path(id);
        size_t n = trm_params[id].path_length;
#ifdef __cplusplus
        size_t found = direct ? trmodern::find_param({s, n}) : linear(s, n);
#else
        size_t found = direct ? trm_param_find(s, n) : linear(s, n);
#endif
        if (found != id) return 1;
      }
      double elapsed = now_us() - start;
      if (r >= 0) printf("%d %d %.3f\n", r, direct, elapsed);
    }
  }
}
