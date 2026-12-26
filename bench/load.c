#define _POSIX_C_SOURCE 200809L
#include <dlfcn.h>
#include <inttypes.h>
#include <stdio.h>
#include <time.h>

int main(int argc, char** argv) {
  struct timespec a, b;
  if (argc != 2 || clock_gettime(CLOCK_MONOTONIC, &a)) return 1;
  void* handle = dlopen(argv[1], RTLD_NOW | RTLD_LOCAL);
  if (!handle) {
    fprintf(stderr, "%s\n", dlerror());
    return 2;
  }
  if (clock_gettime(CLOCK_MONOTONIC, &b)) return 3;
  if (!dlsym(handle, "trm_codec_parse") || dlclose(handle)) return 4;
  printf("%" PRId64 "\n", (int64_t)(b.tv_sec - a.tv_sec) * 1000000000 + b.tv_nsec - a.tv_nsec);
  return 0;
}
