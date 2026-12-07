#include "zip.h"
#include "zipconf.h"
#include <map>
#include <string>
#include <vector>

class cebpp {
  zip_t *epub;
  std::vector<std::string> _spine;
  std::map<std::string, std::string> _manifest;
  zip_int64_t read_file(const char *path, char *&buf);

public:
  cebpp(const char *path);
};
