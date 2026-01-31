cmake_minimum_required(VERSION 3.10)
project(OBJViewer)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Trouver les packages nécessaires
find_package(OpenGL REQUIRED)
find_package(GLEW REQUIRED)
find_package(glfw3 REQUIRED)
find_package(GLM REQUIRED)

# Créer l'exécutable
add_executable(obj_viewer obj_viewer.cpp)

# Lier les bibliothèques
target_link_libraries(obj_viewer
    OpenGL::GL
    GLEW::GLEW
    glfw
    GLM::GLM
)

# Options de compilation
target_compile_options(obj_viewer PRIVATE -Wall -Wextra)
