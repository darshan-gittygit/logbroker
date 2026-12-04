cmake_minimum_required(VERSION 3.25)
project(logbroker LANGUAGES CXX)
set(CMAKE_CXX_EXTENSIONS OFF)

set(BROKER_SANITIZE "" CACHE STRING "Sanitizers to enable, e.g. address,undefined or thread")
if(BROKER_SANITIZE)
  add_compile_options(-fsanitize=${BROKER_SANITIZE} -fno-omit-frame-pointer)
  add_link_options(-fsanitize=${BROKER_SANITIZE})
endif()

# --- library: all real code lives here ---
add_library(broker_core src/version.cpp)
target_compile_features(broker_core PUBLIC cxx_std_20)
target_compile_options(broker_core PRIVATE -Wall -Wextra -Wpedantic)
target_include_directories(broker_core PUBLIC include)

# --- program ---
add_executable(logbroker src/main.cpp)
target_compile_features(logbroker PRIVATE cxx_std_20)
target_compile_options(logbroker PRIVATE -Wall -Wextra -Wpedantic)
target_link_libraries(logbroker PRIVATE broker_core)

# --- GoogleTest ---
include(FetchContent)
FetchContent_Declare(
  googletest
  GIT_REPOSITORY https://github.com/google/googletest.git
  GIT_TAG        v1.18.0
)
FetchContent_MakeAvailable(googletest)

# --- tests ---
enable_testing()
add_executable(logbroker_tests tests/version_test.cpp)
target_compile_options(logbroker_tests PRIVATE -Wall -Wextra -Wpedantic)
target_link_libraries(logbroker_tests PRIVATE broker_core GTest::gtest_main)
include(GoogleTest)
gtest_discover_tests(logbroker_tests)
