/*++

Copyright (c) 2008  Future Technology Devices International Ltd.

Module Name:

    FT2232h.h

Abstract:

    FT2232H And FT4232H Hi-Speed Dual Type Devices Base Class Declaration/Definition.

Environment:

    kernel & user mode

Revision History:

    07/07/08    kra     Created.
    01/08/08    kra     Removed ftcjtag.h include, modified FTC_GetHiSpeedDeviceNameLocationIDChannel and
                        FTC_GetHiSpeedDeviceType methods, to remove reference to FT2232H_DEVICE_TYPE and
                        FT2232H_DEVICE_TYPE enum values defined in DLL header file.
    15/08/08    kra     Modified FTC_IsDeviceNameLocationIDValid and FTC_InsertDeviceHandle methods to add the type
                        of hi-speed device to OpenedHiSpeedDevices ie array of FTC_HI_SPEED_DEVICE_DATA structures.
                        Add new FTC_IsDeviceHiSpeedType method.
	
--*/

#define WIO_DEFINED

#include "stdafx.h"

#include "FT2232h.h"

BOOL FT2232h::FTC_DeviceInUse(LPSTR lpDeviceName, DWORD dwLocationID)
{
  BOOL bDeviceInUse = FALSE;
  DWORD dwProcessId = 0;
  bool bLocationIDFound = false;
  INT iDeviceCntr = 0;

  if (uiNumOpenedHiSpeedDevices > 0)
  {
    dwProcessId = GetCurrentProcessId();

    for (iDeviceCntr = 0; ((iDeviceCntr < MAX_NUM_DEVICES) && !bLocationIDFound); iDeviceCntr++)
    {
      // Only check device name and location id not the current application
      if (OpenedHiSpeedDevices[iDeviceCntr].dwProcessId != dwProcessId)
      {
        if (strcmp(OpenedHiSpeedDevices[iDeviceCntr].szDeviceName, lpDeviceName) == 0)
        {
          if (OpenedHiSpeedDevices[iDeviceCntr].dwLocationID == dwLocationID)
            bLocationIDFound = true;
        }
      }
    }

    if (bLocationIDFound)
      bDeviceInUse = TRUE;
  }

  return bDeviceInUse;
}

BOOL FT2232h::FTC_DeviceOpened(LPSTR lpDeviceName, DWORD dwLocationID, FTC_HANDLE *pftHandle)
{
  BOOL bDeviceOpen = FALSE;
  DWORD dwProcessId = 0;
  bool bLocationIDFound = false;
  INT iDeviceCntr = 0;

  if (uiNumOpenedHiSpeedDevices > 0)
  {
    dwProcessId = GetCurrentProcessId();

    for (iDeviceCntr = 0; ((iDeviceCntr < MAX_NUM_DEVICES) && !bLocationIDFound); iDeviceCntr++)
    {
      if (OpenedHiSpeedDevices[iDeviceCntr].dwProcessId == dwProcessId)
      {
        if (strcmp(OpenedHiSpeedDevices[iDeviceCntr].szDeviceName, lpDeviceName) == 0)
        {
          if (OpenedHiSpeedDevices[iDeviceCntr].dwLocationID == dwLocationID)
          {
            // Device has already been opened by this application, so just return the handle to the device
            *pftHandle = OpenedHiSpeedDevices[iDeviceCntr].hDevice;
            bLocationIDFound = true;
          }
        }
      }
    }

    if (bLocationIDFound)
      bDeviceOpen = TRUE;
  }

  return bDeviceOpen;
}

