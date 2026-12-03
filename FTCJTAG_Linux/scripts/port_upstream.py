#!/usr/bin/env python3
"""Recreate the mechanical port from the retained FTDI source. Run before hand patches."""
from pathlib import Path
import re

root = Path(__file__).resolve().parents[1]
up = root / 'upstream/ftcjtag'
src = root / 'src'
for name in ['FT2232c.cpp', 'FT2232c.h', 'FT2232h.cpp', 'FT2232h.h',
             'FT2232hMpsseJtag.cpp', 'FT2232hMpsseJtag.h', 'FTCJTAG.cpp']:
    s = (up / name).read_text(encoding='cp1252')
    s = s.replace('#include <windows.h>', '#include "linux_platform.h"')
    s = s.replace('#include <io.h>', '#include <unistd.h>')
    s = s.replace('"ftcjtag.h"', '"FTCJTAG.h"').replace('"ft2232hmpssejtag.h"', '"FT2232hMpsseJtag.h"')
    s = s.replace('(FT_HANDLE)ftHandle', 'ftc_native_handle(ftHandle)')
    s = s.replace('delete pDevInfoList;', 'delete [] pDevInfoList;')
    s = s.replace('const CHAR ', 'const char ').replace('  CHAR szErrorMsg', '  char szErrorMsg')
    s = s.replace('strlen(szDeviceNameBuffer) <=', 'strlen(szDeviceNameBuffer) <')
    s = s.replace('FT_GetDeviceInfoDetail(', 'ftc_device_detail(').replace('FT_GetDeviceInfoList(', 'ftc_device_list(')
    s = s.replace('FT_Close(ftc_native_handle(ftHandle))', 'ftc_close_handle(ftHandle)')
    s = s.replace('EnterCriticalSection(&threadAccess);', 'FtcLock methodLock(&threadAccess);')
    s = s.replace('  LeaveCriticalSection(&threadAccess);', '')
    s = s.replace('new FT_DEVICE_LIST_INFO_NODE[', 'new (std::nothrow) FT_DEVICE_LIST_INFO_NODE[')
    (src / name).write_text(s, encoding='utf-8')

s = (up / 'FTCJTAG.h').read_text(encoding='cp1252')
start = s.index('// The following ifdef')
end = s.index('typedef DWORD FTC_HANDLE;')
s = s[:start] + '''/* Linux uses the matching D2XX package's 32-bit Windows-compatible types. */
#include <stdint.h>
#include <sys/time.h>
#include "WinTypes.h"
#define FTCJTAG_API __attribute__((visibility("default")))

''' + s[end:]
s = s.replace('#ifdef __cplusplus\nextern "C" {', '''#if defined(__cplusplus)
static_assert(sizeof(DWORD) == 4 && sizeof(ULONG) == 4 && sizeof(BOOL) == 4, "D2XX ABI widths");
static_assert(sizeof(BYTE) == 1 && sizeof(WORD) == 2, "D2XX ABI widths");
extern "C" {''')
(root / 'include/FTCJTAG.h').write_text(s, encoding='utf-8')
(src / 'stdafx.h').write_text('#pragma once\n#include "linux_platform.h"\n#define MAX_NUM_DEVICES 50\n')
