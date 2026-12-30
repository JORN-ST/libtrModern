#include <string.h>

#include "libtrModern/codec.h"
#include "unity.h"
void setUp(void) {}
void tearDown(void) {}
static void test_id_roundtrip(void) {
  char buf[1024];
  int n = trm_codec_write_inform_response(buf, sizeof(buf), "42");
  TEST_ASSERT_TRUE(n > 0);
  trm_message_t m;
  TEST_ASSERT_EQUAL_INT(0, trm_codec_parse(buf, (size_t)n, &m));
  TEST_ASSERT_EQUAL_INT(TRM_RPC_INFORM_RESPONSE, m.rpc);
  TEST_ASSERT_EQUAL_STRING("42", m.id);
}
static void test_fault_roundtrip(void) {
  char buf[2048];
  int n = trm_codec_write_fault(buf, sizeof(buf), "7", 9005, "Invalid parameter name");
  TEST_ASSERT_TRUE(n > 0);
  trm_message_t m;
  TEST_ASSERT_EQUAL_INT(0, trm_codec_parse(buf, (size_t)n, &m));
  TEST_ASSERT_EQUAL_INT(TRM_RPC_FAULT, m.rpc);
  TEST_ASSERT_EQUAL_INT(9005, m.fault_code);
  TEST_ASSERT_EQUAL_STRING("Invalid parameter name", m.fault_string);
  TEST_ASSERT_EQUAL_STRING("7", m.id);
  TEST_ASSERT_EQUAL_INT(-1, trm_codec_write_fault(buf, sizeof(buf), "7", 1234, "x"));
}
static void test_set_values(void) {
  const char* xml =
      "<soap:Envelope><soap:Body><cwmp:SetParameterValues><ParameterList>"
      "<ParameterValueStruct><Name>Device.WiFi.SSID.1.SSID</Name>"
      "<Value xsi:type=\"xsd:string\">home&gt;net</Value></ParameterValueStruct>"
      "</ParameterList></cwmp:SetParameterValues></soap:Body></soap:Envelope>";
  trm_message_t m;
  TEST_ASSERT_EQUAL_INT(0, trm_codec_parse(xml, strlen(xml), &m));
  TEST_ASSERT_EQUAL_INT(TRM_RPC_SET_PARAMETER_VALUES, m.rpc);
  TEST_ASSERT_EQUAL_INT(1, (int)m.name_count);
  TEST_ASSERT_EQUAL_INT(1, (int)m.value_count);
}
static void test_malformed(void) {
  trm_message_t m;
  const char* bad1 = "<soap:Envelope><soap:Body><cwmp:Inform></soap:Body></soap:Envelope>";
  TEST_ASSERT_EQUAL_INT(-1, trm_codec_parse(bad1, strlen(bad1), &m));
  const char* bad2 = "<soap:Envelope><soap:Body><cwmp:Inform>";
  TEST_ASSERT_EQUAL_INT(-1, trm_codec_parse(bad2, strlen(bad2), &m));
  const char* text_only = "<x>Inform</x>";
  TEST_ASSERT_EQUAL_INT(-1, trm_codec_parse(text_only, strlen(text_only), &m));
}
static void test_attr_gt(void) {
  const char* xml =
      "<soap:Envelope><soap:Header><cwmp:ID a=\"1>2\">99</cwmp:ID></soap:Header>"
      "<soap:Body><cwmp:Reboot/></soap:Body></soap:Envelope>";
  trm_message_t m;
  TEST_ASSERT_EQUAL_INT(0, trm_codec_parse(xml, strlen(xml), &m));
  TEST_ASSERT_EQUAL_INT(TRM_RPC_REBOOT, m.rpc);
  TEST_ASSERT_EQUAL_STRING("99", m.id);
}
int main(void) {
  UNITY_BEGIN();
  RUN_TEST(test_id_roundtrip);
  RUN_TEST(test_fault_roundtrip);
  RUN_TEST(test_set_values);
  RUN_TEST(test_malformed);
  RUN_TEST(test_attr_gt);
  return UNITY_END();
}
