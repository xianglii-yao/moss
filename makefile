CXX = clang++
LLVM_CONFIG = llvm-config
CXXFLAGS = -std=c++17 -g -O2
LLVM_CXXFLAGS = $(shell $(LLVM_CONFIG) --cxxflags 2>/dev/null || echo "-I/usr/include")
LLVM_LDFLAGS = $(shell $(LLVM_CONFIG) --ldflags --libs core 2>/dev/null || echo "-lLLVM")

SOURCES = msc.cc
TARGET = msc
HEADERS = lexer.h parser.h codegen.h

all: $(TARGET)

$(TARGET): $(SOURCES) $(HEADERS)
	$(CXX) $(CXXFLAGS) $(LLVM_CXXFLAGS) -o $(TARGET) $(SOURCES) $(LLVM_LDFLAGS)

clean:
	rm -f $(TARGET) *.o output.ll

test: $(TARGET)
	./$(TARGET) main.ms

.PHONY: all clean test install-llvm
