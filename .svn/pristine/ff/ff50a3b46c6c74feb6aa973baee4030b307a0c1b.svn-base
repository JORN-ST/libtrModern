#include "unity.h"
#include "libtrModern/backup.h"
#include <stdio.h>
void setUp(void) {}
void tearDown(void) {}
static void test_roundtrip(void) {
    remove("/tmp/trm_backup_test.db");
    TEST_ASSERT_EQUAL_INT(0, trm_backup_save("/tmp/trm_backup_test.db"));
    TEST_ASSERT_EQUAL_INT(3832, trm_backup_count("/tmp/trm_backup_test.db"));
}
int main(void) { UNITY_BEGIN(); RUN_TEST(test_roundtrip); return UNITY_END(); }
