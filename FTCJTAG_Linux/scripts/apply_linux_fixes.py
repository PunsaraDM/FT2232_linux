#!/usr/bin/env python3
"""Auditable semantic changes layered on port_upstream.py; see PORTING_REPORT.md."""
from pathlib import Path
import re
root = Path(__file__).resolve().parents[1]
src = root / 'src'

def body(s, name, text):
    m = re.search(r'\b' + re.escape(name) + r'\([^;]*?\)\s*\{', s)
    if not m: raise ValueError(name)
    start = m.end(); end = start; depth = 1
    while depth:
        if s[end] == '{': depth += 1
        elif s[end] == '}': depth -= 1
        end += 1
    return s[:start] + '\n' + text.strip() + '\n' + s[end-1:]

for cls, high in [('FT2232c', False), ('FT2232h', True)]:
    p = src / (cls + '.cpp'); s = p.read_text()
    if high:
        s = body(s, 'FT2232h::FTC_GetNumHiSpeedDevices', 'return ftc_enumerate(true, lpdwNumHiSpeedDevices, *HiSpeedIndexes);')
        s = body(s, 'FT2232h::FTC_GetHiSpeedDeviceNameLocationIDChannel', 'return ftc_name(true, dwDeviceIndex, lpDeviceName, dwDeviceNameBufferSize, lpdwLocationID, lpChannel, dwChannelBufferSize, lpdwDeviceType);')
        name = 'FTC_OpenSpecifiedHiSpeedDevice'
    else:
        s = body(s, 'FT2232c::FTC_GetNumDevices', 'return ftc_enumerate(false, lpdwNumDevices, *FT2232CIndexes);')
        s = body(s, 'FT2232c::FTC_GetNumNotOpenedDevices', 'return ftc_enumerate(false, lpdwNumNotOpenedDevices, *FT2232CIndexes, true);')
        s = body(s, 'FT2232c::FTC_GetDeviceNameLocationID', 'return ftc_name(false, dwDeviceIndex, lpDeviceName, dwBufferSize, lpdwLocationID, nullptr, 0, nullptr);')
        name = 'FTC_OpenSpecifiedDevice'
    s = body(s, cls + '::' + name, '''
  *pftHandle = 0;
  if (!lpDeviceName) return FTC_NULL_DEVICE_NAME_BUFFER_POINTER;
  if (strlen(lpDeviceName) >= MAX_NUM_DEVICE_NAME_CHARS) return FTC_INVALID_DEVICE_NAME;
''' + ('''
  if (!lpChannel) return FTC_NULL_CHANNEL_BUFFER_POINTER;
  char channel[2] = {static_cast<char>(std::toupper(static_cast<unsigned char>(lpChannel[0]))), 0};
  if (!lpChannel[0] || lpChannel[1] || (channel[0] != 'A' && channel[0] != 'B')) return FTC_INVALID_CHANNEL;
''' if high else '') + '''
  if (FTC_DeviceOpened(lpDeviceName, dwLocationID, pftHandle)) return FTC_SUCCESS;
  if (''' + ('uiNumOpenedHiSpeedDevices' if high else 'uiNumOpenedDevices') + ''' >= MAX_NUM_DEVICES) return FTC_INSUFFICIENT_RESOURCES;
  FT_HANDLE native = nullptr;
  DWORD type = 0;
  FTC_STATUS status = ftc_open_selected(lpDeviceName, dwLocationID, ''' + ('channel, true' if high else 'nullptr, false') + ''', &native, &type);
  if (status) return status;
  *pftHandle = ftc_register_handle(native);
  if (!*pftHandle) { FT_Close(native); return FTC_INSUFFICIENT_RESOURCES; }
  FTC_InsertDeviceHandle(lpDeviceName, dwLocationID, ''' + ('channel, type, ' if high else '') + '''*pftHandle);
  return FTC_SUCCESS;
''')
    s = s.replace('    FTC_RemoveHiSpeedDeviceHandle(ftHandle);', '    if (Status == FTC_SUCCESS) FTC_RemoveHiSpeedDeviceHandle(ftHandle);')
    s = s.replace('    FTC_RemoveDeviceHandle(ftHandle);', '    if (Status == FTC_SUCCESS) FTC_RemoveDeviceHandle(ftHandle);')
    # WinTypes.h defines FT_DEVICE as an enum, distinct from DWORD in C++.
    s = s.replace('FT_GetDeviceInfo(ftc_native_handle(ftHandle), &dwDeviceType,', 'FT_GetDeviceInfo(ftc_native_handle(ftHandle), reinterpret_cast<FT_DEVICE *>(&dwDeviceType),')
    if high:
        s = body(s, 'FT2232h::FTC_SetDeviceLatencyTimer', '''
  FTC_STATUS status = FTC_IsDeviceHandleValid(ftHandle);
  if (status) return status;
  if (LatencyTimermSec < MIN_LATENCY_TIMER_VALUE) return FTC_INVALID_TIMER_VALUE;
  return FT2232c::FTC_SetDeviceLatencyTimer(ftHandle, LatencyTimermSec);
''')
        for on in ['On', 'Off']:
            method = 'FTC_Turn' + on + 'DivideByFiveClockingHiSpeedDevice'
            state = 'TRUE' if on == 'On' else 'FALSE'
            cmd = 'TURN_' + on.upper() + '_DIVIDE_BY_FIVE_CLOCKING_CMD'
            s = body(s, cls + '::' + method, f'''
  FTC_STATUS status = FTC_IsHiSpeedDeviceHandleValid(ftHandle);
  if (status) return status;
  FTC_AddByteToOutputBuffer({cmd}, TRUE);
  status = FTC_SendBytesToDevice(ftHandle);
  if (!status) FTC_SetDeviceDivideByFiveState(ftHandle, {state});
  return status;
''')
        s = body(s, 'FT2232h::FTC_InitHiSpeedDevice', 'return FTC_SUCCESS; // mode commands are sent after MPSSE enable in InitDevice')
    else:
        s = body(s, 'FT2232c::FTC_Timeout', '''
  SYSTEMTIME end;
  GetLocalTime(&end);
  int64_t us = (int64_t(end.tv_sec) - StartSystemTime.tv_sec) * 1000000 + end.tv_usec - StartSystemTime.tv_usec;
  return us >= int64_t(dwTimeoutmSecs) * 1000;
''')
        s = body(s, 'FT2232c::FTC_SendBytesToDevice', '''
  FTC_STATUS status = ftc_write_exact(ftc_native_handle(ftHandle), OutputBuffer, dwNumBytesToSend);
  dwNumBytesToSend = 0;
  return status;
''')
        s = body(s, 'FT2232c::FTC_SendCommandsSequenceToDevice', 'return FTC_SendBytesToDevice(ftHandle);')
        s = body(s, 'FT2232c::FTC_ReadFixedNumBytesFromDevice', '''
  if (dwNumBytesToRead > INPUT_BUFFER_SIZE || *lpdwNumDataBytesRead > dwNumBytesToRead) return FTC_IO_ERROR;
  DWORD existing = *lpdwNumDataBytesRead;
  DWORD received = 0;
  FTC_STATUS status = ftc_read_exact(ftc_native_handle(ftHandle), (*InputBuffer) + existing, dwNumBytesToRead - existing, &received);
  *lpdwNumDataBytesRead += received;
  return status;
''')
        s = body(s, 'FT2232c::FTC_ReadCommandsSequenceBytesFromDevice', 'return FTC_ReadFixedNumBytesFromDevice(ftHandle, InputBuffer, dwNumBytesToRead, lpdwNumBytesRead);')
        s = body(s, 'FT2232c::FTC_SendReadBytesToFromDevice', '''
  FTC_STATUS status = ftc_duplex(ftc_native_handle(ftHandle), OutputBuffer, dwNumBytesToSend, *InputBuffer, dwNumBytesToRead, lpdwNumBytesRead);
  dwNumBytesToSend = 0;
  return status;
''')
        s = s.replace('  OutputBuffer[dwNumBytesToSend] =', '  if (dwNumBytesToSend >= OUTPUT_BUFFER_SIZE) throw std::length_error("output buffer full");\n  OutputBuffer[dwNumBytesToSend] =')
        # All queued counts supplied by the driver must be capped to local capacity.
        s = s.replace('dwNumBytesDeviceInputBuffer, &dwNumBytesRead)', 'std::min<DWORD>(dwNumBytesDeviceInputBuffer, INPUT_BUFFER_SIZE), &dwNumBytesRead)')
        s = s.replace('    FTC_SendBytesToDevice(ftHandle);', '    Status = FTC_SendBytesToDevice(ftHandle);\n    if (Status) return Status;')
        s = s.replace('        FTC_ReadBytesFromDevice(', '        Status = FTC_ReadBytesFromDevice(')
    p.write_text(s)

