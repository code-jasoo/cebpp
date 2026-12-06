cmake_minimum_required(VERSION 3.14)
include(FetchContent)
project(cebpp
  VERSION 1.0.0
  LANGUAGES C CXX
)

FetchContent_Declare(
  pugixml
  GIT_REPOSITORY https://github.com/zeux/pugixml
  GIT_TAG v1.16
)

FetchContent_Declare(
  libzip
  GIT_REPOSITORY https://github.com/nih-at/libzip
  GIT_TAG v1.12.1
)

set(ENABLE_GNUTLS OFF CACHE BOOL "" FORCE)
set(ENABLE_OPENSSL OFF CACHE BOOL "" FORCE)
set(ENABLE_COMMONCRYPTO OFF CACHE BOOL "" FORCE)

set(BUILD_TOOLS OFF CACHE BOOL "" FORCE)
set(BUILD_REGRESS OFF CACHE BOOL "" FORCE)
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(BUILD_DOC OFF CACHE BOOL "" FORCE)

FetchContent_MakeAvailable(pugixml)
FetchContent_MakeAvailable(libzip)

add_library(cebpp STATIC
  src/cebpp.cpp
)
target_include_directories(cebpp PUBLIC include)
target_link_libraries(cebpp PRIVATE 
  pugixml
  zip
)

add_executable(cebpp_test
  tests/main.cpp
)
target_link_libraries(cebpp_test PRIVATE cebpp)
