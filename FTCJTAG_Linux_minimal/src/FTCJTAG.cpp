/*++

Copyright (c) 2005  Future Technology Devices International Ltd.

Module Name:

    ftcjtag.cpp

Abstract:

    API DLL for FT2232H and FT4232H Hi-Speed Dual Device and FT2232D Dual Device setup to simulate the
    Joint Test Action Group(JTAG) synchronous serial protocol.
    Defines the entry point for the DLL application.

Environment:

    kernel & user mode

Revision History:

    07/02/05    kra     Created.
    24/08/05    kra     Added new function JTAG_GenerateClockPulses and new error code FTC_INVALID_NUMBER_CLOCK_PULSES
    16/09/05    kra     Added break statements after DLL_THREAD_ATTACH and DLL_THREAD_DETACH for multiple threaded applications
    07/07/08    kra     Added new functions for FT2232H and FT4232H hi-speed devices.
    19/08/08    kra     Added new function JTAG_CloseDevice.
	
--*/

#include "stdafx.h"

#include "linux_platform.h"

#include "FTCJTAG.h"

#include "FT2232hMpsseJtag.h"

namespace {
pthread_mutex_t apiMutex = PTHREAD_MUTEX_INITIALIZER;
struct Library {
  FT2232hMpsseJtag engine;
  ~Library() { ftc_close_all(); }
};
Library& library() { static Library instance; return instance; }
}

extern "C" FTCJTAG_API
FTC_STATUS WINAPI JTAG_GetNumDevices(LPDWORD lpdwNumDevices)
{
  try {
    FtcLock lock(&apiMutex);
    if (!lpdwNumDevices) return FTC_NULL_INPUT_OUTPUT_BUFFER_POINTER;
    FTC_STATUS status = library().engine.JTAG_GetNumDevices(lpdwNumDevices);
    return status;
  } catch (const std::bad_alloc&) { return FTC_INSUFFICIENT_RESOURCES; }
    catch (const std::length_error&) { return FTC_COMMAND_SEQUENCE_BUFFER_FULL; }
    catch (...) { return FTC_IO_ERROR; }
}

extern "C" FTCJTAG_API
FTC_STATUS WINAPI JTAG_GetNumHiSpeedDevices(LPDWORD lpdwNumHiSpeedDevices)
{
  try {
    FtcLock lock(&apiMutex);
    if (!lpdwNumHiSpeedDevices) return FTC_NULL_INPUT_OUTPUT_BUFFER_POINTER;
    FTC_STATUS status = library().engine.JTAG_GetNumHiSpeedDevices(lpdwNumHiSpeedDevices);
    return status;
  } catch (const std::bad_alloc&) { return FTC_INSUFFICIENT_RESOURCES; }
    catch (const std::length_error&) { return FTC_COMMAND_SEQUENCE_BUFFER_FULL; }
    catch (...) { return FTC_IO_ERROR; }
}

extern "C" FTCJTAG_API
FTC_STATUS WINAPI JTAG_GetDeviceNameLocID(DWORD dwDeviceNameIndex, LPSTR lpDeviceNameBuffer, DWORD dwBufferSize, LPDWORD lpdwLocationID)
{
  try {
    FtcLock lock(&apiMutex);
    if (!lpdwLocationID) return FTC_NULL_INPUT_OUTPUT_BUFFER_POINTER;
    FTC_STATUS status = library().engine.JTAG_GetDeviceNameLocationID(dwDeviceNameIndex, lpDeviceNameBuffer, dwBufferSize, lpdwLocationID);
    return status;
  } catch (const std::bad_alloc&) { return FTC_INSUFFICIENT_RESOURCES; }
    catch (const std::length_error&) { return FTC_COMMAND_SEQUENCE_BUFFER_FULL; }
    catch (...) { return FTC_IO_ERROR; }
}

extern "C" FTCJTAG_API
FTC_STATUS WINAPI JTAG_GetHiSpeedDeviceNameLocIDChannel(DWORD dwDeviceNameIndex, LPSTR lpDeviceNameBuffer, DWORD dwBufferSize, LPDWORD lpdwLocationID, LPSTR lpChannel, DWORD dwChannelBufferSize, LPDWORD lpdwHiSpeedDeviceType)
{
  try {
    FtcLock lock(&apiMutex);
    if (!lpdwLocationID) return FTC_NULL_INPUT_OUTPUT_BUFFER_POINTER;
    if (!lpdwHiSpeedDeviceType) return FTC_NULL_INPUT_OUTPUT_BUFFER_POINTER;
    FTC_STATUS status = library().engine.JTAG_GetHiSpeedDeviceNameLocationIDChannel(dwDeviceNameIndex, lpDeviceNameBuffer, dwBufferSize, lpdwLocationID, lpChannel, dwChannelBufferSize, lpdwHiSpeedDeviceType);
    return status;
  } catch (const std::bad_alloc&) { return FTC_INSUFFICIENT_RESOURCES; }
    catch (const std::length_error&) { return FTC_COMMAND_SEQUENCE_BUFFER_FULL; }
    catch (...) { return FTC_IO_ERROR; }
}

