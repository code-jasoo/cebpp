#include "cebpp/cebpp_old.h"
#include "pugixml.hpp"
#include "zip.h"
#include "zipconf.h"
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>

#define MAGIC {'C', 'E', 'B', 'K'}
#define VERSION {'C', 'E', 'B', '1'}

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

void cebpp::write_le(uint64_t value, uint8_t size, uint32_t offset) {
  _file.seekp(offset, std::ios::beg);

  for (uint8_t i = 0; i < size; i++) {
    uint8_t byte = (value >> (i * 8)) & 0xFF;
    _file.write(reinterpret_cast<const char *>(&byte), 1);
  }
}

void cebpp::write_data(const void *data, size_t size, uint32_t offset) {
  _file.seekp(offset, std::ios::beg);
  _file.write(static_cast<const char *>(data), size);
}

// TODO: Clean up code base a bit. Add documentation.
// TODO: Implement image decoding and simplification methods.
// TODO: Implement <img> tag handling and properly write image lump offset.
// TODO: Implement image lump and write it properly, after the text lump.
// TODO: Ensure version 2 forward compatibility is present (compression)
cebpp::cebpp(const char *path) {
  // Uncompress EPUB
  int err;
  epub = zip_open(path, ZIP_RDONLY, &err);
  if (!epub) {
    std::cout << "Unable to uncompress epub" << std::endl;
    return;
  }

  /*
  zip_int64_t entries = zip_get_num_entries(epub, 0);

  for (zip_int64_t i = 0; i < entries; i++) {
    const char *name = zip_get_name(epub, i, 0);
    if (name) {
      std::cout << name << std::endl;
    }
  }
  */
  create_ceb("test.ceb");
  if (init_ceb() > 0) {
    std::cout << "something went wrong" << std::endl;
    return;
  }

  for (std::string s : _spine) {
    std::cout << s << std::endl;
  }

  extract_content("Text/chapter001.xhtml");

  // for (auto [key, value] : _manifest) {
  //   std::cout << value << std::endl;
  // }
  close_ceb();
}

std::string cebpp::normalize_path(const char *path) {
  return (static_cast<std::filesystem::path>(parent_path) / std::string(path))
      .lexically_normal()
      .generic_string();
}

int cebpp::create_ceb(const char *path) {
  _file.open(path, std::ios::binary | std::ios::out | std::ios::trunc);
  if (!_file.is_open()) {
    return -1;
  }
  return 0;
}

int cebpp::close_ceb() {
  _file.close();
  if (_file.is_open()) {
    return -1;
  }
  return 0;
}

void cebpp::write_header() {
  write_data(_meta.magic, 4, 0);
  write_data(_meta.version, 4, 4);
  write_data(_meta.title, 128, 8);
  write_data(_meta.author, 64, 136);
  write_le(_meta.d_off, 4, 200);
  write_le(_meta.s_off, 4, 204);
  write_le(_meta.n_d, 2, 208);
  write_le(_meta.img_off, 4, 210);
}

int cebpp::init_ceb() {
  // Extract root file container.xml) path.
  char *buf;
  zip_int64_t size = read_file("META-INF/container.xml", buf);
  pugi::xml_document doc;
  pugi::xml_parse_result result =
      doc.load_buffer(buf, static_cast<size_t>(size));
  delete[] buf;

  pugi::xml_node rootfile =
      doc.child("container").child("rootfiles").child("rootfile");
  if (!rootfile) {
    return 1;
  }
  const char *content_path = rootfile.attribute("full-path").value();
  parent_path = std::filesystem::path(content_path).parent_path();

  size = read_file(content_path, buf);
  result = doc.load_buffer(buf, static_cast<size_t>(size));
  pugi::xml_node manifest = doc.child("package").child("manifest");
  pugi::xml_node spine = doc.child("package").child("spine");
  pugi::xpath_node title_node = doc.select_node("//*[local-name()='title']");
  pugi::xpath_node author_node = doc.select_node("//*[local-name()='creator']");

  if (!manifest || !spine) {
    return 1;
  }

  for (pugi::xml_node n : manifest.children()) {
    _manifest[n.attribute("id").value()] = n.attribute("href").value();
  }

  for (pugi::xml_node n : spine.children()) {
    _spine.push_back(n.attribute("idref").value());
  }

  // Define header data
  _meta = ceb_metadata{.magic = MAGIC,
                       .version = VERSION,
                       .title = "",
                       .author = "",
                       .d_off = 0,
                       .s_off = 0,
                       .n_d = 0,
                       .img_off = 0};
  std::string title = title_node.node().text().get();
  std::string author = author_node.node().text().get();
  strncpy(_meta.title, title.c_str(), title.size());
  strncpy(_meta.author, author.c_str(), author.size());

  write_header();

  lump_offset = 214;
  return 0;
}

