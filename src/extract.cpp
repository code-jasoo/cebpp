// Extraction functions for cebpp.

#include <algorithm>
#include <cstring>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <sys/cdefs.h>

#include "cebpp/cebpp.h"
#include "cebpp/utf8.h"
#include "pugixml.hpp"

cebpp::cebpp(std::function<int(const char *, char *&)> callback) {
  _parent_path.reserve(64);
  _read_file = callback;
}

void cebpp::_set_parent_path(std::string_view path) {
  int i;
  _parent_path.clear();
  i = path.find_last_of('/');
  if (i != std::string::npos) {
    _parent_path = path.substr(0, i);
  }
}

std::string cebpp::_normalize_path(std::string path) {
  for (int i = 0; i < path.size(); i++) {
    if (path[i] != '.' && path[i] != '/') {
      return _parent_path + "/" + path.substr(i);
    }
  }
  return path;
}

void cebpp::_get_spine_metadata() {
  char *buf;
  int size;
  size = _read_file("META-INF/container.xml", buf);

  pugi::xml_document doc;
  pugi::xml_parse_result result = doc.load_buffer(buf, size);

  if (!result) {
    return;
  }

  // Get rootfile node containing the content.opf file path.
  pugi::xml_node root =
      doc.child("container").child("rootfiles").child("rootfile");

  if (!root) {
    return;
  }
  // content.opf file path
  std::string path = root.attribute("full-path").value();

  _set_parent_path(path);

  // Delete old buffer and read content.opf file.
  delete[] buf;
  size = _read_file(path.c_str(), buf);

  result = doc.load_buffer(buf, size);

  pugi::xml_node package = doc.child("package");
  pugi::xml_node manifest = package.child("manifest");
  pugi::xml_node spine = package.child("spine");
  pugi::xml_node metadata = package.child("metadata");

  if (!manifest || !spine || !metadata) {
    return;
  }

  // Add all spine contents to _spine vector
  for (pugi::xml_node n : spine.children()) {
    if (!strcmp(n.name(), "itemref")) {
      _spine.push_back(n.attribute("idref").value());
    }
  }

  // Replace _spine contents with corresponding manifest value
  // TODO: Check if all spine elements were replaced with their corresponding
  // hrefs.
  for (pugi::xml_node n : manifest.children()) {
    if (!strcmp(n.name(), "item")) {
      auto it =
          std::find(_spine.begin(), _spine.end(), n.attribute("id").value());

      if (it == _spine.end()) {
        continue;
      }
      _spine[std::distance(_spine.begin(), it)] =
          _normalize_path(n.attribute("href").value());
    }
  }

  // Extract author and title metadata from <metadata> node.
  pugi::xpath_node author_node =
      metadata.select_node("//*[local-name()='creator']");
  pugi::xpath_node title_node =
      metadata.select_node("//*[local-name()='title']");

  std::string author = author_node.node().text().get();
  std::string title = title_node.node().text().get();

  // Truncate the string to 64 bytes, ensuring no unicode characters are split
  // if present.
  utf_truncate(author, 64);
  utf_truncate(title, 64);

  // Copy strings to _header struct.
  strcpy(_header.author, author.c_str());
  strcpy(_header.title, title.c_str());
  delete[] buf;
}

void cebpp::__recurse_node(pugi::xml_node n, SegmentType s) {
  // If node is an image
  if (!strcmp(n.name(), "img") || !strcmp(n.name(), "image")) {
    // Add IMAGE segment to vector
    Segment seg;
    std::string img_path = _normalize_path(n.attribute("src").value());
    seg.length = 4; // 4 bytes per image offset
    seg.type = SegmentType::IMAGE;
    _segments.push_back(seg);

    // Add to image vector table.
    for (ImageEntry i : _images) {
      if (i.path == img_path) {
        return;
      }
    }
    ImageEntry ie;
    ie.path = img_path;
    ie.header = _get_image_size(ie.path.c_str());
    ie.offset = _image_offset;
    /*
    std::cout << "Path: " << ie.path << std::endl;
    std::cout << "Size: " << (ie.header.width * ie.header.height) / 1024
              << "kB (raw)" << std::endl;
    std::cout << "Width: " << ie.header.width << std::endl;
    std::cout << "Height: " << ie.header.height << std::endl;
    */
    _image_offset += ((ie.header.width * ie.header.height) / 8) +
                     ((ie.header.width * ie.header.height) % 8 != 0) +
                     4; // +4 bytes for ImageHeader
    _images.push_back(ie);
    return;
  }
  for (pugi::xml_node c : n.children()) {
    if (c.type() == pugi::node_cdata || c.type() == pugi::node_pcdata) {
      // text
      Segment seg;
      seg.type = s;
      seg.length = strlen(c.text().get());
      _segments.push_back(seg);
    } else {
      std::string tag = c.name();
      SegmentType next_type = s;
      // Apply style to segment
      if (tag == "em" || tag == "i") {
        next_type = SegmentType::ITALIC;
      } else if (tag == "strong" || tag == "b") {
        next_type = SegmentType::BOLD;
      } else if (tag == "s" || tag == "del" || tag == "strike") {
        next_type = SegmentType::STRIKETHROUGH;
      } else if (tag == "u") {
        next_type = SegmentType::UNDERLINE;
      }
      __recurse_node(c, next_type);
    }
  }
  if (!strcmp(n.name(), "p") && !_segments.empty()) {
    _segments.back().type |= SegmentType::NEWLINE;
  }
}

