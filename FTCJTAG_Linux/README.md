# FTCJTAG for Linux

This is a source port of FTDI's FTCJTAG 2.0 release (marketed as 2.0.0), built and software-tested on Rocky Linux 8.10 x86-64 with GCC 8.5 and glibc 2.28. It provides all 41 public APIs, including the 18 required APIs, through `build/release/libftcjtag.so`. It uses the real FTDI D2XX API. Physical FT2232H and DUT validation remain pending.

The original application was unavailable and was not compiled. Compatibility is with the public high-speed FTDI API, not undisclosed application-specific header changes. See [PORTING_REPORT.md](PORTING_REPORT.md), [TEST_REPORT.md](TEST_REPORT.md), and [DEPENDENCIES.md](DEPENDENCIES.md).

## Build

The workspace contains matched official D2XX 1.4.33 headers and library for development. On Linux, with GCC, G++, GNU Make, binutils and Python 3 available:

```sh
make
make debug
make release
make test
make hardware
make compatibility
```

`make test` builds a separate test library against a mock driver. Production release/debug libraries always link against the configured real D2XX library. `make hardware` compiles hardware executables and does not run them. Compilation and software-only tests require no root access. No internet is used during these builds.

Optional memory and undefined-behavior checks require matching GCC sanitizer runtimes:

```sh
bash scripts/run_sanitizers.sh
```

Use `make clean` to remove compiled outputs, including sanitizer builds. Verification logs are retained.

## Offline deployment with the laptop's existing D2XX

Transfer `FTCJTAG_Linux_offline.tar.gz` and its checksum through the approved process. The archive deliberately excludes downloaded D2XX binaries and copyrighted reference PDFs. It includes the port, original source and notices, matched development headers, Makefile, compiled port library, hardware test programs and verification evidence. Do not replace the existing verified laptop driver.

```sh
sha256sum -c FTCJTAG_Linux_offline.tar.gz.sha256
tar -xzf FTCJTAG_Linux_offline.tar.gz
cd FTCJTAG_Linux
```

Replace `/existing/d2xx/include` and `/existing/d2xx/lib` with the installed driver's matching header and library directories. Headers from another version must not be substituted. `D2XX_LIB` must contain a usable `libftd2xx.so` linker name; if only a versioned file exists, create that symlink in a separate project-local directory, leaving the installation intact.

```sh
make clean
make release D2XX_INCLUDE=/existing/d2xx/include D2XX_LIB=/existing/d2xx/lib \
  D2XX_RUNPATH='$$ORIGIN:/existing/d2xx/lib'
make test D2XX_INCLUDE=/existing/d2xx/include D2XX_LIB=/existing/d2xx/lib \
  D2XX_RUNPATH='$$ORIGIN:/existing/d2xx/lib'
make hardware D2XX_INCLUDE=/existing/d2xx/include D2XX_LIB=/existing/d2xx/lib \
  D2XX_RUNPATH='$$ORIGIN:/existing/d2xx/lib'
make compatibility D2XX_INCLUDE=/existing/d2xx/include D2XX_LIB=/existing/d2xx/lib
```

The double dollar in a **Make command-line value** preserves the single ELF `$ORIGIN`. The Makefile's default also searches `$ORIGIN/../../third_party/d2xx/lib`. The library itself has RUNPATH; application RUNPATH alone does not supply transitive dependency search paths.

To use the supplied prebuilt port without rebuilding, point the loader at the existing D2XX directory:

```sh
LD_LIBRARY_PATH=/existing/d2xx/lib ./build/test_smoke
```

A C application placed in the project root can be linked with GCC:

```sh
gcc main.c -Iinclude -I/existing/d2xx/include \
  -Lbuild/release -L/existing/d2xx/lib -lftcjtag -lftd2xx \
  -Wl,-rpath,'$ORIGIN/build/release:/existing/d2xx/lib' \
  -Wl,-rpath-link,/existing/d2xx/lib -o jtag_app
```

Recompile the application against `include/FTCJTAG.h`. Public `DWORD`, `ULONG`, `BOOL`, `FTC_STATUS`, and `FTC_HANDLE` are 32 bits. Handles are opaque numeric tokens mapped internally to full-width D2XX pointers. Never cast an FTC handle to `FT_HANDLE`, or exchange handles between D2XX and FTCJTAG.

## Hardware verification

Enumeration alone does not drive JTAG signals:

```sh
LD_LIBRARY_PATH=/existing/d2xx/lib ./build/test_ftcjtag --list
```

For the following tests, physically disconnect the DUT and **all external JTAG/GPIO wiring**. MPSSE initialization and loopback tests drive TCK, TDI and TMS despite internal loopback being selected. Use the index printed by enumeration:

```sh
LD_LIBRARY_PATH=/existing/d2xx/lib ./build/test_d2xx --open 0
LD_LIBRARY_PATH=/existing/d2xx/lib ./build/test_mpsse --disconnected 0
LD_LIBRARY_PATH=/existing/d2xx/lib ./build/test_ftcjtag --disconnected 0
```

The last test checks opening, type, synchronization, 1 MHz clock, 2 ms latency, internal loopback and closing. Existing USB permissions and driver binding must already allow D2XX access. These programs do not change OS driver installation or USB policy.

See [docs/DUT_VERIFICATION.md](docs/DUT_VERIFICATION.md) before connecting a target. No SRAM writes or firmware programming are performed by default or implemented as guessed DUT protocols.

## Device identity and thread behavior

Always obtain name, location and channel together using `JTAG_GetHiSpeedDeviceNameLocIDChannel`; pass those values unchanged to `JTAG_OpenHiSpeedDevice`. Linux D2XX does not support Windows location-based opening. If D2XX returns a zero location ID, the port returns a deterministic nonzero identity token derived from serial number, description and device type. This is not a physical USB location. Re-enumerate after reconnecting or EEPROM changes.

Opening uses a unique serial number when available, otherwise a unique description. Duplicate identities, conflicting channel suffixes, stale locations and A/B mismatches are rejected. Post-open identity is checked again before use. Devices lacking both an identifiable A/B suffix and a unique usable identity require correction of their identification; the port never guesses a channel. There is no Olimex VID/PID override.

API calls are serialized, with recursive engine locks preserving the original nested-call behavior. Each handle has separate TAP and low-GPIO state. Concurrent API calls are supported; concurrent logical command-sequence construction on the same handle still requires application-level coordination. Do not interleave direct scans with a queued command sequence. After an I/O failure, reinitialize the device before continuing. Do not reuse inherited handles after `fork()`; open fresh handles in a child process.

## Acquisition and licensing

`bash scripts/download_dependencies.sh` downloads pinned, checksum-verified original source and D2XX 1.4.33 into project-local directories; add `--references` to acquire the references. It is for a connected development host and is not required on the restricted laptop. Existing files with different hashes are rejected.

FTDI's source license permits modification and redistribution with the original copyright notice intact. D2XX is restricted to FTDI products. See `LICENSES/` and `DEPENDENCIES.md`. The deployment archive omits D2XX binaries because the downloaded package embeds libusb but lacks the source/relink materials needed to establish its complete LGPL redistribution compliance here. Use the laptop's existing verified D2XX installation.
