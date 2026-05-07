cmake_minimum_required(VERSION 3.16)

project(IndomieSim LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if (MSVC)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>DLL")
endif()

set(SRC_DIR ${CMAKE_CURRENT_SOURCE_DIR}/src)
set(INCLUDE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/include)
set(VENDOR_DIR ${CMAKE_CURRENT_SOURCE_DIR}/vendor)

find_package(OpenGL REQUIRED)

include(FetchContent)

FetchContent_Declare(
    glfw
    GIT_REPOSITORY https://github.com/glfw/glfw.git
    GIT_TAG 3.4
)

FetchContent_Declare(
    glad
    GIT_REPOSITORY https://github.com/Dav1dde/glad.git
    GIT_TAG v2.0.6
)

FetchContent_Declare(
    glm
    GIT_REPOSITORY https://github.com/g-truc/glm.git
    GIT_TAG 1.0.1
)

FetchContent_Declare(
    stb
    GIT_REPOSITORY https://github.com/nothings/stb.git
    GIT_TAG master
)

FetchContent_MakeAvailable(glfw glm stb)

FetchContent_GetProperties(glad)
if (NOT glad_POPULATED)
    FetchContent_Populate(glad)
    add_subdirectory(${glad_SOURCE_DIR}/cmake ${glad_BINARY_DIR})
endif()

glad_add_library(glad_gl_core_33 REPRODUCIBLE API gl:core=3.3)

add_library(stb_image INTERFACE)
target_include_directories(stb_image INTERFACE
    ${stb_SOURCE_DIR}
)

add_executable(IndomieSim
    ${SRC_DIR}/main.cpp
)

target_include_directories(IndomieSim PRIVATE
    ${INCLUDE_DIR}
)

target_link_libraries(IndomieSim PRIVATE
    glad_gl_core_33
    glfw
    glm::glm
    stb_image
    OpenGL::GL
)

if (MSVC)
    target_compile_options(IndomieSim PRIVATE /W4)
else()
    target_compile_options(IndomieSim PRIVATE -Wall -Wextra -Wpedantic)
endif()
