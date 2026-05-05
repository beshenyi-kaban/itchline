cmake_minimum_required(VERSION 3.16)
project(itchline CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

add_compile_options(-Wall -Wextra -Wpedantic -fno-omit-frame-pointer)

add_library(itchline STATIC
    src/parser.cpp
    src/book.cpp
    src/sequencer.cpp
    src/recovery.cpp
    src/feed.cpp
    src/checksum.cpp
    src/vwap.cpp
)
target_include_directories(itchline PUBLIC include)
target_link_libraries(itchline PUBLIC pthread)

enable_testing()
add_subdirectory(tests)
