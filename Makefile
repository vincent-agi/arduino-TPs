# Tests unitaires des croquis Arduino, compilés sur l'ordinateur (faux Arduino.h dans tests/mock).
# Usage : make test        -> tous les TP
#         make test-03     -> un seul TP (raccourci par numéro)
#         make test-03-station-meteo-connectee  -> nom complet
CXX ?= g++
CXXFLAGS = -std=c++11 -Wall -Wextra -Wno-unused-function -I tests/mock -x c++
BUILD = build

TESTS = $(wildcard tests/*/test_main.cpp)
DOSSIERS = $(patsubst tests/%/test_main.cpp,%,$(TESTS))
MOCKS = $(wildcard tests/mock/*.cpp)

.PHONY: test clean
test: $(addprefix test-,$(DOSSIERS))

test-%: tests/%/test_main.cpp $(MOCKS) $(wildcard tests/mock/*.h)
	@mkdir -p $(BUILD)
	@$(CXX) $(CXXFLAGS) -o $(BUILD)/$* tests/$*/test_main.cpp $(MOCKS)
	@$(BUILD)/$*

# Raccourcis par numéro : test-01 -> test-01-de-electronique, etc.
$(foreach d,$(DOSSIERS),$(eval test-$(firstword $(subst -, ,$(d))): test-$(d)))

clean:
	rm -rf $(BUILD)
