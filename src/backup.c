#include "libtrModern/backup.h"

#include <stddef.h>

#include "libtrModern/model_generated.h"
#include "libtrModern/version.h"
#include "sqlite3.h"
#define TRM_STR_IMPL(n) #n
#define TRM_STR(n) TRM_STR_IMPL(n)
int trm_backup_save(const char* db_path) {
  sqlite3* db = NULL;
  if (sqlite3_open(db_path, &db) != SQLITE_OK) return -1;
  char* err = NULL;
  sqlite3_exec(db,
               "PRAGMA journal_mode=WAL;"
               "CREATE TABLE IF NOT EXISTS meta(k TEXT PRIMARY KEY, v TEXT);"
               "CREATE TABLE IF NOT EXISTS params(path TEXT PRIMARY KEY, access INTEGER, type "
               "TEXT, value TEXT);"
               "PRAGMA user_version=1; BEGIN; DELETE FROM params;",
               NULL, NULL, &err);
  sqlite3_stmt* st = NULL;
  sqlite3_prepare_v2(db, "INSERT INTO params(path,access,type,value) VALUES(?1,?2,?3,'')", -1, &st,
                     NULL);
  for (int i = 0; i < TRM_PARAM_COUNT; i++) {
    sqlite3_bind_text(st, 1, trm_param_path(i), trm_params[i].path_length, SQLITE_STATIC);
    sqlite3_bind_int(st, 2, (int)trm_params[i].access);
    sqlite3_bind_text(st, 3, trm_param_type(i), -1, SQLITE_STATIC);
    if (sqlite3_step(st) != SQLITE_DONE) {
      sqlite3_finalize(st);
      sqlite3_close(db);
      return -1;
    }
    sqlite3_reset(st);
  }
  sqlite3_finalize(st);
  sqlite3_exec(db,
               "INSERT OR REPLACE INTO meta(k,v) "
               "VALUES('param_count','" TRM_STR(TRM_PARAM_COUNT) "'),('schema_version','1'),('codec_version','1'),('model_"
               "version','Device:2.14'),('lib_version','" TRMODERN_VERSION "'); COMMIT;",
               NULL, NULL, &err);
  sqlite3_close(db);
  return 0;
}
int trm_backup_count(const char* db_path) {
  sqlite3* db = NULL;
  if (sqlite3_open(db_path, &db) != SQLITE_OK) return -1;
  sqlite3_stmt* st = NULL;
  sqlite3_prepare_v2(db, "SELECT COUNT(*) FROM params", -1, &st, NULL);
  int n = -1;
  if (sqlite3_step(st) == SQLITE_ROW) n = sqlite3_column_int(st, 0);
  sqlite3_finalize(st);
  sqlite3_close(db);
  return n;
}
const char* trmodern_sqlite_version(void) { return sqlite3_libversion(); }
