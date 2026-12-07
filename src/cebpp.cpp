#include "cebpp/cebpp.h"
#include "pugixml.hpp"
#include "zip.h"
#include "zipconf.h"
#include <cstddef>
#include <iostream>

void dfs(pugi::xml_node node) {
  std::cout << node.name() << "<" << std::endl;
  for (pugi::xml_node n : node.children()) {

    dfs(n);
  }
}

zip_int64_t cebpp::read_file(const char *path, char *&buf) {
  zip_int64_t n = 0;
  zip_stat_t stats;
  zip_file_t *file = zip_fopen(epub, path, 0);
  zip_stat_init(&stats);
  if (!file) {
    return -1;
  }
  if (zip_stat(epub, path, 0, &stats) != 0) {
    zip_fclose(file);
    return -1;
  }
  buf = new char[stats.size + 1];
  n = zip_fread(file, buf, stats.size);
  if (zip_fclose(file) != 0) {
    delete[] buf;
    return -1;
  }
  buf[n] = '\0';
  return n;
}

cebpp::cebpp(const char *path) {
  // Uncompress EPUB
  int err;
  epub = zip_open(path, ZIP_RDONLY, &err);
  if (!epub) {
    std::cout << "Unable to uncompress epub" << std::endl;
    return;
  }

  zip_int64_t entries = zip_get_num_entries(epub, 0);

  for (zip_int64_t i = 0; i < entries; i++) {
    const char *name = zip_get_name(epub, i, 0);
    if (name) {
      std::cout << name << std::endl;
    }
  }

  char *buf;
  zip_int64_t size = read_file("META-INF/container.xml", buf);
  std::cout << buf << std::endl;

  pugi::xml_document doc;
  pugi::xml_parse_result result =
      doc.load_buffer(buf, static_cast<size_t>(size));
  delete[] buf;

  if (!result) {
    return;
  }

  pugi::xml_node rootfile =
      doc.child("container").child("rootfiles").child("rootfile");

  if (!rootfile) {
    return;
  }

  const char *content_path = rootfile.attribute("full-path").value();

  size = read_file(content_path, buf);
  result = doc.load_buffer(buf, static_cast<size_t>(size));
  pugi::xml_node manifest = doc.child("package").child("manifest");

  for (pugi::xml_node n : manifest.children()) {
    std::cout << "id: " << n.attribute("id").value()
              << " href: " << n.attribute("href").value() << std::endl;
    _manifest[n.attribute("id").value()] = n.attribute("href").value();
  }

  pugi::xml_node spine = doc.child("package").child("spine");
  std::cout << "spine" << std::endl;
  for (pugi::xml_node n : spine.children()) {
    std::cout << n.attribute("idref").value() << std::endl;
    _spine.push_back(n.attribute("idref").value());
  }

  // TODO: Clean up manifest and spine extraction to separate helper method.
  // TODO: Parse chapter contents into text with custom formatting syntax
}
