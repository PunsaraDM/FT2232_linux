# Porting report

## Result and verification boundary

The FTDI source port implements all 41 functions declared by the high-speed FTCJTAG header. All 18 mandatory functions are present in the real-driver-linked ELF shared library. Release and debug builds, GCC C application linking, protocol tests and sanitizer tests were executed in Rocky Linux 8.10. No FT2232H or DUT was available for physical testing. Original application compatibility has not been exercised because that application and its private header are unavailable.

## Selected implementation and analysis

The selected source is the unmodified `FTCJTAG_Source.zip` obtained from FTDI's regional server. Its actual link was discovered in FTDI's `Support/SoftwareExamples/MPSSE/FTCJTAG.htm` page. It contains FT2232c.cpp/.h, FT2232h.cpp/.h, FT2232hMpsseJtag.cpp/.h, FTCJTAG.cpp/.h, D2XX Windows header, VS project, export definition and license. High-speed classes, channel A/B enumeration and the 2.0 version string establish that this is an implementation, not a binary or sample-only archive. The primary FTDI website identifies the high-speed release as 2.0.0. The source reports `2.0`; this string is retained for API compatibility. The FaultyProject mirror was inspected during acquisition but none of its changes were used.

The complete source and project dependency declarations were inspected before conversion. The retained implementation has three layers:

| Source | Responsibilities and portability findings |
|---|---|
| FTCJTAG.cpp | All C exports delegate into one engine. DllMain allocated the engine and invoked its destructor without deleting it. Replaced with lazy C++ static lifetime and a C exception boundary. |
| FT2232c.cpp/.h | Legacy enumeration, handle tracking, shared output buffer, D2XX communication, synchronization and timeouts. Used Windows process IDs, wall-clock FILETIME arithmetic, Sleep, DWORD pointer casts, location opening and several unchecked I/O counts. |
| FT2232h.cpp/.h | High-speed device enumeration, A/B identity, type, divide-by-five/adaptive modes, latency and clock formulas. Location-based opening and mutable caller channel strings required replacement. Initialization sent clock-mode commands before MPSSE was enabled. |
| FT2232hMpsseJtag.cpp/.h | Complete GPIO, TMS/TAP tables, scans, final-bit unpacking, pulses, command queues and error strings. Global TAP/pin state, recursive critical sections, array allocation/deletion, buffer accounting and boundary behavior required review. |
| FTCJTAG.h / FTCJTAG.def | Public constants, status codes, structures, buffer dimensions and function signatures retained. ELF exports are unmangled C symbols; internal C++ symbols are hidden. |
| stdafx, resources, VS project | Windows precompiled header, Windows headers, io.h, resource metadata and DLL-specific build inputs. None is needed in the GNU Make build. No runtime DLL loader, Windows thread creation or external proprietary application dependency was found in the library source. |

All converted source is in `src/`; the original archive contents remain in `upstream/ftcjtag/`. `docs/upstream-port.diff` provides a source-to-port comparison. Conversion scripts recreate the changes in order: `port_upstream.py`, `apply_linux_fixes.py`, `polish_port.py`. They are maintenance aids; ordinary builds compile the supplied source directly and do not run conversion scripts.

## Linux adaptation

- `windows.h` is replaced by an isolated POSIX adapter plus the selected official D2XX headers. `io.h` becomes `unistd.h`. Case-sensitive include filenames are corrected.
- `Sleep(milliseconds)` uses EINTR-aware nanosleep, with sched_yield for Sleep(0). Timeouts use CLOCK_MONOTONIC in microseconds, avoiding local-time jumps and FILETIME unit errors.
- Windows critical sections become recursive pthread mutexes. RAII releases locks on exceptions. An outer API mutex protects lazy initialization, handle translation and cross-device context selection.
- WINAPI uses the Linux D2XX header definition. `__declspec` becomes ELF default visibility on C entry points. A linker export map hides internal symbols. All APIs catch C++ exceptions and return FTC error codes.
- The original public 32-bit FTC_HANDLE representation is preserved through opaque, non-reused numeric tokens. A private table retains each full-width FT_HANDLE pointer and owning process. Pointer truncation is eliminated without enlarging public structures or integer output arguments.
- The matching Linux D2XX WinTypes.h supplies DWORD/ULONG/BOOL at 32 bits and BYTE/WORD at 8/16 bits. Its LONG and CHAR are unsigned (unlike some Windows definitions); the port does not redefine vendor types. Internal text uses char where required. FTCJTAG does not expose a LONG field or parameter. Public structure sizes, alignment and buffers are asserted by the C and C++ tests. Native pointers remain 64 bits.
- FT_OPEN_BY_LOCATION is replaced by deterministic enumeration, identity selection and post-open verification. Real nonzero D2XX locations are retained; otherwise deterministic identity tokens are exposed. Serial/description ambiguity and conflicting channel requests fail. This is an unavoidable Linux location semantic difference.
- Read and write operations account for short transfers, cap requests, reject impossible returned counts, propagate errors (including synchronization-drain errors) and use finite timeouts from device open onward. Full-duplex reads drain concurrently with writes to avoid USB receive backpressure during large scans or queued commands. The production library uses D2XX directly; the mock is confined to separate test artifacts.
- Unclosed native handles are closed at library teardown. Failed opens, duplicate opens, queue buffers and close errors have explicit ownership handling. A failed close keeps its token available for retry.

