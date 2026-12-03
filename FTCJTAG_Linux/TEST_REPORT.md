# Software verification report

Verification date: 2026-12-03. All reported executions occurred in the official Rocky Linux 8.10 x86-64 userspace imported into WSL2. No connected FT2232H or DUT was used. The complete logs are `build/verification.log`, `build/sanitizers.log`, `build/offline-package.log` and `build/environment.txt`.

## Build environment and binary compatibility

| Item | Actual result |
|---|---|
| Operating system | Rocky Linux 8.10 (Green Obsidian), platform el8 |
| Compiler | GCC/G++ 8.5.0, Red Hat build 8.5.0-31 |
| Runtime packages | glibc 2.28-251.el8_10.2; libstdc++ 8.5.0-31.el8_10 |
| Build tools | GNU Make 4.2.1; binutils 2.30 |
| Release shared library | Successfully compiled and linked, -O2 -g, PIC, no unresolved symbols |
| Debug shared library | Successfully compiled and linked, -O0 -g3 |
| Architecture | ELF64, little-endian, x86-64, shared object |
| Port dependencies | libftd2xx.so, libstdc++.so.6, libm.so.6, libgcc_s.so.1, libpthread.so.0, libc.so.6 |
| Port maximum GLIBC requirement | GLIBC_2.17, within target 2.28 |
| Port maximum GLIBCXX requirement | GLIBCXX_3.4.21, within Rocky 8's 3.4.25 baseline |
| Port maximum CXXABI requirement | CXXABI_1.3, within Rocky 8's 1.3.11 baseline |
| Port DT_RUNPATH | `$ORIGIN:$ORIGIN/../../third_party/d2xx/lib` |
| Selected driver | Official Linux x86-64 D2XX 1.4.33, matched package headers |
| Driver maximum GLIBC requirement | GLIBC_2.17; no GLIBCXX or CXXABI requirement |
| Dynamic relocation checks | `ldd -r` resolved both libraries without missing dependencies or unresolved symbols |
| Public exports | All 41 header declarations exported as C symbols; all 18 mandatory exports passed |

The verification script executed `file`, `readelf -h`, `readelf -d`, `readelf --version-info`, `nm -D --defined-only`, and `ldd -r` on the port and driver, and enforced architecture and symbol-version limits. Compatibility is established for this Rocky 8.10 userspace and selected D2XX package. It does not establish the unknown laptop's driver version or hardware behavior.

## Executed software tests

`make test` passed. Its representative C program was compiled and linked with **GCC**, with all 18 required API references retained in its symbol relocations. It was then executed successfully. The original proprietary application was not compiled.

The real-driver-linked smoke test loaded the production port and executed version retrieval, a 1 MHz divisor calculation, invalid-divisor handling and invalid-handle handling. It performs no USB access and requires no device.

The separate mock-linked test library passed **221 scan/state cases**, plus the additional checks below. The mock interprets MPSSE commands, captures TDI, supplies TDO and tracks the full independent 16-state TAP graph. It is excluded from production and from compiled deployment artifacts.

