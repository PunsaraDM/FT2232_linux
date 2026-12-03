# DUT-dependent verification

This stage has not been executed. Obtain the DUT's authoritative JTAG/debug documentation and board schematic before running it. Confirm VTref, compatible signal voltages, ground, TCK/TMS/TDI/TDO, reset wiring, selected FTDI channel, chain order, number of TAPs, IR lengths, reset-selected instruction, IDCODE availability and expected IDCODE. Start with a conservative divisor selected for that board. No values are assumed here.

1. Complete the disconnected FT2232H test in README.md first. Disconnect USB/power before changing wiring as required by the hardware's connection procedure.
2. Connect the reviewed DUT JTAG interface. Identify the correct FTDI interface using `build/test_ftcjtag --list`. Avoid another process owning it.
3. If the DUT selects a 32-bit IDCODE DR on TAP reset, run the following with actual reviewed values:

```sh
LD_LIBRARY_PATH=/existing/d2xx/lib ./build/test_jtag_idcode \
  INTERFACE_INDEX CLOCK_DIVISOR EXPECTED_IDCODE
```

`JTAG_InitDevice` synchronizes MPSSE, emits seven TMS-high clocks to reset TAP, then enters Run-Test/Idle. The test reads a 32-bit DR and compares it with the supplied expected value. A TAP without reset-selected IDCODE requires the next form instead.

4. To explicitly select the IDCODE instruction, supply the actual IR width, IDCODE opcode and DR width:

```sh
LD_LIBRARY_PATH=/existing/d2xx/lib ./build/test_jtag_idcode \
  INTERFACE_INDEX CLOCK_DIVISOR EXPECTED_IDCODE IR_BITS IDCODE_OPCODE DR_BITS
```

Numeric arguments accept decimal or `0x` hexadecimal. This small example supports a single configured TAP, IR widths 2..32, and DR widths 2..32. It performs IR scanning with JTAG_Write, DR scanning with JTAG_Read, and returns to idle. Multi-TAP chains need application-specific concatenation, bypass handling and offsets; extend the procedure from actual chain documentation before use. A successful single IDCODE read is not evidence of SRAM or firmware access.

5. Record the detected serial/channel, D2XX version, selected divisor/frequency, expected and observed IDCODE, board revision and power state. Repeat at the intended operational clock. Use a logic analyzer to verify TMS transitions, TCK idle polarity, output on falling edge, input on rising edge, least-significant-bit order, and the last shift bit on the exit transition. Verify an authorized non-byte-aligned IR and DR scan with the actual DUT's documented registers.
6. For JTAG_WriteRead testing, choose a documented safe register or BYPASS instruction with known chain length. Compare returned data using that register's documented pipeline/delay. Do not assume same-scan echo from a physical DUT.
7. SRAM reads/writes and ISRAM upload must be added only from the actual debug/proprietary protocol specification. Start with approved reads. Any memory-write test must name the authorized disposable region, backup/restore process and expected result. No memory writes, resets of the processor, run commands or firmware programming are performed by the supplied IDCODE program.

Acceptance requires repeatable expected IDCODE, verified IR/DR scan lengths and ordering, known-safe read/write register behavior and application-level tests on the real hardware. RISC-V execution need not be started for these transport checks; the supplied program contains no processor run command.
