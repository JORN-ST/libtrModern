#include "libtrModern/model_generated.hpp"
#include "libtrModern/model_generated.h"
#include <cassert>
#include <cstring>
#include <iostream>
int main() {
    static_assert(trmodern::kParams.size() == 3832);
    assert((int)trmodern::kParams.size() == TRM_PARAM_COUNT);
    for (size_t i = 0; i < trmodern::kParams.size(); i++) {
        assert(trmodern::kParams[i].path == trm_params[i].path);
        assert((trmodern::kParams[i].access == trmodern::Access::ReadWrite) ==
               (trm_params[i].access == TRM_RW));
    }
    std::cout << "model_cpp OK " << trmodern::kParams.size() << "\n";
    return 0;
}
