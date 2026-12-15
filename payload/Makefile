CXX      ?= c++
CXXFLAGS := -std=c++17 -Wall -Wextra -Wpedantic -g -fsanitize=address,undefined
BUILD    := build

test: $(BUILD)/test_payload
	./$(BUILD)/test_payload

$(BUILD)/test_payload: src/payload.cpp src/payload.hpp tests/test_payload.cpp | $(BUILD)
	$(CXX) $(CXXFLAGS) -Isrc src/payload.cpp tests/test_payload.cpp -o $@

$(BUILD):
	mkdir -p $(BUILD)

clean:
	rm -rf $(BUILD)

.PHONY: test clean
