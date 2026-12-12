#include "zip.h"
#include "zipconf.h"
#include <cstdint>
#include <fstream>
#include <map>
#include <pugixml.hpp>
#include <string>
#include <sys/types.h>
#include <vector>

#include "structs.h"

class cebpp {
  zip_t *epub;
  std::string parent_path;

  std::ofstream _file;

  uint32_t lump_offset;

  std::vector<Segment> _segments;
  uint32_t segment_offset;

  std::vector<std::string> _spine;
  std::map<std::string, std::string> _manifest;
  ceb_header _meta{};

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
