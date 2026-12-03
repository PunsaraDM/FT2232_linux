#!/usr/bin/env python3
"""Final reviewed fixes. Execute after the other two conversion scripts."""
from pathlib import Path
import re
root=Path(__file__).resolve().parents[1]
src=root/'src'
def body(s,name,text):
    m=re.search(r'\b'+re.escape(name)+r'\([^;]*?\)\s*\{',s)
    assert m,name
    a=m.end();b=a;depth=1
    while depth:
        depth+=(s[b]=='{')-(s[b]=='}');b+=1
    return s[:a]+'\n'+text.strip()+'\n'+s[b-1:]

p=src/'FT2232c.cpp';s=p.read_text()
s=s.replace('      FTC_ReadBytesFromDevice(ftHandle, &InputBuffer, std::min<DWORD>(dwNumBytesDeviceInputBuffer, INPUT_BUFFER_SIZE), &dwNumBytesRead);', '      Status = FTC_ReadBytesFromDevice(ftHandle, &InputBuffer, std::min<DWORD>(dwNumBytesDeviceInputBuffer, INPUT_BUFFER_SIZE), &dwNumBytesRead);\n    if (Status) return Status;')
s=body(s,'FT2232c::FTC_SetDeviceLoopbackState','''
  FTC_AddByteToOutputBuffer(bLoopbackState ? TURN_ON_LOOPBACK_CMD : TURN_OFF_LOOPBACK_CMD, true);
  return FTC_SendBytesToDevice(ftHandle);
''')
s=body(s,'FT2232c::FTC_ReadBytesFromDevice','''
  if (dwNumBytesToRead > INPUT_BUFFER_SIZE) return FTC_IO_ERROR;
  return FT_Read(ftc_native_handle(ftHandle), *InputBuffer, dwNumBytesToRead, lpdwNumBytesRead);
''')
p.write_text(s)
# Remove the obsolete helper after moving clock-mode initialization after MPSSE enable.
p=src/'FT2232h.cpp';s=p.read_text()
s=re.sub(r'FTC_STATUS FT2232h::FTC_InitHiSpeedDevice\(FTC_HANDLE ftHandle\)\s*\{[^}]*\}\s*','',s)
p.write_text(s)
p=src/'FT2232h.h';s=p.read_text();s=s.replace('  FTC_STATUS FTC_InitHiSpeedDevice(FTC_HANDLE ftHandle);\n','');p.write_text(s)
p=src/'FT2232hMpsseJtag.cpp';s=p.read_text()
s=s.replace('''    if ((Status = FTC_InitHiSpeedDevice(ftHandle)) == FTC_SUCCESS)
    {
      Status = InitDevice(ftHandle, dwClockDivisor);
    }''','''    Status = InitDevice(ftHandle, dwClockDivisor);''')
p.write_text(s)
p=src/'FT2232h.cpp';s=p.read_text()
s=s.replace('  if (FTC_DeviceOpened(lpDeviceName, dwLocationID, pftHandle)) return FTC_SUCCESS;', '''  if (FTC_DeviceOpened(lpDeviceName, dwLocationID, pftHandle)) {
    for (const auto& device : OpenedHiSpeedDevices)
      if (device.dwProcessId == GetCurrentProcessId() && device.hDevice == *pftHandle && strcmp(device.szChannel,channel)) { *pftHandle=0; return FTC_INVALID_CHANNEL; }
    return FTC_SUCCESS;
  }''')
s=s.replace('return FTC_SUCCESS; // mode commands', '(void)ftHandle;\n  return FTC_SUCCESS; // mode commands')
# Avoid enum pointer aliasing at the D2XX ABI boundary.
for name in ['FTC_IsDeviceHiSpeedType','FTC_IsDeviceHiSpeedFT2232HType']:
    pattern=r'FTC_STATUS FT2232h::'+name+r'\(FTC_HANDLE ftHandle,'
    m=re.search(pattern,s);assert m
    end=s.index('\n}',m.start());part=s[m.start():end]
    part=part.replace('DWORD dwDeviceType = 0;', 'FT_DEVICE dwDeviceType = FT_DEVICE_UNKNOWN;')
    part=part.replace('reinterpret_cast<FT_DEVICE *>(&dwDeviceType)', '&dwDeviceType')
    s=s[:m.start()]+part+s[end:]
p.write_text(s)

