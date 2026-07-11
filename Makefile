# file: MAKEFILE
# version: 0.1
# date: 2026-07-09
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
CFLAGS := $(OPTFLAGS)

# ** Phony targets *****************************************************************************
all: bin eos

.PHONY: all clean bin debug

clean: 
	@rm -rf $(BUILD) $(BIN)

bin:
	@mkdir -p $(BIN)
	@mkdir -p $(BUILD)

debug:
	@$(eval CFLAGS := $(DBGFLAGS))
	@:

# ** Build targets *****************************************************************************
EOS_SRC = $(CMD)/eos.cpp $(BASE) $(CORE)
EOS_OBJ = $(patsubst ./src/%.cpp, $(BUILD)/%.o, $(EOS_SRC))
eos: bin $(EOS_OBJ)
	$(CXX) $(STD) $(CFLAGS) $(EOS_OBJ) -o $(BIN)/eos

$(BUILD)/%.o: ./src/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(STD) $(CFLAGS) $(INCLUDE) -c $< -o $@
