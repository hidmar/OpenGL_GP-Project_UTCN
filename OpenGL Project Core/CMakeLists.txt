cmake_minimum_required(VERSION 3.20)
project(AlpineVillage3D)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Add Homebrew search paths for Apple Silicon / Intel macOS
list(APPEND CMAKE_PREFIX_PATH "/opt/homebrew" "/usr/local")

include_directories(/opt/homebrew/include .)

add_definitions(-DGL_SILENCE_DEPRECATION -DGLM_ENABLE_EXPERIMENTAL)

find_package(glfw3 REQUIRED)
find_package(OpenGL REQUIRED)

add_executable(AlpineVillage3D
    main.cpp
    Window.cpp
    Window.h
    Camera.cpp
    Camera.hpp
    Shader.cpp
    Shader.hpp
    Mesh.cpp
    Mesh.hpp
    Model3D.cpp
    Model3D.hpp
    Terrain.cpp
    Terrain.hpp
    Skybox.cpp
    Skybox.hpp
    ParticleSystem.cpp
    ParticleSystem.hpp
    CollisionManager.cpp
    CollisionManager.hpp
    CameraTour.cpp
    CameraTour.hpp
    HelpOverlay.cpp
    HelpOverlay.hpp
    stb_image.cpp
    stb_image.h
    tiny_obj_loader.cpp
    tiny_obj_loader.h
)

target_link_libraries(AlpineVillage3D PRIVATE glfw OpenGL::GL "-framework OpenGL")

# Ensure assets and shaders are accessible from build directory
file(CREATE_LINK "${CMAKE_CURRENT_SOURCE_DIR}/assets" "${CMAKE_CURRENT_BINARY_DIR}/assets" SYMBOLIC)
file(CREATE_LINK "${CMAKE_CURRENT_SOURCE_DIR}/shaders" "${CMAKE_CURRENT_BINARY_DIR}/shaders" SYMBOLIC)
