# =============================================================
#  Makefile — RayQuest build script
#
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

COMMON := -std=c++17 -Wall -Wextra -Isrc

# ---------- Windows (.exe, default target) ----------
WIN_CXX  := x86_64-w64-mingw32-g++
WIN_BIN  := rayquest.exe
WIN_INC  := -Ivendor/raylib-win64/include
WIN_LIBS := -Lvendor/raylib-win64/lib -lraylib -lopengl32 -lgdi32 -lwinmm
WIN_LINK := -static -static-libgcc -static-libstdc++ -mwindows

windows: $(WIN_BIN)

$(WIN_BIN): $(SRC)
	$(WIN_CXX) $(COMMON) $(WIN_INC) $(SRC) -o $@ $(WIN_LIBS) $(WIN_LINK)

# ---------- Linux (for local compile/run checks) ----------
LIN_CXX  := g++
LIN_BIN  := rayquest
LIN_INC  := -Ivendor/raylib-linux/include
LIN_LIBS := -Lvendor/raylib-linux/lib -Wl,-rpath,'$$ORIGIN/vendor/raylib-linux/lib' -lraylib -lm

linux: $(LIN_BIN)

$(LIN_BIN): $(SRC)
	$(LIN_CXX) $(COMMON) $(LIN_INC) $(SRC) -o $@ $(LIN_LIBS)

run-linux: linux
	./$(LIN_BIN)

# ---------- Audio preview (offline render of every sound) ----------
#  Bounces each game sound to audio-preview/*.wav using the same synthesis as
#  the game (no window / audio device). Converts to .mp3 if ffmpeg is installed.
PREVIEW_BIN := audio_preview
PREVIEW_DIR := audio-preview

audio-preview:
	$(LIN_CXX) $(COMMON) $(LIN_INC) tools/audio_preview.cpp src/audio.cpp -o $(PREVIEW_BIN) $(LIN_LIBS)
	@mkdir -p $(PREVIEW_DIR)
	./$(PREVIEW_BIN) $(PREVIEW_DIR)
	@if command -v ffmpeg >/dev/null 2>&1; then \
	  echo "Converting to .mp3 with ffmpeg..."; \
	  for w in $(PREVIEW_DIR)/*.wav; do ffmpeg -y -loglevel error -i "$$w" "$${w%.wav}.mp3" && rm -f "$$w"; done; \
	  echo "MP3s written to $(PREVIEW_DIR)/"; \
	else \
	  echo "ffmpeg not found — left .wav files in $(PREVIEW_DIR)/ (play those, or install ffmpeg to get .mp3)"; \
	fi

clean:
	rm -f $(WIN_BIN) $(LIN_BIN) $(PREVIEW_BIN) src/*.o
	rm -rf $(PREVIEW_DIR)

.DEFAULT_GOAL := windows
.PHONY: windows linux run-linux audio-preview clean
