#include "unity.h"
#include "libtrModern/trmodern.h"
#include <string.h>
void setUp(void) {}
void tearDown(void) {}
static void test_version(void) { TEST_ASSERT_EQUAL_STRING("0.2.1", trmodern_version()); }
int main(void) { UNITY_BEGIN(); RUN_TEST(test_version); return UNITY_END(); }
