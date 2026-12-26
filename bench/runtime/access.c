// Compile this translation unit as C11 or as C++23.
#include <stdint.h>
#include <string.h>
#ifdef __cplusplus
#include "libtrModern/model_generated.hpp"
#define COUNT trmodern::kParams.size()
#define ENTRY(i) const auto d = trmodern::kParams[i]
#define PATH(i) d.path.data()
#define LENGTH d.path.size()
#define TYPE(i) d.type.data()
#define RUN run_cpp
extern "C"
#else
#include "libtrModern/model_generated.h"
#define COUNT TRM_PARAM_COUNT
#define ENTRY(i) const trm_param_desc_t d = trm_params[i]
#ifdef TRM_POOL_BYTES
#define PATH(i) trm_param_path(i)
#define LENGTH d.path_length
#define TYPE(i) trm_param_type(i)
#else
#define PATH(i) d.path
#define LENGTH strlen(d.path)
#define TYPE(i) d.type
#endif
#define RUN run_c
#endif
uint64_t RUN(unsigned test, const uint32_t *order) {
    uint64_t sum = 0;
    if (test == 0) {
        for (size_t i = 0; i < COUNT; ++i) {
            ENTRY(i);
            sum += (unsigned)d.access;
        }
    } else if (test == 1) {
        for (size_t j = 0; j < COUNT; ++j) {
            size_t i = order[j];
            ENTRY(i);
            sum += (unsigned char)PATH(i)[7] + (unsigned)d.access;
        }
    } else if (test == 2) {
        for (size_t i = 0; i < COUNT; ++i) {
            ENTRY(i);
            sum += LENGTH;
        }
    } else {
        for (size_t i = 0; i < COUNT; ++i) {
            ENTRY(i);
            const char *path = PATH(i);
            const char *type = TYPE(i);
            size_t n = LENGTH;
            if (n < 8 || path[n] || strcmp(type, "string")) return 0;
            sum = sum * 131 + (unsigned)d.access;
            for (size_t j = 0; j < n; ++j) sum = sum * 131 + (unsigned char)path[j];
        }
    }
    return sum;
}
