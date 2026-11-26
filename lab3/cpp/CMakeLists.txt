cmake_minimum_required(VERSION 3.16)
if(POLICY CMP0167)
    cmake_policy(SET CMP0167 NEW)
endif()
project(LR3_CPP LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

file(GLOB LIB_SOURCES CONFIGURE_DEPENDS src/*.cpp)
list(REMOVE_ITEM LIB_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/src/main.cpp")
add_library(lr3_structures ${LIB_SOURCES})
target_include_directories(lr3_structures PUBLIC include)
target_compile_options(lr3_structures PRIVATE -Wall -Wextra -Wpedantic)

add_executable(lr3_cpp src/main.cpp)
target_link_libraries(lr3_cpp PRIVATE lr3_structures)

add_executable(structures_test tests/structures_test.cpp)
target_link_libraries(structures_test PRIVATE lr3_structures)

find_package(Boost QUIET)
if(Boost_FOUND)
    add_executable(boost_structures_test tests/boost_test.cpp)
    target_include_directories(boost_structures_test PRIVATE ${Boost_INCLUDE_DIRS})
    target_link_libraries(boost_structures_test PRIVATE lr3_structures)
endif()

enable_testing()
add_test(NAME structures_test COMMAND structures_test)
if(Boost_FOUND)
    add_test(NAME boost_structures_test COMMAND boost_structures_test)
endif()

option(LR3_FETCH_GTEST "Download Google Test if it is not installed" OFF)
find_package(GTest QUIET)
if(NOT GTest_FOUND AND LR3_FETCH_GTEST)
    include(FetchContent)
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    FetchContent_Declare(
        googletest
        URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.zip
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    )
    FetchContent_MakeAvailable(googletest)
    set(GTest_FOUND TRUE)
endif()

if(GTest_FOUND)
    add_executable(gtest_structures_test tests/gtest_test.cpp)
    target_link_libraries(gtest_structures_test PRIVATE lr3_structures GTest::gtest_main)
    include(GoogleTest)
    gtest_discover_tests(gtest_structures_test)
else()
    message(STATUS "Google Test не найден. Для загрузки из сети включите -DLR3_FETCH_GTEST=ON")
endif()

option(LR3_FETCH_CATCH2 "Download Catch2 if it is not installed" OFF)
find_package(Catch2 3 QUIET)
if(NOT Catch2_FOUND AND LR3_FETCH_CATCH2)
    include(FetchContent)
    FetchContent_Declare(
        catch2
        URL https://github.com/catchorg/Catch2/archive/refs/tags/v3.5.4.zip
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    )
    FetchContent_MakeAvailable(catch2)
    set(Catch2_FOUND TRUE)
endif()

if(Catch2_FOUND)
    add_executable(catch2_structures_test tests/catch2_test.cpp)
    target_link_libraries(catch2_structures_test PRIVATE lr3_structures Catch2::Catch2WithMain)
    add_test(NAME catch2_structures_test COMMAND catch2_structures_test)
else()
    message(STATUS "Catch2 не найден. Для загрузки из сети включите -DLR3_FETCH_CATCH2=ON")
endif()

add_executable(structures_benchmark benchmarks/structures_benchmark.cpp)
target_link_libraries(structures_benchmark PRIVATE lr3_structures)

option(ENABLE_COVERAGE "Enable coverage flags" OFF)
if(ENABLE_COVERAGE AND CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    # PUBLIC: флаги получат и библиотека, и все программы, которые с ней связаны
    target_compile_options(lr3_structures PUBLIC --coverage -O0 -g)
    target_link_options(lr3_structures PUBLIC --coverage)
endif()
add_test(NAME cli_test COMMAND bash ${CMAKE_CURRENT_SOURCE_DIR}/tests/cli_test.sh $<TARGET_FILE:lr3_cpp>)
