#include <cebpp/cebpp.h>
#include <gtest/gtest.h>
#include <string>

// Private method tester
namespace cebpp {

class ReaderTest : public ::testing::Test {
protected:
  Reader reader;
  int set_parent_path(const char *path, size_t length) {
    return reader._set_parent_path(path, length);
  }
  std::string normalize_path(const char *path) {
    return reader._normalize_path(path);
  }

  const char *get_parent_path() const { return reader._parent_path; }
};

TEST_F(ReaderTest, SetParentPath) {
  // Test for default case
  std::string path = "OEBPS/content.opf";
  set_parent_path(path.c_str(), path.size());
  EXPECT_STREQ(get_parent_path(), "OEBPS");

  // Nested directory
  path = "OTHER/OEBPS/content.opf";
  set_parent_path(path.c_str(), path.size());
  EXPECT_STREQ(get_parent_path(), "OTHER/OEBPS");

  // Long directory name >64
  path = "EXTREMELY/LONG/DIRECTORY/TREE/EXTREMELY/LONG/DIRECTORY/TREE/"
         "EXTREMELY/LONG/DIRECTORY/TREE/content.opf";
  int i = set_parent_path(path.c_str(), path.size());
  EXPECT_EQ(i, -1);
  EXPECT_STREQ(get_parent_path(), "");

  // Root directory
  path = "content.opf";
  set_parent_path(path.c_str(), path.size());
  EXPECT_STREQ(get_parent_path(), "");
}

TEST_F(ReaderTest, NormalizePath) {
  // Setup
  std::string content_path = "OEBPS/content.opf";
  set_parent_path(content_path.c_str(), content_path.size());

  // Test regular case
  std::string path = normalize_path("Text/chapter1.xhtml");
  EXPECT_STREQ(path.c_str(), "OEBPS/Text/chapter1.xhtml");

  path = normalize_path("../Text/chapter1.xhtml");
  EXPECT_STREQ(path.c_str(), "OEBPS/Text/chapter1.xhtml");

  path = normalize_path("./Text/chapter1.xhtml");
  EXPECT_STREQ(path.c_str(), "OEBPS/Text/chapter1.xhtml");
}

}; // namespace cebpp
