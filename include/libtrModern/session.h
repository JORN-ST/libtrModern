#ifndef LIBTRMODERN_SESSION_H
#define LIBTRMODERN_SESSION_H
#include <stddef.h>
#include <stdint.h>

#include "libtrModern/codec.h"
#ifdef __cplusplus
extern "C" {
#endif
typedef enum {
  TRM_SESSION_IDLE = 0,
  TRM_SESSION_INFORM_SENT,
  TRM_SESSION_ESTABLISHED,
  TRM_SESSION_RPC_PENDING,
  TRM_SESSION_CLOSED,
  TRM_SESSION_FAILED
} trm_session_state_t;
#define TRM_QUEUE_MAX 32
#define TRM_MAX_ATTEMPTS 5
typedef struct {
  trm_rpc_t rpc;
  char id[64];
  int attempts;
  int64_t next_retry_ms;
} trm_queue_entry_t;
typedef struct {
  trm_session_state_t state;
  trm_queue_entry_t queue[TRM_QUEUE_MAX];
  size_t head;
  size_t count;
} trm_session_t;
void trm_session_init(trm_session_t* s);
/* State transitions driven by parsed messages. Returns 0 or -1. */
int trm_session_on_message(trm_session_t* s, const trm_message_t* msg);
int trm_session_enqueue(trm_session_t* s, trm_rpc_t rpc, const char* id);
/* Next due entry at now_ms, or NULL. Does not pop. */
const trm_queue_entry_t* trm_session_next(trm_session_t* s, int64_t now_ms);
void trm_session_ack(trm_session_t* s);
/* Failure: exponential backoff 1s,2s,4s,... capped 60s; after
 * TRM_MAX_ATTEMPTS the session is FAILED and the entry dropped. */
void trm_session_fail(trm_session_t* s, int64_t now_ms);
int64_t trm_backoff_ms(int attempts);
#ifdef __cplusplus
}
#endif
#endif