| Coverage | Executed checks |
|---|---|
| C and C++ headers | Scalar widths, 32-bit FTC token / 64-bit native pointer sizes, public structure sizes, alignment, field offset and all three buffer dimensions |
| Mandatory symbols | All 18 required names checked with nm; full public header also checked |
| TAP states | Both IR and DR; every supported final state; every abstract starting/final state combination |
| Bit ordering | LSB-first write capture and deterministic 0x96 TDO pattern, final-bit placement, stay-in-shift behavior |
| Scan lengths | 2, 3, 7, 8, 9, 15, 16, 17, 31, 32, 33, 257 bits; duplex lengths also 32776 and maximum 524280 bits |
| Golden commands | Exact original-style 8-bit write command bytes; high-speed one-clock count-minus-one encoding |
| Clock APIs | 60 MHz/divide-by-five selection, divisor 29, maximum valid divisor 65535, invalid 65536, pulse validation |
| MPSSE init | AA/AB synchronization, mode commands after enabling, TAP reset into idle |
| GPIO | Low and high bank write/read values, independent per-device pin/TAP context, legacy high-byte access |
| Latency and loopback | Set/get, minimum range, functional mock loopback, setter fault propagation |
| Partial I/O | Driver accepts only seven bytes/write and three bytes/read during large duplex scans |
| Parameter errors | Null outputs, null buffers, invalid bit/byte counts, insufficient data bytes, invalid TAP state |
| Bounds | Exact device-name capacity rejected without modifying adjacent bytes; receive and queued wire-byte caps |
| Selection | Channel A/B distinction, mismatched channel before and after open, wrong location, duplicate identities, serial-less ambiguity, more than 50 eligible interfaces, zero devices |
| Handles and cleanup | Repeated open returns the same token, two separate handles retain their own TAP state, close invalidates tokens, close counters |
| Library lifecycle | dlopen/dlclose test leaves a mock device open and verifies that library teardown closes its native handle and frees queue resources |
| Queues | 125 queued duplex scans force metadata growth; exact returned data verified; receive cap and failed-add rollback; empty sequence error |
| Supporting device families | Legacy FT2232C enumeration/open/init/GPIO/convenience queues and FT4232H type/init paths through the mock |
| Thread serialization | Two application threads each issue 100 clock-setting calls on separate devices |
| Faults and timeouts | Simulated write/read errors, zero-progress writes and absent synchronization echo return errors instead of hanging |

`scripts/run_sanitizers.sh` executed the protocol suite with AddressSanitizer and UndefinedBehaviorSanitizer, leak detection enabled and immediate failure on diagnostic. It passed without address, undefined-behavior or leak findings. This is not ThreadSanitizer coverage or a proof of every possible failure/interleaving.

The development cycle exposed harness header/RUNPATH issues, the queue's wire-byte boundary, and retained source warning/allocation issues; these were corrected before the passing runs. Earlier diagnostic logs are retained locally but omitted from the deployment archive. No failed run is counted as passing evidence.

## Offline archive verification

The deployment archive was extracted into a fresh temporary Linux directory. Its per-file SHA-256 manifest was checked, and absence of a bundled D2XX binary was confirmed. The extracted source was then rebuilt using the explicitly selected external real D2XX 1.4.33 library and matching external headers. Release and hardware-test builds, the GCC C link/runtime checks, all 221 mock scan/state cases and the dlopen/dlclose cleanup test passed there. No dependency downloader was invoked. The first package check caught a missing Makefile; it was included before the passing fresh-directory build. The final archive also normalizes executable permissions for the supplied test programs and scripts.

## Hardware test programs built, not hardware-executed

- `test_d2xx`: read-only enumeration by default; explicit open/close test.
- `test_mpsse`: explicit disconnected-pin opt-in; reset/enable MPSSE, AA -> FA AA, reset and close.
- `test_ftcjtag`: list-only default; explicit disconnected-pin open/type/init/clock/latency/internal-loopback/close test.
- `test_jtag_idcode`: explicit operator-provided interface/divisor/expected IDCODE, optional IR opcode/width and DR width. No SRAM writes, firmware upload or processor run command.

All four were compiled with GCC against the actual D2XX/port libraries. Their physical operations were not executed. Required hardware connection state and execution commands are in README.md and docs/DUT_VERIFICATION.md.

## Acceptance status

| Stage | Status |
|---|---|
| Original-source port and complete public API | Implemented |
| Release/debug library | Successfully compiled and linked |
| GCC C integration example | Successfully compiled, linked and software-executed |
| Mandatory/full API exports | Verified |
| Mock protocol suite and sanitizers | Passed |
| Fresh extracted offline rebuild against external D2XX | Passed |
| Rocky 8.10 ELF/userspace compatibility | Verified for selected driver/build |
| Actual FT2232H USB/MPSSE/JTAG behavior | Pending physical test |
| Real DUT IDCODE/IR/DR | Pending physical test |
| Proprietary application, SRAM and ISRAM upload | Not verified; application and protocol unavailable |
| Unknown installed laptop D2XX version | Not verified; final local build supports explicit matching paths |

The user's earlier successful D2XX/MPSSE tests on the laptop are background evidence supplied in the request; they were not repeated or claimed as this port's hardware tests.
