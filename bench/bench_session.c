#include <stdio.h>
#include <string.h>
#include <time.h>

#include "libtrModern/codec.h"
#include "libtrModern/model_values.h"
#include "libtrModern/session.h"
static const char* INFORM =
    "<soap:Envelope><soap:Header><cwmp:ID>42</cwmp:ID></soap:Header>"
    "<soap:Body><cwmp:Inform><DeviceId><SerialNumber>0001</SerialNumber>"
    "</DeviceId></cwmp:Inform></soap:Body></soap:Envelope>";
int main(void) {
  const int iters = 200000;
  char buf[1024];
  trm_model_reset();
  struct timespec a, b;
  clock_gettime(CLOCK_MONOTONIC, &a);
  long ok = 0;
  for (int i = 0; i < iters; i++) {
    trm_message_t m;
    trm_session_t s;
    trm_session_init(&s);
    if (trm_codec_parse(INFORM, strlen(INFORM), &m) == 0) ok++;
    trm_session_on_message(&s, &m);
    trm_session_enqueue(&s, TRM_RPC_GET_PARAMETER_VALUES, m.id);
    trm_model_set("Device.DeviceInfo.BootFirmwareImage", "img");
    if (trm_codec_write_inform_response(buf, sizeof(buf), m.id) > 0) ok++;
    trm_session_ack(&s);
  }
  clock_gettime(CLOCK_MONOTONIC, &b);
  double sec = (b.tv_sec - a.tv_sec) + (b.tv_nsec - a.tv_nsec) / 1e9;
  printf("bench_session: %d iters, %.0f sessions/s, ok=%ld\n", iters, iters / sec, ok);
  return ok == 2L * iters ? 0 : 1;
}
