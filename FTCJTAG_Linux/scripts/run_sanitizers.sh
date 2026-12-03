#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p build/mock-asan
flags='-fsanitize=address,undefined -fno-omit-frame-pointer'
g++ -std=c++11 -pthread -fPIC -shared -g $flags -Ithird_party/d2xx/include tests/mock_d2xx/mock.cpp -o build/mock-asan/libftd2xx.so
make all BUILD=build/asan MODE=debug D2XX_LIB=build/mock-asan D2XX_RUNPATH="$(pwd)/build/mock-asan" SANITIZE="$flags"
g++ -std=c++11 -pthread -g $flags -Iinclude -Ithird_party/d2xx/include tests/unit/test.cpp -Lbuild/asan -lftcjtag -Lbuild/mock-asan -lftd2xx -Wl,-rpath,"$(pwd)/build/asan:$(pwd)/build/mock-asan" -o build/test_sanitized
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ./build/test_sanitized
