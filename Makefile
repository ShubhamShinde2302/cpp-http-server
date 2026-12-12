CXX ?= g++
CXXFLAGS ?= -O2 -Wall -Wextra
Ledger: server.cpp http.hpp platform.hpp thread_pool.h database.hpp
	$(CXX) $(CXXFLAGS) -std=c++20 -pthread server.cpp -o $@ -lsqlite3 -lcrypto
test: Ledger
	python3 test.py
.PHONY: test
