#include <cassert>
#include <cstring>
#include <iostream>

#include "libtrModern/codec.hpp"
int main() {
  const char* getpv =
      "<soap:Envelope><soap:Header><cwmp:ID>7</cwmp:ID></soap:Header>"
      "<soap:Body><cwmp:GetParameterValues><ParameterNames>"
      "<string>Device.DeviceInfo.Manufacturer</string>"
      "</ParameterNames></cwmp:GetParameterValues></soap:Body></soap:Envelope>";
  auto m = trmodern::parse(std::span<const char>(getpv, std::strlen(getpv)));
  assert(m && m->rpc == trmodern::Rpc::GetParameterValues);
  assert(m->id == "7" && m->names.size() == 1);
  assert(m->names[0] == "Device.DeviceInfo.Manufacturer");
  trm_message_t workspace;
  auto reused =
      trmodern::parse_with_workspace(std::span<const char>(getpv, std::strlen(getpv)), workspace);
  assert(reused && reused->names == m->names && reused->id == m->id);
  assert(!trmodern::parse_with_workspace({}, workspace));
  assert(reused->names[0] == "Device.DeviceInfo.Manufacturer");
  auto bad = trmodern::parse(std::span<const char>("xxx", 3));
  assert(!bad);
  auto resp = trmodern::write_inform_response("42");
  assert(resp && resp->find("InformResponse") != std::string::npos);
  auto m2 = trmodern::parse(std::span<const char>(resp->data(), resp->size()));
  assert(m2 && m2->rpc == trmodern::Rpc::InformResponse);
  assert(m2->id == "42");
  auto escaped = trmodern::write_inform_response("A&B");
  assert(escaped);
  auto decoded = trmodern::parse(*escaped);
  assert(decoded && decoded->id == "A&B");
  assert(trmodern::write_inform_response(std::string(63, 34)));
  assert(!trmodern::write_inform_response(std::string(64, 'a')));
  std::cout << "codec_cpp OK\n";
  return 0;
}
