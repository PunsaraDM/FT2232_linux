CC = gcc
CXX = g++
D2XX_INCLUDE ?= third_party/d2xx/include
D2XX_LIB ?=
D2XX_RUNPATH ?= $$ORIGIN:$$ORIGIN/../../third_party/d2xx/lib
BUILD ?= build/release
MODE ?= release
CPPFLAGS += -Iinclude -I$(D2XX_INCLUDE) -Isrc
CXXFLAGS += -std=c++11 -fPIC -fvisibility=hidden -Wall -Wextra -Wformat=2 -Werror=return-type -pthread
CFLAGS += -std=c11 -Wall -Wextra
ifeq ($(MODE),debug)
CXXFLAGS += -O0 -g3
else
CXXFLAGS += -O2
endif
SOURCES = src/FTCJTAG.cpp src/FT2232c.cpp src/FT2232h.cpp src/FT2232hMpsseJtag.cpp src/linux_platform.cpp
OBJECTS = $(patsubst src/%.cpp,$(BUILD)/%.o,$(SOURCES))
LIB = $(BUILD)/libftcjtag.so
D2XX_LINK = $(if $(D2XX_LIB),-L$(D2XX_LIB)) -lftd2xx

.PHONY: all release debug test hardware compatibility clean
all: $(LIB)
$(BUILD):
	mkdir -p $@
$(BUILD)/%.o: src/%.cpp Makefile | $(BUILD)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -MMD -MP -c $< -o $@
$(LIB): $(OBJECTS) Makefile scripts/exports.map
	$(CXX) -shared -pthread -Wl,--no-undefined -Wl,-z,relro,-z,now -Wl,--enable-new-dtags -Wl,-soname,libftcjtag.so -Wl,--version-script=scripts/exports.map -Wl,-rpath,'$(D2XX_RUNPATH)' -o $@ $(OBJECTS) $(D2XX_LINK)
release:
	$(MAKE) all MODE=release BUILD=build/release
debug:
	$(MAKE) all MODE=debug BUILD=build/debug
test: all
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_api_link.c -L$(BUILD) -lftcjtag -Wl,-rpath,'$$ORIGIN/$(notdir $(BUILD))' -o build/test_api_link
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_smoke.c -L$(BUILD) -lftcjtag -Wl,-rpath,'$$ORIGIN/$(notdir $(BUILD))' -o build/test_smoke
	bash scripts/verify_exports.sh $(LIB)
	./build/test_api_link
	./build/test_smoke
hardware: all
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_ftcjtag.c -L$(BUILD) -lftcjtag -Wl,-rpath,'$$ORIGIN/$(notdir $(BUILD))' -o build/test_ftcjtag
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_jtag_idcode.c -L$(BUILD) -lftcjtag -Wl,-rpath,'$$ORIGIN/$(notdir $(BUILD))' -o build/test_jtag_idcode
compatibility: all
	bash scripts/verify_compatibility.sh $(LIB) $(if $(D2XX_LIB),$(D2XX_LIB)/libftd2xx.so,libftd2xx.so)
clean:
	rm -rf build/release build/debug build/test_api_link build/test_smoke build/test_ftcjtag build/test_jtag_idcode
-include $(OBJECTS:.o=.d)