// Read text and create segment formatters accordingly.
void cebpp::read_text(pugi::xml_node n, SegmentType s) {

  if (std::string(n.name()) == "img") {
    std::string src = "NOTIMPL";
    Segment seg;
    seg.length = src.size();
    seg.type = SegmentType::IMAGE;
    _segments.push_back(seg);
  } else if (std::string(n.name()) == "br") {
    Segment seg;
    seg.length = 1;
    seg.type = SegmentType::NORMAL;
    _segments.push_back(seg);
    write_data("\n", 1, lump_offset);
    lump_offset++;
  }

  for (pugi::xml_node c : n.children()) {
    if (c.type() == pugi::node_cdata || c.type() == pugi::node_pcdata) {
      // If regular text
      Segment seg;
      seg.length = strlen(c.value());
      seg.type = s;
      if (c == n.last_child() && std::string(n.name()) == "p") {
        seg.length++;
        _segments.push_back(seg);
        write_data(c.value(), strlen(c.value()), lump_offset);
        lump_offset += strlen(c.value());
        write_data("\n", 1, lump_offset);
        lump_offset++;
      } else {
        _segments.push_back(seg);
        write_data(c.value(), strlen(c.value()), lump_offset);
        lump_offset += strlen(c.value());
      }
    } else {
      // If another tag
      std::string tag = c.name();
      SegmentType next_type;
      if (tag == "em" || tag == "i") {
        next_type = SegmentType::ITALIC;
      } else if (tag == "strong" || tag == "b") {
        next_type = SegmentType::BOLD;
      } else if (tag == "s" || tag == "del" || tag == "strike") {
        next_type = SegmentType::STRIKETHROUGH;
      } else if (tag == "u") {
        next_type = SegmentType::UNDERLINE;
      } else if (tag == "img") {
        std::string src = "NOTIMPL";
        Segment seg;
        seg.length = src.size();
        seg.type = SegmentType::IMAGE;
        _segments.push_back(seg);
        continue;
      }

      read_text(c, next_type);
    }
  }
  /*
  if (std::string(n.name()) == "p") {
    Segment seg;
    seg.length = 1;
    seg.type = SegmentType::NORMAL;
    _segments.push_back(seg);
    write_data("\n", 1, lump_offset);
    lump_offset++;
  }*/
}

int cebpp::extract_content(const char *path) {
  char *buf;

  // Use std::filesystem::path to handle the path shortcuts and whatnot.
  std::string normal_path = normalize_path(path);
  zip_int64_t size = read_file(normal_path.c_str(), buf);

  if (size < 0) {
    std::cout << "couldnt read file: " << normal_path.c_str() << std::endl;
    return -1;
  }

  pugi::xml_document doc;
  pugi::xml_parse_result result =
      doc.load_buffer(buf, static_cast<size_t>(size));
  pugi::xpath_node_set nodes = doc.select_nodes("//p | //img");
  nodes.sort();

  for (const pugi::xpath_node xn : nodes) {
    pugi::xml_node n = xn.node();
    n.print(std::cout);
    read_text(n, SegmentType::NORMAL);
  }

  for (Segment s : _segments) {
    std::cout << "Length: " << s.length
              << " Type:" << static_cast<unsigned>(s.type) << std::endl;
  }
  return 0;
}
