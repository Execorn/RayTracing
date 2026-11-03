CXX      := g++
CXXFLAGS := -Wall -Wextra -O3 -std=c++17 -fopenmp
LDFLAGS  := -lsfml-graphics -lsfml-window -lsfml-system -fopenmp

SRCDIR  := ./src/
BINDIR  := ./build/

SOURCES := $(wildcard $(SRCDIR)*.cpp)
OBJECTS := $(patsubst $(SRCDIR)%.cpp,$(BINDIR)%.o,$(SOURCES))

EXECUTABLE := RayTracing

all: mkdirs $(EXECUTABLE)

$(EXECUTABLE): $(OBJECTS)
	$(CXX) $(OBJECTS) $(CXXFLAGS) $(LDFLAGS) -o $@

$(BINDIR)%.o: $(SRCDIR)%.cpp | mkdirs
	$(CXX) -c $(CXXFLAGS) $< -o $@

mkdirs:
	@mkdir -p $(BINDIR)

clean:
	rm -rf $(BINDIR) $(EXECUTABLE)

run: $(EXECUTABLE)
	./$(EXECUTABLE)

.PHONY: all clean mkdirs run