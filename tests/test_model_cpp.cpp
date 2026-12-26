#include "libtrModern/model_generated.hpp"
#include "libtrModern/model_generated.h"
#include <cassert>
#include <cstring>
#include <iostream>
int main() {
    static_assert(trmodern::kParams.size() == EXPECTED_COUNT);
    assert((int)trmodern::kParams.size() == TRM_PARAM_COUNT);
    for (size_t i = 0; i < trmodern::kParams.size(); i++) {
        assert(trmodern::kParams[i].path == trm_param_path(i));
        assert(trmodern::kParams[i].path.data() == trm_param_path(i));
        assert(trmodern::kParams[i].type == "string");
        assert((trmodern::kParams[i].access == trmodern::Access::ReadWrite) ==
               (trm_params[i].access == TRM_RW));
    }
    size_t count = 0;
    for (auto d : trmodern::kParams) assert(d.path == trm_param_path(count++));
    assert(count == TRM_PARAM_COUNT);
    std::cout << "model_cpp OK " << trmodern::kParams.size() << "\n";
    return 0;
}
