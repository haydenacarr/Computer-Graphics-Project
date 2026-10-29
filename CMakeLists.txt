cmake_minimum_required(VERSION 3.31)
project(ComputerGraphics CXX)

# 1. Force C++23 standard matching your previous flag
set(CMAKE_CXX_STANDARD 26)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 2. Tell CMake to automatically output compile_commands.json for Neovim/LSP
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# 3. Dynamically set Homebrew paths based on macOS architecture
if(EXISTS "/opt/homebrew")
    set(HOMEBREW_PREFIX "/opt/homebrew")
else()
    set(HOMEBREW_PREFIX "/usr/local")
endif()

# 4. Add include search paths (Local project + Homebrew packages)
include_directories(
    include
    ${HOMEBREW_PREFIX}/include
)

# 5. Add library search paths for linking Homebrew packages
link_directories(${HOMEBREW_PREFIX}/lib)

# 6. Locate the native macOS OpenGL Framework
find_package(OpenGL REQUIRED)

# 7. Collect all your C++ source files inside the src/ folder
file(GLOB_RECURSE SOURCES "src/*.cpp")

# 8. Define the executable target name matching your previous layout
add_executable(CG ${SOURCES})

# 9. Set compiler warnings flags matching your original flags
target_compile_options(CG PRIVATE -Wall -Wextra -O2 -Wno-deprecated-declarations)

# 10. Link SDL2, GLEW, and the macOS native OpenGL Framework to your target
target_link_libraries(CG 
    PRIVATE 
    SDL2 
    GLEW 
    GLM
    assimp
    OpenGL::GL
)

