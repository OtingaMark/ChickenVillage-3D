cmake_minimum_required(VERSION 3.20)

project(ChickenVillage LANGUAGES CXX)

# Use C++17 for the entire project.
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Find the required graphics libraries.
find_package(OpenGL REQUIRED)
find_package(glfw3 CONFIG REQUIRED)
find_package(GLEW REQUIRED)
find_package(glm CONFIG REQUIRED)

# Compile all environment source files.
add_executable(ChickenVillage
    src/main.cpp
    src/graphics/Mesh.cpp
    src/objects/Building.cpp
    src/objects/Road.cpp
    src/objects/Tree.cpp
    src/objects/Environment.cpp
    src/objects/RaceTrack.cpp
    src/objects/ChickenCoop.cpp

    src/core/Window.cpp
    src/core/Shader.cpp

    src/graphics/Camera.cpp
    src/graphics/Mesh.cpp
)

target_include_directories(ChickenVillage PRIVATE
    include
)

# Allow source files to include headers from include/.
target_include_directories(ChickenVillage PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

# Link the required OpenGL libraries.
target_link_libraries(ChickenVillage PRIVATE
    glfw
    GLEW::GLEW
    OpenGL::GL
    glm::glm
)
)
