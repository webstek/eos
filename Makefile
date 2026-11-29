# file: Makefile
# version: 0.13
# date: 2026-11-26
# author: Kyle Webster

# ** Compilation config ************************************************************************
CXX := clang++-20
STD := -std=c++20
BUILD := ./build
BIN := ./bin
CMD := ./src/cmd
BASE := $(wildcard ./src/base/*.cpp)
CORE := $(wildcard ./src/core/*.cpp)
DATA := $(wildcard ./src/data/*.cpp)
LIB := $(wildcard ./lib/*.cpp)
INCLUDE := -I./src -I./lib
OPTFLAGS := -O3 -DNDEBUG
MATHFLAGS := -fno-finite-math-only #-ffast-math
DBGFLAGS := -g -Wall -DEOS_DEBUG
LFLAGS := -flto #-fuse-ld=lld
OMPFLAGS := -fopenmp -DEOS_OMP
NANOVDBFLAGS := -DNANOVDB_USE_ZIP
SIMDFLAGS := -mavx2 -march=native
LDFLAGS := -DEOS_LOW_DISCREPANCY
OMP := 1
SIMD := 1
LOWDISCREPANCY := 1
BASEFLAGS := $(OPTFLAGS) $(NANOVDBFLAGS)
CFLAGS = $(BASEFLAGS) \
	$(if $(filter 1,$(OMP)),$(OMPFLAGS)) \
	$(if $(filter 1,$(SIMD)),$(SIMDFLAGS)) \
	$(if $(filter 1,$(LOWDISCREPANCY)),$(LDFLAGS))
DEPFLAGS := -MMD -MP

# ** Phony targets *****************************************************************************
all: bin eos

.PHONY: all dbg clean bin debug noomp nosimd nolowdiscrepancy spectral

dbg: bin debug eos

clean: 
	@rm -rf $(BUILD) $(BIN)

bin:
	@mkdir -p $(BIN)
	@mkdir -p $(BUILD)

debug:
	@$(eval BASEFLAGS := $(DBGFLAGS) $(NANOVDBFLAGS))
	@:

noomp:
	@$(eval OMP := 0)
	@:

nosimd:
	@$(eval SIMD := 0)
	@:

nolowdiscrepancy:
	@$(eval LOWDISCREPANCY := 0)
	@:

spectral:
	@$(eval BASEFLAGS := $(OPTFLAGS) -DEOS_SPECTRAL)
	@:

# ** Build targets *****************************************************************************
EOS_SRC = $(CMD)/eos.cpp $(BASE) $(CORE) $(DATA) $(LIB)
EOS_OBJ = \
	$(patsubst ./src/%.cpp, $(BUILD)/%.o, $(patsubst ./lib/%.cpp, $(BUILD)/lib/%.o, $(EOS_SRC)))
eos: bin $(EOS_OBJ)
	$(CXX) $(STD) $(CFLAGS) $(LFLAGS) $(EOS_OBJ) -o $(BIN)/eos -lz

$(BUILD)/%.o: ./src/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(STD) $(CFLAGS) $(MATHFLAGS) $(INCLUDE) $(DEPFLAGS) -c $< -o $@

$(BUILD)/lib/%.o: ./lib/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(STD) $(CFLAGS) $(INCLUDE) $(DEPFLAGS) -c $< -o $@

-include $(EOS_OBJ:.o=.d)
