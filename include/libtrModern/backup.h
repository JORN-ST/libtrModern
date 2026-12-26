#ifndef LIBTRMODERN_BACKUP_H
#define LIBTRMODERN_BACKUP_H
#ifdef __cplusplus
extern "C" {
#endif
/* Snapshot deskryptorow modelu do SQLite. Zwraca 0 OK, -1 blad. */
int trm_backup_save(const char* db_path);
/* Weryfikacja backupu: liczba parametrow lub -1. */
int trm_backup_count(const char* db_path);
#ifdef __cplusplus
}
#endif
#endif
