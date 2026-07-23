# file: Makefile
# version: 0.2
# date: 2026-07-23
# author: Kyle Webster

# ** Compilation config ************************************************************************
CXX := clang++-20
STD := -std=c++20
BUILD := ./build
BIN := ./bin
CMD := ./src/cmd
BASE := $(wildcard ./src/base/*.cpp)
CORE := $(wildcard ./src/core/*.cpp)
INCLUDE := -I./src -I./lib
OPTFLAGS := -O3
DBGFLAGS := -g -Wall
OMPFLAGS := -fopenmp -DEOS_OMP
OMP := 1
BASEFLAGS := $(OPTFLAGS)
CFLAGS = $(BASEFLAGS) $(if $(filter 1,$(OMP)),$(OMPFLAGS))

# ** Phony targets *****************************************************************************
all: bin eos

.PHONY: all clean bin debug noomp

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
EOS_SRC = $(CMD)/eos.cpp $(BASE) $(CORE)
EOS_OBJ = $(patsubst ./src/%.cpp, $(BUILD)/%.o, $(EOS_SRC))
eos: bin $(EOS_OBJ)
	$(CXX) $(STD) $(CFLAGS) $(EOS_OBJ) -o $(BIN)/eos

$(BUILD)/%.o: ./src/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(STD) $(CFLAGS) $(INCLUDE) -c $< -o $@
