cmake_minimum_required(VERSION 3.23)

project(ka_tilepack)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(ka_common)

add_subdirectory(src/core)
add_subdirectory(src/normalize)
