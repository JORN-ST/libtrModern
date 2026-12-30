#include "libtrModern/codec.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const struct {
  const char* name;
  trm_rpc_t rpc;
} RPCS[] = {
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
static const char* find_sub(const char* s, size_t len, const char* needle) {
  size_t nl = strlen(needle);
  if (nl > len) return NULL;
  for (size_t i = 0; i + nl <= len; i++)
    if (memcmp(s + i, needle, nl) == 0) return s + i;
  return NULL;
}
typedef struct {
  const char* name;
  size_t len;
} Tag;

static int local(Tag t, const char* name) {
  const char* colon = memchr(t.name, ':', t.len);
  if (colon) {
    t.len -= (size_t)(colon + 1 - t.name);
    t.name = colon + 1;
  }
  return t.len == strlen(name) && memcmp(t.name, name, t.len) == 0;
}

static int space(char c) { return c == ' ' || c == '\t' || c == '\r' || c == '\n'; }

static const char* entities[] = {"&amp;", "&lt;", "&gt;", "&quot;", "&apos;"};
static const char symbols[] = "&<>\"'";

static int read_id(const char* p, const char* end, trm_message_t* msg) {
  size_t n = 0;
  while (p < end) {
    if (n >= sizeof(msg->id) - 1) return -1;
    if (*p != '&') {
      msg->id[n++] = *p++;
      continue;
    }
    size_t i = 0;
    for (; i < 5; i++) {
      size_t len = strlen(entities[i]);
      if ((size_t)(end - p) >= len && !memcmp(p, entities[i], len)) {
        msg->id[n++] = symbols[i];
        p += len;
        break;
      }
    }
    if (i == 5) return -1;
  }
  msg->id[n] = 0;
  return 0;
}

// Bounded SOAP subset. Keep qualified names for closing tags and dispatch by local name.
int trm_codec_parse(const char* xml, size_t len, trm_message_t* out) {
  if (!xml || !out || !len || memchr(xml, 0, len)) return -1;
  memset(out, 0, sizeof(*out));
  Tag stack[32] = {0};
  size_t depth = 0;
  int root = 0, header = 0, body = 0, seen_id = 0;
  const char* p = xml;
  const char* end = xml + len;
  while (p < end) {
    const char* text = p;
    while (p < end && *p != '<') {
      if (depth < 3 && !space(*p)) return -1;
      ++p;
    }
    if (p == end) break;
    const char* text_end = p;
    int id = depth == 3 && local(stack[1], "Header") && local(stack[2], "ID");
    int param = depth == 5 && local(stack[1], "Body") && local(stack[3], "ParameterNames") &&
                local(stack[4], "string");
    int pname = depth == 6 && local(stack[1], "Body") && local(stack[5], "Name");
    int pvalue = depth == 6 && local(stack[1], "Body") && local(stack[5], "Value");
    int fcode = depth >= 3 && local(stack[depth - 1], "FaultCode");
    int fstring = depth >= 3 && local(stack[depth - 1], "FaultString");
    ++p;
    if (p == end) return -1;
    if (*p == '/') {
      ++p;
      if (!depth) return -1;
      Tag open = stack[--depth];
      if ((size_t)(end - p) < open.len || memcmp(p, open.name, open.len)) return -1;
      p += open.len;
      while (p < end && space(*p)) ++p;
      if (p == end || *p != '>') return -1;
      if (id && read_id(text, text_end, out)) return -1;
      if (param || pname) {
        if (out->name_count >= 64) return -1;
        out->names[out->name_count] = text;
        out->name_lens[out->name_count++] = (size_t)(text_end - text);
      }
      if (pvalue) {
        if (out->value_count >= 64) return -1;
        out->values[out->value_count] = text;
        out->value_lens[out->value_count++] = (size_t)(text_end - text);
      }
      if (fcode) {
        char tmp[16] = {0};
        size_t n = (size_t)(text_end - text);
        if (n >= sizeof(tmp)) return -1;
        memcpy(tmp, text, n);
        out->fault_code = atoi(tmp);
      }
      if (fstring) {
        size_t n = (size_t)(text_end - text);
        if (n >= sizeof(out->fault_string)) n = sizeof(out->fault_string) - 1;
        memcpy(out->fault_string, text, n);
        out->fault_string[n] = 0;
      }
      ++p;
      continue;
    }
    if (id || param || pname || pvalue || fcode || fstring) return -1;
    if (*p == '?' || ((end - p) >= 3 && !memcmp(p, "!--", 3))) {
      int pi = *p == '?';
      p += pi ? 1 : 3;
      p = find_sub(p, (size_t)(end - p), pi ? "?>" : "-->");
      if (!p) return -1;
      p += pi ? 2 : 3;
      continue;
    }
    if (*p == '!' || depth >= 32) return -1;
    Tag t = {p, 0};
    while (p < end && !space(*p) && *p != '/' && *p != '>') {
      if (*p == '<' || *p == '=' || *p == '"' || *p == '\'') return -1;
      ++p;
    }
    t.len = (size_t)(p - t.name);
    if (!t.len) return -1;
    while (p < end && space(*p)) {
      while (p < end && space(*p)) ++p;
      if (p == end || *p == '/' || *p == '>') break;
      const char* attr = p;
      while (p < end && !space(*p) && *p != '=' && *p != '>' && *p != '<') ++p;
      if (p == attr) return -1;
      while (p < end && space(*p)) ++p;
      if (p == end || *p++ != '=') return -1;
      while (p < end && space(*p)) ++p;
      if (p == end || (*p != '"' && *p != '\'')) return -1;
      char quote = *p++;
      while (p < end && *p != quote) {
        if (*p++ == '<') return -1;
      }
      if (p == end) return -1;
      ++p;
    }
    int empty = p < end && *p == '/';
    if (empty) ++p;
    if (p == end || *p++ != '>') return -1;
    if (depth == 0) {
      if (root || !local(t, "Envelope")) return -1;
      root = 1;
    } else if (depth == 1) {
      if (!header && !body && local(t, "Header"))
        header = 1;
      else if (!body && local(t, "Body"))
        body = 1;
      else
        return -1;
    } else if (depth == 2 && body) {
      if (out->rpc != TRM_RPC_UNKNOWN) return -1;
      for (size_t i = 0; i < sizeof(RPCS) / sizeof(*RPCS); ++i) {
        if (local(t, RPCS[i].name)) {
          out->rpc = RPCS[i].rpc;
          break;
        }
      }
      if (out->rpc == TRM_RPC_UNKNOWN) return -1;
    } else if (depth == 2 && local(t, "ID")) {
      if (seen_id) return -1;
      seen_id = 1;
    }
    if (!empty) stack[depth++] = t;
  }
  return depth == 0 && out->rpc != TRM_RPC_UNKNOWN ? 0 : -1;
}
int trm_codec_write_inform_response(char* buf, size_t cap, const char* id) {
  static const char* fmt =
      "<?xml version=\"1.0\" encoding=\"UTF-8\"?>"
      "<soap:Envelope xmlns:soap=\"http://schemas.xmlsoap.org/soap/envelope/\" "
      "xmlns:cwmp=\"urn:dslforum-org:cwmp-1-0\">"
      "<soap:Header><cwmp:ID soap:mustUnderstand=\"1\">%s</cwmp:ID></soap:Header>"
      "<soap:Body><cwmp:InformResponse><MaxEnvelopes>1</MaxEnvelopes>"
      "</cwmp:InformResponse></soap:Body></soap:Envelope>";
  if (!buf || !cap) return -1;
  if (!id) id = "1";
  size_t n = 0;
  for (const char* f = fmt; *f; ++f) {
    if (*f != '%') {
      if (n >= cap - 1) return -1;
      buf[n++] = *f;
      continue;
    }
    ++f;
    for (size_t i = 0; id[i]; ++i) {
      if (i >= 63 || (unsigned char)id[i] < 32) return -1;
      const char* match = strchr(symbols, id[i]);
      const char* s = match ? entities[match - symbols] : id + i;
      size_t count = match ? strlen(s) : 1;
      if (count >= cap - n) return -1;
      memcpy(buf + n, s, count);
      n += count;
    }
  }
  buf[n] = 0;
  return (int)n;
}

int trm_codec_write_fault(char* buf, size_t cap, const char* id, int code,
                          const char* fault_string) {
  if (!buf || !cap || code < 9000 || code > 9019) return -1;
  if (!id) id = "1";
  if (!fault_string) fault_string = "";
  char head[512];
  int hn = snprintf(head, sizeof(head),
                    "<?xml version=\"1.0\" encoding=\"UTF-8\"?>"
                    "<soap:Envelope xmlns:soap=\"http://schemas.xmlsoap.org/soap/envelope/\" "
                    "xmlns:cwmp=\"urn:dslforum-org:cwmp-1-0\">"
                    "<soap:Header><cwmp:ID soap:mustUnderstand=\"1\">%s</cwmp:ID></soap:Header>"
                    "<soap:Body><soap:Fault><faultcode>Client</faultcode>"
                    "<faultstring>CWMP fault</faultstring><detail><cwmp:Fault>"
                    "<FaultCode>%d</FaultCode><FaultString>",
                    id, code);
  const char* tail =
      "</FaultString></cwmp:Fault></detail></soap:Fault></soap:Body></soap:Envelope>";
  if (hn < 0) return -1;
  size_t total = (size_t)hn + strlen(fault_string) + strlen(tail);
  if (total + 1 > cap) return -1;
  memcpy(buf, head, (size_t)hn);
  memcpy(buf + hn, fault_string, strlen(fault_string));
  memcpy(buf + hn + strlen(fault_string), tail, strlen(tail) + 1);
  return (int)total;
}
