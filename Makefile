# Build and test setup for the chess engine.
#
# Usage (use mingw32-make on Windows, make elsewhere):
#   mingw32-make          Build every test program into build/
#   mingw32-make game     Build the Windows desktop app
#   make game             Build the universal macOS app on a Mac
#   make mac-zip          Package the macOS app for distribution
#   mingw32-make test     Build and run every test program
#   mingw32-make clean    Delete the build/ folder
#
# Adding files needs no Makefile changes:
#   - Any .cpp under classes/ or namespaces/ is compiled and linked into every test.
#   - Any file named *_test.cpp under test/ becomes its own test program.

CXX      ?= g++
CXXFLAGS := -std=c++23 -Wall -Wextra -Wpedantic
# -MMD -MP write .d files that track header dependencies, so editing a header
# rebuilds only the files that include it.
DEPFLAGS := -MMD -MP

BUILD := build

# Platform differences: file extension, running a program, making and removing
# folders. cmd.exe is forced on Windows so the commands below behave the same
# no matter which terminal make is started from.
ifeq ($(OS),Windows_NT)
SHELL := cmd.exe
EXE   := .exe
native = $(subst /,\,$(1))
mkdir  = if not exist "$(call native,$(1))" mkdir "$(call native,$(1))"
rmdir  = if exist "$(call native,$(1))" rmdir /s /q "$(call native,$(1))"
else
EXE   :=
native = $(1)
mkdir  = mkdir -p $(1)
rmdir  = rm -rf $(1)
endif

# Recursive wildcard: $(call rwildcard,folder,*.cpp) finds matches in all
# subfolders.
rwildcard = $(foreach d,$(wildcard $(1:=/*)),$(call rwildcard,$d,$2) $(filter $(subst *,%,$2),$d))

LIB_SRCS  := $(call rwildcard,classes,*.cpp) $(call rwildcard,namespaces,*.cpp)
LIB_OBJS  := $(LIB_SRCS:%.cpp=$(BUILD)/%.o)
TEST_SRCS := $(call rwildcard,test,*_test.cpp)
TEST_BINS := $(TEST_SRCS:%.cpp=$(BUILD)/%$(EXE))
RUN_TESTS := $(TEST_BINS:%=run/%)

.PHONY: all test clean
# Keep the intermediate .o files instead of deleting them after linking.
.SECONDARY:

all: $(TEST_BINS)

GAME_DEPS := $(LIB_SRCS) $(wildcard app/*.h classes/*.h enums/*.h namespaces/*.h structs/*.h) Makefile
PIECES := assets/pieces/little-chess/spritesheet/pieces_spritesheet_512.png
BADGE := assets/icons/brilliant.png
SOUND := assets/audios/witty-alien-brilliant-scream.mp3

ifeq ($(OS),Windows_NT)
.PHONY: game
game: $(BUILD)/StockSadit.exe

$(BUILD)/pieces.o: app/pieces.rc $(PIECES) $(BADGE) $(SOUND)
	@$(call mkdir,$(@D))
	windres $< -O coff -o $@

$(BUILD)/StockSadit.exe: app/main.cpp $(GAME_DEPS) $(BUILD)/pieces.o
	$(CXX) $(CXXFLAGS) -O2 -static -mwindows app/main.cpp $(LIB_SRCS) $(BUILD)/pieces.o -o $@ -lgdiplus -lgdi32 -luser32 -lshlwapi -ladvapi32 -lmfreadwrite -lmfplat -lmfuuid -lxaudio2_8 -lole32
else
ifeq ($(shell uname -s),Darwin)
APP := $(BUILD)/StockSadit.app
.PHONY: game mac-zip
game: $(APP)/Contents/MacOS/StockSadit

$(APP)/Contents/MacOS/StockSadit: app/mac.mm app/Info.plist $(GAME_DEPS) $(PIECES) $(BADGE) $(SOUND)
	mkdir -p $(@D) $(APP)/Contents/Resources
	cp $(PIECES) $(APP)/Contents/Resources/LittleChess.png
	cp $(BADGE) $(APP)/Contents/Resources/brilliant.png
	cp $(SOUND) $(APP)/Contents/Resources/brilliant.mp3
	cp app/Info.plist $(APP)/Contents/Info.plist
	clang++ $(CXXFLAGS) -O2 -arch arm64 -arch x86_64 -mmacosx-version-min=13.0 -fobjc-arc app/mac.mm $(LIB_SRCS) -framework Cocoa -o $@
	codesign --force --sign - $(APP)

mac-zip: game
	codesign --verify --strict $(APP)
	lipo $(APP)/Contents/MacOS/StockSadit -verify_arch arm64 x86_64
	ditto -c -k --keepParent $(APP) $(BUILD)/StockSadit-macOS.zip
endif
endif

# Build every test program first, then run them all. Depending on
# $(TEST_BINS) before $(RUN_TESTS) keeps the build output separate from the
# run output instead of alternating between them. A failing test returns a
# non-zero exit code, which stops make with an error.
test: $(TEST_BINS) $(RUN_TESTS)

# Every run waits for every test binary, so no test starts while another is
# still being built (matters with -j, where prerequisites run in parallel).
$(RUN_TESTS): $(TEST_BINS)

run/%: %
	@$(call native,$<)

# Link a test program from its own object file plus all the class objects.
$(BUILD)/%$(EXE): $(BUILD)/%.o $(LIB_OBJS)
	$(CXX) $^ -o $@

# Compile one source file into an object file.
$(BUILD)/%.o: %.cpp
	@$(call mkdir,$(@D))
	$(CXX) $(CXXFLAGS) $(DEPFLAGS) -c $< -o $@

clean:
	@$(call rmdir,$(BUILD))

-include $(LIB_OBJS:.o=.d) $(TEST_SRCS:%.cpp=$(BUILD)/%.d)
