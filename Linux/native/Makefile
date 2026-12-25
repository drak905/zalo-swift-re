.DEFAULT_GOAL := olaz
CXXFLAGS += -std=c++17 -Wall -Wextra -O2
.PHONY: test
test: tests
	./tests

tests: tests.cpp chat.hpp
	$(CXX) $(CXXFLAGS) $< -o $@ $(shell pkg-config --cflags --libs glib-2.0)

olaz: main.cpp chat.hpp
	$(CXX) $(CXXFLAGS) $< -o $@ $(shell pkg-config --cflags --libs gtk+-3.0)

.PHONY: package
package: olaz
	tar -czf olaz-linux-$(shell uname -m).tar.gz --transform='s,^,Olaz/,' \
		olaz README.md Makefile main.cpp chat.hpp tests.cpp -C ../.. LICENSE
