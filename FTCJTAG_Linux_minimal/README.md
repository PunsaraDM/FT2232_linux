# FTCJTAG Linux - minimal offline package

Contains the port source and public header, stripped Rocky Linux 8.10 x86-64 library, build files, D2XX 1.4.33 headers, required notices, checksums, and small integration/hardware test programs. The requested VNC transfer folder also contains text-encoded copies of both libraries and a Python restoration script. Use the laptop's existing verified D2XX library by default.

## Transfer both libraries through VNC copy/paste

Only `libftcjtag.so` was compiled here. `libftd2xx.so` is FTDI's downloaded Linux x86-64 D2XX 1.4.33 binary, retained unchanged.

Open `vnc_transfer/README.txt`. Copy `restore_libraries.py` and the five `.txt` part files into a directory on the server, preserving filenames. Each text part is smaller than 50 KiB. Then run:

```sh
python3 restore_libraries.py
```

It joins and decodes each library's parts separately into `restored_libs/libftcjtag.so` and `restored_libs/libftd2xx.so`, verifies SHA-256 checksums, and refuses to overwrite different existing files. Requires Python 3.6+ with no extra packages or internet. The two libraries remain separate `.so` files. Headers are already plain text and can be copied normally.

## Use the supplied library

From the directory containing the archive and checksum:

```sh
sha256sum -c FTCJTAG_Linux_offline_minimal.tar.gz.sha256
tar -xzf FTCJTAG_Linux_offline_minimal.tar.gz
cd FTCJTAG_Linux_minimal
sha256sum -c SHA256SUMS
LD_LIBRARY_PATH=/existing/d2xx/lib ./build/test_smoke
```

Replace `/existing/d2xx/lib` with the actual existing driver directory. The smoke test checks library loading, version, clock calculation and invalid parameters without accessing USB.

The prebuilt library exports all 41 public APIs, including the required 18. It was built and software-tested in Rocky Linux 8.10; requirements are at most GLIBC_2.17, GLIBCXX_3.4.21 and CXXABI_1.3. Actual FT2232H/DUT operation remains unverified. The unavailable original application was not compiled.

## Rebuild against the installed D2XX

Requires GCC, G++, GNU Make and the installed driver's matching headers/library. No internet or root privileges are needed. The included headers belong to D2XX 1.4.33; use the installed driver's headers when its version differs. Always clean before changing driver paths or versions.

```sh
make clean
make release D2XX_INCLUDE=/existing/d2xx/include D2XX_LIB=/existing/d2xx/lib \
  D2XX_RUNPATH='$$ORIGIN:/existing/d2xx/lib'
make test D2XX_INCLUDE=/existing/d2xx/include D2XX_LIB=/existing/d2xx/lib
make hardware D2XX_INCLUDE=/existing/d2xx/include D2XX_LIB=/existing/d2xx/lib
make compatibility D2XX_INCLUDE=/existing/d2xx/include D2XX_LIB=/existing/d2xx/lib
```

`make test` checks C header/structure compatibility, all 18 C API references, exports, and safe runtime loading. The full development protocol/mock/sanitizer suite is omitted from this minimal package; it previously passed 221 scan/state cases and sanitizer checks. `make hardware` only builds the two hardware programs. `make debug` builds a debug library when needed; a debug binary is not bundled. Compatibility checks require binutils, file and Python 3.

`D2XX_LIB` must contain the existing `libftd2xx.so` linker name. Do not overwrite the installed driver. The double dollar in the Make command preserves the ELF `$ORIGIN` expression. When `D2XX_LIB` is omitted, the linker uses its normal system search paths; compatibility checking requires an explicit driver directory.

A C application in this directory can be linked using:

```sh
gcc main.c -Iinclude -I/existing/d2xx/include \
  -Lbuild/release -L/existing/d2xx/lib -lftcjtag -lftd2xx \
  -Wl,-rpath,'$ORIGIN/build/release:/existing/d2xx/lib' \
  -Wl,-rpath-link,/existing/d2xx/lib -o jtag_app
```

Public FTC_HANDLE values remain 32-bit opaque tokens; native D2XX pointers are kept internally at full width. Never interchange FTC_HANDLE and FT_HANDLE. API compatibility follows the official high-speed FTCJTAG header, not undisclosed application modifications.

## Optional hardware checks

Enumeration only:

```sh
LD_LIBRARY_PATH=/existing/d2xx/lib ./build/test_ftcjtag --list
```

Disconnect the DUT and **all external JTAG/GPIO wiring** before the internal loopback test. Initialization drives TCK/TDI/TMS even with internal loopback:

```sh
LD_LIBRARY_PATH=/existing/d2xx/lib ./build/test_ftcjtag --disconnected 0
```

Replace `0` with the enumerated interface index. This checks open/type/init/clock/latency/loopback/close. Device opening uses unique serial/description selection and validates A/B; returned nonzero synthetic location IDs on Linux identify device identity, not physical USB topology. Always use the name/location/channel returned by enumeration together. Ambiguous identities are rejected.

For a reviewed, correctly wired **single-TAP** DUT, supply actual documented values:

```sh
LD_LIBRARY_PATH=/existing/d2xx/lib ./build/test_jtag_idcode \
  INTERFACE_INDEX CLOCK_DIVISOR EXPECTED_IDCODE
# Optional explicit instruction selection:
LD_LIBRARY_PATH=/existing/d2xx/lib ./build/test_jtag_idcode \
  INTERFACE_INDEX CLOCK_DIVISOR EXPECTED_IDCODE IR_BITS IDCODE_OPCODE DR_BITS
```

The first form assumes reset selects a 32-bit IDCODE DR. The second supports IR/DR widths 2..32 and an operator-supplied opcode. Confirm the DUT voltage, wiring, chain, instruction widths/opcodes and expected IDCODE before use. No DUT values are assumed, and no SRAM writes, firmware programming or processor run commands are included. Reinitialize after I/O errors; coordinate command-sequence construction in the application.

FTDI and libusb license notices are in LICENSES/. D2XX is limited to FTDI-based products; text encoding does not change license terms. The text transfer is prepared for your requested copy to your own server; further redistribution requires satisfying the applicable licenses. Source provenance and driver-header hashes are in DEPENDENCIES.txt. Download archives, upstream duplicates, Windows projects, PDFs, development tools, logs, debug binaries and mock tests are excluded.
