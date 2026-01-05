cmake_minimum_required(VERSION 3.1.0)

set(TOOL_PATH  /home/jyh/works/linux/111_UTi260W/5.work/uti260w/tools/linux/toolchain/arm-rockchip830-linux-uclibcgnueabihf/)
set(TOOLCHAIN_PATH ${TOOL_PATH}/bin)
set(CMAKE_C_COMPILER ${TOOLCHAIN_PATH}/arm-rockchip830-linux-uclibcgnueabihf-gcc)
# set(CMAKE_C_FLAGS "-I${TOOL_PATH}/arm-rockchip830-linux-uclibcgnueabihf/include")
set(CMAKE_CXX_COMPILER ${TOOLCHAIN_PATH}/arm-rockchip830-linux-uclibcgnueabihf-g++)

set(CMAKE_C_COMPILER_WORKS TRUE CACHE INTERNAL "")
set(CMAKE_CXX_COMPILER_WORKS TRUE CACHE INTERNAL "")

project(libemb VERSION 1.0.1 LANGUAGES C)

add_definitions(-DHAVE_CLOCK_GETTIME=1)

file(GLOB EMB_SRCS 
    ${CMAKE_CURRENT_SOURCE_DIR}/src/hal/*.c
    ${CMAKE_CURRENT_SOURCE_DIR}/src/utils/*.c)

include_directories(
    ${libemb_SOURCE_DIR}/inc
    ${libemb_SOURCE_DIR}/inc/hal
    ${libemb_SOURCE_DIR}/inc/utils)

add_library(emb SHARED ${EMB_SRCS})
target_include_directories(emb PUBLIC
    $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/inc/utils>
    $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/inc/hal>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>)
set_target_properties(emb PROPERTIES
    VERSION ${PROJECT_VERSION}
    SOVERSION ${PROJECT_VERSION_MAJOR})

include(GNUInstallDirs)
install(TARGETS emb DESTINATION ${CMAKE_INSTALL_LIBDIR})
install(DIRECTORY inc/utils inc/hal DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/emb)
message(STATUS "summary of build options:
    Install prefix:  ${CMAKE_INSTALL_PREFIX}
    Target system:   ${CMAKE_SYSTEM_NAME}
    Compiler:
      C compiler:    ${CMAKE_C_COMPILER} (${CMAKE_C_COMPILER_ID})
      CFLAGS:        ${CMAKE_C_FLAGS_${_build_type}} ${CMAKE_C_FLAGS}
")

option(BUILD_EXAMPLES "Build example programs" ON)

if(BUILD_EXAMPLES)
    add_subdirectory(src/example)
endif()