cmake_minimum_required(VERSION 3.28)

project(MyProjects LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)


add_executable(bmp_reader
        BMPReader/main.cpp
        BMPReader/lib/src/bmp.cpp
)

target_include_directories(bmp_reader PRIVATE BMPReader/lib/include)
target_compile_features(bmp_reader PRIVATE cxx_std_17)
set_target_properties(bmp_reader PROPERTIES CXX_STANDARD 17)

# Keep the default image path valid when running from the build directory.
add_custom_command(TARGET bmp_reader POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/BMPReader/images"
        "$<TARGET_FILE_DIR:bmp_reader>/images"
        VERBATIM
)

add_library(idx_lib STATIC
        idx_lst/lib/src/List.cpp
        idx_lst/lib/src/Index.cpp
)

target_sources(idx_lib
        PUBLIC
        FILE_SET CXX_MODULES
        BASE_DIRS idx_lst/lib/include
        FILES
        idx_lst/lib/include/List.cppm
        idx_lst/lib/include/Index.cppm
        idx_lst/lib/include/SearchResult.cppm
        PRIVATE
        FILE_SET binary_module TYPE CXX_MODULES
        BASE_DIRS idx_lst/lib/include
        FILES idx_lst/lib/include/BinaryFile.cppm
)

add_executable(list_demo idx_lst/main.cpp)
target_link_libraries(list_demo PRIVATE idx_lib)

foreach (app IN ITEMS list_builder index_builder index_search deduplicate_list)
    add_executable(${app} idx_lst/${app}.cpp)
    target_link_libraries(${app} PRIVATE idx_lib)
endforeach ()


if (MSVC)
    target_compile_options(bmp_reader PRIVATE /utf-8)
    target_compile_options(list_demo PRIVATE /utf-8)
endif ()
