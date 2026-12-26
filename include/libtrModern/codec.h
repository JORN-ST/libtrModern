#ifndef LIBTRMODERN_CODEC_H
#define LIBTRMODERN_CODEC_H
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef enum {
    TRM_RPC_UNKNOWN = 0, TRM_RPC_INFORM, TRM_RPC_INFORM_RESPONSE,
    TRM_RPC_GET_PARAMETER_VALUES, TRM_RPC_GET_PARAMETER_VALUES_RESPONSE,
    TRM_RPC_SET_PARAMETER_VALUES, TRM_RPC_SET_PARAMETER_VALUES_RESPONSE,
    TRM_RPC_GET_PARAMETER_NAMES, TRM_RPC_REBOOT, TRM_RPC_FACTORY_RESET,
    TRM_RPC_DOWNLOAD, TRM_RPC_UPLOAD, TRM_RPC_TRANSFER_COMPLETE,
    TRM_RPC_GET_RPC_METHODS, TRM_RPC_FAULT
} trm_rpc_t;
typedef struct {
    trm_rpc_t rpc;
    char id[64];
    /* parametry: wskazniki w bufor wejsciowy, zero kopii */
    const char *names[64];
    size_t name_lens[64];
    size_t name_count;
} trm_message_t;
/* Parsuje kopertę SOAP/CWMP. Zwraca 0 OK, -1 blad. Bez alokacji. */
int trm_codec_parse(const char *xml, size_t len, trm_message_t *out);
/* Serializuje odpowiedz InformResponse do bufora. Zwraca dlugosc lub -1. */
int trm_codec_write_inform_response(char *buf, size_t cap, const char *id);
#ifdef __cplusplus
}
#endif
#endif
