cmake_minimum_required(VERSION 3.16)

if (POLICY CMP0091)
    cmake_policy(SET CMP0091 NEW)
endif()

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

FetchContent_Declare(
    assimp
    GIT_REPOSITORY https://github.com/assimp/assimp.git
    GIT_TAG v5.3.1
)

# Nonaktifkan fitur Assimp yang tidak diperlukan agar build lebih cepat.
set(ASSIMP_BUILD_TESTS        OFF CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_ASSIMP_TOOLS OFF CACHE BOOL "" FORCE)
set(ASSIMP_INSTALL            OFF CACHE BOOL "" FORCE)
set(ASSIMP_NO_EXPORT          ON  CACHE BOOL "" FORCE)

FetchContent_MakeAvailable(glfw assimp)

FetchContent_GetProperties(glad)
if (NOT glad_POPULATED)
    FetchContent_Populate(glad)
    add_subdirectory(${glad_SOURCE_DIR}/cmake ${glad_BINARY_DIR})
endif()

glad_add_library(glad_gl_core_33 REPRODUCIBLE API gl:core=3.3)

FetchContent_GetProperties(glm)
if (NOT glm_POPULATED)
    FetchContent_Populate(glm)
endif()

add_library(glm INTERFACE)
target_include_directories(glm INTERFACE
    ${glm_SOURCE_DIR}
)

FetchContent_GetProperties(stb)
if (NOT stb_POPULATED)
    FetchContent_Populate(stb)
endif()

add_library(stb_image INTERFACE)
target_include_directories(stb_image INTERFACE
    ${stb_SOURCE_DIR}
)

add_executable(IndomieSim
    ${SRC_DIR}/main.cpp
    ${SRC_DIR}/Shader.cpp
    ${SRC_DIR}/Camera.cpp
    ${SRC_DIR}/Model.cpp
    ${SRC_DIR}/Scene.cpp
)

target_include_directories(IndomieSim PRIVATE
    ${INCLUDE_DIR}
)

target_link_libraries(IndomieSim PRIVATE
    glad_gl_core_33
    glfw
    glm
    stb_image
    assimp
    OpenGL::GL
)

if (MSVC)
    target_compile_options(IndomieSim PRIVATE /W4)
else()
    target_compile_options(IndomieSim PRIVATE -Wall -Wextra -Wpedantic)
endif()
