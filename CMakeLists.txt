cmake_minimum_required(VERSION 3.20)

project(FLOORS
    VERSION 1.0
    LANGUAGES CXX C
)

# -----------------------------
# C++ standard (matches VS)
# -----------------------------
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# -----------------------------
# Collect source files
# -----------------------------
file(GLOB_RECURSE FLOORS_SOURCES
    FLOORS/src/*.cpp
)

file(GLOB IMGUI_SOURCES
    FLOORS/imgui/*.cpp
)

set(GLAD_SOURCE
    FLOORS/glad/glad.c
)

# -----------------------------
# Executable
# -----------------------------
add_executable(FLOORS
    ${FLOORS_SOURCES}
    ${IMGUI_SOURCES}
    ${GLAD_SOURCE}
)

# -----------------------------
# Include directories
# -----------------------------
target_include_directories(FLOORS PRIVATE
    FLOORS/src
    FLOORS/include

    Dependencies/glad/include
    Dependencies/GLFW/include
    Dependencies/imgui

    FLOORS/imgui
)

# -----------------------------
# OpenGL
# -----------------------------
find_package(OpenGL REQUIRED)
target_link_libraries(FLOORS PRIVATE OpenGL::GL)

# -----------------------------
# GLFW (prebuilt)
# -----------------------------
target_link_libraries(FLOORS PRIVATE
    ${CMAKE_SOURCE_DIR}/Dependencies/GLFW/lib-vc2022/glfw3.lib
)

# -----------------------------
# Windows system libs
# -----------------------------
if (WIN32)
    target_link_libraries(FLOORS PRIVATE
        opengl32
        user32
        gdi32
        shell32
    )
endif()

# -----------------------------
# ImGui loader definition
# -----------------------------
target_compile_definitions(FLOORS PRIVATE
    IMGUI_IMPL_OPENGL_LOADER_GLAD
)

# -----------------------------
# Output
# -----------------------------
set_target_properties(FLOORS PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}
)
