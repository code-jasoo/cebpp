#include <string>

#include "structs.h"
#include <pugixml.hpp>

namespace cebpp {

class Reader {

  friend class ReaderTest;

  ceb_header _header;
  char _parent_path[64];

  int _set_parent_path(const char *path, size_t length);
  std::string _normalize_path(const char *path);

public:
  static constexpr const char *ContainerPath = "META-INF/container.xml";

  Reader() = default;

  // Takes in a buffer containing uncompressed container.xml data.
  std::string get_opf(const char *buffer, size_t length);

  // Extract information from OPF file.
  int extract_info(const char *, size_t length);

  int get_metadata();
  int get_spine();
  int get_toc();
  int get_manifest();

  // Given a valid id from the manifest, retrieve corresponding file entry.
  const FileEntry get_path(const char *id);

  int get_page(FileEntry file);
  int get_image(FileEntry file);
};

class Writer {
public:
  Writer();
};

class ReaderTest;
class WriterTest;

}; // namespace cebpp
