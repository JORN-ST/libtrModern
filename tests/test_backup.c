#include "sqlite3.h"
#include "libtrModern/version.h"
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
    sqlite3 *db = NULL;
    sqlite3_stmt *st = NULL;
    TEST_ASSERT_EQUAL_INT(SQLITE_OK, sqlite3_open("trm_backup_test.db", &db));
    const char *sql = "SELECT (SELECT v FROM meta WHERE k='lib_version'),"
                      "(SELECT v FROM meta WHERE k='param_count')";
    TEST_ASSERT_EQUAL_INT(SQLITE_OK, sqlite3_prepare_v2(db, sql, -1, &st, NULL));
    TEST_ASSERT_EQUAL_INT(SQLITE_ROW, sqlite3_step(st));
    TEST_ASSERT_EQUAL_STRING(TRMODERN_VERSION, (const char *)sqlite3_column_text(st, 0));
    TEST_ASSERT_EQUAL_INT(TRM_PARAM_COUNT, sqlite3_column_int(st, 1));
    sqlite3_finalize(st);
    sqlite3_close(db);
}
int main(void) { UNITY_BEGIN(); RUN_TEST(test_roundtrip); return UNITY_END(); }
