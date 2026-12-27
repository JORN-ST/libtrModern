#include "unity.h"
#include "libtrModern/version.h"
#include <string.h>
void setUp(void) {}
void tearDown(void) {}
static void test_versions(void) {
    TEST_ASSERT_EQUAL_STRING("0.2.1", trmodern_version());
    TEST_ASSERT_EQUAL_INT(1, trmodern_codec_version());
    TEST_ASSERT_EQUAL_INT(1, trmodern_backup_schema_version());
    TEST_ASSERT_EQUAL_STRING("3.55.0", trmodern_sqlite_version());
}
int main(void) { UNITY_BEGIN(); RUN_TEST(test_versions); return UNITY_END(); }
