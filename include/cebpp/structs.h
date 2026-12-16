#include <cstdint>
#include <stdint.h>
#include <string>

struct ceb_header {
  const char magic[4] = {'C', 'E', 'B', 'K'};
  const char version[4] = {'C', 'E', 'B', '1'};
  char title[64];
  char author[64];
  uint32_t d_off;   // Descriptor List Offset
  uint32_t s_off;   // Segment List Offset
  uint16_t n_d;     // Number of Descriptors
  uint32_t img_off; // Cover Image Offset
};

struct Descriptor {
  uint32_t lump_offset;
  uint32_t compressed_length;   // not implemented
  uint32_t uncompressed_length; // not implemented
  uint32_t segment_offset;
  uint16_t segment_count;
};

struct Segment {
  uint8_t type;
  uint16_t length;
};

struct ImageHeader {
  uint16_t width;
  uint16_t height;
};

struct ImageEntry {
  std::string path;
  uint32_t offset;
  ImageHeader header{};
};

enum SegmentType : uint8_t {
  NORMAL = 0x00,
  ITALIC = 0x01,
  BOLD = 0x02,
  BOLD_ITALIC = 0x03,
  STRIKETHROUGH = 0x04,
  UNDERLINE = 0x05,
  IMAGE = 0xFF,
  HEADER = 0xFE,
  NEWLINE = 0x40,
};
