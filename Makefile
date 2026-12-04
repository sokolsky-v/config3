BUILD_DIR := build
CXX ?= g++
CXXFLAGS := -std=c++17 -Wall -Wextra -Wpedantic -Isrc

.PHONY: build test clean

build:
mkdir -p 
  src/main.cpp src/assembler.cpp -lyaml-cpp -o /uvm_asm

test: build
  tests/test_stage1_ir.cpp src/assembler.cpp -lyaml-cpp -o /test_stage1
.//test_stage1

clean:
rm -rf 
