#include <string.h>

#include "libtrModern/codec.h"
#include "unity.h"
void setUp(void) {}
void tearDown(void) {}
static const char* INFORM =
    "<soap:Envelope><soap:Header><cwmp:ID>42</cwmp:ID></soap:Header>"
    "<soap:Body><cwmp:Inform><DeviceId/></cwmp:Inform></soap:Body></soap:Envelope>";
static const char* GETPV =
    "<soap:Envelope><soap:Header><cwmp:ID>7</cwmp:ID></soap:Header>"
    "<soap:Body><cwmp:GetParameterValues><ParameterNames>"
    "<string>Device.DeviceInfo.Manufacturer</string>"
    "<string>Device.DeviceInfo.SoftwareVersion</string>"
    "</ParameterNames></cwmp:GetParameterValues></soap:Body></soap:Envelope>";
static void test_inform(void) {
  trm_message_t m;
  TEST_ASSERT_EQUAL_INT(0, trm_codec_parse(INFORM, strlen(INFORM), &m));
  TEST_ASSERT_EQUAL_INT(TRM_RPC_INFORM, m.rpc);
  TEST_ASSERT_EQUAL_STRING("42", m.id);
}
static void test_getpv(void) {
  trm_message_t m;
  TEST_ASSERT_EQUAL_INT(0, trm_codec_parse(GETPV, strlen(GETPV), &m));
  TEST_ASSERT_EQUAL_INT(TRM_RPC_GET_PARAMETER_VALUES, m.rpc);
  TEST_ASSERT_EQUAL_INT(2, (int)m.name_count);
  TEST_ASSERT_EQUAL_INT(30, (int)m.name_lens[0]);
}
static void test_garbage(void) {
  trm_message_t m;
  TEST_ASSERT_EQUAL_INT(-1, trm_codec_parse("xxx", 3, &m));
  TEST_ASSERT_EQUAL_INT(-1, trm_codec_parse(NULL, 0, &m));
}
static void test_write(void) {
  char buf[1024];
  int n = trm_codec_write_inform_response(buf, sizeof(buf), "42");
  TEST_ASSERT_TRUE(n > 0);
  TEST_ASSERT_NOT_NULL(strstr(buf, "InformResponse"));
  TEST_ASSERT_NOT_NULL(strstr(buf, ">42<"));
  trm_message_t m;
  TEST_ASSERT_EQUAL_INT(0, trm_codec_parse(buf, (size_t)n, &m));
  TEST_ASSERT_EQUAL_INT(TRM_RPC_INFORM_RESPONSE, m.rpc);
  TEST_ASSERT_EQUAL_STRING("42", m.id);
}

static void test_scope(void) {
  const char* xml =
      "<s:Envelope><s:Header><x:ID a='>'>Inform</x:ID></s:Header>"
      "<s:Body><!-- InformResponse --><x:Reboot/></s:Body></s:Envelope>";
  trm_message_t m;
  TEST_ASSERT_EQUAL_INT(0, trm_codec_parse(xml, strlen(xml), &m));
  TEST_ASSERT_EQUAL_INT(TRM_RPC_REBOOT, m.rpc);
  TEST_ASSERT_EQUAL_STRING("Inform", m.id);
  for (size_t n = 0; n < strlen(xml); ++n) TEST_ASSERT_EQUAL_INT(-1, trm_codec_parse(xml, n, &m));
}
static void test_invalid(void) {
  const char* bad[] = {"Inform", "<Envelope><Body><InformExtra/></Body></Envelope>",
                       "<Envelope><Body><Inform/><Reboot/></Body></Envelope>",
                       "<Envelope><Body><Inform></Reboot></Body></Envelope>",
                       "<Envelope><Header><ID/><ID/></Header><Body><Inform/></Body></Envelope>"};
  trm_message_t m;
  for (size_t i = 0; i < sizeof(bad) / sizeof(*bad); i++)
    TEST_ASSERT_EQUAL_INT(-1, trm_codec_parse(bad[i], strlen(bad[i]), &m));
}
static void test_limits(void) {
  char buf[1024];
  const char* id = "A&B<>'\"";
  int n = trm_codec_write_inform_response(buf, sizeof(buf), id);
  TEST_ASSERT_TRUE(n > 0);
  trm_message_t m;
  TEST_ASSERT_EQUAL_INT(0, trm_codec_parse(buf, n, &m));
  TEST_ASSERT_EQUAL_STRING(id, m.id);
  TEST_ASSERT_EQUAL_INT(-1, trm_codec_write_inform_response(buf, n, id));
  TEST_ASSERT_EQUAL_INT(n, trm_codec_write_inform_response(buf, n + 1, id));
  TEST_ASSERT_EQUAL_INT(-1, trm_codec_write_inform_response(NULL, 1024, id));
  char long_id[65];
  memset(long_id, 'a', 64);
  long_id[64] = 0;
  TEST_ASSERT_EQUAL_INT(-1, trm_codec_write_inform_response(buf, sizeof(buf), long_id));
}
int main(void) {
  UNITY_BEGIN();
  RUN_TEST(test_inform);
  RUN_TEST(test_getpv);
  RUN_TEST(test_garbage);
  RUN_TEST(test_write);
  RUN_TEST(test_scope);
  RUN_TEST(test_invalid);
  RUN_TEST(test_limits);
  return UNITY_END();
}
