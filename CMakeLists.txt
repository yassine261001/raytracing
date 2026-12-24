cmake_minimum_required(VERSION 3.20)
project(raytracing CXX)
set(CMAKE_CXX_STANDARD 17)

# without a build type CMake compiles with no optimization at all, which makes the
# renderer several times slower. default to Release unless one was chosen.
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

find_package(Threads REQUIRED)

add_executable(raytracing main.cpp)
target_link_libraries(raytracing PRIVATE Threads::Threads)
