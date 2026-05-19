CXX      = g++
CXXFLAGS = -std=c++17 -Wall -Wextra
INCLUDE  = -I./include $(shell sdl2-config --cflags)
LIB      = $(shell sdl2-config --libs) -lSDL2_ttf -lSDL2_image

SRCDIR = src
OBJDIR = obj
BINDIR = bin

OBJS = $(addprefix $(OBJDIR)/, main.o render.o procinfo.o)
EXEC = $(addprefix $(BINDIR)/, task_manager)

# CREATE DIRECTORIES (IF THEY DON'T ALREADY EXIST)
mkdirs := $(shell mkdir -p $(OBJDIR) $(BINDIR))

# BUILD EVERYTHING
all: $(EXEC)

$(EXEC): $(OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $^ $(LIB)

$(OBJDIR)/%.o: $(SRCDIR)/%.cpp
	$(CXX) $(CXXFLAGS) -c -o $@ $< $(INCLUDE)

# REMOVE OLD FILES
clean:
	rm -f $(OBJS) $(EXEC)

.PHONY: all clean
