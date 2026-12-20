# Compiler
CXX = g++

# Compiler flags
CXXFLAGS = -Wall -std=c++98 -pthread

# GTK flags
GTK_CFLAGS = $(shell pkg-config --cflags gtk+-2.0)
GTK_LIBS = $(shell pkg-config --libs gtk+-2.0)


TARGET_TEST_MENU = main

SRCS_TEST_MENU = main2.cpp


OBJS_TEST_GAME = $(SRCS_TEST_GAME:.cpp=.o)
OBJS_TEST_MENU = $(SRCS_TEST_MENU:.cpp=.o)


# Default target
all: $(TARGET_TEST_MENU) symlink

# Rule to compile source files into object files
%.o: %.cpp
	$(CXX) $(CXXFLAGS) $(GTK_CFLAGS) -c $< -o $@

# Rule to compile the GUI Menu Unit Test
$(TARGET_TEST_MENU): $(OBJS_TEST_MENU)
	$(CXX) $(CXXFLAGS) -o $(TARGET_TEST_MENU) $(OBJS_TEST_MENU) $(GTK_LIBS)

# Rule to create symbolic links in the current directory
symlink:$(TARGET_TEST_MENU) 
	ln -sf $(TARGET_TEST_MENU) ./p2_exec

# Clean up generated files
clean:
	rm -f p2_exec $(TARGET_TEST_MENU) $(OBJS_TEST_MENU) *.exe test 

# Run GUI tests
test_gui: $(TARGET_TEST_MENU)
	./$(TARGET_TEST_MENU)

# Run all tests
test: $(TARGET_TEST_MENU) 
	./$(TARGET_TEST_MENU)

# Phony targets
.PHONY: all clean test test_gui symlink
