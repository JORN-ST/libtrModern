#include "unity.h"
#include "libtrModern/model_generated.h"
#include <string.h>
void setUp(void) {}
void tearDown(void) {}
static void test_count(void) { TEST_ASSERT_EQUAL_INT(3832, TRM_PARAM_COUNT); }
static void test_sorted(void) {
    for (int i = 1; i < TRM_PARAM_COUNT; i++)
        TEST_ASSERT_TRUE(strcmp(trm_params[i-1].path, trm_params[i].path) < 0);
}
static void test_known(void) {
    int found = 0;
    for (int i = 0; i < TRM_PARAM_COUNT; i++)
        if (strcmp(trm_params[i].path, "Device.DeviceInfo.Manufacturer") == 0) found = 1;
    TEST_ASSERT_TRUE(found);
}
int main(void) { UNITY_BEGIN(); RUN_TEST(test_count); RUN_TEST(test_sorted); RUN_TEST(test_known); return UNITY_END(); }