p = src / 'FT2232hMpsseJtag.cpp'; s = p.read_text()
# Reset previously indexed the six-entry TAP tables with Undefined (6).
s = s.replace('  DWORD dwNumTmsClocks = 0;\n\n  if (CurrentJtagState == Undefined)', '''  DWORD dwNumTmsClocks = 0;
  if (NewJtagState == Undefined) {
    SetJTAGToNewState(0x7f, 7, false);
    CurrentJtagState = TestLogicReset;
    return 7;
  }
  if (CurrentJtagState == Undefined)''', 1)
s = s.replace('if (dwDataBitIndex == 8)', 'if (dwDataBitIndex == 0)')
# A same-shift ending must still clock the reserved final data bit.
for name, bits, read, write in [('AddWriteCommandDataToOutPutBuffer','dwNumBitsToWrite',False,True),
                               ('AddReadCommandToOutputBuffer','dwNumBitsToRead',True,False),
                               ('AddWriteReadCommandDataToOutPutBuffer','dwNumBitsToWriteRead',True,True)]:
    begin = s.index('FT2232hMpsseJtag::' + name + '(')
    end = s.index('\n}', begin)
    part = s[begin:end]
    pos = part.index('  // end it in state passed in')
    op = '0x3b' if read and write else ('0x2a' if read else '0x1b')
    part = part[:pos] + f'''  if (dwTapControllerState == DWORD(CurrentJtagState + 1)) {{
    AddByteToOutputBuffer({op}, false);
    AddByteToOutputBuffer(0, false);
''' + ('    AddByteToOutputBuffer(dwLastDataBit & 1u, false);\n' if write else '') + ('    return 1;\n' if read else '    return;\n') + '''  }
''' + part[pos:]
    s = s[:begin] + part + s[end:]
