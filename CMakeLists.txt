cmake_minimum_required(VERSION 3.22)
project(RecursiveMod VERSION 0.1.4 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(RMOD_BUILD_TEST "Build the headless test app (RecursiveModTest)" ON)

include(FetchContent)
FetchContent_Declare(JUCE
  GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
  GIT_TAG 8.0.17-security  # includes the ASIO SDK headers
  GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

add_subdirectory(core)
add_subdirectory(plugin)
if (RMOD_BUILD_TEST)
  add_subdirectory(tools)
endif()
