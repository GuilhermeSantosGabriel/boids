cmake_minimum_required(VERSION 3.16)
project(boids_aquarium VERSION 0.2.0 LANGUAGES C CXX)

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
    src/Shader.cpp
    src/Camera.cpp
    src/BoidSimulation.cpp
    src/FishRenderer.cpp
    src/AquariumRenderer.cpp
    src/BackgroundRenderer.cpp
    src/stb_image.cpp
)

target_include_directories(boids-aquarium PRIVATE
    ${PROJECT_SOURCE_DIR}/include
    ${PROJECT_SOURCE_DIR}/includes
)

target_link_libraries(boids-aquarium PRIVATE
    glfw
    OpenGL::GL
    ${CMAKE_DL_LIBS}
)

# Ensure assets/shaders and assets/textures resolve regardless of the shell's cwd.
target_compile_definitions(boids-aquarium PRIVATE
    BOIDS_ASSET_DIR="${PROJECT_SOURCE_DIR}/assets"
)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(boids-aquarium PRIVATE
        $<$<COMPILE_LANGUAGE:CXX>:-Wall;-Wextra;-Wpedantic>
    )
endif()
