#include "util.h"
#include <LittleFS.h>

String jsonEscape(const char* s) {
  String out;
  for (; *s; s++) {
    if (*s == '"' || *s == '\\') out += '\\';
    if ((uint8_t)*s >= 0x20) out += *s;
  }
  return out;
}

String cleanText(const String& s, size_t maxBytes) {
  String out;
  for (char c : s) out += (uint8_t)c < 0x20 || c == 0x7F ? ' ' : c;
  out.trim();
  if (out.length() > maxBytes) {
    size_t n = maxBytes;
    while (n && ((uint8_t)out[n] & 0xC0) == 0x80) n--;
    out.remove(n);
  }
  return out;
}

bool replaceFile(const char* path, const String& content) {
  File f = LittleFS.open("/tmp", "w");
  if (!f) return false;
  bool ok = f.print(content) == content.length();
  f.close();
  return ok && LittleFS.rename("/tmp", path);
}