extern "C" FTCJTAG_API
FTC_STATUS WINAPI JTAG_Open(FTC_HANDLE *pftHandle)
{
  try {
    FtcLock lock(&apiMutex);
    if (!pftHandle) return FTC_NULL_INPUT_OUTPUT_BUFFER_POINTER;
    FTC_STATUS status = library().engine.JTAG_OpenDevice(pftHandle);
    return status;
  } catch (const std::bad_alloc&) { return FTC_INSUFFICIENT_RESOURCES; }
    catch (const std::length_error&) { return FTC_COMMAND_SEQUENCE_BUFFER_FULL; }
    catch (...) { return FTC_IO_ERROR; }
}

extern "C" FTCJTAG_API
FTC_STATUS WINAPI JTAG_OpenEx(LPSTR lpDeviceName, DWORD dwLocationID, FTC_HANDLE *pftHandle)
{
  try {
    FtcLock lock(&apiMutex);
    if (!pftHandle) return FTC_NULL_INPUT_OUTPUT_BUFFER_POINTER;
    FTC_STATUS status = library().engine.JTAG_OpenSpecifiedDevice(lpDeviceName, dwLocationID, pftHandle);
    return status;
  } catch (const std::bad_alloc&) { return FTC_INSUFFICIENT_RESOURCES; }
    catch (const std::length_error&) { return FTC_COMMAND_SEQUENCE_BUFFER_FULL; }
    catch (...) { return FTC_IO_ERROR; }
}

extern "C" FTCJTAG_API
FTC_STATUS WINAPI JTAG_OpenHiSpeedDevice(LPSTR lpDeviceName, DWORD dwLocationID, LPSTR lpChannel, FTC_HANDLE *pftHandle)
{
  try {
    FtcLock lock(&apiMutex);
    if (!pftHandle) return FTC_NULL_INPUT_OUTPUT_BUFFER_POINTER;
    FTC_STATUS status = library().engine.JTAG_OpenSpecifiedHiSpeedDevice(lpDeviceName, dwLocationID, lpChannel, pftHandle);
    return status;
  } catch (const std::bad_alloc&) { return FTC_INSUFFICIENT_RESOURCES; }
    catch (const std::length_error&) { return FTC_COMMAND_SEQUENCE_BUFFER_FULL; }
    catch (...) { return FTC_IO_ERROR; }
}

extern "C" FTCJTAG_API
FTC_STATUS WINAPI JTAG_GetHiSpeedDeviceType(FTC_HANDLE ftHandle, LPDWORD lpdwHiSpeedDeviceType)
{
  try {
    FtcLock lock(&apiMutex);
    if (!lpdwHiSpeedDeviceType) return FTC_NULL_INPUT_OUTPUT_BUFFER_POINTER;
    if (!ftc_native_handle(ftHandle)) return FTC_INVALID_HANDLE;
    library().engine.LinuxSelectContext(ftHandle);
    FTC_STATUS status = library().engine.JTAG_GetHiSpeedDeviceType(ftHandle, lpdwHiSpeedDeviceType);
    library().engine.LinuxFinishContext(ftHandle, status, false);
    return status;
  } catch (const std::bad_alloc&) { return FTC_INSUFFICIENT_RESOURCES; }
    catch (const std::length_error&) { return FTC_COMMAND_SEQUENCE_BUFFER_FULL; }
    catch (...) { return FTC_IO_ERROR; }
}

extern "C" FTCJTAG_API
FTC_STATUS WINAPI JTAG_Close(FTC_HANDLE ftHandle)
{
  try {
    FtcLock lock(&apiMutex);

    if (!ftc_native_handle(ftHandle)) return FTC_INVALID_HANDLE;
    library().engine.LinuxSelectContext(ftHandle);
    FTC_STATUS status = library().engine.JTAG_CloseDevice(ftHandle);
    library().engine.LinuxFinishContext(ftHandle, status, true);
    return status;
  } catch (const std::bad_alloc&) { return FTC_INSUFFICIENT_RESOURCES; }
    catch (const std::length_error&) { return FTC_COMMAND_SEQUENCE_BUFFER_FULL; }
    catch (...) { return FTC_IO_ERROR; }
}

extern "C" FTCJTAG_API
FTC_STATUS WINAPI JTAG_CloseDevice(FTC_HANDLE ftHandle, PFTC_CLOSE_FINAL_STATE_PINS pCloseFinalStatePinsData)
{
  try {
    FtcLock lock(&apiMutex);

    if (!ftc_native_handle(ftHandle)) return FTC_INVALID_HANDLE;
    library().engine.LinuxSelectContext(ftHandle);
    FTC_STATUS status = library().engine.JTAG_CloseDevice(ftHandle, pCloseFinalStatePinsData);
    library().engine.LinuxFinishContext(ftHandle, status, true);
    return status;
  } catch (const std::bad_alloc&) { return FTC_INSUFFICIENT_RESOURCES; }
    catch (const std::length_error&) { return FTC_COMMAND_SEQUENCE_BUFFER_FULL; }
    catch (...) { return FTC_IO_ERROR; }
}