FTC_STATUS FT2232h::FTC_IsDeviceNameLocationIDValid(LPSTR lpDeviceName, DWORD dwLocationID, LPDWORD lpdwDeviceType)
{
  FTC_STATUS Status = FTC_SUCCESS;
  DWORD dwNumHiSpeedDevices = 0;
  HiSpeedDeviceIndexes HiSpeedIndexes;
  DWORD dwFlags = 0;
  DWORD dwProductVendorID = 0;
  DWORD dwLocID = 0;
  SerialNumber szSerialNumber;
  char szDeviceNameBuffer[DEVICE_STRING_BUFF_SIZE + 1];
  FT_HANDLE ftHandle;
  bool bDeviceNameFound = false;
  bool bLocationIDFound = false;
  DWORD dwDeviceIndex = 0;

  // Get the number of hi-speed devices connected to the system
  if ((Status = FTC_GetNumHiSpeedDevices(&dwNumHiSpeedDevices, &HiSpeedIndexes)) == FTC_SUCCESS)
  {
    if (dwNumHiSpeedDevices > 0)
    {
      do
      {
        bDeviceNameFound = false;

        // If the FT_GetDeviceInfoDetail function returns a location id of 0 then this device is already open
        Status = ftc_device_detail(HiSpeedIndexes[dwDeviceIndex], &dwFlags, lpdwDeviceType, &dwProductVendorID,
                                        &dwLocID, szSerialNumber, szDeviceNameBuffer, &ftHandle);

        if (Status == FTC_SUCCESS)
        {
          if (strcmp(szDeviceNameBuffer, lpDeviceName) == 0)
          {
            bDeviceNameFound = true;

            if (dwLocID == dwLocationID)
              bLocationIDFound = true;
          }
        }
        dwDeviceIndex++;
      }
      while ((dwDeviceIndex < dwNumHiSpeedDevices) && (Status == FTC_SUCCESS) && (bDeviceNameFound == false));

      if (bDeviceNameFound == true)
      {
        if (dwLocID == 0) {
          Status = FTC_DEVICE_IN_USE;
        }
        else 
        {
          if (bLocationIDFound == false)
            Status = FTC_INVALID_LOCATION_ID;
        }
      }
      else
        Status = FTC_INVALID_DEVICE_NAME;
    }
    else
      Status = FTC_DEVICE_NOT_FOUND;
  }

  return Status;
}

FTC_STATUS FT2232h::FTC_IsDeviceHiSpeedType(FT_DEVICE_LIST_INFO_NODE devInfo, LPBOOL lpbHiSpeedDeviceType)
{
  FTC_STATUS Status = FTC_SUCCESS;
  LPSTR pszStringSearch;

  *lpbHiSpeedDeviceType = FALSE;

  // The MPSSE hi-speed controller on both the FT2232H and FT4232H hi-speed dual devices, is available
  // through channel A and channel B
  if ((devInfo.Type == FT_DEVICE_2232H) || (devInfo.Type == FT_DEVICE_4232H))
  {
    // Search for the first occurrence of the channel string ie ' A' or ' B'. The Description field contains the device name
    if (((pszStringSearch = strstr(strupr(devInfo.Description), DEVICE_NAME_CHANNEL_A)) != NULL) ||
        ((pszStringSearch = strstr(strupr(devInfo.Description), DEVICE_NAME_CHANNEL_B)) != NULL))
    {
      // Ensure the last two characters of the device name is ' A' ie channel A or ' B' ie channel B
      if (strlen(pszStringSearch) == 2)
        *lpbHiSpeedDeviceType = TRUE; 
    }
  }

  return Status;
}

void FT2232h::FTC_InsertDeviceHandle(LPSTR lpDeviceName, DWORD dwLocationID, LPSTR lpChannel, DWORD dwDeviceType, FTC_HANDLE ftHandle)
{
  DWORD dwProcessId = 0;
  INT iDeviceCntr = 0;
  bool bDeviceftHandleInserted = false;

  if (uiNumOpenedHiSpeedDevices < MAX_NUM_DEVICES)
  {
    dwProcessId = GetCurrentProcessId();

    for (iDeviceCntr = 0; ((iDeviceCntr < MAX_NUM_DEVICES) && !bDeviceftHandleInserted); iDeviceCntr++)
    {
      if (OpenedHiSpeedDevices[iDeviceCntr].dwProcessId == 0)
      {
        OpenedHiSpeedDevices[iDeviceCntr].dwProcessId = dwProcessId;
        strcpy_s(OpenedHiSpeedDevices[iDeviceCntr].szDeviceName, lpDeviceName);
        OpenedHiSpeedDevices[iDeviceCntr].dwLocationID = dwLocationID;
        strcpy_s(OpenedHiSpeedDevices[iDeviceCntr].szChannel, lpChannel);
        OpenedHiSpeedDevices[iDeviceCntr].bDivideByFiveClockingState = TRUE;
        OpenedHiSpeedDevices[iDeviceCntr].dwDeviceType = dwDeviceType;
        OpenedHiSpeedDevices[iDeviceCntr].hDevice = ftHandle;

        uiNumOpenedHiSpeedDevices = uiNumOpenedHiSpeedDevices + 1;

        bDeviceftHandleInserted = true;
      }
    }
  }
}