s = s.replace('      Sleep(20); // wait for all the USB stuff to complete\n\n    if (Status == FTC_SUCCESS)\n      Status = InitDataInOutClockFrequency', '''      Sleep(20); // wait for all the USB stuff to complete
    if (Status == FTC_SUCCESS && FTC_IsHiSpeedDeviceHandleValid(ftHandle) == FTC_SUCCESS) {
      Status = FTC_TurnOffDivideByFiveClockingHiSpeedDevice(ftHandle);
      if (!Status) Status = FTC_TurnOffAdaptiveClockingHiSpeedDevice(ftHandle);
      if (!Status) Status = FTC_TurnOffThreePhaseDataClockingHiSpeedDevice(ftHandle);
    }
    if (Status == FTC_SUCCESS)
      Status = InitDataInOutClockFrequency''')
s = s.replace('DEVICE_READ_TIMEOUT_INFINITE, DEVICE_WRITE_TIMEOUT', 'MAX_COMMAND_TIMEOUT_PERIOD, DEVICE_WRITE_TIMEOUT')
s = s.replace('  (*OpenedDevicesCommandsSequenceData', '  (*OpenedDevicesCommandsSequenceData')
s = s.replace('    (*OpenedDevicesCommandsSequenceData[iCommandsSequenceDataDeviceIndex].pCommandsSequenceDataOutPutBuffer)[dwNumBytesToSend] =', '    if (dwNumBytesToSend >= OUTPUT_BUFFER_SIZE - 1) throw std::length_error("command sequence full");\n    (*OpenedDevicesCommandsSequenceData[iCommandsSequenceDataDeviceIndex].pCommandsSequenceDataOutPutBuffer)[dwNumBytesToSend] =')
s = s.replace('  FTC_STATUS Status = FTC_SUCCESS;\n  DWORD dwTotalNumClockPulsesBytes', '  FTC_STATUS Status = FTC_SUCCESS;\n  FTC_ClearOutputBuffer();\n  DWORD dwTotalNumClockPulsesBytes')
# Sequence allocation is transactional, and each pointer array has its real allocated extent.
s = body(s, 'FT2232hMpsseJtag::CreateReadCommandsSequenceDataBuffer', '''
  auto entries = new (std::nothrow) PReadCommandSequenceData[dwSizeReadCmdsSequenceDataBuffer]();
  if (!entries) return nullptr;
  for (DWORD i = 0; i < dwSizeReadCmdsSequenceDataBuffer; ++i) {
    entries[i] = reinterpret_cast<PReadCommandSequenceData>(new (std::nothrow) DWORD[2]());
    if (!entries[i]) {
      for (DWORD j = 0; j < i; ++j) delete [] reinterpret_cast<DWORD *>(entries[j]);
      delete [] entries; return nullptr;
    }
  }
  return reinterpret_cast<PReadCommandsSequenceData>(entries);
''')
s = body(s, 'FT2232hMpsseJtag::DeleteReadCommandsSequenceDataBuffer', '''
  auto entries = reinterpret_cast<PReadCommandSequenceData *>(pReadCmdsSequenceDataBuffer);
  if (!entries) return;
  for (DWORD i = 0; i < dwSizeReadCommandsSequenceDataBuffer; ++i) delete [] reinterpret_cast<DWORD *>(entries[i]);
  delete [] entries;
''')
s = body(s, 'FT2232hMpsseJtag::AddReadCommandSequenceData', '''
  if (iCommandsSequenceDataDeviceIndex < 0) return FTC_INVALID_HANDLE;
  auto& data = OpenedDevicesCommandsSequenceData[iCommandsSequenceDataDeviceIndex];
  DWORD bytes, remaining;
  GetNumDataBytesToRead(dwNumBitsToRead, &bytes, &remaining);
  if (GetTotalNumCommandsSequenceDataBytesToRead() + bytes > INPUT_BUFFER_SIZE) return FTC_COMMAND_SEQUENCE_BUFFER_FULL;
  if (data.dwNumReadCommandSequences == data.dwSizeReadCommandsSequenceDataBuffer) {
    DWORD size = data.dwSizeReadCommandsSequenceDataBuffer + COMMAND_SEQUENCE_READ_DATA_BUFFER_SIZE_INCREMENT;
    auto replacement = CreateReadCommandsSequenceDataBuffer(size);
    if (!replacement) return FTC_INSUFFICIENT_RESOURCES;
    CopyReadCommandsSequenceDataBuffer(replacement, data.pReadCommandsSequenceDataBuffer, data.dwSizeReadCommandsSequenceDataBuffer);
    DeleteReadCommandsSequenceDataBuffer(data.pReadCommandsSequenceDataBuffer, data.dwSizeReadCommandsSequenceDataBuffer);
    data.pReadCommandsSequenceDataBuffer = replacement;
    data.dwSizeReadCommandsSequenceDataBuffer = size;
  }
  auto item = (*data.pReadCommandsSequenceDataBuffer)[data.dwNumReadCommandSequences++];
  (*item)[0] = dwNumBitsToRead; (*item)[1] = dwNumTmsClocks;
  return FTC_SUCCESS;
''')
s = s.replace('  FTC_STATUS Status = FTC_SUCCESS;\n  DWORD dwDeviceIndex = 0;\n  bool bDeviceDataBuffersCreated', '''  for (DWORD i = 0; i < MAX_NUM_DEVICES; ++i)
    if (OpenedDevicesCommandsSequenceData[i].hDevice == ftHandle) return FTC_SUCCESS;
  if (dwNumOpenedDevices >= MAX_NUM_DEVICES) return FTC_INSUFFICIENT_RESOURCES;
  FTC_STATUS Status = FTC_SUCCESS;
  DWORD dwDeviceIndex = 0;
  bool bDeviceDataBuffersCreated''')
