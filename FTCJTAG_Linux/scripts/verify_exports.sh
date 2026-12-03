#!/usr/bin/env bash
set -euo pipefail
lib=${1:-build/release/libftcjtag.so}
symbols=$(nm -D --defined-only "$lib" | awk '{print $3}')
count=0
while read -r symbol; do
  grep -qx "$symbol" <<<"$symbols" || { echo "MISSING: $symbol" >&2; exit 1; }
  count=$((count+1))
done <<'SYMBOLS'
JTAG_GenerateClockPulses
JTAG_GetDeviceLatencyTimer
JTAG_GetDllVersion
JTAG_GetHiSpeedDeviceClock
JTAG_GetHiSpeedDeviceGPIOs
JTAG_GetHiSpeedDeviceNameLocIDChannel
JTAG_GetHiSpeedDeviceType
JTAG_GetNumHiSpeedDevices
JTAG_InitDevice
JTAG_OpenHiSpeedDevice
JTAG_Read
JTAG_SetClock
JTAG_SetDeviceLatencyTimer
JTAG_SetHiSpeedDeviceGPIOs
JTAG_SetLoopback
JTAG_TurnOffDivideByFiveClockingHiSpeedDevice
JTAG_TurnOnDivideByFiveClockingHiSpeedDevice
JTAG_Write
SYMBOLS
echo "PASS: $count mandatory C API exports"
# Also require every declaration in the supplied complete public header.
while read -r symbol; do
  grep -qx "$symbol" <<<"$symbols" || { echo "MISSING supporting API: $symbol"; exit 1; }
done < <(sed -n 's/.*WINAPI \(JTAG_[A-Za-z0-9_]*\)(.*/\1/p' include/FTCJTAG.h)
echo "PASS: all public header functions exported"
