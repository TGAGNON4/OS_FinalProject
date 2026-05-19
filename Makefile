# Compiler and warning settings.
CXX      = g++
CXXFLAGS = -std=c++17 -Wall -Wextra

# SDL include and link flags (core SDL2 + TTF + image modules).
INCLUDE  = -I./include $(shell sdl2-config --cflags)
LIB      = $(shell sdl2-config --libs) -lSDL2_ttf -lSDL2_image

# Project layout.
SRCDIR = src
OBJDIR = obj
BINDIR = bin

# Build targets.
OBJS = $(addprefix $(OBJDIR)/, main.o render.o procinfo.o)
EXEC = $(addprefix $(BINDIR)/, task_manager)

# Ensure output directories exist.
mkdirs := $(shell mkdir -p $(OBJDIR) $(BINDIR))

# Default target builds the executable.
all: $(EXEC)

# Link object files into final binary.
$(EXEC): $(OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $^ $(LIB)

# Compile each source file into its matching object file.
$(OBJDIR)/%.o: $(SRCDIR)/%.cpp
	$(CXX) $(CXXFLAGS) -c -o $@ $< $(INCLUDE)

# Remove generated build artifacts.
clean:
	rm -f $(OBJS) $(EXEC)
