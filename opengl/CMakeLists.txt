cmake_minimum_required(VERSION 3.16)

project(boids_aquarium VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(OpenGL REQUIRED)
find_package(glfw3 3.3 REQUIRED)

add_executable(boids-aquarium
    src/main.cpp
    src/glad.c
)

target_include_directories(boids-aquarium PRIVATE
    ${PROJECT_SOURCE_DIR}/includes
    ${PROJECT_SOURCE_DIR}/stb_image
)

target_link_libraries(boids-aquarium PRIVATE
    glfw
    OpenGL::GL
    ${CMAKE_DL_LIBS}
)

set_target_properties(boids-aquarium PROPERTIES
    VS_DEBUGGER_WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}"
)
