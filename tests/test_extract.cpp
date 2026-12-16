#include <cebpp/cebpp.h>
#include <gtest/gtest.h>
#include <string>

// Private method tester
namespace cebpp {

class ReaderTest : public ::testing::Test {
protected:
  Reader reader;
  void set_parent_path(std::string path) { reader._set_parent_path(path); }
  std::string normalize_path(std::string path) {
    return reader._normalize_path(path);
  }

  std::string get_parent_path() const { return reader._parent_path; }
};

TEST_F(ReaderTest, SetParentPath) {
  // Test for default case
  std::string path = "OEBPS/content.opf";
  set_parent_path(path);
  EXPECT_STREQ(get_parent_path().c_str(), "OEBPS");

  // Nested directory
  path = "OTHER/OEBPS/content.opf";
  set_parent_path(path);
  EXPECT_STREQ(get_parent_path().c_str(), "OTHER/OEBPS");

  // Long directory name >64
  path = "EXTREMELY/LONG/DIRECTORY/TREE/EXTREMELY/LONG/DIRECTORY/TREE/"
         "EXTREMELY/LONG/DIRECTORY/TREE/content.opf";
  set_parent_path(path);
  EXPECT_STREQ(get_parent_path().c_str(), "");

  // Root directory
  path = "content.opf";
  set_parent_path(path);
  EXPECT_STREQ(get_parent_path().c_str(), "");
}

TEST_F(ReaderTest, NormalizePath) {
  // Setup
  std::string content_path = "OEBPS/content.opf";
  set_parent_path(content_path);

  // Test regular case
  std::string path = normalize_path("Text/chapter1.xhtml");
  EXPECT_STREQ(path.c_str(), "OEBPS/Text/chapter1.xhtml");

  path = normalize_path("../Text/chapter1.xhtml");
  EXPECT_STREQ(path.c_str(), "OEBPS/Text/chapter1.xhtml");

  path = normalize_path("./Text/chapter1.xhtml");
  EXPECT_STREQ(path.c_str(), "OEBPS/Text/chapter1.xhtml");
}

}; // namespace cebpp
