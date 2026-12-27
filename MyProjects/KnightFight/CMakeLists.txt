cmake_minimum_required(VERSION 3.28)
project(KnightBot LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/sdk/source/CMakeLists.txt")
    message(FATAL_ERROR "SDK not found. Run bash setup_sdk.sh first.")
endif()

set(KF_SDK_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(KF_SDK_INSTALL OFF CACHE BOOL "" FORCE)
add_subdirectory(sdk/source "${CMAKE_CURRENT_BINARY_DIR}/sdk-build")

add_executable(knight_bot main.cpp strategy.cpp)
target_link_libraries(knight_bot PRIVATE kf_sdk)

add_executable(strategy_tests strategy_tests.cpp strategy.cpp)
target_link_libraries(strategy_tests PRIVATE kf_sdk)
enable_testing()
add_test(NAME strategy_tests COMMAND strategy_tests)
