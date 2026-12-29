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

find_package(Threads REQUIRED)

# GLFW: the installed version, otherwise it is downloaded and built with the project
find_package(glfw3 3.3 QUIET)
if(NOT glfw3_FOUND)
    message(STATUS "GLFW is not installed, downloading it")
    include(FetchContent)
    if(POLICY CMP0135)
        cmake_policy(SET CMP0135 NEW)
    endif()
    set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
    set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
    set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(GLFW_INSTALL OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(glfw
        URL https://github.com/glfw/glfw/releases/download/3.4/glfw-3.4.zip
        URL_HASH SHA256=b5ec004b2712fd08e8861dc271428f048775200a2df719ccf575143ba749a3e9)
    FetchContent_MakeAvailable(glfw)
endif()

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
    F3D_SHADER_DIRECTORY="${CMAKE_CURRENT_SOURCE_DIR}/src/rendering")
target_link_libraries(f3d_engine PUBLIC glad glfw Threads::Threads)
if(WIN32)
    target_compile_definitions(f3d_engine PUBLIC _USE_MATH_DEFINES NOMINMAX)    # M_PI and std::min
endif()
if(MINGW)
    # The programs start without the DLLs of the compiler. The MinGW of CLion cannot link winpthread
    # statically, so its DLL is put next to the programs there.
    include(CheckCXXSourceCompiles)
    set(CMAKE_REQUIRED_LINK_OPTIONS -static)
    check_cxx_source_compiles("#include <thread>\nint main() { std::thread([] {}).join(); }" F3D_CAN_LINK_STATICALLY)
    unset(CMAKE_REQUIRED_LINK_OPTIONS)
    if(F3D_CAN_LINK_STATICALLY)
        target_link_options(f3d_engine PUBLIC -static)
    else()
        target_link_options(f3d_engine PUBLIC -static-libgcc -static-libstdc++)
        get_filename_component(F3D_COMPILER_DIRECTORY ${CMAKE_CXX_COMPILER} DIRECTORY)
        foreach(directory . tests examples/blocks examples/forest examples/race)
            file(COPY ${F3D_COMPILER_DIRECTORY}/libwinpthread-1.dll DESTINATION ${CMAKE_BINARY_DIR}/${directory})
        endforeach()
    endif()
endif()
if(MSVC)
    target_compile_options(f3d_engine PRIVATE /W4)
else()
    target_compile_options(f3d_engine PRIVATE -Wall -Wextra -Wpedantic)
endif()

# Examples
add_executable(F3D src/main.cpp)
target_link_libraries(F3D PRIVATE f3d_engine)
add_subdirectory(examples/blocks)
add_subdirectory(examples/forest)
add_subdirectory(examples/race)

if(F3D_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