extern "C" FTCJTAG_API
FTC_STATUS WINAPI JTAG_InitDevice(FTC_HANDLE ftHandle, DWORD dwClockDivisor)
{
  try {
    FtcLock lock(&apiMutex);

    if (!ftc_native_handle(ftHandle)) return FTC_INVALID_HANDLE;
    library().engine.LinuxSelectContext(ftHandle);
    FTC_STATUS status = library().engine.JTAG_InitDevice(ftHandle, dwClockDivisor);
    library().engine.LinuxFinishContext(ftHandle, status, false);
    return status;
  } catch (const std::bad_alloc&) { return FTC_INSUFFICIENT_RESOURCES; }
    catch (const std::length_error&) { return FTC_COMMAND_SEQUENCE_BUFFER_FULL; }
    catch (...) { return FTC_IO_ERROR; }
}

extern "C" FTCJTAG_API
FTC_STATUS WINAPI JTAG_TurnOnDivideByFiveClockingHiSpeedDevice(FTC_HANDLE ftHandle)
{
  try {
    FtcLock lock(&apiMutex);

    if (!ftc_native_handle(ftHandle)) return FTC_INVALID_HANDLE;
    library().engine.LinuxSelectContext(ftHandle);
    FTC_STATUS status = library().engine.JTAG_TurnOnDivideByFiveClockingHiSpeedDevice(ftHandle);
    library().engine.LinuxFinishContext(ftHandle, status, false);
    return status;
  } catch (const std::bad_alloc&) { return FTC_INSUFFICIENT_RESOURCES; }
    catch (const std::length_error&) { return FTC_COMMAND_SEQUENCE_BUFFER_FULL; }
    catch (...) { return FTC_IO_ERROR; }
}

extern "C" FTCJTAG_API
FTC_STATUS WINAPI JTAG_TurnOffDivideByFiveClockingHiSpeedDevice(FTC_HANDLE ftHandle)
{
  try {
    FtcLock lock(&apiMutex);

    if (!ftc_native_handle(ftHandle)) return FTC_INVALID_HANDLE;
    library().engine.LinuxSelectContext(ftHandle);
    FTC_STATUS status = library().engine.JTAG_TurnOffDivideByFiveClockingHiSpeedDevice(ftHandle);
    library().engine.LinuxFinishContext(ftHandle, status, false);
    return status;
  } catch (const std::bad_alloc&) { return FTC_INSUFFICIENT_RESOURCES; }
    catch (const std::length_error&) { return FTC_COMMAND_SEQUENCE_BUFFER_FULL; }
    catch (...) { return FTC_IO_ERROR; }
}

extern "C" FTCJTAG_API
FTC_STATUS WINAPI JTAG_TurnOnAdaptiveClockingHiSpeedDevice(FTC_HANDLE ftHandle)
{
  try {
    FtcLock lock(&apiMutex);

    if (!ftc_native_handle(ftHandle)) return FTC_INVALID_HANDLE;
    library().engine.LinuxSelectContext(ftHandle);
    FTC_STATUS status = library().engine.JTAG_TurnOnAdaptiveClockingHiSpeedDevice(ftHandle);
    library().engine.LinuxFinishContext(ftHandle, status, false);
    return status;
  } catch (const std::bad_alloc&) { return FTC_INSUFFICIENT_RESOURCES; }
    catch (const std::length_error&) { return FTC_COMMAND_SEQUENCE_BUFFER_FULL; }
    catch (...) { return FTC_IO_ERROR; }
}

extern "C" FTCJTAG_API
FTC_STATUS WINAPI JTAG_TurnOffAdaptiveClockingHiSpeedDevice(FTC_HANDLE ftHandle)
{
  try {
    FtcLock lock(&apiMutex);

    if (!ftc_native_handle(ftHandle)) return FTC_INVALID_HANDLE;
    library().engine.LinuxSelectContext(ftHandle);
    FTC_STATUS status = library().engine.JTAG_TurnOffAdaptiveClockingHiSpeedDevice(ftHandle);
    library().engine.LinuxFinishContext(ftHandle, status, false);
    return status;
  } catch (const std::bad_alloc&) { return FTC_INSUFFICIENT_RESOURCES; }
    catch (const std::length_error&) { return FTC_COMMAND_SEQUENCE_BUFFER_FULL; }
    catch (...) { return FTC_IO_ERROR; }
}

extern "C" FTCJTAG_API
FTC_STATUS WINAPI JTAG_SetDeviceLatencyTimer(FTC_HANDLE ftHandle, BYTE timerValue)
{
  try {
    FtcLock lock(&apiMutex);

    if (!ftc_native_handle(ftHandle)) return FTC_INVALID_HANDLE;
    library().engine.LinuxSelectContext(ftHandle);
    FTC_STATUS status = library().engine.JTAG_SetDeviceLatencyTimer(ftHandle, timerValue);
    library().engine.LinuxFinishContext(ftHandle, status, false);
    return status;
  } catch (const std::bad_alloc&) { return FTC_INSUFFICIENT_RESOURCES; }
    catch (const std::length_error&) { return FTC_COMMAND_SEQUENCE_BUFFER_FULL; }
    catch (...) { return FTC_IO_ERROR; }
}

