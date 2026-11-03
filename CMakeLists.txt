cmake_minimum_required(VERSION 3.31)
project(ComputerGraphics CXX)

#set C++26 standard
set(CMAKE_CXX_STANDARD 26)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

#output compile_commands.json
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

#dynamically set Homebrew paths based on macOS architecture
if(EXISTS "/opt/homebrew")
    set(HOMEBREW_PREFIX "/opt/homebrew")
else()
    set(HOMEBREW_PREFIX "/usr/local")
endif()

#add include search paths
include_directories(
    include
    ${HOMEBREW_PREFIX}/include
)

#add library search paths for linking Homebrew packages
link_directories(${HOMEBREW_PREFIX}/lib)

#locate OpenGL
find_package(OpenGL REQUIRED)

#collect all C++ source files inside src/
file(GLOB_RECURSE SOURCES "src/*.cpp")

#define the executable target name
add_executable(CG ${SOURCES})

#set compiler warnings flags
target_compile_options(CG PRIVATE -Wall -Wextra -O2 -Wno-deprecated-declarations)

#link libs
target_link_libraries(CG 
    PRIVATE 
    SDL2 
    GLEW 
    GLM
    assimp
    OpenGL::GL
)

