#include <cassert>
#include <iostream>

#include "libtrModern/model_values.hpp"
int main() {
  trmodern::model_reset();
  assert(trmodern::model_set("Device.DeviceInfo.BootFirmwareImage", "img2"));
  auto v = trmodern::model_get("Device.DeviceInfo.BootFirmwareImage");
  assert(v && *v == "img2");
  auto bad = trmodern::model_set("Device.DeviceInfo.Manufacturer", "x");
  assert(!bad && bad.error() == 9008);
  std::cout << "model_values_cpp ok\n";
  return 0;
}
