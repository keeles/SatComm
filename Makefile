CXX      ?= c++
CC       ?= cc
CXXFLAGS := -std=c++17 -Wall -Wextra -Wpedantic -g -fsanitize=address,undefined -Isrc -Ilib
CFLAGS   := -Wall -Wextra -g -fsanitize=address,undefined
BUILD    := build

LIB_SRC  := src/hex.cpp src/payload.cpp src/crypto.cpp src/server.cpp
TESTS    := hex payload crypto server e2e

test: $(TESTS:%=run_%)

run_%: $(BUILD)/test_%
	./$<

$(BUILD)/test_%: tests/test_%.cpp $(LIB_SRC) $(wildcard src/*.hpp) $(BUILD)/monocypher.o | $(BUILD)
	$(CXX) $(CXXFLAGS) tests/test_$*.cpp $(LIB_SRC) $(BUILD)/monocypher.o -o $@

$(BUILD)/monocypher.o: lib/monocypher.c lib/monocypher.h | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD):
	mkdir -p $(BUILD)

clean:
	rm -rf $(BUILD)

.SECONDARY:
.PHONY: test clean
