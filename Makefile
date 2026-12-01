# Cross-platform build (Mac / Linux / Windows MinGW).
# Windows: use ComputerGraphicsLab.cbp in Code::Blocks or mingw32-make.

CXX      ?= c++
CXXFLAGS ?= -std=c++11 -Wall -I. -Iinclude
LDFLAGS  ?=

UNAME_S := $(shell uname -s 2>/dev/null)

SRCS = main.cpp objects.cpp transformations.cpp projections.cpp
ifeq ($(UNAME_S),Darwin)
  SRCS += mac_drawable.mm
endif
TARGET = bin/ComputerGraphicsLab

ifeq ($(UNAME_S),Darwin)
  CXXFLAGS += -DGL_SILENCE_DEPRECATION
  LDFLAGS  += -framework OpenGL -framework GLUT -framework Cocoa
else ifeq ($(UNAME_S),Linux)
  CXXFLAGS += -DGL_SILENCE_DEPRECATION
  LDFLAGS  += -lGL -lGLU -lglut
else ifeq ($(OS),Windows_NT)
  LDFLAGS  += -Llib -lfreeglut -lopengl32 -lglu32 -lgdi32 -lwinmm
  TARGET    = bin/ComputerGraphicsLab.exe
else
  $(warning Unknown OS; try: make LDFLAGS="-framework OpenGL -framework GLUT")
endif

.PHONY: all run clean

all: $(TARGET)

$(TARGET): $(SRCS) objects.h transformations.h projections.h
	@if not exist bin mkdir bin 2>nul || true
	$(CXX) $(CXXFLAGS) $(SRCS) -o $(TARGET) $(LDFLAGS)

run: $(TARGET)
	./$(TARGET)

clean:
ifeq ($(OS),Windows_NT)
	@if exist bin\ComputerGraphicsLab.exe del /f /q bin\ComputerGraphicsLab.exe 2>nul || true
else
	rm -f $(TARGET)
endif
