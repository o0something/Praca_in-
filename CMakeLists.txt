cmake_minimum_required(VERSION 4.0)
project(Praca_Inż LANGUAGES C CXX)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_CXX_STANDARD 17)

find_package(PkgConfig REQUIRED)
find_package(OpenGL REQUIRED)
find_package(GLEW REQUIRED)
find_package(glfw3 REQUIRED)
find_package(Eigen3 REQUIRED)
find_package(Boost REQUIRED COMPONENTS program_options)

pkg_check_modules(ASSIMP REQUIRED assimp)
pkg_check_modules(GLFW REQUIRED glfw3)
pkg_check_modules(EPOXY REQUIRED epoxy)

include_directories(
        ${GLFW_INCLUDE_DIRS}
        ${EPOXY_INCLUDE_DIRS}
        ${CMAKE_SOURCE_DIR}
        ${STB_INCLUDE_DIR}
        ${ASSIMP_INCLUDE_DIRS}
        include
)

add_executable(main 
    src/app/main.cpp
    src/app/app.cpp
    src/render/shader.cpp
    src/render/model.cpp
    src/comp/stylizer.cpp
    src/render/camera.cpp
    src/comp/preprocess.cpp
    include/glad/glad.c
)
target_compile_definitions(main PRIVATE PROJECT_ROOT_DIR="${CMAKE_CURRENT_SOURCE_DIR}/")
target_include_directories(main PRIVATE
    ${CMAKE_SOURCE_DIR}/include
)
target_compile_options(main PRIVATE
    -g
    -Wall -Wextra -Wpedantic
)
target_link_libraries(main
    ${GLFW_LIBRARIES}
    ${EPOXY_LIBRARIES}
    ${ASSIMP_LIBRARIES}
    OpenGL::GL
    GLEW::GLEW
    glfw
    dl
    pthread
    Eigen3::Eigen
    Boost::program_options
)

