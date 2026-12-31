# FPGA RAM Mapper
# Works with g++ on Linux/macOS and MinGW-w64 on Windows (`mingw32-make`).
# Run from the repository root.

CXX := g++
CXXFLAGS := -O2 -std=c++11

SRCS := src/main.cpp src/circuit.cpp
HDRS := src/circuit.h
TARGET := mapper

$(TARGET): $(SRCS) $(HDRS)
	$(CXX) $(CXXFLAGS) -o $@ $(SRCS)

# Convenience run examples, e.g. `make run-stratix`
.PHONY: run-stratix run-nolutram run-withlutram run-mbwithlutram
run-stratix: $(TARGET)
	./$(TARGET) 1

run-nolutram: $(TARGET)
	./$(TARGET) 2 8192 32 10

run-withlutram: $(TARGET)
	./$(TARGET) 3 8192 32 10

run-mbwithlutram: $(TARGET)
	./$(TARGET) 4 2 8192 32 10 131072 128 300
