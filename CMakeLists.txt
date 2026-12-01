cmake_minimum_required(VERSION 3.20)
project(lab05 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_compile_options(-Wall -Wextra -Wpedantic)

option(ENABLE_SANITIZERS "Enable AddressSanitizer" OFF)
if(ENABLE_SANITIZERS)
    add_compile_options(-fsanitize=address -fno-omit-frame-pointer)
    add_link_options(-fsanitize=address)
endif()

add_library(books
    src/book.cpp
    src/book_tree.cpp
    src/criteria.cpp
    src/selection.cpp
)
target_include_directories(books PUBLIC include)

add_executable(lab05 src/main.cpp)
target_link_libraries(lab05 PRIVATE books)

find_package(GTest REQUIRED)
enable_testing()
add_executable(lab05_tests tests/test_books.cpp)
target_link_libraries(lab05_tests PRIVATE books GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(lab05_tests)
