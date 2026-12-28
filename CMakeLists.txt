cmake_minimum_required(VERSION 3.16)
project(F3D VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release)
endif()

option(F3D_BUILD_TESTS "Build the tests" ON)
option(F3D_TESTS_USE_EGL "Create the OpenGL context of the tests with EGL" OFF)

find_package(glfw3 REQUIRED)
find_package(Threads REQUIRED)

# Third-party code, kept apart so that its warnings do not mix with ours
add_library(glad STATIC external/glad/src/glad.c)
target_include_directories(glad SYSTEM PUBLIC external/glad/include)
target_link_libraries(glad PUBLIC ${CMAKE_DL_LIBS})

# Engine
file(GLOB_RECURSE F3D_SOURCES CONFIGURE_DEPENDS src/*.cpp src/*.h)
list(REMOVE_ITEM F3D_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/src/main.cpp)

add_library(f3d_engine STATIC ${F3D_SOURCES})
target_include_directories(f3d_engine PUBLIC src)
target_include_directories(f3d_engine SYSTEM PRIVATE external/stb)
target_compile_definitions(f3d_engine PUBLIC
    F3D_ASSET_DIRECTORY="${CMAKE_CURRENT_SOURCE_DIR}/assets"
    F3D_SHADER_DIRECTORY="${CMAKE_CURRENT_SOURCE_DIR}/src/shader")
target_link_libraries(f3d_engine PUBLIC glad glfw Threads::Threads)
if(MSVC)
    target_compile_definitions(f3d_engine PUBLIC _USE_MATH_DEFINES NOMINMAX)
    target_compile_options(f3d_engine PRIVATE /W4)
else()
    target_compile_options(f3d_engine PRIVATE -Wall -Wextra -Wpedantic)
endif()

# Example
add_executable(F3D src/main.cpp)
target_link_libraries(F3D PRIVATE f3d_engine)

if(F3D_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
