#ifndef LIBTRMODERN_VERSION_H
#define LIBTRMODERN_VERSION_H
#define TRMODERN_VERSION_MAJOR 0
#define TRMODERN_VERSION_MINOR 2
#define TRMODERN_VERSION_PATCH 1
#define TRMODERN_VERSION "0.2.1"
#define TRMODERN_CODEC_VERSION 1
#define TRMODERN_BACKUP_SCHEMA_VERSION 1
#define TRMODERN_MODEL_VERSION "Device:2.14"
#ifdef __cplusplus
extern "C" {
#endif
const char* trmodern_version(void);
int trmodern_codec_version(void);
int trmodern_backup_schema_version(void);
const char* trmodern_sqlite_version(void);
#ifdef __cplusplus
}
#endif
#endif