void FT2232h::FTC_SetDeviceDivideByFiveState(FTC_HANDLE ftHandle, BOOL bDivideByFiveClockingState)
{
  DWORD dwProcessId = 0;
  INT iDeviceCntr = 0;
  BOOL bDevicempHandleFound = FALSE;

  if (uiNumOpenedHiSpeedDevices > 0)
  {
    dwProcessId = GetCurrentProcessId();

    for (iDeviceCntr = 0; ((iDeviceCntr < MAX_NUM_DEVICES) && !bDevicempHandleFound); iDeviceCntr++)
    {
      if (OpenedHiSpeedDevices[iDeviceCntr].dwProcessId == dwProcessId)
      {
        if (OpenedHiSpeedDevices[iDeviceCntr].hDevice == ftHandle)
        {
          bDevicempHandleFound = TRUE;

          OpenedHiSpeedDevices[iDeviceCntr].bDivideByFiveClockingState = bDivideByFiveClockingState;
        }
      }
    }
  }
}

BOOL FT2232h::FTC_GetDeviceDivideByFiveState(FTC_HANDLE ftHandle)
{
  BOOL bDivideByFiveClockingState = FALSE;
  DWORD dwProcessId = 0;
  INT iDeviceCntr = 0;
  BOOL bDevicempHandleFound = FALSE;

  if (uiNumOpenedHiSpeedDevices > 0)
  {
    dwProcessId = GetCurrentProcessId();

    for (iDeviceCntr = 0; ((iDeviceCntr < MAX_NUM_DEVICES) && !bDevicempHandleFound); iDeviceCntr++)
    {
      if (OpenedHiSpeedDevices[iDeviceCntr].dwProcessId == dwProcessId)
      {
        if (OpenedHiSpeedDevices[iDeviceCntr].hDevice == ftHandle)
        {
          bDevicempHandleFound = TRUE;

          bDivideByFiveClockingState = OpenedHiSpeedDevices[iDeviceCntr].bDivideByFiveClockingState;
        }
      }
    }
  }

  return bDivideByFiveClockingState;
}

FT2232h::FT2232h(void)
{
  INT iDeviceCntr = 0;

  uiNumOpenedHiSpeedDevices = 0;

  for (iDeviceCntr = 0; (iDeviceCntr < MAX_NUM_DEVICES); iDeviceCntr++)
    OpenedHiSpeedDevices[iDeviceCntr].dwProcessId = 0;

  dwNumBytesToSend = 0;
}

FT2232h::~FT2232h(void)
{

}

FTC_STATUS FT2232h::FTC_GetNumHiSpeedDevices(LPDWORD lpdwNumHiSpeedDevices, HiSpeedDeviceIndexes *HiSpeedIndexes)
{
return ftc_enumerate(true, lpdwNumHiSpeedDevices, *HiSpeedIndexes);
}

FTC_STATUS FT2232h::FTC_GetHiSpeedDeviceNameLocationIDChannel(DWORD dwDeviceIndex, LPSTR lpDeviceName, DWORD dwDeviceNameBufferSize, LPDWORD lpdwLocationID, LPSTR lpChannel, DWORD dwChannelBufferSize, LPDWORD lpdwDeviceType)
{
return ftc_name(true, dwDeviceIndex, lpDeviceName, dwDeviceNameBufferSize, lpdwLocationID, lpChannel, dwChannelBufferSize, lpdwDeviceType);
}