s = s.replace('POutputByteBuffer(new OutputByteBuffer)', 'reinterpret_cast<POutputByteBuffer>(new (std::nothrow) BYTE[OUTPUT_BUFFER_SIZE])')
s = s.replace('delete [] pCmdsSequenceDataOutPutBuffer;', 'delete [] reinterpret_cast<BYTE *>(pCmdsSequenceDataOutPutBuffer);')
s = s.replace('delete [] OpenedDevicesCommandsSequenceData[dwDeviceIndex].pCommandsSequenceDataOutPutBuffer;', 'delete [] reinterpret_cast<BYTE *>(OpenedDevicesCommandsSequenceData[dwDeviceIndex].pCommandsSequenceDataOutPutBuffer);')
s = s.replace('        Status = FTC_SendCommandsSequenceToDevice(ftHandle);', '''        dwTotalNumBytesToBeRead = GetTotalNumCommandsSequenceDataBytesToRead();
        Status = FTC_SendReadBytesToFromDevice(ftHandle, &InputBuffer, dwTotalNumBytesToBeRead, &dwNumBytesRead);''')
s = s.replace('            Status = FTC_ReadCommandsSequenceBytesFromDevice(ftHandle, &InputBuffer, dwTotalNumBytesToBeRead, &dwNumBytesRead);', '')
# Track TAP and GPIO state independently for each public handle.
s += '''
void FT2232hMpsseJtag::LinuxSelectContext(FTC_HANDLE handle) {
  if (activeContext == handle) return;
  if (activeContext) for (auto& c : contexts) if (c.handle == activeContext) {
    c.state = CurrentJtagState; c.direction = dwSavedLowPinsDirection; c.value = dwSavedLowPinsValue;
  }
  activeContext = handle;
  for (auto& c : contexts) if (c.handle == handle) {
    CurrentJtagState = c.state; dwSavedLowPinsDirection = c.direction; dwSavedLowPinsValue = c.value; return;
  }
  for (auto& c : contexts) if (!c.handle) {
    c = {handle, Undefined, 0, 0};
    CurrentJtagState = Undefined; dwSavedLowPinsDirection = dwSavedLowPinsValue = 0; return;
  }
  throw std::length_error("device contexts full");
}
void FT2232hMpsseJtag::LinuxFinishContext(FTC_HANDLE handle, FTC_STATUS status, bool closing) {
  iCommandsSequenceDataDeviceIndex = -1;
  if (status == FTC_IO_ERROR || status == FTC_FAILED_TO_COMPLETE_COMMAND || status == FTC_DEVICE_NOT_FOUND) CurrentJtagState = Undefined;
  if (closing && !status) {
    for (auto& c : contexts) if (c.handle == handle) c = {};
    activeContext = 0;
  }
}
'''
# Failure in a queue addition rolls back its unsent bytes and predicted TAP state.
for method in ['AddDeviceWriteCommand', 'AddDeviceReadCommand', 'AddDeviceWriteReadCommand']:
    start = s.index('FT2232hMpsseJtag::' + method + '('); end = s.index('\n}', start)
    part = s[start:end]
    pos = part.index('  FTC_STATUS Status')
    part = part[:pos] + '''  DWORD index = GetCommandsSequenceDataDeviceIndex(ftHandle);
  if (index >= MAX_NUM_DEVICES) return FTC_INVALID_HANDLE;
  DWORD oldCount = OpenedDevicesCommandsSequenceData[index].dwNumBytesToSend;
  JtagStates oldState = CurrentJtagState;
''' + part[pos:]
    part = part.replace('  return Status;', '''  if (Status != FTC_SUCCESS) { OpenedDevicesCommandsSequenceData[index].dwNumBytesToSend = oldCount; CurrentJtagState = oldState; }
  return Status;''')
    s = s[:start] + part + s[end:]
