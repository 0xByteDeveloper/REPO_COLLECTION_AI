# THANOS — Makefile
# Linux (g++) ve Windows çapraz derleme (llvm-mingw: x86_64-w64-mingw32-g++)
CXX      ?= g++
CXXWIN   ?= x86_64-w64-mingw32-g++
CXXFLAGS := -std=c++17 -O2 -Wall -Wextra -Wno-unused-parameter
LDFLAGS  := -pthread
SRC      := src/parsers.cpp src/entropy.cpp src/sigengine.cpp src/heuristics.cpp \
            src/analyzer.cpp src/pe_meta.cpp src/rules.cpp src/fusion.cpp \
            src/hardcore.cpp src/tools.cpp \
            src/httpserver.cpp src/web_assets.cpp src/main.cpp

all: thanos thanos.exe

thanos: $(SRC) src/*.hpp
	$(CXX) $(CXXFLAGS) $(SRC) -o thanos $(LDFLAGS)

thanos.exe: $(SRC) src/*.hpp
	$(CXXWIN) $(CXXFLAGS) $(SRC) -o thanos.exe -lws2_32 -static

web:
	python3 tools/embed_web.py

clean:
	rm -f thanos thanos.exe

.PHONY: all web clean
