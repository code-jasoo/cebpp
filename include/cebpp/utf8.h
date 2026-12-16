#include <cstdint>
#include <string>

// Identifiers for unicode leading bytes
enum UTF8 {
  ASCII = 1,
  TWO_BYTES = 2,
  THREE_BYTES = 3,
  FOUR_BYTES = 4,
  CONTINUATION = 0,
  INVALID = -1
};

// Helper methods for handling strings with unicode.

// Returns the type of byte.
UTF8 get_type(uint8_t b);

// Truncate to n bytes without spltting unicode.
void utf_truncate(std::string &str, size_t n);
