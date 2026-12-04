# Tests unitaires des croquis Arduino, compilés sur l'ordinateur (faux Arduino.h).
# Usage : make test        -> tous les TP
#         make test-01     -> un seul TP (01-de-electronique)
CXX ?= g++
CXXFLAGS = -std=c++11 -Wall -Wextra -Wno-unused-function -I tests/mock -x c++
BUILD = build

TESTS = $(wildcard tests/*/test_main.cpp)

.PHONY: test clean
test: $(patsubst tests/%/test_main.cpp,test-%,$(TESTS))

test-%: tests/%/test_main.cpp tests/mock/Arduino.cpp tests/mock/Arduino.h
	@mkdir -p $(BUILD)
	@$(CXX) $(CXXFLAGS) -o $(BUILD)/$* tests/$*/test_main.cpp tests/mock/Arduino.cpp
	@$(BUILD)/$*

# Raccourci : make test-01
test-0%: ; @$(MAKE) --no-print-directory test-$(notdir $(firstword $(wildcard tests/0$**)))

clean:
	rm -rf $(BUILD)
