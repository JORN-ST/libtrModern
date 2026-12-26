#include <array>
#include <atomic>
#include <thread>

#include "libtrModern/codec.hpp"
#include "libtrModern/model_generated.hpp"

int main() {
  std::atomic<bool> ok{true};
  std::array<std::thread, 4> workers;
  for (size_t t = 0; t < workers.size(); ++t) {
    workers[t] = std::thread([t, &ok] {
      trm_message_t workspace;
      const auto id = std::to_string(t);
      for (size_t i = 0; i < 512; ++i) {
        auto xml = trmodern::write_inform_response(id);
        if (!xml) {
          ok = false;
          return;
        }
        auto msg = trmodern::parse_with_workspace(*xml, workspace);
        if (!msg || msg->id != id || trmodern::kParams[(t + i) % TRM_PARAM_COUNT].path.empty()) {
          ok = false;
          return;
        }
      }
    });
  }
  for (auto& worker : workers) worker.join();
  return ok ? 0 : 1;
}
