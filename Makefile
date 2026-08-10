# file: Makefile
# version: 0.7
# date: 2026-08-10
# author: Kyle Webster

# ** Compilation config ************************************************************************
CXX := clang++-20
STD := -std=c++20
BUILD := ./build
BIN := ./bin
CMD := ./src/cmd
BASE := $(wildcard ./src/base/*.cpp)
CORE := $(wildcard ./src/core/*.cpp)
LIB := $(wildcard ./lib/*.cpp)
INCLUDE := -I./src -I./lib
OPTFLAGS := -O3 -ffast-math
DBGFLAGS := -g -Wall -DEOS_DEBUG
LFLAGS := -flto -fuse-ld=lld
OMPFLAGS := -fopenmp -DEOS_OMP
OMP := 1
BASEFLAGS := $(OPTFLAGS)
CFLAGS = $(BASEFLAGS) $(if $(filter 1,$(OMP)),$(OMPFLAGS)) -DEOS_LOW_DISCREPANCY

# ** Phony targets *****************************************************************************
all: bin eos

.PHONY: all dbg clean bin debug noomp

dbg: bin debug eos

clean: 
	@rm -rf $(BUILD) $(BIN)

bin:
	@mkdir -p $(BIN)
	@mkdir -p $(BUILD)

debug:
	@$(eval BASEFLAGS := $(DBGFLAGS))
	@:

noomp:
	@$(eval OMP := 0)
	@:

# ** Build targets *****************************************************************************
EOS_SRC = $(CMD)/eos.cpp $(BASE) $(CORE) $(LIB)
EOS_OBJ = \
	$(patsubst ./src/%.cpp, $(BUILD)/%.o, $(patsubst ./lib/%.cpp, $(BUILD)/lib/%.o, $(EOS_SRC)))
eos: bin $(EOS_OBJ)
	$(CXX) $(STD) $(CFLAGS) $(LFLAGS) $(EOS_OBJ) -o $(BIN)/eos

$(BUILD)/%.o: ./src/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(STD) $(CFLAGS) $(INCLUDE) -c $< -o $@

$(BUILD)/lib/%.o: ./lib/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(STD) $(CFLAGS) $(INCLUDE) -c $< -o $@
