#include <pugixml.hpp>

#include "structs.h"

namespace cebpp {

class Reader {
  ceb_header _header;

public:
  static constexpr const char *ContainerPath = "META-INF/container.xml";

  Reader();

  // Takes in a buffer containing uncompressed container.xml data.
  int open(const char *buffer);

  int get_metadata();
  int get_spine();
  int get_toc();
  int get_manifest();

  // Given a valid id from the manifest, retrieve corresponding file entry.
  const FileEntry get_path(const char *id);

  int get_page(FileEntry file);
  int get_image(FileEntry file);
};

class Writer {};

}; // namespace cebpp
