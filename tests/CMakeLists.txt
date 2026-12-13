cmake_minimum_required(VERSION 3.14)
project(cebpp_test_suite)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# GoogleTest requires at least C++17
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/.. ${CMAKE_CURRENT_BINARY_DIR}/build)

include(FetchContent)
FetchContent_Declare(
  googletest
  URL https://github.com/google/googletest/archive/03597a01ee50ed33e9dfd640b249b4be3799d395.zip
)
# For Windows: Prevent overriding the parent project's compiler/linker settings
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

enable_testing()

add_executable(cebpp_test_suite
  test_extract.cpp
)

target_compile_options(cebpp_test_suite PRIVATE -fsanitize=address,undefined -g -fno-omit-frame-pointer)
target_link_options(cebpp_test_suite PRIVATE -fsanitize=address,undefined)

target_link_libraries(cebpp_test_suite PRIVATE
  cebpp
  GTest::gtest_main
)

include(GoogleTest)
gtest_discover_tests(cebpp_test_suite)
