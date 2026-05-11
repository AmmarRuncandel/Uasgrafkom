cmake_minimum_required(VERSION 3.20)

project(HydrogenQuantumOrbitalVisualizer LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")

find_package(OpenGL REQUIRED)
find_package(glfw3 CONFIG REQUIRED)
find_package(GLEW CONFIG REQUIRED)
find_package(glm CONFIG REQUIRED)

function(add_atom_target target_name source_file)
    add_executable(${target_name} "${source_file}")
    target_link_libraries(${target_name}
        PRIVATE
            glfw
            GLEW::GLEW
            glm::glm
            OpenGL::GL
    )

    if(WIN32)
        target_link_libraries(${target_name} PRIVATE glu32)
    endif()
endfunction()

add_atom_target(atom_2d "src/atom.cpp")
add_atom_target(wave_atom_2d "src/wave_atom_2d.cpp")
add_atom_target(atom_realtime "src/atom_realtime.cpp")
add_atom_target(atom_raytracer "src/atom_raytracer.cpp")
