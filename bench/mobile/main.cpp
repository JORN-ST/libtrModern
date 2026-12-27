#ifdef NDEBUG
#error "Benchmark requires validation enabled"
#endif
#include <algorithm>
#include <cassert>
#include <chrono>
#include <cstdio>
#include <numeric>
#include <string>
#include <string_view>

#include "libtrModern/codec.h"
#include "libtrModern/lookup.h"
#include "libtrModern/model_generated.h"
using namespace std;
using clk = chrono::steady_clock;
constexpr int N = TRM_PARAM_COUNT;
uint16_t idx[N];
string_view path(int i) { return {trm_param_path(i), trm_params[i].path_length}; }
int lookup(string_view s, int mode) {
  if (mode == 2) {
    size_t id = trm_param_find(s.data(), s.size());
    return id == SIZE_MAX ? -1 : int(id);
  }
  if (mode == 1) {
    auto p = lower_bound(idx, idx + N, s, [](int i, string_view v) { return path(i) < v; });
    return p != idx + N && path(*p) == s ? *p : -1;
  }
  for (int i = 0; i < N; i++)
    if (path(i) == s) return i;
  return -1;
}
int main() {
  auto start = clk::now();
  iota(idx, idx + N, 0);
  sort(idx, idx + N, [](int i, int j) { return path(i) < path(j); });
  printf("build_us %.2f bytes %zu\n", chrono::duration<double, micro>(clk::now() - start).count(),
         sizeof idx);
  for (int i = 0; i < N; i++) assert(lookup(path(i), true) == i);
  string xml[4][256];
  int sizes[] = {1, 8, 32, 64}, ids[256], bytes[4] = {};
  for (int i = 0; i < 256; i++) ids[i] = (101 + 997 * i) % N;
  for (int k = 0; k < 4; k++)
    for (int i = 0; i < 256; i += sizes[k]) {
      auto &s = xml[k][i];
      s = "<soap:Envelope><soap:Body><cwmp:GetParameterValues><ParameterNames>";
      for (int j = 0; j < sizes[k]; j++) s += "<string>" + string(path(ids[i + j])) + "</string>";
      s += "</ParameterNames></cwmp:GetParameterValues></soap:Body></soap:Envelope>";
      bytes[k] += s.size();
    }
  for (int r = -12; r < 120; r++)
    for (int a = 0; a < 12; a++) {
      int t = (a + 12 + r) % 12, k = t % 4, b = sizes[k];
      auto begin = clk::now();
      for (int i = 0; i < 256; i += b) {
        auto &s = xml[k][i];
        trm_message_t m;
        assert(!trm_codec_parse(s.data(), s.size(), &m) && m.name_count == b &&
               m.rpc == TRM_RPC_GET_PARAMETER_VALUES);
        for (int j = 0; j < b; j++)
          assert(lookup({m.names[j], m.name_lens[j]}, t / 4) == ids[i + j]);
      }
      double us = chrono::duration<double, micro>(clk::now() - begin).count();
      if (r >= 0) printf("%d %d %d %d %.3f\n", r, t / 4, b, bytes[k], us);
    }
}