FTC_STATUS FT2232h::FTC_OpenSpecifiedHiSpeedDevice(LPSTR lpDeviceName, DWORD dwLocationID, LPSTR lpChannel, FTC_HANDLE *pftHandle)
{
*pftHandle = 0;
  if (!lpDeviceName) return FTC_NULL_DEVICE_NAME_BUFFER_POINTER;
  if (strlen(lpDeviceName) >= MAX_NUM_DEVICE_NAME_CHARS) return FTC_INVALID_DEVICE_NAME;

  if (!lpChannel) return FTC_NULL_CHANNEL_BUFFER_POINTER;
  char channel[2] = {static_cast<char>(std::toupper(static_cast<unsigned char>(lpChannel[0]))), 0};
  if (!lpChannel[0] || lpChannel[1] || (channel[0] != 'A' && channel[0] != 'B')) return FTC_INVALID_CHANNEL;

  if (FTC_DeviceOpened(lpDeviceName, dwLocationID, pftHandle)) {
    for (const auto& device : OpenedHiSpeedDevices)
      if (device.dwProcessId == GetCurrentProcessId() && device.hDevice == *pftHandle && strcmp(device.szChannel,channel)) { *pftHandle=0; return FTC_INVALID_CHANNEL; }
    return FTC_SUCCESS;
  }
  if (uiNumOpenedHiSpeedDevices >= MAX_NUM_DEVICES) return FTC_INSUFFICIENT_RESOURCES;
  FT_HANDLE native = nullptr;
  DWORD type = 0;
  FTC_STATUS status = ftc_open_selected(lpDeviceName, dwLocationID, channel, true, &native, &type);
  if (status) return status;
  *pftHandle = ftc_register_handle(native);
  if (!*pftHandle) { FT_Close(native); return FTC_INSUFFICIENT_RESOURCES; }
  FTC_InsertDeviceHandle(lpDeviceName, dwLocationID, channel, type, *pftHandle);
  return FTC_SUCCESS;
}

FTC_STATUS FT2232h::FTC_GetHiSpeedDeviceType(FTC_HANDLE ftHandle, LPBOOL lpbHiSpeedFT2232HTDeviceType)
{
  FTC_STATUS Status = FTC_SUCCESS;
  BOOL bHiSpeedTypeDevice = FALSE;

  if ((Status = FTC_IsHiSpeedDeviceHandleValid( ftHandle)) == FTC_SUCCESS)
  {
    if ((Status = FTC_IsDeviceHiSpeedType(ftHandle, &bHiSpeedTypeDevice)) == FTC_SUCCESS)
    {
      // Is the device a hi-speed device ie a FT2232H or FT4232H hi-speed device
      if (bHiSpeedTypeDevice == TRUE)
        Status = FTC_IsDeviceHiSpeedFT2232HType(ftHandle, lpbHiSpeedFT2232HTDeviceType);
      else
        Status = FTC_INVALID_HANDLE;
    }
  }
 
  return Status;
}

FTC_STATUS FT2232h::FTC_CloseDevice(FTC_HANDLE ftHandle)
{
  FTC_STATUS Status = FTC_SUCCESS;

  if ((Status = FTC_IsHiSpeedDeviceHandleValid(ftHandle)) == FTC_SUCCESS)
  {
    Status = ftc_close_handle(ftHandle);

    if (Status == FTC_SUCCESS) FTC_RemoveHiSpeedDeviceHandle(ftHandle);
  }

  if (Status == FTC_INVALID_HANDLE) {
    Status = FT2232c::FTC_CloseDevice(ftHandle);
  }

  return Status;
}

FTC_STATUS FT2232h::FTC_IsDeviceHandleValid(FTC_HANDLE ftHandle)
{
  FTC_STATUS Status = FTC_SUCCESS;

  if ((Status = FTC_IsHiSpeedDeviceHandleValid(ftHandle)) == FTC_INVALID_HANDLE)
  {
    Status = FT2232c::FTC_IsDeviceHandleValid(ftHandle);
  }

  return Status;
}

FTC_STATUS FT2232h::FTC_IsHiSpeedDeviceHandleValid(FTC_HANDLE ftHandle)
{
  FTC_STATUS Status = FTC_SUCCESS;
  DWORD dwProcessId = 0;
  INT iDeviceCntr = 0;
  bool bDevicempHandleFound = false;

  if ((uiNumOpenedHiSpeedDevices > 0) && (ftHandle > 0))
  {
    dwProcessId = GetCurrentProcessId();

    for (iDeviceCntr = 0; ((iDeviceCntr < MAX_NUM_DEVICES) && !bDevicempHandleFound); iDeviceCntr++)
    {
      if (OpenedHiSpeedDevices[iDeviceCntr].dwProcessId == dwProcessId)
      {
        if (OpenedHiSpeedDevices[iDeviceCntr].hDevice == ftHandle)
          bDevicempHandleFound = true;
      }
    }

    if (!bDevicempHandleFound)
      Status = FTC_INVALID_HANDLE;
  }
  else
    Status = FTC_INVALID_HANDLE;

  return Status;
}

