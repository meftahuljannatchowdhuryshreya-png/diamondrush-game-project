# -----------------------------------------------------------------------------
# Modular C++ Raylib Makefile configuration
# -----------------------------------------------------------------------------

CXX = g++
CXXFLAGS = -std=c++1a -O2 -Wall -I.

# Target executables name
TARGET = starship_decryptor

# Detect OS
ifeq ($(OS),Windows_NT)
    # Windows system rules
    LIBS = -lraylib -lopengl32 -lgdi32 -lwinmm
    RM = del /Q
    EXE = .exe
else
    UNAME_S := $(shell uname -s)
    ifeq ($(UNAME_S),Linux)
        # Linux standard libraries
        LIBS = -lraylib -lGL -lm -lpthread -ldl -lrt -lX11
        RM = rm -f
        EXE =
    endif
    ifeq ($(UNAME_S),Darwin)
        # MacOS framework bindings
        LIBS = -lraylib -lglfw -framework OpenGL -framework Cocoa -framework IOKit -framework CoreVideo
        RM = rm -f
        EXE =
    endif
endif

all: $(TARGET)

$(TARGET): main.cpp types.hpp audio.hpp level_data.hpp player.hpp enemy.hpp environment.hpp
	$(CXX) $(CXXFLAGS) main.cpp -o $(TARGET)$(EXE) $(LIBS)

clean:
	$(RM) $(TARGET)$(EXE)

.PHONY: all clean
