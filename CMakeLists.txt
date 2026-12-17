cmake_minimum_required(VERSION 3.20)
project(Mini_City)

set(CMAKE_CXX_STANDARD 17)
add_compile_definitions(GLM_ENABLE_EXPERIMENTAL)

include_directories(/opt/homebrew/include)
link_directories(/opt/homebrew/lib)
find_package(OpenGL REQUIRED)

add_executable(Mini_City
        main.cpp
        Camera.cpp
        Mesh.cpp
        Model3D.cpp
        Shader.cpp
        stb_image.cpp
        Window.cpp
        tiny_obj_loader.cpp
        Rain.cpp
        SkyBox.cpp
)

target_link_libraries(Mini_City
        OpenGL::GL
        glfw
        glew
)