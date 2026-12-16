/*
 * For future reference:
 * If this library gets optimized for ondevice use, change these
 * to PSRAM allocation equivalents if PSRAM is available.
 * See: https://github.com/nothings/stb/blob/master/stb_image.h
 *
 * #define STBI_MALLOC(sz)           malloc(sz)
 * #define STBI_REALLOC(p,newsz)     realloc(p,newsz)
 * #define STBI_FREE(p)              free(p)
 */
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#include "cebpp/cebpp.h"

ImageHeader cebpp::_get_image_size(const char *path) {
  int x;
  int y;
  int n;
  char *buf;
  int size;
  size = _read_file(path, buf);

  if (!stbi_info_from_memory(reinterpret_cast<const stbi_uc *>(buf), size, &x,
                             &y, &n)) {
    return ImageHeader{};
  }
  // We do not expect there to be large resolution images.
  ImageHeader header = {.width = static_cast<uint16_t>(x),
                        .height = static_cast<uint16_t>(y)};
  delete[] buf;
  return header;
}