extern "C" FTCJTAG_API
FTC_STATUS WINAPI JTAG_GetDeviceLatencyTimer(FTC_HANDLE ftHandle, LPBYTE lpTimerValue)
{
  try {
    FtcLock lock(&apiMutex);
    if (!lpTimerValue) return FTC_NULL_INPUT_OUTPUT_BUFFER_POINTER;
    if (!ftc_native_handle(ftHandle)) return FTC_INVALID_HANDLE;
    library().engine.LinuxSelectContext(ftHandle);
    FTC_STATUS status = library().engine.JTAG_GetDeviceLatencyTimer(ftHandle, lpTimerValue);
    library().engine.LinuxFinishContext(ftHandle, status, false);
    return status;
  } catch (const std::bad_alloc&) { return FTC_INSUFFICIENT_RESOURCES; }
    catch (const std::length_error&) { return FTC_COMMAND_SEQUENCE_BUFFER_FULL; }
    catch (...) { return FTC_IO_ERROR; }
}

extern "C" FTCJTAG_API
FTC_STATUS WINAPI JTAG_GetClock(DWORD dwClockDivisor, LPDWORD lpdwClockFrequencyHz)
{
  try {
    FtcLock lock(&apiMutex);
    if (!lpdwClockFrequencyHz) return FTC_NULL_INPUT_OUTPUT_BUFFER_POINTER;
    FTC_STATUS status = library().engine.JTAG_GetClock(dwClockDivisor, lpdwClockFrequencyHz);
    return status;
  } catch (const std::bad_alloc&) { return FTC_INSUFFICIENT_RESOURCES; }
    catch (const std::length_error&) { return FTC_COMMAND_SEQUENCE_BUFFER_FULL; }
    catch (...) { return FTC_IO_ERROR; }
}

extern "C" FTCJTAG_API
FTC_STATUS WINAPI JTAG_GetHiSpeedDeviceClock(DWORD dwClockDivisor, LPDWORD lpdwClockFrequencyHz)
{
  try {
    FtcLock lock(&apiMutex);
    if (!lpdwClockFrequencyHz) return FTC_NULL_INPUT_OUTPUT_BUFFER_POINTER;
    FTC_STATUS status = library().engine.JTAG_GetHiSpeedDeviceClock(dwClockDivisor, lpdwClockFrequencyHz);
    return status;
  } catch (const std::bad_alloc&) { return FTC_INSUFFICIENT_RESOURCES; }
    catch (const std::length_error&) { return FTC_COMMAND_SEQUENCE_BUFFER_FULL; }
    catch (...) { return FTC_IO_ERROR; }
}

extern "C" FTCJTAG_API
FTC_STATUS WINAPI JTAG_SetClock(FTC_HANDLE ftHandle, DWORD dwClockDivisor, LPDWORD lpdwClockFrequencyHz)
{
  try {
    FtcLock lock(&apiMutex);
    if (!lpdwClockFrequencyHz) return FTC_NULL_INPUT_OUTPUT_BUFFER_POINTER;
    if (!ftc_native_handle(ftHandle)) return FTC_INVALID_HANDLE;
    library().engine.LinuxSelectContext(ftHandle);
    FTC_STATUS status = library().engine.JTAG_SetClock(ftHandle, dwClockDivisor, lpdwClockFrequencyHz);
    library().engine.LinuxFinishContext(ftHandle, status, false);
    return status;
  } catch (const std::bad_alloc&) { return FTC_INSUFFICIENT_RESOURCES; }
    catch (const std::length_error&) { return FTC_COMMAND_SEQUENCE_BUFFER_FULL; }
    catch (...) { return FTC_IO_ERROR; }
}

extern "C" FTCJTAG_API
FTC_STATUS WINAPI JTAG_SetLoopback(FTC_HANDLE ftHandle, BOOL bLoopbackState)
{
  try {
    FtcLock lock(&apiMutex);

    if (!ftc_native_handle(ftHandle)) return FTC_INVALID_HANDLE;
    library().engine.LinuxSelectContext(ftHandle);
    FTC_STATUS status = library().engine.JTAG_SetDeviceLoopbackState(ftHandle, bLoopbackState);
    library().engine.LinuxFinishContext(ftHandle, status, false);
    return status;
  } catch (const std::bad_alloc&) { return FTC_INSUFFICIENT_RESOURCES; }
    catch (const std::length_error&) { return FTC_COMMAND_SEQUENCE_BUFFER_FULL; }
    catch (...) { return FTC_IO_ERROR; }
}

