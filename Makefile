CXX      ?= c++
STD      ?= c++11
CXXFLAGS ?= -O2
WARN      = -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Wshadow -Werror
SANITIZE  = -O1 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined -fno-omit-frame-pointer
BUILD    ?= build
PYTHON   ?= python3

.PHONY: all test sanitize vectors bench sample clean

all: test

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/test_main: tests/test_main.cpp BhimInteger.h | $(BUILD)
	$(CXX) -std=$(STD) $(CXXFLAGS) $(WARN) $< -o $@

$(BUILD)/test_vectors: tests/test_vectors.cpp BhimInteger.h | $(BUILD)
	$(CXX) -std=$(STD) $(CXXFLAGS) $(WARN) $< -o $@

$(BUILD)/test_compile: tests/test_compile.cpp tests/odr_second_tu.cpp BhimInteger.h | $(BUILD)
	$(CXX) -std=$(STD) $(CXXFLAGS) $(WARN) tests/test_compile.cpp tests/odr_second_tu.cpp -o $@

$(BUILD)/vectors.txt: tests/gen_vectors.py | $(BUILD)
	$(PYTHON) $< $@

# Unit, property and fuzz tests, then the Python reference vectors.
test: $(BUILD)/test_compile $(BUILD)/test_main $(BUILD)/test_vectors $(BUILD)/vectors.txt
	$(BUILD)/test_compile
	$(BUILD)/test_main
	$(BUILD)/test_vectors $(BUILD)/vectors.txt

# Same tests under AddressSanitizer + UndefinedBehaviorSanitizer.
sanitize: $(BUILD)/vectors.txt
	$(CXX) -std=$(STD) $(SANITIZE) $(WARN) tests/test_main.cpp -o $(BUILD)/test_main_san
	$(CXX) -std=$(STD) $(SANITIZE) $(WARN) tests/test_vectors.cpp -o $(BUILD)/test_vectors_san
	$(BUILD)/test_main_san
	$(BUILD)/test_vectors_san $(BUILD)/vectors.txt

sample: | $(BUILD)
	$(CXX) -std=$(STD) $(CXXFLAGS) $(WARN) SampleCode.cpp -o $(BUILD)/sample
	echo 12345654321 | $(BUILD)/sample

bench: | $(BUILD)
	$(CXX) -std=c++17 -O2 -DNDEBUG bench/bench.cpp -o $(BUILD)/bench
	$(BUILD)/bench

clean:
	rm -rf $(BUILD)
