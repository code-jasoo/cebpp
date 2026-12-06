#include "cebpp/cebpp.h"
#include "pugixml.hpp"
#include <iostream>

void dfs(pugi::xml_node node) {
  std::cout << node.name() << "<" << std::endl;
  for (pugi::xml_node n : node.children()) {
    dfs(n);
  }
}

cebpp::cebpp(const char *path) {
  pugi::xml_document doc;
  pugi::xml_parse_result parsed = doc.load_file(path);
  std::cout << "successfully parsed " << path << std::endl;
  pugi::xml_node root = doc.document_element();
  dfs(root);
}
