#include "libtrModern/codec.h"
#include <string.h>
static const struct { const char *name; trm_rpc_t rpc; } RPCS[] = {
    {"InformResponse", TRM_RPC_INFORM_RESPONSE},
    {"Inform", TRM_RPC_INFORM},
    {"GetParameterValuesResponse", TRM_RPC_GET_PARAMETER_VALUES_RESPONSE},
    {"GetParameterValues", TRM_RPC_GET_PARAMETER_VALUES},
    {"SetParameterValuesResponse", TRM_RPC_SET_PARAMETER_VALUES_RESPONSE},
    {"SetParameterValues", TRM_RPC_SET_PARAMETER_VALUES},
    {"GetParameterNames", TRM_RPC_GET_PARAMETER_NAMES},
    {"FactoryReset", TRM_RPC_FACTORY_RESET},
    {"TransferComplete", TRM_RPC_TRANSFER_COMPLETE},
    {"GetRPCMethods", TRM_RPC_GET_RPC_METHODS},
    {"Download", TRM_RPC_DOWNLOAD},
    {"Upload", TRM_RPC_UPLOAD},
    {"Reboot", TRM_RPC_REBOOT},
    {"Fault", TRM_RPC_FAULT},
};
static const char *find_sub(const char *s, size_t len, const char *needle) {
    size_t nl = strlen(needle);
    if (nl > len) return NULL;
    for (size_t i = 0; i + nl <= len; i++)
        if (memcmp(s + i, needle, nl) == 0) return s + i;
    return NULL;
}
int trm_codec_parse(const char *xml, size_t len, trm_message_t *out) {
    if (!xml || !out || len == 0) return -1;
    memset(out, 0, sizeof(*out));
    out->rpc = TRM_RPC_UNKNOWN;
    const char *id = find_sub(xml, len, ":ID>");
    if (id) {
        const char *v = id + 4;
        const char *e = find_sub(v, len - (size_t)(v - xml), "<");
        if (e && (size_t)(e - v) < sizeof(out->id)) {
            memcpy(out->id, v, (size_t)(e - v));
            out->id[e - v] = 0;
        }
    }
    for (size_t i = 0; i < sizeof(RPCS)/sizeof(RPCS[0]); i++) {
        if (find_sub(xml, len, RPCS[i].name)) { out->rpc = RPCS[i].rpc; break; }
    }
    if (out->rpc == TRM_RPC_UNKNOWN) return -1;
    /* nazwy parametrow: <string>...</string> w ParameterNames */
    const char *p = xml;
    size_t remain = len;
    while (out->name_count < 64) {
        const char *s = find_sub(p, remain, "<string>");
        if (!s) break;
        const char *v = s + 8;
        const char *e = find_sub(v, len - (size_t)(v - xml), "</string>");
        if (!e) break;
        out->names[out->name_count] = v;
        out->name_lens[out->name_count] = (size_t)(e - v);
        out->name_count++;
        p = e + 9;
        remain = len - (size_t)(p - xml);
    }
    return 0;
}
int trm_codec_write_inform_response(char *buf, size_t cap, const char *id) {
    static const char *fmt =
        "<?xml version=\"1.0\" encoding=\"UTF-8\"?>"
        "<soap:Envelope xmlns:soap=\"http://schemas.xmlsoap.org/soap/envelope/\" "
        "xmlns:cwmp=\"urn:dslforum-org:cwmp-1-0\">"
        "<soap:Header><cwmp:ID soap:mustUnderstand=\"1\">%s</cwmp:ID></soap:Header>"
        "<soap:Body><cwmp:InformResponse><MaxEnvelopes>1</MaxEnvelopes>"
        "</cwmp:InformResponse></soap:Body></soap:Envelope>";
    int n = 0;
    const char *f = fmt;
    while (*f) {
        if (f[0] == '%' && f[1] == 's') {
            const char *v = id ? id : "1";
            while (*v) { if ((size_t)n + 1 >= cap) return -1; buf[n++] = *v++; }
            f += 2;
        } else {
            if ((size_t)n + 1 >= cap) return -1;
            buf[n++] = *f++;
        }
    }
    buf[n] = 0;
    return n;
}
