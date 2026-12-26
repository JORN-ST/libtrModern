#include <stddef.h>
#include <stdint.h>
#include "libtrModern/codec.h"
int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    trm_message_t m;
    trm_codec_parse((const char *)data, size, &m);
    return 0;
}
