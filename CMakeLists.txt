cmake_minimum_required(VERSION 3.21)

# The repository may sit on a slow Windows mount, and generated files must not
# end up in it, so only builds outside the source tree are allowed.
file(REAL_PATH "${CMAKE_SOURCE_DIR}" scope_source_dir)
file(REAL_PATH "${CMAKE_BINARY_DIR}" scope_binary_dir)
string(FIND "${scope_binary_dir}/" "${scope_source_dir}/" scope_in_source)
if(scope_in_source EQUAL 0)
    message(FATAL_ERROR
        "Build outside the source tree, for example with: cmake --preset dev\n"
        "Then delete the CMakeCache.txt and CMakeFiles left in ${CMAKE_BINARY_DIR}.")
endif()

project(scope-front-panel VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)

option(SCOPE_TSAN "Build with ThreadSanitizer and run only the lock-free tests" OFF)

find_package(Qt6 6.8 REQUIRED COMPONENTS Core Test)
if(NOT SCOPE_TSAN)
    find_package(Qt6 6.8 REQUIRED COMPONENTS Quick)
endif()

add_compile_options(-Wall -Wextra -Wpedantic -Wshadow)
if(SCOPE_TSAN)
    add_compile_options(-fsanitize=thread)
    add_link_options(-fsanitize=thread)
endif()

enable_testing()
add_subdirectory(app)
add_subdirectory(tests/app)
