#include "libtrModern/lookup.h"
#include "unity.h"
#include "libtrModern/model_generated.h"
#include <string.h>
void setUp(void) {}
void tearDown(void) {}
static void test_lookup(void) {
    for (size_t i = 0; i < TRM_PARAM_COUNT; ++i)
        TEST_ASSERT_TRUE(trm_param_find(trm_param_path(i), trm_params[i].path_length) == i);
    const char slice[] = "Device.DeviceInfo.Manufacturer!";
    TEST_ASSERT_TRUE(trm_param_find(slice, sizeof slice - 2) != SIZE_MAX);
    TEST_ASSERT_TRUE(trm_param_find(slice, sizeof slice - 1) == SIZE_MAX);
    TEST_ASSERT_TRUE(trm_param_find(slice, sizeof slice - 3) == SIZE_MAX);
    TEST_ASSERT_TRUE(trm_param_find(NULL, 1) == SIZE_MAX);
    TEST_ASSERT_TRUE(trm_param_find(slice, SIZE_MAX) == SIZE_MAX);
    TEST_ASSERT_TRUE(trm_param_find("z", 1) == SIZE_MAX);
    TEST_ASSERT_TRUE(trm_param_find("", 0) == SIZE_MAX);
}
static void test_count(void) { TEST_ASSERT_EQUAL_INT(EXPECTED_COUNT, TRM_PARAM_COUNT); }
static void test_sorted(void) {
    for (int i = 1; i < TRM_PARAM_COUNT; i++)
        TEST_ASSERT_TRUE(strcmp(trm_param_path(i-1), trm_param_path(i)) < 0);
}
static void test_known(void) {
    int found = 0;
    for (int i = 0; i < TRM_PARAM_COUNT; i++)
        if (strcmp(trm_param_path(i), "Device.DeviceInfo.Manufacturer") == 0) found = 1;
    TEST_ASSERT_TRUE(found);
}
static void test_pool(void) {
    size_t off = 0;
    for (size_t i = 0; i < TRM_PARAM_COUNT; ++i) {
        const trm_param_desc_t *d = &trm_params[i];
        TEST_ASSERT_EQUAL_UINT32(off, d->path_offset);
        TEST_ASSERT_TRUE(off + d->path_length < TRM_POOL_BYTES);
        TEST_ASSERT_EQUAL_CHAR(0, trm_path_pool[off + d->path_length]);
        TEST_ASSERT_EQUAL_UINT16(d->path_length, strlen(trm_param_path(i)));
        TEST_ASSERT_EQUAL_STRING("string", trm_param_type(i));
        TEST_ASSERT_TRUE(d->access == TRM_RO || d->access == TRM_RW);
        off += d->path_length + 1;
    }
    TEST_ASSERT_EQUAL_UINT32(TRM_POOL_BYTES, off);
    TEST_ASSERT_NULL(trm_param_path(TRM_PARAM_COUNT));
    TEST_ASSERT_NULL(trm_param_type(SIZE_MAX));
}
int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_lookup);
    RUN_TEST(test_pool);
    RUN_TEST(test_count);
    RUN_TEST(test_sorted);
    RUN_TEST(test_known);
    return UNITY_END();
}
