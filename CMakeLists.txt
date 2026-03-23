cmake_minimum_required(VERSION 3.16.0)

project(fork)

set(CMAKE_CXX_STANDARD 20)

set(CXX_SOURCES_ROOT ${CMAKE_SOURCE_DIR}/src/c++)
set(THIRD_PARTY_ROOT ${CXX_SOURCES_ROOT}/third_party)

set(FQZCOMP_SOURCE_DIR ${THIRD_PARTY_ROOT}/fqzcomp)
set(FQZCOMP_INCLUDE_DIR ${FQZCOMP_SOURCE_DIR})

set(PGNANOCOMMON_INCLUDE_DIR ${CXX_SOURCES_ROOT}/commonLib)
set(PGNANOCOMPRESSION_INCLUDE_DIR ${CXX_SOURCES_ROOT}/compressionLib)

set(BUILD_BUNDLED false CACHE BOOLEAN "NULL")

if (BUILD_BUNDLED)
    set(CMAKE_BUILD_RPATH "$ORIGIN/lib")
endif()

#SET(BUILD_FAT_BINARY false CACHE BOOLEAN "NULL")
#
#if(BUILD_FAT_BINARY)
#    message(STATUS "Configuring a static fat binary...")
#    set(Boost_USE_STATIC_LIBS ON)
#    set(Boost_USE_STATIC_LIBS ON)
#    set(Protobuf_USE_STATIC_LIBS ON)
#    set(ZLIB_USE_STATIC_LIBS ON)
#    set(ARROW_BUILD_STATIC ON)
#
#    set(CMAKE_EXE_LINKER_FLAGS "-static-libgcc -static-libstdc++")
#else()
#    message(STATUS "Configuring a standard dynamic binary...")
#endif()

include_directories(${PGNANOCOMMON_INCLUDE_DIR})
include_directories(${FQZCOMP_INCLUDE_DIR})
include_directories(${PGNANOCOMPRESSION_INCLUDE_DIR})

add_subdirectory(src/c++)
add_subdirectory(pod5)

SET(BUILD_TYPE "BUILD_TYPE" CACHE STRING "NULL")