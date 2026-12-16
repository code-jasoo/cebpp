cmake_minimum_required(VERSION 3.14)
include(FetchContent)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
project(cebpp
  VERSION 1.0.0
  LANGUAGES C CXX
)

FetchContent_Declare(
  pugixml
  GIT_REPOSITORY https://github.com/zeux/pugixml
  GIT_TAG v1.16
)

FetchContent_MakeAvailable(pugixml)

add_library(cebpp STATIC
  src/core.cpp
  src/cebfmt.cpp
  src/extract.cpp
  src/image.cpp
  src/write.cpp
  src/utf8.cpp
)
target_include_directories(cebpp PUBLIC include)
target_include_directories(cebpp PRIVATE src/internal/stb)
target_link_libraries(cebpp PUBLIC 
  pugixml
)
