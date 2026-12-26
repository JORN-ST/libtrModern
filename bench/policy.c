#define _POSIX_C_SOURCE 200809L
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "libtrModern/codec.h"
#include "libtrModern/model_generated.h"

static uint64_t now(void) {
  struct timespec t;
  if (clock_gettime(CLOCK_MONOTONIC, &t)) abort();
  return (uint64_t)t.tv_sec * 1000000000 + t.tv_nsec;
}

static volatile uint64_t sink;
int main(int argc, char** argv) {
  const int check = argc > 1 && !strcmp(argv[1], "--check");
  static const char xml[] =
      "<s:Envelope xmlns:s='http://schemas.xmlsoap.org/soap/envelope/' "
      "xmlns:c='urn:dslforum-org:cwmp-1-0'><s:Header><c:ID s:mustUnderstand='1'>42</c:ID>"
      "</s:Header><s:Body><c:GetParameterValues><ParameterNames>"
      "<string>Device.DeviceInfo.Manufacturer</string>"
      "</ParameterNames></c:GetParameterValues></s:Body></s:Envelope>";
  trm_message_t msg;
  uint64_t start = now();
  uint64_t sum = 0;
  for (size_t i = 0; i < TRM_PARAM_COUNT; ++i) {
    const char* path = trm_param_path(i);
    if (strlen(path) != trm_params[i].path_length) return 1;
    sum += (unsigned char)path[7];
  }
  sink = sum;
  uint64_t first = now() - start;
  const unsigned scans = check ? 1 : 512;
  const unsigned parses = check ? 1 : 10000;
  start = now();
  for (unsigned j = 0; j < scans; ++j) {
    for (size_t i = 0; i < TRM_PARAM_COUNT; ++i)
      sum += (unsigned char)trm_param_path(i)[7] + trm_params[i].access;
    sink = sum;
    __asm__ volatile("" ::: "memory");
  }
  uint64_t lookup = now() - start;
  start = now();
  for (unsigned j = 0; j < parses; ++j) {
    __asm__ volatile("" ::: "memory");
    if (trm_codec_parse(xml, sizeof(xml) - 1, &msg) || msg.rpc != TRM_RPC_GET_PARAMETER_VALUES ||
        msg.name_count != 1 || strcmp(msg.id, "42"))
      return 2;
    sink = msg.name_lens[0];
  }
  uint64_t parse = now() - start;
  if (!check) {
    printf("%" PRIu64 ",%.3f,%.3f,%" PRIu64 "\n", first, (double)lookup / scans / TRM_PARAM_COUNT,
           (double)parse / parses, sum);
    fflush(stdout);
    if (argc > 1 && !strcmp(argv[1], "--wait") && getchar() != 'x') return 3;
  }
  return 0;
}
