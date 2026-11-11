
cmake_minimum_required(VERSION 3.20)

project(ChickenVillage LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Graphics dependencies
find_package(OpenGL REQUIRED)
find_package(glfw3 CONFIG REQUIRED)
find_package(GLEW REQUIRED)
find_package(glm CONFIG REQUIRED)

# All project source files
add_executable(ChickenVillage
    src/main.cpp

    # Core
    src/core/Shader.cpp
    src/core/Window.cpp

    # Graphics
    src/graphics/Camera.cpp
    src/graphics/Cube.cpp
    src/graphics/Mesh.cpp

    # Objects and environment
    src/objects/Building.cpp
    src/objects/Chicken.cpp
    src/objects/ChickenCoop.cpp
    src/objects/Environment.cpp
    src/objects/RaceTrack.cpp
    src/objects/Road.cpp
    src/objects/Tree.cpp
)

target_include_directories(ChickenVillage PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(ChickenVillage PRIVATE
    glfw
    GLEW::GLEW
    OpenGL::GL
    glm::glm
)
