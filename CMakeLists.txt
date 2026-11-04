cmake_minimum_required(VERSION 3.20)

project(ChickenVillage LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(OpenGL REQUIRED)
find_package(glfw3 CONFIG REQUIRED)
find_package(GLEW REQUIRED)
find_package(glm CONFIG REQUIRED)

add_executable(ChickenVillage
    src/main.cpp

    src/core/Window.cpp
    src/core/Shader.cpp

    src/graphics/Camera.cpp
    src/graphics/Mesh.cpp
)

target_include_directories(ChickenVillage PRIVATE
    include
)

target_link_libraries(ChickenVillage PRIVATE
    glfw
    GLEW::GLEW
    OpenGL::GL
    glm::glm
)