p=src/'FT2232hMpsseJtag.h';s=p.read_text()
s=re.sub(r'typedef PReadCommandSequenceData ReadCommandsSequenceData\[1\];\s*typedef ReadCommandsSequenceData \*PReadCommandsSequenceData;', 'typedef PReadCommandSequenceData *PReadCommandsSequenceData;', s)
p.write_text(s)
p=src/'FT2232hMpsseJtag.cpp';s=p.read_text()
for name in ['pReadCommandsSequenceDataBuffer','pSourceBuffer','pDestinationBuffer','data.pReadCommandsSequenceDataBuffer']:
    s=s.replace('(*'+name+')[',name+'[')
# Remove tautologies and obsolete unused locals; keep warnings enabled.
s=s.replace('(dwClockDivisor >= MIN_CLOCK_DIVISOR) && ', '')
s=s.replace('(StatusCode >= FTC_SUCCESS) && ', '')
s=s.replace('sprintf(szErrorMsg, "%s%d", EN_New_Errors[FTC_INVALID_STATUS_CODE - FTC_FAILED_TO_COMPLETE_COMMAND], StatusCode);', 'snprintf(szErrorMsg, sizeof szErrorMsg, "Unknown status code = %u", StatusCode);')
for name in ['AddWriteCommandDataToOutPutBuffer','AddWriteReadCommandDataToOutPutBuffer']:
    start=s.index('FT2232hMpsseJtag::'+name+'(');a=s.index('{',start)
    s=s[:a+1]+'\n  (void)dwNumBytesToWrite;'+s[a+1:]
for name,var in [('GetDataFromExternalDevice','dwNumBytesDeviceInputBuffer'),('GenerateTCKClockPulses','dwDataBufferIndex'),('JTAG_AddWriteCommand','dwNumCommandDataBytes'),('JTAG_AddReadCommand','dwNumTmsClocks'),('JTAG_AddWriteReadCommand','dwNumCommandDataBytes'),('JTAG_AddWriteReadCommand','dwNumTmsClocks')]:
    start=s.index('FT2232hMpsseJtag::'+name+'(');end=s.index('\n}',start)
    part=s[start:end].replace('  DWORD '+var+' = 0;\n','',1);s=s[:start]+part+s[end:]
s=s.replace('  switch (CurrentJtagState)\n  {','  switch (CurrentJtagState)\n  {\n    case Undefined: break;',1)
s=s.replace('      dwNumReadBytesProcessed = (dwNumReadBytesProcessed + dwNumReadDataBytes);', '''      dwNumReadBytesProcessed = (dwNumReadBytesProcessed + dwNumReadDataBytes);
      if (dwNumReadBytesProcessed > dwNumBytesRead) throw std::length_error("sequence read bounds");''')
