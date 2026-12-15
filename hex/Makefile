CXX      ?= c++
CXXFLAGS := -std=c++17 -Wall -Wextra -Wpedantic -g -fsanitize=address,undefined
BUILD    := build

test: test_hex
	./$(BUILD)/test_hex

test_hex: $(BUILD)/test_hex

$(BUILD)/test_hex: src/hex.cpp src/hex.hpp tests/test_hex.cpp | $(BUILD)
	$(CXX) $(CXXFLAGS) -Isrc src/hex.cpp tests/test_hex.cpp -o $@

$(BUILD):
	mkdir -p $(BUILD)

clean:
	rm -rf $(BUILD)

.PHONY: test test_hex clean
