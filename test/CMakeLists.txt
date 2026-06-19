cmake_minimum_required(VERSION 3.14)
project(gpio_viewer_tests CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Fetch GoogleTest
include(FetchContent)
FetchContent_Declare(
  googletest
  GIT_REPOSITORY https://github.com/google/googletest.git
  GIT_TAG v1.14.0
)
FetchContent_MakeAvailable(googletest)

enable_testing()

# Include mock headers before real ESP32 headers
include_directories(
  ${CMAKE_CURRENT_SOURCE_DIR}/mocks
  ${CMAKE_CURRENT_SOURCE_DIR}/../src
)

# Since gpio_viewer.h defines globals (not just declares them),
# we must use a single translation unit approach
add_executable(gpio_viewer_test
  test_all.cpp
)

target_link_libraries(gpio_viewer_test
  GTest::gtest_main
)

include(GoogleTest)
gtest_discover_tests(gpio_viewer_test)
