// Extraction functions for cebpp.

#include <cstring>
#include <iostream>

#include "cebpp/cebpp.h"
#include "pugixml.hpp"

int cebpp::Reader::_set_parent_path(const char *path, size_t length) {
  int i = -1;
  // Zero initialize parent path.
  memset(_parent_path, 0, sizeof(_parent_path));
  for (int j = length - 1; j >= 0; j--) {
    if (path[j] == '/') {
      i = j;
      break;
    }
  }
  if (i + 1 > 64) {
    return -1;
  }
  memcpy(_parent_path, path, i + 1);
  _parent_path[i] = '\0';
  return 0;
}

std::string cebpp::Reader::_normalize_path(const char *path) {
  // Remove relative pathing
  // i.e ../../Text/chapter1.xhtml => Text/chapter1.xhtml
  int i = -1;
  for (int j = 0; j < strlen(path); j++) {
    if (path[j] != '/' && path[j] != '.') {
      i = j;
      break;
    }
  }
  char filename[strlen(path) - i + 1];
  memcpy(filename, path + i, strlen(path) - i);
  filename[strlen(path) - i] = '\0';

  // Concatenate parent path and relative path
  size_t length = strlen(_parent_path) + strlen(filename) + 2;
  char new_path[length];
  memcpy(new_path, _parent_path, strlen(_parent_path));
  memcpy(new_path + strlen(_parent_path) + 1, filename, strlen(filename));
  new_path[strlen(_parent_path)] = '/';
  new_path[length - 1] = '\0';

  return new_path;
}

std::string cebpp::Reader::get_opf(const char *buffer, size_t length) {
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
    return nullptr;
  }

  pugi::xml_attribute opf_path = content.attribute("full-path");
  // Set the parent path for the reader
  if (_set_parent_path(opf_path.value(), strlen(opf_path.value())) == -1) {
    return nullptr;
  }

  return opf_path.value();
}
