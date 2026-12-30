#include "libtrModern/session.h"

#include <string.h>
void trm_session_init(trm_session_t* s) { memset(s, 0, sizeof(*s)); }
int64_t trm_backoff_ms(int attempts) {
  if (attempts < 1) attempts = 1;
  int64_t ms = 1000LL << (attempts - 1);
  return ms > 60000 ? 60000 : ms;
}
int trm_session_on_message(trm_session_t* s, const trm_message_t* msg) {
  if (!s || !msg) return -1;
  switch (msg->rpc) {
    case TRM_RPC_INFORM:
      s->state = TRM_SESSION_ESTABLISHED;
      return 0;
    case TRM_RPC_INFORM_RESPONSE:
      if (s->state == TRM_SESSION_INFORM_SENT || s->state == TRM_SESSION_IDLE)
        s->state = TRM_SESSION_ESTABLISHED;
      return 0;
    case TRM_RPC_FAULT:
      s->state = TRM_SESSION_FAILED;
      return 0;
    default:
      if (s->state == TRM_SESSION_ESTABLISHED) s->state = TRM_SESSION_RPC_PENDING;
      return 0;
  }
}
int trm_session_enqueue(trm_session_t* s, trm_rpc_t rpc, const char* id) {
  if (!s || s->count >= TRM_QUEUE_MAX) return -1;
  trm_queue_entry_t* e = &s->queue[(s->head + s->count) % TRM_QUEUE_MAX];
  memset(e, 0, sizeof(*e));
  e->rpc = rpc;
  if (id) {
    size_t n = strlen(id);
    if (n >= sizeof(e->id)) n = sizeof(e->id) - 1;
    memcpy(e->id, id, n);
  }
  s->count++;
  return 0;
}
const trm_queue_entry_t* trm_session_next(trm_session_t* s, int64_t now_ms) {
  if (!s || s->count == 0) return NULL;
  const trm_queue_entry_t* e = &s->queue[s->head];
  return now_ms >= e->next_retry_ms ? e : NULL;
}
static void pop(trm_session_t* s) {
  if (s->count == 0) return;
  s->head = (s->head + 1) % TRM_QUEUE_MAX;
  s->count--;
}
void trm_session_ack(trm_session_t* s) {
  pop(s);
  if (s->count == 0 && s->state == TRM_SESSION_RPC_PENDING) s->state = TRM_SESSION_ESTABLISHED;
}
void trm_session_fail(trm_session_t* s, int64_t now_ms) {
  if (!s || s->count == 0) return;
  trm_queue_entry_t* e = &s->queue[s->head];
  e->attempts++;
  if (e->attempts >= TRM_MAX_ATTEMPTS) {
    pop(s);
    s->state = TRM_SESSION_FAILED;
    return;
  }
  e->next_retry_ms = now_ms + trm_backoff_ms(e->attempts);
}
