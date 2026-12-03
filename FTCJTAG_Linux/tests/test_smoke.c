#include "FTCJTAG.h"
#include <stdio.h>
#include <string.h>
int main(void) {
    char version[32]; DWORD hz=0;
    if(JTAG_GetDllVersion(version,sizeof version) || strcmp(version,"2.0")) return 1;
    if(JTAG_GetHiSpeedDeviceClock(29,&hz) || hz!=1000000) return 2;
    if(JTAG_GetHiSpeedDeviceClock(65536,&hz)!=FTC_INVALID_CLOCK_DIVISOR) return 3;
    if(JTAG_Close(0)!=FTC_INVALID_HANDLE) return 4;
    puts("PASS: real D2XX-linked library load, version, clocks and invalid handle (no USB access)"); return 0;
}
