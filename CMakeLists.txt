cmake_minimum_required(VERSION 3.16)
project(Compresor10Algoritmos LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(compresor
    src/main.cpp
    src/compressor.cpp
    src/algorithms.cpp
    src/algorithms/rle.cpp
    src/algorithms/huffman.cpp
    src/algorithms/shannon_fano.cpp
    src/algorithms/lzw.cpp
    src/algorithms/lz77.cpp
    src/algorithms/lz78.cpp
    src/algorithms/lzss.cpp
    src/algorithms/arithmetic.cpp
    src/algorithms/bwt.cpp
    src/algorithms/bpe.cpp
)

target_include_directories(compresor PRIVATE include src/algorithms)
set_target_properties(compresor PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin/$<CONFIG>"
)

if(MSVC)
    target_compile_options(compresor PRIVATE /W4)
else()
    target_compile_options(compresor PRIVATE -Wall -Wextra -Wpedantic)
endif()