void FT2232h::FTC_RemoveHiSpeedDeviceHandle(FTC_HANDLE ftHandle)
{
  DWORD dwProcessId = 0;
  INT iDeviceCntr = 0;
  bool bDevicempHandleFound = false;

  if (uiNumOpenedHiSpeedDevices > 0)
  {
    dwProcessId = GetCurrentProcessId();

    for (iDeviceCntr = 0; ((iDeviceCntr < MAX_NUM_DEVICES) && !bDevicempHandleFound); iDeviceCntr++)
    {
      if (OpenedHiSpeedDevices[iDeviceCntr].dwProcessId == dwProcessId)
      {
        if (OpenedHiSpeedDevices[iDeviceCntr].hDevice == ftHandle)
        {
          OpenedHiSpeedDevices[iDeviceCntr].dwProcessId = 0;
          strcpy(OpenedHiSpeedDevices[iDeviceCntr].szDeviceName, "");
          OpenedHiSpeedDevices[iDeviceCntr].dwLocationID = 0;
          OpenedHiSpeedDevices[iDeviceCntr].hDevice = 0;

          uiNumOpenedHiSpeedDevices = uiNumOpenedHiSpeedDevices - 1;

          bDevicempHandleFound = true;
        }
      }
    }
  }
}

FTC_STATUS FT2232h::FTC_TurnOnDivideByFiveClockingHiSpeedDevice(FTC_HANDLE ftHandle)
{
FTC_STATUS status = FTC_IsHiSpeedDeviceHandleValid(ftHandle);
  if (status) return status;
  FTC_AddByteToOutputBuffer(TURN_ON_DIVIDE_BY_FIVE_CLOCKING_CMD, TRUE);
  status = FTC_SendBytesToDevice(ftHandle);
  if (!status) FTC_SetDeviceDivideByFiveState(ftHandle, TRUE);
  return status;
}

FTC_STATUS FT2232h::FTC_TurnOffDivideByFiveClockingHiSpeedDevice(FTC_HANDLE ftHandle)
{
FTC_STATUS status = FTC_IsHiSpeedDeviceHandleValid(ftHandle);
  if (status) return status;
  FTC_AddByteToOutputBuffer(TURN_OFF_DIVIDE_BY_FIVE_CLOCKING_CMD, TRUE);
  status = FTC_SendBytesToDevice(ftHandle);
  if (!status) FTC_SetDeviceDivideByFiveState(ftHandle, FALSE);
  return status;
}

FTC_STATUS FT2232h::FTC_TurnOnAdaptiveClockingHiSpeedDevice(FTC_HANDLE ftHandle)
{
  FTC_AddByteToOutputBuffer(TURN_ON_ADAPTIVE_CLOCKING_CMD, TRUE);

  return FTC_SendBytesToDevice(ftHandle);
}

FTC_STATUS FT2232h::FTC_TurnOffAdaptiveClockingHiSpeedDevice(FTC_HANDLE ftHandle)
{
  FTC_AddByteToOutputBuffer(TURN_OFF_ADAPTIVE_CLOCKING_CMD, TRUE);

  return FTC_SendBytesToDevice(ftHandle);
}

FTC_STATUS FT2232h::FTC_TurnOnThreePhaseDataClockingHiSpeedDevice(FTC_HANDLE ftHandle)
{
  FTC_AddByteToOutputBuffer(TURN_ON_THREE_PHASE_DATA_CLOCKING_CMD, TRUE);

  return FTC_SendBytesToDevice(ftHandle);
}

FTC_STATUS FT2232h::FTC_TurnOffThreePhaseDataClockingHiSpeedDevice(FTC_HANDLE ftHandle)
{
  FTC_AddByteToOutputBuffer(TURN_OFF_THREE_PHASE_DATA_CLOCKING_CMD, TRUE);

  return FTC_SendBytesToDevice(ftHandle);
}

FTC_STATUS FT2232h::FTC_SetDeviceLatencyTimer(FTC_HANDLE ftHandle, BYTE LatencyTimermSec)
{
FTC_STATUS status = FTC_IsDeviceHandleValid(ftHandle);
  if (status) return status;
  if (LatencyTimermSec < MIN_LATENCY_TIMER_VALUE) return FTC_INVALID_TIMER_VALUE;
  return FT2232c::FTC_SetDeviceLatencyTimer(ftHandle, LatencyTimermSec);
}

