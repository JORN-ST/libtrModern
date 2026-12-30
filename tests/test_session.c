#include <string.h>

#include "libtrModern/session.h"
#include "unity.h"
void setUp(void) {}
void tearDown(void) {}
static void test_state_and_queue(void) {
  trm_session_t s;
  trm_session_init(&s);
  trm_message_t m;
  memset(&m, 0, sizeof(m));
  m.rpc = TRM_RPC_INFORM;
  TEST_ASSERT_EQUAL_INT(0, trm_session_on_message(&s, &m));
  TEST_ASSERT_EQUAL_INT(TRM_SESSION_ESTABLISHED, s.state);
  TEST_ASSERT_EQUAL_INT(0, trm_session_enqueue(&s, TRM_RPC_GET_PARAMETER_VALUES, "1"));
  TEST_ASSERT_EQUAL_INT(0, trm_session_enqueue(&s, TRM_RPC_REBOOT, "2"));
  const trm_queue_entry_t* e = trm_session_next(&s, 0);
  TEST_ASSERT_NOT_NULL(e);
  TEST_ASSERT_EQUAL_INT(TRM_RPC_GET_PARAMETER_VALUES, e->rpc);
  trm_session_ack(&s);
  e = trm_session_next(&s, 0);
  TEST_ASSERT_EQUAL_INT(TRM_RPC_REBOOT, e->rpc);
}
static void test_backoff(void) {
  TEST_ASSERT_EQUAL_INT64(1000, trm_backoff_ms(1));
  TEST_ASSERT_EQUAL_INT64(2000, trm_backoff_ms(2));
  TEST_ASSERT_EQUAL_INT64(60000, trm_backoff_ms(20));
  trm_session_t s;
  trm_session_init(&s);
  trm_session_enqueue(&s, TRM_RPC_DOWNLOAD, "9");
  trm_session_fail(&s, 10000);
  TEST_ASSERT_NULL(trm_session_next(&s, 10500));
  TEST_ASSERT_NOT_NULL(trm_session_next(&s, 11000));
  for (int i = 0; i < 4; i++) trm_session_fail(&s, 20000);
  TEST_ASSERT_EQUAL_INT(TRM_SESSION_FAILED, s.state);
  TEST_ASSERT_EQUAL_INT(0, (int)s.count);
}
static void test_queue_full(void) {
  trm_session_t s;
  trm_session_init(&s);
  for (int i = 0; i < TRM_QUEUE_MAX; i++)
    TEST_ASSERT_EQUAL_INT(0, trm_session_enqueue(&s, TRM_RPC_REBOOT, "x"));
  TEST_ASSERT_EQUAL_INT(-1, trm_session_enqueue(&s, TRM_RPC_REBOOT, "x"));
}
int main(void) {
  UNITY_BEGIN();
  RUN_TEST(test_state_and_queue);
  RUN_TEST(test_backoff);
  RUN_TEST(test_queue_full);
  return UNITY_END();
}
