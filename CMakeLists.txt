# Tell CMake to use vcpkg
set(CMAKE_TOOLCHAIN_FILE "${CMAKE_CURRENT_SOURCE_DIR}\\vcpkg\\scripts\\buildsystems\\vcpkg.cmake" CACHE STRING "Vcpkg toolchain file")

cmake_minimum_required(VERSION 3.15)
project(ChickenVillage-3D)

# Set C++ standard to C++17
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)



# Find the libraries we just installed via vcpkg
find_package(OpenGL REQUIRED)
find_package(glfw3 CONFIG REQUIRED)
find_package(GLEW CONFIG REQUIRED)
find_package(glm CONFIG REQUIRED)
find_package(tinyobjloader CONFIG REQUIRED)

# Automatically grab ALL .cpp files from the src/ folder and its subfolders (including src/objects/)
file(GLOB_RECURSE SOURCES "src/*.cpp")

# Create the executable
add_executable(ChickenVillage ${SOURCES}
    include/graphics/ModelLoader.h)

# Tell the compiler where your header files are (if you have an 'include' folder)
target_include_directories(ChickenVillage PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)

# Link the libraries to your project
target_link_libraries(ChickenVillage PRIVATE 
    OpenGL::GL 
    glfw 
    GLEW::GLEW 
    glm::glm
    tinyobjloader::tinyobjloader
)

# Copy model assets next to the executable so relative asset paths work when
# ChickenVillage.exe is launched from its build output directory.
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/assets")
    add_custom_command(TARGET ChickenVillage POST_BUILD
        COMMAND "${CMAKE_COMMAND}" -E copy_directory
            "${CMAKE_CURRENT_SOURCE_DIR}/assets"
            "$<TARGET_FILE_DIR:ChickenVillage>/assets"
        COMMENT "Copying model assets beside ChickenVillage.exe"
    )
endif()