s=body(s,'FT2232hMpsseJtag::GetGeneralPurposeLowerInputOutputPins','''
  BYTE value=0; DWORD received=0;
  AddByteToOutputBuffer(GET_LOW_BYTE_DATA_BITS_CMD, true);
  AddByteToOutputBuffer(SEND_ANSWER_BACK_IMMEDIATELY_CMD, false);
  FTC_STATUS status=FTC_SendBytesToDevice(ftHandle);
  if (!status) status=ftc_read_exact(ftc_native_handle(ftHandle), &value, 1, &received);
  if (!status) { memset(pLowPinsInputData,0,sizeof *pLowPinsInputData); GetGeneralPurposeInputOutputPinsInputStates(value>>4,pLowPinsInputData); }
  return status;
''')
for high in [False,True]:
    name='GetHiSpeedDeviceGeneralPurposeInputOutputPins' if high else 'GetGeneralPurposeInputOutputPins'
    decode='GetHiSpeedDeviceGeneralPurposeInputOutputPinsInputStates' if high else 'GetGeneralPurposeInputOutputPinsInputStates'
    s=body(s,'FT2232hMpsseJtag::'+name,'''
  Sleep(5);
  FTC_STATUS status=FTC_SUCCESS;
  if (bControlLowInputOutputPins) status=GetGeneralPurposeLowerInputOutputPins(ftHandle,pLowPinsInputData);
  if (status || !bControlHighInputOutputPins) return status;
  BOOL is2232=FALSE;
  status=FTC_IsDeviceHiSpeedFT2232HType(ftHandle,&is2232);
  if (status) return status;
  memset(pHighPinsInputData,0,sizeof *pHighPinsInputData);
  if (!is2232) return FTC_SUCCESS; // FT4232H has no high-byte MPSSE GPIO
  BYTE value=0; DWORD received=0;
  AddByteToOutputBuffer(GET_HIGH_BYTE_DATA_BITS_CMD,true);
  AddByteToOutputBuffer(SEND_ANSWER_BACK_IMMEDIATELY_CMD,false);
  status=FTC_SendBytesToDevice(ftHandle);
  if (!status) status=ftc_read_exact(ftc_native_handle(ftHandle),&value,1,&received);
  if (!status) '''+decode+'''(value,pHighPinsInputData);
  return status;
''')
s=body(s,'FT2232hMpsseJtag::GenerateClockPulsesHiSpeedDevice','''
  FTC_ClearOutputBuffer();
  DWORD remaining=dwNumClockPulses;
  do {
    DWORD block=std::min<DWORD>(remaining,bPulseClockTimesEightFactor ? 65536 : 8);
    BYTE cmd=bPulseClockTimesEightFactor ? CLK_FOR_TIMES_EIGHT_CLOCKS_NO_DATA_BYTES_CMD : CLK_FOR_NUM_CLOCKS_NO_DATA_BYTES_CMD;
    if (bControlLowInputOutputPin) cmd=bStopClockPulsesState ? CLK_FOR_TIMES_EIGHT_CLOCKS_GPIOL2_HIGH_NO_DATA_BYTES_CMD : CLK_FOR_TIMES_EIGHT_CLOCKS_GPIOL2_LOW_NO_DATA_BYTES_CMD;
    AddByteToOutputBuffer(cmd,true);
    AddByteToOutputBuffer((block-1)&0xff,false);
    if (bPulseClockTimesEightFactor || bControlLowInputOutputPin) AddByteToOutputBuffer(((block-1)>>8)&0xff,false);
    FTC_STATUS status=FTC_SendBytesToDevice(ftHandle);
    if (status) return status;
    remaining-=block;
  } while (remaining);
  return FTC_SUCCESS;
''')
# Clear queued commands invalidates only predicted TAP state; the next scan emits a reset.
start=s.index('void FT2232hMpsseJtag::ClearDeviceCommandSequenceData(');a=s.index('{',start)
s=s[:a+1]+'\n  CurrentJtagState = Undefined;'+s[a+1:]
for method,args in [('JTAG_ClearCommandSequence',None),('JTAG_AddWriteCommand','bInstructionTestData, dwNumBitsToWrite, pWriteDataBuffer, dwNumBytesToWrite, dwTapControllerState'),('JTAG_AddReadCommand','bInstructionTestData, dwNumBitsToRead, dwTapControllerState'),('JTAG_AddWriteReadCommand','bInstructionTestData, dwNumBitsToWriteRead, pWriteDataBuffer, dwNumBytesToWrite, dwTapControllerState')]:
    target=method.replace('JTAG_','').replace('Command','Command')
    target={'JTAG_AddWriteCommand':'AddDeviceWriteCommand','JTAG_AddReadCommand':'AddDeviceReadCommand','JTAG_AddWriteReadCommand':'AddDeviceWriteReadCommand'}.get(method)
    s=body(s,'FT2232hMpsseJtag::'+method,'''
  FtcLock methodLock(&threadAccess);
  if (!dwNumOpenedDevices) return FTC_DEVICE_NOT_OPENED;
  if (dwNumOpenedDevices != 1) return FTC_TOO_MANY_DEVICES;
  FTC_HANDLE handle=0;
  for (const auto& d : OpenedDevicesCommandsSequenceData) if (d.hDevice) handle=d.hDevice;
  LinuxSelectContext(handle);
'''+('  ClearDeviceCommandSequenceData(handle); return FTC_SUCCESS;' if args is None else '  return '+target+'(handle, '+args+');'))
p.write_text(s)
# Successful reads and write-only sequences return a deterministic byte count.
p=src/'FTCJTAG.cpp';s=p.read_text();s=s.replace('    if (!lpdwNumBytesReturned) return FTC_NULL_INPUT_OUTPUT_BUFFER_POINTER;', '    if (!lpdwNumBytesReturned) return FTC_NULL_INPUT_OUTPUT_BUFFER_POINTER;\n    *lpdwNumBytesReturned = 0;')
p.write_text(s)
# The legacy FT2232C also exposes high-byte GPIOs.
p=src/'FT2232hMpsseJtag.cpp';s=p.read_text()
start=s.index('FTC_STATUS FT2232hMpsseJtag::GetGeneralPurposeInputOutputPins(');end=s.index('\n}',start)
part=s[start:end].replace('  if (!is2232) return FTC_SUCCESS;', '  BOOL isHigh=FALSE;\n  status=FTC_IsDeviceHiSpeedType(ftHandle,&isHigh);\n  if (status) return status;\n  if (isHigh && !is2232) return FTC_SUCCESS;')
s=s[:start]+part+s[end:];p.write_text(s)