p.write_text(s)
p = src / 'FT2232hMpsseJtag.h'; s = p.read_text()
s = s.replace("'\\x00', '\\x00'};\nconst BYTE ShiftInstructionRegToNewJTAGState", "'\\x00', '\\x0F'};\nconst BYTE ShiftInstructionRegToNewJTAGState")
s = s.replace("'\\x01', '\\x00', '\\x00'};", "'\\x01', '\\x07', '\\x00'};")
s = s.replace('{5,  3,  2,  7,  0,  0}', '{5,  3,  2,  7,  0,  6}').replace('{5,  4,  6,  2,  0,  0}', '{5,  4,  6,  2,  5,  0}')
s = s.replace('class FT2232hMpsseJtag : private FT2232h\n{', '''class FT2232hMpsseJtag : private FT2232h
{
  struct Context { FTC_HANDLE handle; JtagStates state; DWORD direction; DWORD value; };
  Context contexts[100] = {};
  FTC_HANDLE activeContext = 0;
public:
  void LinuxSelectContext(FTC_HANDLE handle);
  void LinuxFinishContext(FTC_HANDLE handle, FTC_STATUS status, bool closing);
''')
p.write_text(s)

# C entry points: lazy lifecycle, checked output pointers, C++ exception boundary.
p = src / 'FTCJTAG.cpp'; s = p.read_text()
prefix = s[:s.index('static FT2232hMpsseJtag *')]
prefix += '''namespace {
pthread_mutex_t apiMutex = PTHREAD_MUTEX_INITIALIZER;
struct Library {
  FT2232hMpsseJtag engine;
  ~Library() { ftc_close_all(); }
};
Library& library() { static Library instance; return instance; }
}
'''
entries = re.finditer(r'extern "C" __declspec\(dllexport\)\s*FTC_STATUS WINAPI (JTAG_\w+)\(([^)]*)\)\s*\{\s*return ([^;]+);\s*\}', s, re.S)
out = [prefix]
for m in entries:
    name, params, call = m.groups()
    checks = []
    for param in params.split(','):
        param = param.strip(); key = param.split()[-1].lstrip('*')
        if key.startswith('lpdw') or key == 'pftHandle' or key == 'lpTimerValue':
            checks.append(f'    if (!{key}) return FTC_NULL_INPUT_OUTPUT_BUFFER_POINTER;')
    handle = bool(re.search(r'\bFTC_HANDLE ftHandle\b', params))
    call = call.replace('pFT2232hMpsseJtag->', 'library().engine.')
    closing = name in ['JTAG_Close', 'JTAG_CloseDevice']
    out.append('extern "C" FTCJTAG_API\nFTC_STATUS WINAPI ' + name + '(' + params + ')\n{\n  try {\n    FtcLock lock(&apiMutex);\n' + '\n'.join(checks) + '\n' +
               ('    if (!ftc_native_handle(ftHandle)) return FTC_INVALID_HANDLE;\n    library().engine.LinuxSelectContext(ftHandle);\n' if handle else '') +
               '    FTC_STATUS status = ' + call + ';\n' +
               (f'    library().engine.LinuxFinishContext(ftHandle, status, {str(closing).lower()});\n' if handle else '') +
               '    return status;\n  } catch (const std::bad_alloc&) { return FTC_INSUFFICIENT_RESOURCES; }\n    catch (const std::length_error&) { return FTC_COMMAND_SEQUENCE_BUFFER_FULL; }\n    catch (...) { return FTC_IO_ERROR; }\n}\n')
assert len(out) == 42, len(out)
p.write_text('\n'.join(out))
