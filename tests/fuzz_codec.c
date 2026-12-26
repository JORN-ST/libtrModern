#include <stdint.h>

#include "libtrModern/codec.h"

int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  trm_message_t message;
  trm_codec_parse((const char*)data, size, &message);
  return 0;
}