void cebpp::_get_segments() {
  char *buf;
  int size;
  uint32_t l_offset = 0;
  uint32_t s_offset = 0;

  pugi::xml_document doc;

  for (std::string p : _spine) {
    int last = _segments.size();
    _descriptors.push_back(
        Descriptor{.lump_offset = l_offset, .segment_offset = s_offset});
    size = _read_file(p.c_str(), buf);
    pugi::xml_parse_result result = doc.load_buffer(buf, size);

    pugi::xpath_node_set elements = doc.select_nodes("//p | //img | //image");
    elements.sort();
    for (pugi::xpath_node n : elements) {
      __recurse_node(n.node(), SegmentType::NORMAL);
    }
    _descriptors.back().segment_count = _segments.size() - last;
    _descriptors.back().segment_offset = s_offset;

    s_offset += _descriptors.back().segment_count;
    delete[] buf;
  }
}

int cebpp::convert(const char *name) {
  _get_spine_metadata();
  std::cout << "Author: " << _header.author << std::endl;
  std::cout << "Title: " << _header.title << std::endl;
  for (std::string p : _spine) {
    std::cout << p << std::endl;
  }
  _get_segments();
  for (ImageEntry i : _images) {
    std::cout << i.path << std::endl;
  }
  std::cout << _descriptors[10].segment_offset << std::endl;
  for (int i = 0; i < _descriptors[10].segment_count; i++) {
    std::cout << "Segment type: 0x" << std::hex << std::uppercase
              << std::setfill('0') << std::setw(2)
              << (int)_segments[_descriptors[10].segment_offset + i].type
              << std::endl;
    std::cout << "Segment length: " << std::dec
              << _segments[_descriptors[10].segment_offset + i].length
              << std::endl;
  }
  return 0;
}
/*
std::string cebpp::get_opf(const char *buffer, size_t length) {
  pugi::xml_document doc;
  pugi::xml_parse_result result = doc.load_buffer(buffer, length);

  if (!result) {
    std::cout << "Unable to open document." << std::endl;
    return nullptr;
  }

  // Retrieve the first rootfile node.
  pugi::xml_node content =
      doc.child("container").child("rootfiles").first_child();

  if (!content) {
    return "";
  }

  pugi::xml_attribute opf_path = content.attribute("full-path");
  // Set the parent path for the reader
  _set_parent_path(opf_path.value());

  return opf_path.value();
}

int cebpp::extract_info(const char *buffer, size_t size) {
  pugi::xml_document doc;
  pugi::xml_parse_result result = doc.load_buffer(buffer, size);

  if (!result) {
    return -1;
  }

  pugi::xml_node package = doc.child("package");

  if (!package) {
    return -1;
  }

  pugi::xml_node spine = package.child("spine");
  pugi::xml_node manifest = package.child("manifest");
  pugi::xml_node metadata = package.child("metadata");

  if (!spine || !manifest || !metadata) {
    return -1;
  }

  // Extract spine data
  for (pugi::xml_node n : spine.children()) {
    if (!strcmp(n.name(), "itemref")) {
      continue;
    }
    _spine.push_back(n.attribute("idref").value());
  }

  // Extract manifest data
  for (pugi::xml_node n : manifest.children()) {
    if (!strcmp(n.name(), "item")) {
      continue;
    }
    // Find the position of the ID in the spine if present
    auto it =
        std::find(_spine.begin(), _spine.end(), n.attribute("id").value());
    if (it == _spine.end()) {
      continue;
    }
    // Replace ID with path
    _spine.insert(it, n.attribute("href").value());
  }

  pugi::xpath_node author_node =
      metadata.select_node("//*[local-name()='creator']");
  pugi::xpath_node title_node =
      metadata.select_node("//*[local-name()='title']");

  std::string author = author_node.node().text().get();
  std::string title = title_node.node().text().get();

  if (author.size() > 64) {
    utf_truncate(author, 64);
  }

  if (title.size() > 64) {
    utf_truncate(title, 64);
  }

  strcpy(_header.author, author.c_str());
  strcpy(_header.title, title.c_str());

  return 0;
}

void cebpp::extract_images(const char *buffer, size_t length) {
  pugi::xml_document doc;
  pugi::xml_parse_result result = doc.load_buffer(buffer, length);

  pugi::xpath_node_set image_nodes = doc.select_nodes("//img, //image");

  for (pugi::xpath_node n : image_nodes) {
    std::string src = n.node().attribute("src").value();
    ImageEntry img{};
    img.path = src;
    _images.push_back(img);
  }
}

void cebpp::image_init(ImageEntry &entry, const char *buffer, size_t length) {}
*/
const std::vector<std::string> &cebpp::get_spine() { return _spine; }

const ceb_header cebpp::get_metadata() { return _header; }
