# Makefile for Multi-threaded Web Crawler with gprof support

CC = gcc
CFLAGS = -Wall -Wextra -std=c99 -pthread -O2
LIBS = -lcurl -lpthread -lrt

# Target executable
TARGET = webcrawler

# Source files
SOURCES = main.c functions.c

# Object files
OBJECTS = $(SOURCES:.c=.o)

# Default target
all: $(TARGET)

# Build the executable
$(TARGET): $(OBJECTS)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJECTS) $(LIBS)

# Compile source files to object files
%.o: %.c functions.h
	$(CC) $(CFLAGS) -c $< -o $@

# Clean up build files
clean:
	rm -f $(OBJECTS) $(TARGET) gmon.out Book*.txt

# Install dependencies (Ubuntu/Debian)
install-deps:
	sudo apt-get update
	sudo apt-get install libcurl4-openssl-dev build-essential

# Run with default parameters
run: $(TARGET)
	./$(TARGET) urls.txt 4 1000

# Run with different thread configurations for testing
test-performance: $(TARGET)
	@echo "Testing with 1 thread..."
	./$(TARGET) urls.txt 1 1000
	@echo "\nTesting with 2 threads..."
	./$(TARGET) urls.txt 2 1000
	@echo "\nTesting with 4 threads..."
	./$(TARGET) urls.txt 4 1000
	@echo "\nTesting with 8 threads..."
	./$(TARGET) urls.txt 8 1000

# Debug build
debug: CFLAGS += -g -DDEBUG
debug: $(TARGET)

# Build with gprof profiling enabled
gprof: CFLAGS += -pg
gprof: LIBS += -pg
gprof: clean $(TARGET)
	@echo "Built with gprof support."

# Run the program and generate profiling data
profile-run: gprof
	./$(TARGET) urls.txt 4 1000
	gprof $(TARGET) gmon.out > gprof-report.txt
	@echo "Profiling complete. Report saved to gprof-report.txt"

.PHONY: all clean install-deps run test-performance debug gprof profile-run
