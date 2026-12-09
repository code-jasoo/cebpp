#include "zip.h"
#include "zipconf.h"
#include <cstdint>
#include <fstream>
#include <map>
#include <pugixml.hpp>
#include <string>
#include <sys/types.h>
#include <vector>

class cebpp {

  struct ceb_metadata {
    char magic[4];
    char version[4];
    char title[128];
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

  enum SegmentType : uint8_t {
    NORMAL = 0x00,
    ITALIC = 0x01,
    BOLD = 0x02,
    BOLD_ITALIC = 0x03,
    STRIKETHROUGH = 0x04,
    UNDERLINE = 0x05,
    IMAGE = 0xFF,
    HEADER = 0xFE
  };

  zip_t *epub;
  std::string parent_path;

  std::ofstream _file;

  uint32_t lump_offset;

  std::vector<Segment> _segments;
  uint32_t segment_offset;

  std::vector<std::string> _spine;
  std::map<std::string, std::string> _manifest;
  ceb_metadata _meta{};

  void write_le(uint64_t value, uint8_t size, uint32_t offset);
  void write_data(const void *data, size_t size, uint32_t offset);

  std::string normalize_path(const char *path);
  zip_int64_t read_file(const char *path,
                        char *&buf); // Helper method to read from EPUB
  void read_text(pugi::xml_node n, SegmentType s);

public:
  cebpp(const char *path);

  int init_ceb(); // Load EPUB data in appropriate structures
  int create_ceb(const char *path);
  int close_ceb();
  int extract_content(
      const char *path); // Extracts content from XHTML file, writes lump data
                         // to file, and sets up structures.
  void write_header();
  int write_tables();
};