## Protocol corrections supported by software evidence

The original scan and TAP architecture was retained. Corrections were limited to defects that conflict with the documented operations:

1. Reset passed the `Undefined` sentinel into six-element transition tables. Reset is now an explicit seven-TMS-high command before returning to idle.
2. The cross-shift DR-to-IR and IR-to-DR entries contained zero clocks. Correct transition paths are supplied.
3. Scans ending in the same shift state reserved but never clocked their last bit. The last bit now uses a one-bit MPSSE command while TMS remains low.
4. WriteRead compared `numBits % 8` with 8, causing an invalid shift at byte boundaries. It now handles remainder zero correctly.
5. High-speed clock-mode commands are sent after MPSSE enable/synchronization, including disabling adaptive and three-phase modes before ordinary JTAG use. Divider state updates only after successful writes.
6. High-speed no-data clock counts are encoded as count minus one and large counts are split into representable blocks, following AN_108. Conditional GPIOL2 clocking retains the original command selection.
7. Latency and loopback setters previously discarded D2XX errors. Those errors now reach the caller.
8. Queue allocation/deletion and pointer-array representation are corrected, growth is transactional, wire receive totals are bounded, and failed additions roll back their byte count and predicted TAP state. Clearing a queue invalidates predicted TAP state, forcing a reset on the next scan.
9. Device-name buffers reserve space for NUL. GPIO reads request exact response sizes. Unknown-status error messages use bounded formatting.

Golden command checks verify an 8-bit scan against the retained opcode scheme; an independent 16-state IEEE 1149.1 TAP emulator checks scan endings and TDI/TDO bit ordering. Mock tests do not establish physical edge timing, USB behavior under load, or actual DUT communication.

## Build and deployment

GNU Make uses -fPIC, -shared, pthreads, warnings, --no-undefined, explicit -lftd2xx, an ELF export map, and origin-relative DT_RUNPATH. Debug builds include -O0 -g3; releases use -O2 -g. Both were generated with Rocky GCC 8.5. There is no Wine, OpenOCD or libftdi dependency.

The offline archive includes release/debug port libraries and compiled test programs, source, build files, original FTDI notices and reports. D2XX binaries, external PDFs, sanitizer/mock binaries, the WSL root filesystem and development tools are excluded. Build against the laptop's matching existing driver/header pair using the exact commands in README.md. The build does not install or overwrite any system driver.

## Remaining limitations

- FT2232H USB/JTAG, real internal loopback, pin timing, real partial-transfer behavior, disconnect recovery and DUT tests remain unverified physically.
- SRAM access, ISRAM upload and RISC-V debug require the unavailable application's DUT protocol. The generic JTAG APIs support transport; no addresses, opcodes, register widths or firmware programming sequences have been invented.
- The selected official D2XX 1.4.33 binary was verified. Version 1.4.34 could not be acquired from the attempted official endpoints; no claim is made about its compatibility. The laptop's installed version remains unknown.
- The older programmer guide introduction was acquired as HTML. The older standalone PDF could not be located at the attempted URLs. The full high-speed reference AN_110 was acquired and used as the compatibility authority.
- Linux synthetic locations identify EEPROM identities, not persistent USB topology. Indistinguishable serial-less interfaces cannot be selected safely and are rejected.
- Queue construction on one handle must be coordinated by the application; direct and queued operations must not be interleaved. Reinitialize following I/O errors. Process-fork handle inheritance is unsupported.
- Build compatibility was verified against Rocky 8.10 userspace under WSL2; physical hardware access and the restricted laptop's exact installed packages remain pending.