extern "C" FTCJTAG_API
FTC_STATUS WINAPI JTAG_SetGPIOs(FTC_HANDLE ftHandle, BOOL bControlLowInputOutputPins,
                                PFTC_INPUT_OUTPUT_PINS pLowInputOutputPinsData,
                                BOOL bControlHighInputOutputPins,
                                PFTC_INPUT_OUTPUT_PINS pHighInputOutputPinsData)
{
  try {
    FtcLock lock(&apiMutex);

    if (!ftc_native_handle(ftHandle)) return FTC_INVALID_HANDLE;
    library().engine.LinuxSelectContext(ftHandle);
    FTC_STATUS status = library().engine.JTAG_SetGeneralPurposeInputOutputPins(ftHandle, bControlLowInputOutputPins,
                                                                  pLowInputOutputPinsData, bControlHighInputOutputPins,
                                                                  pHighInputOutputPinsData);
    library().engine.LinuxFinishContext(ftHandle, status, false);
    return status;
  } catch (const std::bad_alloc&) { return FTC_INSUFFICIENT_RESOURCES; }
    catch (const std::length_error&) { return FTC_COMMAND_SEQUENCE_BUFFER_FULL; }
    catch (...) { return FTC_IO_ERROR; }
}

extern "C" FTCJTAG_API
FTC_STATUS WINAPI JTAG_SetHiSpeedDeviceGPIOs(FTC_HANDLE ftHandle, BOOL bControlLowInputOutputPins,
                                             PFTC_INPUT_OUTPUT_PINS pLowInputOutputPinsData,
                                             BOOL bControlHighInputOutputPins,
                                             PFTH_INPUT_OUTPUT_PINS pHighInputOutputPinsData)
{
  try {
    FtcLock lock(&apiMutex);

    if (!ftc_native_handle(ftHandle)) return FTC_INVALID_HANDLE;
    library().engine.LinuxSelectContext(ftHandle);
    FTC_STATUS status = library().engine.JTAG_SetHiSpeedDeviceGeneralPurposeInputOutputPins(ftHandle, bControlLowInputOutputPins,
                                                                               pLowInputOutputPinsData, bControlHighInputOutputPins,
                                                                               pHighInputOutputPinsData);
    library().engine.LinuxFinishContext(ftHandle, status, false);
    return status;
  } catch (const std::bad_alloc&) { return FTC_INSUFFICIENT_RESOURCES; }
    catch (const std::length_error&) { return FTC_COMMAND_SEQUENCE_BUFFER_FULL; }
    catch (...) { return FTC_IO_ERROR; }
}

extern "C" FTCJTAG_API
FTC_STATUS WINAPI JTAG_GetGPIOs(FTC_HANDLE ftHandle, BOOL bControlLowInputOutputPins,
                                PFTC_LOW_HIGH_PINS pLowPinsInputData,
                                BOOL bControlHighInputOutputPins,
                                PFTC_LOW_HIGH_PINS pHighPinsInputData)
{
  try {
    FtcLock lock(&apiMutex);

    if (!ftc_native_handle(ftHandle)) return FTC_INVALID_HANDLE;
    library().engine.LinuxSelectContext(ftHandle);
    FTC_STATUS status = library().engine.JTAG_GetGeneralPurposeInputOutputPins(ftHandle, bControlLowInputOutputPins,
                                                                  pLowPinsInputData, bControlHighInputOutputPins,
                                                                  pHighPinsInputData);
    library().engine.LinuxFinishContext(ftHandle, status, false);
    return status;
  } catch (const std::bad_alloc&) { return FTC_INSUFFICIENT_RESOURCES; }
    catch (const std::length_error&) { return FTC_COMMAND_SEQUENCE_BUFFER_FULL; }
    catch (...) { return FTC_IO_ERROR; }
}

extern "C" FTCJTAG_API
FTC_STATUS WINAPI JTAG_GetHiSpeedDeviceGPIOs(FTC_HANDLE ftHandle, BOOL bControlLowInputOutputPins,
                                             PFTC_LOW_HIGH_PINS pLowPinsInputData,
                                             BOOL bControlHighInputOutputPins,
                                             PFTH_LOW_HIGH_PINS pHighPinsInputData)
{
  try {
    FtcLock lock(&apiMutex);

    if (!ftc_native_handle(ftHandle)) return FTC_INVALID_HANDLE;
    library().engine.LinuxSelectContext(ftHandle);
    FTC_STATUS status = library().engine.JTAG_GetHiSpeedDeviceGeneralPurposeInputOutputPins(ftHandle, bControlLowInputOutputPins,
                                                                               pLowPinsInputData, bControlHighInputOutputPins,
                                                                               pHighPinsInputData);
    library().engine.LinuxFinishContext(ftHandle, status, false);
    return status;
  } catch (const std::bad_alloc&) { return FTC_INSUFFICIENT_RESOURCES; }
    catch (const std::length_error&) { return FTC_COMMAND_SEQUENCE_BUFFER_FULL; }
    catch (...) { return FTC_IO_ERROR; }
}

extern "C" FTCJTAG_API
FTC_STATUS WINAPI JTAG_Write(FTC_HANDLE ftHandle, BOOL bInstructionTestData, DWORD dwNumBitsToWrite,
                             PWriteDataByteBuffer pWriteDataBuffer, DWORD dwNumBytesToWrite,
                             DWORD dwTapControllerState)
{
  try {
    FtcLock lock(&apiMutex);

    if (!ftc_native_handle(ftHandle)) return FTC_INVALID_HANDLE;
    library().engine.LinuxSelectContext(ftHandle);
    FTC_STATUS status = library().engine.JTAG_WriteDataToExternalDevice(ftHandle, bInstructionTestData, dwNumBitsToWrite,
                                                           pWriteDataBuffer, dwNumBytesToWrite, dwTapControllerState);
    library().engine.LinuxFinishContext(ftHandle, status, false);
    return status;
  } catch (const std::bad_alloc&) { return FTC_INSUFFICIENT_RESOURCES; }
    catch (const std::length_error&) { return FTC_COMMAND_SEQUENCE_BUFFER_FULL; }
    catch (...) { return FTC_IO_ERROR; }
}

