# iso_windows_edit — C++ motoru (iwx) derleme dosyası
# Linux (test/geliştirme): make && ./iwx selfcheck
# Windows (MinGW-w64):     make -f Makefile.win   (veya: g++ -std=c++17 -O2 src/*.cpp -o iwx.exe -lws2_32)

CXX      ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra -Wno-unused-parameter
SRC       = $(wildcard src/*.cpp)
BIN       = iwx

.PHONY: all clean data test

all: $(BIN)

# gömülü veriyi ve dashboard'u yeniden üret (python3 gerekli)
data:
	python3 ../../../scripts/gen_cpp_data.py

$(BIN): $(SRC) src/dashboard.h
	$(CXX) $(CXXFLAGS) $(SRC) -o $(BIN)

src/dashboard.h: web/dashboard.html
	@echo "dashboard.h güncel değil — 'make data' çalıştır (ya da scripts/gen_cpp_data.py)"

test: $(BIN)
	./$(BIN) selfcheck
	./$(BIN) demo --out reports/demo
	./$(BIN) list svchost | head -20

clean:
	rm -f $(BIN)
