CC = gcc
CXX = g++
D2XX_INCLUDE ?= third_party/d2xx/include
D2XX_LIB ?= third_party/d2xx/lib
BUILD ?= build/release
MODE ?= release
CPPFLAGS += -Iinclude -I$(D2XX_INCLUDE) -Isrc
CXXFLAGS += -std=c++11 -fPIC -fvisibility=hidden -Wall -Wextra -Wformat=2 -Werror=return-type -pthread
CXXFLAGS += $(SANITIZE)
CFLAGS += -std=c11 -Wall -Wextra
ifeq ($(MODE),debug)
CXXFLAGS += -O0 -g3
else
CXXFLAGS += -O2 -g
endif
SOURCES = src/FTCJTAG.cpp src/FT2232c.cpp src/FT2232h.cpp src/FT2232hMpsseJtag.cpp src/linux_platform.cpp
OBJECTS = $(patsubst src/%.cpp,$(BUILD)/%.o,$(SOURCES))
LIB = $(BUILD)/libftcjtag.so
D2XX_RUNPATH ?= $$ORIGIN:$$ORIGIN/../../third_party/d2xx/lib
LDFLAGS += -Wl,--no-undefined -Wl,-z,relro,-z,now $(SANITIZE)

.PHONY: all debug release test clean hardware compatibility
all: $(LIB)
$(BUILD):
	mkdir -p $@
$(BUILD)/%.o: src/%.cpp Makefile | $(BUILD)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -MMD -MP -c $< -o $@
$(LIB): $(OBJECTS) Makefile scripts/exports.map
	$(CXX) -shared $(LDFLAGS) -Wl,--enable-new-dtags -Wl,-soname,libftcjtag.so -Wl,--version-script=scripts/exports.map -Wl,-rpath,'$(D2XX_RUNPATH)' -o $@ $(OBJECTS) -L$(D2XX_LIB) -lftd2xx -pthread
debug:
	$(MAKE) all MODE=debug BUILD=build/debug
release:
	$(MAKE) all MODE=release BUILD=build/release
build/mock/libftd2xx.so: tests/mock_d2xx/mock.cpp | $(BUILD)
	mkdir -p build/mock
	$(CXX) $(CPPFLAGS) -std=c++11 -fPIC -shared -pthread -Wall -Wextra -g $(SANITIZE) $< -o $@
test: all build/mock/libftd2xx.so
	$(MAKE) all BUILD=build/test MODE=debug D2XX_LIB=build/mock D2XX_RUNPATH='$(abspath build/mock)'
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_api_link.c -L$(BUILD) -lftcjtag -Wl,-rpath,'$(abspath $(BUILD))' -o build/test_api_link
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_smoke.c -L$(BUILD) -lftcjtag -Wl,-rpath,'$$ORIGIN/release' -o build/test_smoke
	$(CXX) $(CPPFLAGS) -std=c++11 -Wall -Wextra -pthread -g $(SANITIZE) tests/unit/test.cpp -Lbuild/test -lftcjtag -Lbuild/mock -lftd2xx -Wl,-rpath,'$$ORIGIN/test:$$ORIGIN/mock' -o build/test_unit
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_lifecycle.c -ldl -o build/test_lifecycle
	bash scripts/verify_exports.sh $(LIB)
	./build/test_api_link
	./build/test_smoke
	./build/test_unit
	./build/test_lifecycle build/mock/libftd2xx.so build/test/libftcjtag.so
hardware: all
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_ftcjtag.c -L$(BUILD) -lftcjtag -Wl,-rpath,'$$ORIGIN/release' -o build/test_ftcjtag
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_jtag_idcode.c -L$(BUILD) -lftcjtag -Wl,-rpath,'$$ORIGIN/release' -o build/test_jtag_idcode
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_d2xx.c -L$(D2XX_LIB) -lftd2xx -Wl,-rpath,'$$ORIGIN/../third_party/d2xx/lib' -o build/test_d2xx
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_mpsse.c -L$(D2XX_LIB) -lftd2xx -Wl,-rpath,'$$ORIGIN/../third_party/d2xx/lib' -o build/test_mpsse
compatibility: all
	bash scripts/verify_compatibility.sh $(LIB) $(D2XX_LIB)/libftd2xx.so
clean:
	rm -rf build/release build/debug build/test build/mock build/asan build/mock-asan build/test_sanitized build/test_lifecycle build/test_api_link build/test_smoke build/test_unit build/test_ftcjtag build/test_jtag_idcode build/test_d2xx build/test_mpsse
-include $(OBJECTS:.o=.d)
