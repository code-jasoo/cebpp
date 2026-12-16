#include <functional>
#include <string>
#include <vector>

#include "structs.h"
#include <pugixml.hpp>

class cebpp {

  friend class cebppTest;

  std::function<int(const char *, char *&)> _read_file;

  ceb_header _header{};
  std::string _parent_path;

  std::vector<std::string> _spine;
  std::vector<Descriptor> _descriptors;
  std::vector<Segment> _segments;
  std::vector<ImageEntry> _images;

  uint32_t _image_offset;
  uint32_t _text_offset;

  void _set_parent_path(std::string_view path);
  std::string _normalize_path(std::string path);

  /*
   * extract.cpp
   */
  // Writes header data to _header.
  void _write_header();

  // Extracts spine and metadata.
  void _get_spine_metadata();

  // Extract segments
  void _get_segments();
  void __recurse_node(pugi::xml_node, SegmentType s);

  // Extract images
  void _get_images();

  /*
   * write.cpp
   */
  // Writes XHTML file to text lump as well as record any images.
  void _write_file(const char *path);

  // From the _images vector, write every ImageEntry onto the image lump.
  void _write_images();

  // Write descriptors
  void _write_descriptors();

  // Write segments
  void _write_segments();

  /*
   * image.cpp
   */
  // Returns ImageHeader containing resolution.
  ImageHeader _get_image_size(const char *path);

  // Resizes image.
  void _resize_image(char *buffer, size_t length, size_t width);

  // Quantize image.
  void _quanize_image(char *buffer, size_t length);

public:
  static constexpr const char *ContainerPath = "META-INF/container.xml";

  // Takes in callback function that takes a pointer, allocates memory and sets
  // pointer to that memory, and writes the data to that buffer.
  cebpp(std::function<int(const char *, char *&)> callback);

  // Converts EPUB archive in CEB.
  // Returns -1 on error, otherwise 0.
  int convert(const char *name);

  const ceb_header get_metadata();
  const std::vector<std::string> &get_spine();
  int get_toc();
};

class cebppTest;
