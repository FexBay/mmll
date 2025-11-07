cmake_minimum_required(VERSION 3.27)
project(decomp)

set(CMAKE_CXX_STANDARD 17)



set(EXTERNAL_RUN 0)


# enable change of compile time variables
set(REUSE_ROPS 0 CACHE BOOL "Enable rop reuse")
set(BENCHMARKS 0 CACHE BOOL "Enable benchmark run")
#set(NUM_VARS 6 CACHE STRING "Number of pis")
#set(TT_TARGET "\"name_of_target\"" CACHE STRING "Target")
option(USE_CUSTOM_TARGET_NAME "Use ")
set(BASE "decomp")
set(EXE_NAME "${BASE}")

if (EXTERNAL_RUN)
    #set(EXE_NAME "${EXE_NAME}_${NUM_VARS}")
    if (REUSE_ROPS)
        set(EXE_NAME "${EXE_NAME}_r")
    endif()
endif()
#add_compile_definitions(NUM_VARS=${NUM_VARS})
        #set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/bin)
configure_file(${CMAKE_SOURCE_DIR}/comp_const.h.in ${CMAKE_BINARY_DIR}/comp_const.h @ONLY)
include_directories(${CMAKE_BINARY_DIR})
set_property(
        DIRECTORY APPEND
        PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/config.h.in"
)
add_executable(${EXE_NAME} utils.h utils.cpp dec_vop.h format.h main.cpp dec_vop.cpp format.cpp
        simulate.cpp
        decomp.cpp
        decomp.h
        opt_rops.cpp
        opt_rops.h
        comp_const.h
        cnor.h
        cnor.cpp
        nor.h
        nor.cpp)

set_target_properties(${EXE_NAME} PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/../bin)
target_compile_options(${EXE_NAME} PRIVATE -w)

#include(FetchContent)

#FetchContent_Declare(
#        mockturtle
#        GIT_REPOSITORY https://github.com/lsils/mockturtle.git
#        GIT_TAG        master
#)

# Disable optional deps
#set(MOCKTURTLE_ENABLE_ABC OFF CACHE BOOL "" FORCE)
#set(MOCKTURTLE_ENABLE_PERCY OFF CACHE BOOL "" FORCE)
#set(MOCKTURTLE_ENABLE_Z3 OFF CACHE BOOL "" FORCE)

target_include_directories(${EXE_NAME} PRIVATE include)
#target_include_directories(${EXE_NAME} PRIVATE include)
#target_include_directories(${EXE_NAME} PRIVATE include/abcsat)
#target_include_directories(${EXE_NAME} PRIVATE include/nauty)
#target_include_directories(${EXE_NAME} PRIVATE include/abcesop)

#find_package(fmt REQUIRED)
#target_link_libraries(${EXE_NAME} PRIVATE fmt::fmt)

if (CMAKE_CXX_COMPILER_VERSION VERSION_LESS 9.0)
    target_link_libraries(${EXE_NAME} PRIVATE stdc++fs)
endif()

if (0)
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -fsanitize=address -g -fno-omit-frame-pointer")
else ()
    if (CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        # Base aggressive optimizations
        set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} -O3 -march=native -mtune=native")
        set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} -ffast-math -fno-math-errno -fno-trapping-math")
        set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} -fomit-frame-pointer -fstrict-aliasing")
        set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} -falign-functions=32 -falign-loops=32")

        # Detect OS
        if(EXISTS "/etc/os-release")
            file(READ "/etc/os-release" OS_RELEASE_CONTENTS)
            string(REGEX MATCH "ID=([a-zA-Z0-9_\\-]+)" _id ${OS_RELEASE_CONTENTS})
            set(OS_ID "${CMAKE_MATCH_1}")
            string(REGEX MATCH "VERSION_ID=\"?([0-9]+)" _ver ${OS_RELEASE_CONTENTS})
            set(OS_VERSION "${CMAKE_MATCH_1}")
            message(STATUS "Detected OS: ${OS_ID} ${OS_VERSION}")
        endif()

        # Ubuntu-specific tweaks
        if (OS_ID STREQUAL "ubuntu")
            message(STATUS "Applying Ubuntu-specific optimizations")

            option(UBUNTU_DISABLE_ASSERTS "Remove assert() in Ubuntu builds" OFF)

            if (UBUNTU_DISABLE_ASSERTS)
                message(STATUS "Ubuntu: disabling assert() (NDEBUG defined)")
                # Explicitly add NDEBUG (CMake would anyway)
                add_compile_definitions(NDEBUG)
            else()
                message(STATUS "Ubuntu: keeping assert() enabled (no NDEBUG)")
                # Forcefully strip -DNDEBUG out of release flags
                string(REPLACE "-DNDEBUG" "" CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE}")
                string(REPLACE "-DNDEBUG" "" CMAKE_C_FLAGS_RELEASE "${CMAKE_C_FLAGS_RELEASE}")
            endif()

            if (OS_VERSION VERSION_GREATER_EQUAL 22)
                set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} -flto=auto -fdevirtualize-at-ltrans")
            else()
                set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} -flto")
            endif()
        endif()

        # AlmaLinux-specific tweaks
        if (OS_ID STREQUAL "almalinux")
            if (OS_VERSION VERSION_GREATER_EQUAL 9)
                message(STATUS "Applying AlmaLinux 9 optimizations")
                set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} -falign-functions=32")
            elseif(OS_VERSION VERSION_EQUAL 8)
                message(STATUS "Applying AlmaLinux 8 optimizations")
                set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} -fno-plt")
            endif()
        endif()

        # Enable LTO via IPO
        include(CheckIPOSupported)
        check_ipo_supported(RESULT LTO_SUPPORTED OUTPUT LTO_ERROR)
        if (LTO_SUPPORTED)
            set(CMAKE_INTERPROCEDURAL_OPTIMIZATION_RELEASE TRUE)
        else()
            message(WARNING "LTO not supported: ${LTO_ERROR}")
        endif()
    endif()
endif()
