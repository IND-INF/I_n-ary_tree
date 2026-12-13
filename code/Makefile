CXX      = g++
CXXFLAGS = -std=c++20 -Wall -Wextra -Wpedantic -O2
LDFLAGS  =

TARGET = app.exe
OBJS   = main.o tests.o nary_tree\NaryTreeExceptions.o TreePrint.o benchmark.o

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) $(OBJS) -o $(TARGET) $(LDFLAGS)

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	-del /Q $(OBJS) $(TARGET) 2>NUL

.PHONY: all clean