extern "C" FTCJTAG_API
FTC_STATUS WINAPI JTAG_Read(FTC_HANDLE ftHandle, BOOL bInstructionTestData, DWORD dwNumBitsToRead,
                            PReadDataByteBuffer pReadDataBuffer, LPDWORD lpdwNumBytesReturned,
                            DWORD dwTapControllerState)
{
  try {
    FtcLock lock(&apiMutex);
    if (!lpdwNumBytesReturned) return FTC_NULL_INPUT_OUTPUT_BUFFER_POINTER;
    *lpdwNumBytesReturned = 0;
    if (!ftc_native_handle(ftHandle)) return FTC_INVALID_HANDLE;
    library().engine.LinuxSelectContext(ftHandle);
    FTC_STATUS status = library().engine.JTAG_ReadDataFromExternalDevice(ftHandle, bInstructionTestData, dwNumBitsToRead,
                                                            pReadDataBuffer, lpdwNumBytesReturned, dwTapControllerState);
    library().engine.LinuxFinishContext(ftHandle, status, false);
    return status;
  } catch (const std::bad_alloc&) { return FTC_INSUFFICIENT_RESOURCES; }
    catch (const std::length_error&) { return FTC_COMMAND_SEQUENCE_BUFFER_FULL; }
    catch (...) { return FTC_IO_ERROR; }
}

extern "C" FTCJTAG_API
FTC_STATUS WINAPI JTAG_WriteRead(FTC_HANDLE ftHandle, BOOL bInstructionData, DWORD dwNumBitsToWriteRead,
                                 PWriteDataByteBuffer pWriteDataBuffer, DWORD dwNumBytesToWrite,
                                 PReadDataByteBuffer pReadDataBuffer, LPDWORD lpdwNumBytesReturned,
                                 DWORD dwTapControllerState)
{
  try {
    FtcLock lock(&apiMutex);
    if (!lpdwNumBytesReturned) return FTC_NULL_INPUT_OUTPUT_BUFFER_POINTER;
    *lpdwNumBytesReturned = 0;
    if (!ftc_native_handle(ftHandle)) return FTC_INVALID_HANDLE;
    library().engine.LinuxSelectContext(ftHandle);
    FTC_STATUS status = library().engine.JTAG_WriteReadDataToFromExternalDevice(ftHandle, bInstructionData, dwNumBitsToWriteRead,
                                                                   pWriteDataBuffer,  dwNumBytesToWrite,
                                                                   pReadDataBuffer, lpdwNumBytesReturned, dwTapControllerState);
    library().engine.LinuxFinishContext(ftHandle, status, false);
    return status;
  } catch (const std::bad_alloc&) { return FTC_INSUFFICIENT_RESOURCES; }
    catch (const std::length_error&) { return FTC_COMMAND_SEQUENCE_BUFFER_FULL; }
    catch (...) { return FTC_IO_ERROR; }
}

extern "C" FTCJTAG_API
FTC_STATUS WINAPI JTAG_GenerateClockPulses(FTC_HANDLE ftHandle, DWORD dwNumClockPulses)
{
  try {
    FtcLock lock(&apiMutex);

    if (!ftc_native_handle(ftHandle)) return FTC_INVALID_HANDLE;
    library().engine.LinuxSelectContext(ftHandle);
    FTC_STATUS status = library().engine.JTAG_GenerateTCKClockPulses(ftHandle, dwNumClockPulses);
    library().engine.LinuxFinishContext(ftHandle, status, false);
    return status;
  } catch (const std::bad_alloc&) { return FTC_INSUFFICIENT_RESOURCES; }
    catch (const std::length_error&) { return FTC_COMMAND_SEQUENCE_BUFFER_FULL; }
    catch (...) { return FTC_IO_ERROR; }
}

extern "C" FTCJTAG_API
FTC_STATUS WINAPI JTAG_GenerateClockPulsesHiSpeedDevice(FTC_HANDLE ftHandle, BOOL bPulseClockTimesEightFactor, DWORD dwNumClockPulses, BOOL bControlLowInputOutputPin, BOOL bStopClockPulsesState)
{
  try {
    FtcLock lock(&apiMutex);

    if (!ftc_native_handle(ftHandle)) return FTC_INVALID_HANDLE;
    library().engine.LinuxSelectContext(ftHandle);
    FTC_STATUS status = library().engine.JTAG_GenerateClockPulsesHiSpeedDevice(ftHandle, bPulseClockTimesEightFactor, dwNumClockPulses, bControlLowInputOutputPin, bStopClockPulsesState);
    library().engine.LinuxFinishContext(ftHandle, status, false);
    return status;
  } catch (const std::bad_alloc&) { return FTC_INSUFFICIENT_RESOURCES; }
    catch (const std::length_error&) { return FTC_COMMAND_SEQUENCE_BUFFER_FULL; }
    catch (...) { return FTC_IO_ERROR; }
}

