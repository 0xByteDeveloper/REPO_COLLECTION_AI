# Makefile — izleyiciFinder (C++17, tek ikili: izleyici + gömülü DB + gömülü web paneli)
# Linux: make && ./izleyici gui --port 18080
# Windows (llvm-mingw): make CXX=x86_64-w64-mingw32-clang++ TARGET=izleyici.exe LDFLAGS="-static -lws2_32"
# Windows (MSVC): cl /std:c++17 /EHsc src\*.cpp /Fe:izleyici.exe ws2_32.lib

CXX      ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra -Wno-unused-parameter
LDFLAGS  ?=
TARGET   ?= izleyici

# db_data.cpp uretilir (wildcard onu gormez) — SRCLIST'e statik eklenir:
# taze klonda "make" tek seferde calismali (embed once calisir, sonra derleme)
SRC := $(filter-out src/db_data.cpp src/web_data.cpp,$(wildcard src/*.cpp)) src/db_data.cpp src/web_data.cpp
HDR := $(wildcard src/*.hpp)

.PHONY: all embed clean demo test

all: embed $(TARGET)

$(TARGET): $(SRC) $(HDR)
	$(CXX) $(CXXFLAGS) -o $@ $(SRC) $(LDFLAGS)

embed: src/db_data.cpp src/web_data.cpp

src/db_data.cpp: data/izleyici_db.json tools/embed_db.py
	python3 tools/embed_db.py

src/web_data.cpp: web/panel.html tools/embed_web.py
	python3 tools/embed_web.py

demo: $(TARGET)
	./$(TARGET) bul --demo

test: $(TARGET)
	@echo "=== selfcheck ==="; ./$(TARGET) selfcheck
	@echo "=== bul --demo (vanilla) ==="; ./$(TARGET) bul --demo | head -40
	@echo "=== bul --temiz (GOD sonrasi) ==="; ./$(TARGET) bul --temiz | head -12
	@echo "=== kapat --dry ==="; ./$(TARGET) kapat --demo --dry | head -30
	@echo "=== db domains ==="; ./$(TARGET) db domains | head -12
	@echo "=== gui (3 sn probe) ==="; timeout 3 ./$(TARGET) gui --port 0 & sleep 1; \
         curl -s http://127.0.0.1:*/api 2>/dev/null | head -c 200; echo; wait || true

clean:
	rm -f $(TARGET) src/db_data.cpp
