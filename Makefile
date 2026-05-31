# =============================================================
#  Makefile — RayQuest build script
#
#  Developed on Ubuntu (headless server); the game runs on Windows as an .exe.
#  Developed on Ubuntu (headless server); the game runs on Windows as an .exe.
#
#  Usage:
#    make            # build rayquest.exe for Windows (default)
#    make linux      # build rayquest for Linux (local compile check)
#    make run-linux  # build and run on Linux (needs a graphical session)
#    make clean      # remove build artifacts
#
#  Raylib is not installed system-wide; it is vendored under vendor/.
#    vendor/raylib-win64  : static library for Windows (mingw-w64)
#    vendor/raylib-linux  : shared library for Linux
# =============================================================

SRC := $(wildcard src/*.cpp)

# Common compile options
COMMON := -std=c++17 -Wall -Wextra -Isrc

# ---------- Windows (.exe, default target) ----------
# x86_64-w64-mingw32-g++ : cross-compiler that builds a Windows executable on Linux
# -static* : statically include the mingw runtime -> no extra DLLs needed on the target PC (single exe)
# Link libraries: raylib + Windows system libs (OpenGL/GDI/WinMM)
WIN_CXX  := x86_64-w64-mingw32-g++
WIN_BIN  := rayquest.exe
WIN_INC  := -Ivendor/raylib-win64/include
WIN_LIBS := -Lvendor/raylib-win64/lib -lraylib -lopengl32 -lgdi32 -lwinmm
WIN_LINK := -static -static-libgcc -static-libstdc++

windows: $(WIN_BIN)

$(WIN_BIN): $(SRC)
	$(WIN_CXX) $(COMMON) $(WIN_INC) $(SRC) -o $@ $(WIN_LIBS) $(WIN_LINK)

# ---------- Linux (for local compile/run checks) ----------
LIN_CXX  := g++
LIN_BIN  := rayquest
LIN_INC  := -Ivendor/raylib-linux/include
# -Wl,-rpath,$ORIGIN : find the vendored .so via a path relative to the executable
LIN_LIBS := -Lvendor/raylib-linux/lib -Wl,-rpath,'$$ORIGIN/vendor/raylib-linux/lib' -lraylib -lm

linux: $(LIN_BIN)

$(LIN_BIN): $(SRC)
	$(LIN_CXX) $(COMMON) $(LIN_INC) $(SRC) -o $@ $(LIN_LIBS)

run-linux: linux
	./$(LIN_BIN)

clean:
	rm -f $(WIN_BIN) $(LIN_BIN) src/*.o

# Make 'windows' the default target
.DEFAULT_GOAL := windows
.PHONY: windows linux run-linux clean