void FT2232h::FTC_GetHiSpeedDeviceClockFrequencyValues(FTC_HANDLE ftHandle, DWORD dwClockFrequencyValue, LPDWORD lpdwClockFrequencyHz)
{
  if (FTC_GetDeviceDivideByFiveState(ftHandle) == FALSE)
    // the state of the clock divide by five is turned off(FALSE)
    *lpdwClockFrequencyHz = (BASE_CLOCK_FREQUENCY_60_MHZ / ((1 + dwClockFrequencyValue) * 2));
  else
    // the state of the clock divide by five is turned on(TRUE)
    *lpdwClockFrequencyHz = (BASE_CLOCK_FREQUENCY_12_MHZ / ((1 + dwClockFrequencyValue) * 2));
}

void FT2232h::FTC_GetHiSpeedDeviceClockFrequencyValues(DWORD dwClockFrequencyValue, LPDWORD lpdwClockFrequencyHz)
{
  *lpdwClockFrequencyHz = (BASE_CLOCK_FREQUENCY_60_MHZ / ((1 + dwClockFrequencyValue) * 2));
}

FTC_STATUS FT2232h::FTC_IsDeviceHiSpeedType(FTC_HANDLE ftHandle, LPBOOL lpbHiSpeedDeviceType)
{
  FTC_STATUS Status = FTC_SUCCESS;
  FT_DEVICE dwDeviceType = FT_DEVICE_UNKNOWN;
  DWORD dwDeviceID = 0;
  SerialNumber szSerialNumber;
  char szDeviceNameBuffer[DEVICE_STRING_BUFF_SIZE + 1];
  PVOID pvDummy = NULL;

  *lpbHiSpeedDeviceType = FALSE;

  if ((Status = FT_GetDeviceInfo(ftc_native_handle(ftHandle), &dwDeviceType, &dwDeviceID, szSerialNumber, szDeviceNameBuffer, pvDummy)) == FTC_SUCCESS)
  {
    if ((dwDeviceType == FT_DEVICE_2232H) || (dwDeviceType == FT_DEVICE_4232H))
    {
      *lpbHiSpeedDeviceType = TRUE;
    }
  }

  return Status;
}

FTC_STATUS FT2232h::FTC_IsDeviceHiSpeedFT2232HType(FTC_HANDLE ftHandle, LPBOOL lpbHiSpeedFT2232HTDeviceype)
{
  FTC_STATUS Status = FTC_SUCCESS;
  FT_DEVICE dwDeviceType = FT_DEVICE_UNKNOWN;
  DWORD dwDeviceID = 0;
  SerialNumber szSerialNumber;
  char szDeviceNameBuffer[DEVICE_STRING_BUFF_SIZE + 1];
  PVOID pvDummy = NULL;

  *lpbHiSpeedFT2232HTDeviceype = FALSE;

  if ((Status = FT_GetDeviceInfo(ftc_native_handle(ftHandle), &dwDeviceType, &dwDeviceID, szSerialNumber, szDeviceNameBuffer, pvDummy)) == FTC_SUCCESS)
  {
    if (dwDeviceType == FT_DEVICE_2232H)
    {
      *lpbHiSpeedFT2232HTDeviceype = TRUE;
    }
  }

  return Status;
}

BOOL FT2232h::FTC_IsDeviceHiSpeedType(FTC_HANDLE ftHandle)
{
  BOOL bHiSpeedDeviceType = FALSE;
  DWORD dwDeviceType = 0;
  DWORD dwProcessId = 0;
  INT iDeviceCntr = 0;
  BOOL bDevicempHandleFound = FALSE;

  if (uiNumOpenedHiSpeedDevices > 0)
  {
    dwProcessId = GetCurrentProcessId();

    for (iDeviceCntr = 0; ((iDeviceCntr < MAX_NUM_DEVICES) && !bDevicempHandleFound); iDeviceCntr++)
    {
      if (OpenedHiSpeedDevices[iDeviceCntr].dwProcessId == dwProcessId)
      {
        if (OpenedHiSpeedDevices[iDeviceCntr].hDevice == ftHandle)
        {
          bDevicempHandleFound = TRUE;

          dwDeviceType = OpenedHiSpeedDevices[iDeviceCntr].dwDeviceType;

          if ((dwDeviceType == FT_DEVICE_2232H) || (dwDeviceType == FT_DEVICE_4232H))
          {
            bHiSpeedDeviceType = TRUE;
          }
        }
      }
    }
  }

  return bHiSpeedDeviceType;
}
