CXXFLAGS += -std=c++17 -Wall -Wextra -O2
.PHONY: test
test: tests
	./tests -k

tests: tests.cpp chat.hpp
	$(CXX) $(CXXFLAGS) $< -o $@ $(shell pkg-config --cflags --libs glib-2.0)
