cmake_minimum_required(VERSION 3.16)
project(DashaBMP LANGUAGES CXX)

add_executable(bmp_reader
        main.cpp
        lib/src/bmp.cpp
)

target_include_directories(bmp_reader PRIVATE lib/include)
target_compile_features(bmp_reader PRIVATE cxx_std_17)