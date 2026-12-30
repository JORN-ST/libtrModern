#include <string.h>

#include "libtrModern/model_values.h"
#include "unity.h"
void setUp(void) { trm_model_reset(); }
void tearDown(void) {}
static void test_find(void) {
  TEST_ASSERT_TRUE(trm_model_find("Device.DeviceInfo.Manufacturer") >= 0);
  TEST_ASSERT_EQUAL_INT(-1, trm_model_find("Device.Nope"));
  TEST_ASSERT_EQUAL_INT(-1, trm_model_find(NULL));
}
static void test_set_get_rw(void) {
  TEST_ASSERT_EQUAL_INT(0, trm_model_set("Device.DeviceInfo.BootFirmwareImage", "img1"));
  char buf[128];
  TEST_ASSERT_EQUAL_INT(0, trm_model_get("Device.DeviceInfo.BootFirmwareImage", buf, sizeof(buf)));
  TEST_ASSERT_EQUAL_STRING("img1", buf);
  TEST_ASSERT_TRUE(trm_model_is_set("Device.DeviceInfo.BootFirmwareImage"));
}
static void test_faults(void) {
  TEST_ASSERT_EQUAL_INT(9005, trm_model_set("Device.Nope", "x"));
  TEST_ASSERT_EQUAL_INT(9008, trm_model_set("Device.DeviceInfo.Manufacturer", "x"));
  char buf[4];
  TEST_ASSERT_EQUAL_INT(9005, trm_model_get("Device.Nope", buf, sizeof(buf)));
}
static void test_validate_types(void) {
  TEST_ASSERT_EQUAL_INT(0, trm_validate_value("boolean", "true"));
  TEST_ASSERT_EQUAL_INT(9007, trm_validate_value("boolean", "yes"));
  TEST_ASSERT_EQUAL_INT(0, trm_validate_value("int", "-42"));
  TEST_ASSERT_EQUAL_INT(9007, trm_validate_value("int", "4.2"));
  TEST_ASSERT_EQUAL_INT(0, trm_validate_value("unsignedInt", "42"));
  TEST_ASSERT_EQUAL_INT(9007, trm_validate_value("unsignedInt", "-1"));
  TEST_ASSERT_EQUAL_INT(9006, trm_validate_value("weirdType", "x"));
}
static void test_all_instances_static(void) {
  TEST_ASSERT_TRUE(TRM_PARAM_COUNT > 0);
  TEST_ASSERT_TRUE(sizeof(trm_model) > (size_t)TRM_PARAM_COUNT * 100u);
}
int main(void) {
  UNITY_BEGIN();
  RUN_TEST(test_find);
  RUN_TEST(test_set_get_rw);
  RUN_TEST(test_faults);
  RUN_TEST(test_validate_types);
  RUN_TEST(test_all_instances_static);
  return UNITY_END();
}
