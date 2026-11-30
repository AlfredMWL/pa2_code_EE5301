CXX ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra -pedantic

TARGET := suraj_parser
SOURCES := main.cpp placement.cpp sparse_matrix.cpp system_builder.cpp \
           matrix_assembler.cpp net_model.cpp debug.cpp \
           cg_solver.cpp grid_spreading.cpp iteration_controller.cpp \
           phase2_io.cpp suraj_parser.cpp
OBJECTS := $(SOURCES:.cpp=.o)

.PHONY: all clean fastplace visualize

all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CXX) $(CXXFLAGS) -o $@ $(OBJECTS)

fastplace: $(TARGET)
	ln -sf $(TARGET) fastplace

visualize: $(TARGET)
	@test -n "$(BASE)" || (echo "Usage: make visualize BASE=toy02"; exit 2)
	./$(TARGET) "$(BASE)"
	python3 visualizer.py "$(BASE)"

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	rm -f $(TARGET) fastplace $(OBJECTS)