#include "FTCJTAG.h"
#include <stddef.h>
_Static_assert(sizeof(BYTE)==1 && sizeof(WORD)==2 && sizeof(DWORD)==4, "scalar ABI");
_Static_assert(sizeof(ULONG)==4 && sizeof(BOOL)==4 && sizeof(FTC_HANDLE)==4, "public ABI");
_Static_assert(sizeof(FTC_INPUT_OUTPUT_PINS)==32 && sizeof(FTH_INPUT_OUTPUT_PINS)==64, "GPIO ABI");
_Static_assert(sizeof(FTC_LOW_HIGH_PINS)==16 && sizeof(FTH_LOW_HIGH_PINS)==32, "GPIO read ABI");
_Static_assert(sizeof(FTC_CLOSE_FINAL_STATE_PINS)==24, "close ABI");
_Static_assert(_Alignof(FTH_INPUT_OUTPUT_PINS)==4 && offsetof(FTH_INPUT_OUTPUT_PINS,bPin8LowHighState)==60, "alignment");
_Static_assert(sizeof(WriteDataByteBuffer)==65536 && sizeof(ReadDataByteBuffer)==65536 && sizeof(ReadCmdSequenceDataByteBuffer)==131071, "buffers");
#define REF(name) (void (*)(void))name
static void (*volatile references[])(void) = {
 REF(JTAG_GenerateClockPulses), REF(JTAG_GetDeviceLatencyTimer), REF(JTAG_GetDllVersion),
 REF(JTAG_GetHiSpeedDeviceClock), REF(JTAG_GetHiSpeedDeviceGPIOs), REF(JTAG_GetHiSpeedDeviceNameLocIDChannel),
 REF(JTAG_GetHiSpeedDeviceType), REF(JTAG_GetNumHiSpeedDevices), REF(JTAG_InitDevice),
 REF(JTAG_OpenHiSpeedDevice), REF(JTAG_Read), REF(JTAG_SetClock), REF(JTAG_SetDeviceLatencyTimer),
 REF(JTAG_SetHiSpeedDeviceGPIOs), REF(JTAG_SetLoopback), REF(JTAG_TurnOffDivideByFiveClockingHiSpeedDevice),
 REF(JTAG_TurnOnDivideByFiveClockingHiSpeedDevice), REF(JTAG_Write)
};
int main(void) { for(unsigned i=0;i<18;++i) if(!references[i]) return 1; return 0; }
