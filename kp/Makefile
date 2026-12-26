CXXFLAGS = -std=c++17 -Wall -Wextra -Wpedantic -O2
all: server client
server client: %: src/%.cpp src/common.hpp
	$(CXX) $(CXXFLAGS) $< -o $@
.PHONY: all