extern "C" FTCJTAG_API
FTC_STATUS WINAPI JTAG_ClearCmdSequence(void)
{
  try {
    FtcLock lock(&apiMutex);

    FTC_STATUS status = library().engine.JTAG_ClearCommandSequence();
    return status;
  } catch (const std::bad_alloc&) { return FTC_INSUFFICIENT_RESOURCES; }
    catch (const std::length_error&) { return FTC_COMMAND_SEQUENCE_BUFFER_FULL; }
    catch (...) { return FTC_IO_ERROR; }
}

extern "C" FTCJTAG_API
FTC_STATUS WINAPI JTAG_AddWriteCmd(BOOL bInstructionTestData, DWORD dwNumBitsToWrite,
                                   PWriteDataByteBuffer pWriteDataBuffer, DWORD dwNumBytesToWrite,
                                   DWORD dwTapControllerState)
{
  try {
    FtcLock lock(&apiMutex);

    FTC_STATUS status = library().engine.JTAG_AddWriteCommand(bInstructionTestData, dwNumBitsToWrite, pWriteDataBuffer,
                                                 dwNumBytesToWrite, dwTapControllerState);
    return status;
  } catch (const std::bad_alloc&) { return FTC_INSUFFICIENT_RESOURCES; }
    catch (const std::length_error&) { return FTC_COMMAND_SEQUENCE_BUFFER_FULL; }
    catch (...) { return FTC_IO_ERROR; }
}

extern "C" FTCJTAG_API
FTC_STATUS WINAPI JTAG_AddReadCmd(BOOL bInstructionTestData, DWORD dwNumBitsToRead, DWORD dwTapControllerState)
{
  try {
    FtcLock lock(&apiMutex);

    FTC_STATUS status = library().engine.JTAG_AddReadCommand(bInstructionTestData, dwNumBitsToRead, dwTapControllerState);
    return status;
  } catch (const std::bad_alloc&) { return FTC_INSUFFICIENT_RESOURCES; }
    catch (const std::length_error&) { return FTC_COMMAND_SEQUENCE_BUFFER_FULL; }
    catch (...) { return FTC_IO_ERROR; }
}

extern "C" FTCJTAG_API
FTC_STATUS WINAPI JTAG_AddWriteReadCmd(BOOL bInstructionTestData, DWORD dwNumBitsToWriteRead,
                                       PWriteDataByteBuffer pWriteDataBuffer, DWORD dwNumBytesToWrite,
                                       DWORD dwTapControllerState)
{
  try {
    FtcLock lock(&apiMutex);

    FTC_STATUS status = library().engine.JTAG_AddWriteReadCommand(bInstructionTestData, dwNumBitsToWriteRead, pWriteDataBuffer,
                                                     dwNumBytesToWrite, dwTapControllerState);
    return status;
  } catch (const std::bad_alloc&) { return FTC_INSUFFICIENT_RESOURCES; }
    catch (const std::length_error&) { return FTC_COMMAND_SEQUENCE_BUFFER_FULL; }
    catch (...) { return FTC_IO_ERROR; }
}

extern "C" FTCJTAG_API
FTC_STATUS WINAPI JTAG_ClearDeviceCmdSequence(FTC_HANDLE ftHandle)
{
  try {
    FtcLock lock(&apiMutex);

    if (!ftc_native_handle(ftHandle)) return FTC_INVALID_HANDLE;
    library().engine.LinuxSelectContext(ftHandle);
    FTC_STATUS status = library().engine.JTAG_ClearDeviceCommandSequence(ftHandle);
    library().engine.LinuxFinishContext(ftHandle, status, false);
    return status;
  } catch (const std::bad_alloc&) { return FTC_INSUFFICIENT_RESOURCES; }
    catch (const std::length_error&) { return FTC_COMMAND_SEQUENCE_BUFFER_FULL; }
    catch (...) { return FTC_IO_ERROR; }
}

extern "C" FTCJTAG_API
FTC_STATUS WINAPI JTAG_AddDeviceWriteCmd(FTC_HANDLE ftHandle, BOOL bInstructionTestData, DWORD dwNumBitsToWrite,
                                         PWriteDataByteBuffer pWriteDataBuffer, DWORD dwNumBytesToWrite,
                                         DWORD dwTapControllerState)
{
  try {
    FtcLock lock(&apiMutex);

    if (!ftc_native_handle(ftHandle)) return FTC_INVALID_HANDLE;
    library().engine.LinuxSelectContext(ftHandle);
    FTC_STATUS status = library().engine.JTAG_AddDeviceWriteCommand(ftHandle, bInstructionTestData, dwNumBitsToWrite,
                                                       pWriteDataBuffer, dwNumBytesToWrite, dwTapControllerState);
    library().engine.LinuxFinishContext(ftHandle, status, false);
    return status;
  } catch (const std::bad_alloc&) { return FTC_INSUFFICIENT_RESOURCES; }
    catch (const std::length_error&) { return FTC_COMMAND_SEQUENCE_BUFFER_FULL; }
    catch (...) { return FTC_IO_ERROR; }
}

