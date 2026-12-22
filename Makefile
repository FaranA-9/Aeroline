# Native C++ build: use make to compile the console, make test-native to test it.
# CXX and CXXFLAGS can be overridden by the caller, e.g. make CXX=clang++.
CXX ?= g++
CXXFLAGS ?= -std=c++17 -Wall -Wextra -Wpedantic

# Shared databases plus each numbered implementation, in task order.
CORE = backend/flight_database.cpp backend/reservation_database.cpp $(sort $(wildcard backend/task*.cpp))
HEADER = backend/airline_database.h backend/console_input.h

all: aeroline

# Recompile when any source or the shared header changes.
aeroline: backend/console_main.cpp $(CORE) $(HEADER)
	$(CXX) $(CXXFLAGS) backend/console_main.cpp $(CORE) -o aeroline

# Build and execute the automated C++ assertions.
test-native: tests/test_backend.cpp $(CORE) $(HEADER)
	$(CXX) $(CXXFLAGS) tests/test_backend.cpp $(CORE) -o test-airline
	./test-airline

# Remove local compiled executables, not the source or website.
clean:
	rm -f aeroline test-airline

.PHONY: all test-native clean
