CXX ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra

cache_model: main.cpp
	$(CXX) $(CXXFLAGS) -o $@ $<

.PHONY: run clean
run: cache_model
	./cache_model

clean:
	rm -f cache_model
