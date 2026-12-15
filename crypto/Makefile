CXX      ?= c++
CC       ?= cc
CXXFLAGS := -std=c++17 -Wall -Wextra -Wpedantic -g -fsanitize=address,undefined
CFLAGS   := -Wall -Wextra -g -fsanitize=address,undefined
BUILD    := build

test: $(BUILD)/test_crypto
	./$(BUILD)/test_crypto

$(BUILD)/test_crypto: src/crypto.cpp src/crypto.hpp tests/test_crypto.cpp $(BUILD)/monocypher.o | $(BUILD)
	$(CXX) $(CXXFLAGS) -Isrc src/crypto.cpp tests/test_crypto.cpp $(BUILD)/monocypher.o -o $@

$(BUILD)/monocypher.o: src/monocypher.c src/monocypher.h | $(BUILD)
	$(CC) $(CFLAGS) -c src/monocypher.c -o $@

$(BUILD):
	mkdir -p $(BUILD)

clean:
	rm -rf $(BUILD)

.PHONY: test clean
