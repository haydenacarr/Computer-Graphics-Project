# Compiler definitions
CXX      := clang++
CXXFLAGS := -std=c++23 -Wall -Wextra -O2 -Wno-deprecated-declarations

# Target Executable Name
TARGET   := CG

# Dynamically locate Homebrew paths (Apple Silicon vs Intel)
HOMEBREW_PREFIX := $(shell if [ -d "/opt/homebrew" ]; then echo "/opt/homebrew"; else echo "/usr/local"; fi)

# Include paths (Local project headers + Homebrew package headers)
INCLUDES := -Iinclude -I$(HOMEBREW_PREFIX)/include

# Library paths and Linker flags
LIB_DIRS := -L$(HOMEBREW_PREFIX)/lib
LDFLAGS  := $(LIB_DIRS) -lSDL2 -lGLEW -framework OpenGL

# Source and Object tracking
SRCS     := $(wildcard src/*.cpp)
OBJS     := $(SRCS:.cpp=.o)

# Default Rule
all: $(TARGET)

# Link Object Files into the Final Executable
$(TARGET): $(OBJS)
	$(CXX) $(OBJS) $(LDFLAGS) -o $@

# Compile C++ Source Files
src/%.o: src/%.cpp
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

# Clean Build Files
clean:
	rm -f src/*.o $(TARGET)

.PHONY: all clean

