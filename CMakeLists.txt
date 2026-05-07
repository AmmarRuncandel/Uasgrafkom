cmake_minimum_required(VERSION 3.16)

project(IndomieSim LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(SRC_DIR ${CMAKE_CURRENT_SOURCE_DIR}/src)
set(INCLUDE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/include)
set(VENDOR_DIR ${CMAKE_CURRENT_SOURCE_DIR}/vendor)

find_package(OpenGL REQUIRED)

add_executable(IndomieSim
    ${SRC_DIR}/main.cpp
)

target_include_directories(IndomieSim PRIVATE
    ${INCLUDE_DIR}
    ${VENDOR_DIR}
    ${VENDOR_DIR}/glad/include
    ${VENDOR_DIR}/glfw/include
)

add_library(glad STATIC
    ${VENDOR_DIR}/glad/src/glad.c
)

target_include_directories(glad PUBLIC
    ${VENDOR_DIR}/glad/include
)

if (EXISTS ${VENDOR_DIR}/glfw/CMakeLists.txt)
    add_subdirectory(${VENDOR_DIR}/glfw)
endif()

target_link_libraries(IndomieSim PRIVATE
    glad
    glfw
    OpenGL::GL
)

if (MSVC)
    target_compile_options(IndomieSim PRIVATE /W4)
else()
    target_compile_options(IndomieSim PRIVATE -Wall -Wextra -Wpedantic)
endif()
