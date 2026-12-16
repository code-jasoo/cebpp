#include "cebpp/utf8.h"
#include <cstdint>
#include <string>

UTF8 get_type(uint8_t b) {
  if ((b & 0x80) == 0x00) {
    return UTF8::ASCII;
  } else if ((b & 0xE0) == 0xC0) {
    return UTF8::TWO_BYTES;
  } else if ((b & 0xF0) == 0xE0) {
    return UTF8::THREE_BYTES;
  } else if ((b & 0xF8) == 0xF0) {
    return UTF8::FOUR_BYTES;
  } else if ((b & 0xC0) == 0x80) {
    return UTF8::CONTINUATION;
  } else {
    return UTF8::INVALID;
  }
}

void utf_truncate(std::string &str, size_t n) {
  if (n >= str.size()) {
    return;
  }
  UTF8 type = get_type(str[n]);
  while (type == UTF8::CONTINUATION) {
    if (type == UTF8::INVALID || n == 0) {
      return;
    }
    --n;
    type = get_type(str[n]);
  }
  str.erase(n);
}
