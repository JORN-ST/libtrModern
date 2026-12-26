#include "libtrModern/model_generated.h"
#include "unity.h"
#include "libtrModern/backup.h"
#include <stdio.h>
void setUp(void) {}
void tearDown(void) {}
static void test_roundtrip(void) {
    remove("trm_backup_test.db");
    TEST_ASSERT_EQUAL_INT(0, trm_backup_save("trm_backup_test.db"));
    TEST_ASSERT_EQUAL_INT(TRM_PARAM_COUNT, trm_backup_count("trm_backup_test.db"));
}
int main(void) { UNITY_BEGIN(); RUN_TEST(test_roundtrip); return UNITY_END(); }