extern "C" FTCJTAG_API
FTC_STATUS WINAPI JTAG_AddDeviceReadCmd(FTC_HANDLE ftHandle, BOOL bInstructionTestData, DWORD dwNumBitsToRead, DWORD dwTapControllerState)
{
  try {
    FtcLock lock(&apiMutex);

    if (!ftc_native_handle(ftHandle)) return FTC_INVALID_HANDLE;
    library().engine.LinuxSelectContext(ftHandle);
    FTC_STATUS status = library().engine.JTAG_AddDeviceReadCommand(ftHandle, bInstructionTestData, dwNumBitsToRead, dwTapControllerState);
    library().engine.LinuxFinishContext(ftHandle, status, false);
    return status;
  } catch (const std::bad_alloc&) { return FTC_INSUFFICIENT_RESOURCES; }
    catch (const std::length_error&) { return FTC_COMMAND_SEQUENCE_BUFFER_FULL; }
    catch (...) { return FTC_IO_ERROR; }
}

extern "C" FTCJTAG_API
FTC_STATUS WINAPI JTAG_AddDeviceWriteReadCmd(FTC_HANDLE ftHandle, BOOL bInstructionTestData, DWORD dwNumBitsToWriteRead,
                                             PWriteDataByteBuffer pWriteDataBuffer, DWORD dwNumBytesToWrite,
                                             DWORD dwTapControllerState)
{
  try {
    FtcLock lock(&apiMutex);

    if (!ftc_native_handle(ftHandle)) return FTC_INVALID_HANDLE;
    library().engine.LinuxSelectContext(ftHandle);
    FTC_STATUS status = library().engine.JTAG_AddDeviceWriteReadCommand(ftHandle, bInstructionTestData, dwNumBitsToWriteRead, pWriteDataBuffer,
                                                           dwNumBytesToWrite, dwTapControllerState);
    library().engine.LinuxFinishContext(ftHandle, status, false);
    return status;
  } catch (const std::bad_alloc&) { return FTC_INSUFFICIENT_RESOURCES; }
    catch (const std::length_error&) { return FTC_COMMAND_SEQUENCE_BUFFER_FULL; }
    catch (...) { return FTC_IO_ERROR; }
}

extern "C" FTCJTAG_API
FTC_STATUS WINAPI JTAG_ExecuteCmdSequence(FTC_HANDLE ftHandle, PReadCmdSequenceDataByteBuffer pReadCmdSequenceDataBuffer,
                                          LPDWORD lpdwNumBytesReturned)
{
  try {
    FtcLock lock(&apiMutex);
    if (!lpdwNumBytesReturned) return FTC_NULL_INPUT_OUTPUT_BUFFER_POINTER;
    *lpdwNumBytesReturned = 0;
    if (!ftc_native_handle(ftHandle)) return FTC_INVALID_HANDLE;
    library().engine.LinuxSelectContext(ftHandle);
    FTC_STATUS status = library().engine.JTAG_ExecuteCommandSequence(ftHandle, pReadCmdSequenceDataBuffer, lpdwNumBytesReturned);
    library().engine.LinuxFinishContext(ftHandle, status, false);
    return status;
  } catch (const std::bad_alloc&) { return FTC_INSUFFICIENT_RESOURCES; }
    catch (const std::length_error&) { return FTC_COMMAND_SEQUENCE_BUFFER_FULL; }
    catch (...) { return FTC_IO_ERROR; }
}

extern "C" FTCJTAG_API
FTC_STATUS WINAPI JTAG_GetDllVersion(LPSTR lpDllVersionBuffer, DWORD dwBufferSize)
{
  try {
    FtcLock lock(&apiMutex);

    FTC_STATUS status = library().engine.JTAG_GetDllVersion(lpDllVersionBuffer, dwBufferSize);
    return status;
  } catch (const std::bad_alloc&) { return FTC_INSUFFICIENT_RESOURCES; }
    catch (const std::length_error&) { return FTC_COMMAND_SEQUENCE_BUFFER_FULL; }
    catch (...) { return FTC_IO_ERROR; }
}

extern "C" FTCJTAG_API
FTC_STATUS WINAPI JTAG_GetErrorCodeString(LPSTR lpLanguage, FTC_STATUS StatusCode, LPSTR lpErrorMessageBuffer, DWORD dwBufferSize)
{
  try {
    FtcLock lock(&apiMutex);

    FTC_STATUS status = library().engine.JTAG_GetErrorCodeString(lpLanguage, StatusCode, lpErrorMessageBuffer, dwBufferSize);
    return status;
  } catch (const std::bad_alloc&) { return FTC_INSUFFICIENT_RESOURCES; }
    catch (const std::length_error&) { return FTC_COMMAND_SEQUENCE_BUFFER_FULL; }
    catch (...) { return FTC_IO_ERROR; }
}
