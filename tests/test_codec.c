#include "unity.h"
#include "libtrModern/codec.h"
#include <string.h>
void setUp(void) {}
void tearDown(void) {}
static const char *INFORM =
 "<soap:Envelope><soap:Header><cwmp:ID>42</cwmp:ID></soap:Header>"
 "<soap:Body><cwmp:Inform><DeviceId/></cwmp:Inform></soap:Body></soap:Envelope>";
static const char *GETPV =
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
}
int main(void) { UNITY_BEGIN(); RUN_TEST(test_inform); RUN_TEST(test_getpv); RUN_TEST(test_garbage); RUN_TEST(test_write); return UNITY_END(); }
