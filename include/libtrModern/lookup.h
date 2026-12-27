#ifndef LIBTRMODERN_LOOKUP_H
#define LIBTRMODERN_LOOKUP_H
#include <string.h>

#include "libtrModern/model_generated.h"

/// Exact model path (including literal {i}), possibly not NUL-terminated.
/// Returns SIZE_MAX on NULL or miss. Both generators emit byte-sorted paths.
static inline size_t trm_param_find(const char* path, size_t len) {
  if (!path || !len || len > UINT16_MAX) return SIZE_MAX;
  size_t lo = 0, hi = TRM_PARAM_COUNT;
  while (lo < hi) {
    size_t mid = lo + (hi - lo) / 2;
    size_t n = trm_params[mid].path_length;
    int cmp = memcmp(path, trm_param_path(mid), len < n ? len : n);
    if (!cmp && len == n) return mid;
    if (cmp < 0 || (!cmp && len < n))
      hi = mid;
    else
      lo = mid + 1;
  }
  return SIZE_MAX;
}
#endif
