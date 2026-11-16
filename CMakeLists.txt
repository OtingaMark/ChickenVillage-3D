
cmake_minimum_required(VERSION 3.20)

# Chicken Village 3D graphics project.
project(ChickenVillage LANGUAGES CXX)

# Use C++17 throughout the project.
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Locate the graphics libraries installed through MSYS2 UCRT64.
find_package(OpenGL REQUIRED)
find_package(glfw3 CONFIG REQUIRED)
find_package(GLEW REQUIRED)
find_package(glm CONFIG REQUIRED)

# Download and build tinyobjloader as part of this project.
# This avoids requiring every team member to install it manually.
include(FetchContent)

FetchContent_Declare(
    tinyobjloader
    GIT_REPOSITORY https://github.com/tinyobjloader/tinyobjloader.git
    GIT_TAG v2.0.0rc13
)

FetchContent_MakeAvailable(tinyobjloader)

# Automatically collect source files from every src/ subfolder.
# This includes the graphics engine, characters, and environment.
file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp"
)

# Create the Chicken Village executable once.
add_executable(ChickenVillage ${SOURCES})

# Make headers in include/ accessible to all source files.
target_include_directories(ChickenVillage PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
)

# Link the graphics libraries and OBJ model loader.
target_link_libraries(ChickenVillage PRIVATE
    OpenGL::GL
    glfw
    GLEW::GLEW
    glm::glm
    tinyobjloader
)

# Copy 3D models and other assets next to the executable.
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/assets")
    add_custom_command(TARGET ChickenVillage POST_BUILD
        COMMAND "${CMAKE_COMMAND}" -E copy_directory
            "${CMAKE_CURRENT_SOURCE_DIR}/assets"
            "$<TARGET_FILE_DIR:ChickenVillage>/assets"
        COMMENT "Copying Chicken Village assets"
    )
endif()
