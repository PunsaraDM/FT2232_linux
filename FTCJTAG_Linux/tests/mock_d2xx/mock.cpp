/* Test-only D2XX emulator. Never linked into the production artifact. */
#include <sys/time.h>
#include "ftd2xx.h"
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <deque>
#include <mutex>
#include <vector>

namespace {
std::mutex mutex;
struct Device {
    bool opened = false, loopback = false;
    BYTE latency = 16, low = 0, high = 0;
    int tap = 0;
    unsigned scan = 0;
    std::vector<BYTE> pending, log, bits;
    std::deque<BYTE> rx;
};
Device dev[64];
int device_count = 2, write_limit = 4096, read_limit = 32768, fail_write = 0, fail_read = 0;
bool duplicates = false, suppress_echo = false, no_serial = false;
int closes = 0;
FT_DEVICE variant = FT_DEVICE_2232H;
// IEEE 1149.1 state graph, indexed independently of the library's six state tables.
const int next[16][2] = {{1,0},{1,2},{3,9},{4,5},{4,5},{6,8},{6,7},{4,8},
                         {1,2},{10,0},{11,12},{11,12},{13,15},{13,14},{11,15},{1,2}};
int index(FT_HANDLE h) {
    for (int i = 0; i < device_count; ++i) if (h == &dev[i] && dev[i].opened) return i;
    return -1;
}
int clock(Device& d, int tms, int tdi) {
    int tdo = d.loopback ? tdi : ((0x96u >> (d.scan % 8)) & 1);
    if (d.tap == 4 || d.tap == 11) { d.bits.push_back(tdi); ++d.scan; }
    d.tap = next[d.tap][tms];
    return tdo;
}
void process(Device& d) {
    size_t p = 0;
    while (p < d.pending.size()) {
        BYTE cmd = d.pending[p];
        size_t available = d.pending.size() - p, header = 1, payload = 0, n = 0;
        bool bytes = cmd == 0x19 || cmd == 0x28 || cmd == 0x39;
        bool bits = cmd == 0x1b || cmd == 0x2a || cmd == 0x3b;
        bool tms = cmd == 0x4b || cmd == 0x6b;
        bool write = cmd == 0x19 || cmd == 0x39 || cmd == 0x1b || cmd == 0x3b;
        bool read = cmd == 0x28 || cmd == 0x39 || cmd == 0x2a || cmd == 0x3b || cmd == 0x6b;
        if (bytes) { header = 3; if (available < header) break; n = 1 + d.pending[p+1] + 256u*d.pending[p+2]; payload = write ? n : 0; }
        if (bits || tms) { header = 2; if (available < header) break; n = 1 + d.pending[p+1]; payload = (write || tms) ? 1 : 0; }
        if (cmd == 0x80 || cmd == 0x82 || cmd == 0x86) header = 3;
        if (cmd == 0x8e) header = 2;
        if (cmd == 0x8f || cmd == 0x98 || cmd == 0x99) header = 3;
        if (available < header + payload) break;
        if (bytes) {
            for (size_t j = 0; j < n; ++j) {
                BYTE value = 0, out = write ? d.pending[p+header+j] : 0;
                for (int b = 0; b < 8; ++b) value |= clock(d, 0, (out >> b) & 1) << b;
                if (read) d.rx.push_back(value);
            }
        } else if (bits || tms) {
            BYTE value = 0, out = payload ? d.pending[p+header] : 0;
            for (size_t b = 0; b < n; ++b) value |= clock(d, tms ? ((out >> b) & 1) : 0, tms ? (out >> 7) : ((out >> b) & 1)) << b;
            if (read) d.rx.push_back(value << (8 - n));
        } else if (cmd == 0xaa || cmd == 0xab) {
            if (!suppress_echo) { d.rx.push_back(0xfa); d.rx.push_back(cmd); }
        } else if (cmd == 0x84) d.loopback = true;
        else if (cmd == 0x85) d.loopback = false;
        else if (cmd == 0x80) d.low = d.pending[p+1];
        else if (cmd == 0x82) d.high = d.pending[p+1];
        else if (cmd == 0x81) d.rx.push_back(d.low);
        else if (cmd == 0x83) d.rx.push_back(d.high);
        else if (cmd == 0x8e) for (unsigned i = 0; i <= d.pending[p+1]; ++i) clock(d,0,0);
        else if (cmd == 0x8f || cmd == 0x98 || cmd == 0x99) {
            unsigned count = (1+d.pending[p+1]+256u*d.pending[p+2])*8;
            for (unsigned i = 0; i < count; ++i) clock(d,0,0);
        }
        p += header + payload;
    }
    d.pending.erase(d.pending.begin(), d.pending.begin() + p);
}
void info(int i, FT_DEVICE_LIST_INFO_NODE& n) {
    n = {}; n.Type = variant; n.ID = 0x04036010;
    n.Flags = FT_FLAGS_HISPEED | (dev[i].opened ? FT_FLAGS_OPENED : 0);
    if (!no_serial) std::snprintf(n.SerialNumber,16,"TEST%03d%c",duplicates ? 0 : i/2, 'A'+i%2);
    std::snprintf(n.Description,64,"FT2232H Test %c",'A'+i%2);
}
}
extern "C" {
void mock_limits(int w, int r) { std::lock_guard<std::mutex> l(mutex); write_limit=w; read_limit=r; }
void mock_failure(int w, int r) { std::lock_guard<std::mutex> l(mutex); fail_write=w; fail_read=r; }
void mock_devices(int n, int duplicate, int serial_missing) { std::lock_guard<std::mutex> l(mutex); device_count=n; duplicates=duplicate; no_serial=serial_missing; }
void mock_clear(int i) { std::lock_guard<std::mutex> l(mutex); dev[i].log.clear(); dev[i].bits.clear(); dev[i].scan=0; }
int mock_tap(int i) { std::lock_guard<std::mutex> l(mutex); return dev[i].tap; }
unsigned mock_scan_bits(int i) { std::lock_guard<std::mutex> l(mutex); return dev[i].bits.size(); }
unsigned mock_log(int i, BYTE *out, unsigned capacity) { std::lock_guard<std::mutex> l(mutex); unsigned n=std::min<size_t>(capacity,dev[i].log.size()); std::copy_n(dev[i].log.begin(),n,out); return n; }
unsigned mock_bit(int i, unsigned bit) { std::lock_guard<std::mutex> l(mutex); return dev[i].bits.at(bit); }
int mock_closes() { return closes; }
void mock_echo(int enabled) { suppress_echo = !enabled; }
void mock_variant(unsigned type) { variant=static_cast<FT_DEVICE>(type); }
FT_STATUS FT_CreateDeviceInfoList(LPDWORD count) { std::lock_guard<std::mutex> l(mutex); *count=device_count; return FT_OK; }
FT_STATUS FT_GetDeviceInfoList(FT_DEVICE_LIST_INFO_NODE *nodes, LPDWORD count) {
    std::lock_guard<std::mutex> l(mutex); *count=std::min<DWORD>(*count,device_count);
    for (DWORD i=0;i<*count;++i) info(i,nodes[i]);
    return FT_OK;
}
FT_STATUS FT_GetDeviceInfoDetail(DWORD i, LPDWORD flags, LPDWORD type, LPDWORD id, LPDWORD loc, LPVOID serial, LPVOID desc, FT_HANDLE *h) {
    std::lock_guard<std::mutex> l(mutex); if (i>=unsigned(device_count)) return FT_DEVICE_NOT_FOUND;
    FT_DEVICE_LIST_INFO_NODE n; info(i,n); *flags=n.Flags; *type=n.Type; *id=n.ID; *loc=0;
    std::strcpy(static_cast<char *>(serial),n.SerialNumber); std::strcpy(static_cast<char *>(desc),n.Description); *h=nullptr; return FT_OK;
}
FT_STATUS FT_OpenEx(PVOID key, DWORD flags, FT_HANDLE *h) {
    std::lock_guard<std::mutex> l(mutex);
    if (flags != FT_OPEN_BY_SERIAL_NUMBER && flags != FT_OPEN_BY_DESCRIPTION) return FT_NOT_SUPPORTED;
    for (int i=0;i<device_count;++i) { FT_DEVICE_LIST_INFO_NODE n; info(i,n);
        if (!std::strcmp(static_cast<char *>(key),flags==FT_OPEN_BY_SERIAL_NUMBER?n.SerialNumber:n.Description)) {
            if (dev[i].opened) return FT_DEVICE_NOT_OPENED;
            dev[i].opened=true; *h=&dev[i]; return FT_OK;
        }
    } return FT_DEVICE_NOT_FOUND;
}
FT_STATUS FT_Open(int i, FT_HANDLE *h) { std::lock_guard<std::mutex> l(mutex); if(i<0||i>=device_count)return FT_DEVICE_NOT_FOUND; dev[i].opened=true; *h=&dev[i];return FT_OK; }
FT_STATUS FT_Close(FT_HANDLE h) { std::lock_guard<std::mutex> l(mutex); int i=index(h); if(i<0)return FT_INVALID_HANDLE; dev[i]=Device();++closes;return FT_OK; }
FT_STATUS FT_GetDeviceInfo(FT_HANDLE h, FT_DEVICE *type, LPDWORD id, PCHAR serial, PCHAR desc, PVOID) {
    std::lock_guard<std::mutex> l(mutex); int i=index(h);if(i<0)return FT_INVALID_HANDLE;FT_DEVICE_LIST_INFO_NODE n;info(i,n);
    *type=variant;*id=n.ID;std::strcpy(serial,n.SerialNumber);std::strcpy(desc,n.Description);return FT_OK;
}
FT_STATUS FT_Write(FT_HANDLE h, LPVOID data, DWORD count, LPDWORD written) {
    std::lock_guard<std::mutex> l(mutex); int i=index(h);*written=0;if(i<0)return FT_INVALID_HANDLE;if(fail_write)return fail_write;
    *written=std::min<DWORD>(count,write_limit);auto p=static_cast<BYTE *>(data);dev[i].pending.insert(dev[i].pending.end(),p,p+*written);dev[i].log.insert(dev[i].log.end(),p,p+*written);process(dev[i]);return FT_OK;
}
FT_STATUS FT_Read(FT_HANDLE h, LPVOID data, DWORD count, LPDWORD read) {
    std::lock_guard<std::mutex> l(mutex);int i=index(h);*read=0;if(i<0)return FT_INVALID_HANDLE;if(fail_read)return fail_read;
    *read=std::min<DWORD>(std::min<DWORD>(count,read_limit),dev[i].rx.size());auto p=static_cast<BYTE *>(data);
    for(DWORD b=0;b<*read;++b){p[b]=dev[i].rx.front();dev[i].rx.pop_front();}return FT_OK;
}
FT_STATUS FT_GetQueueStatus(FT_HANDLE h, LPDWORD count) { std::lock_guard<std::mutex> l(mutex);int i=index(h);if(i<0)return FT_INVALID_HANDLE;*count=dev[i].rx.size();return FT_OK; }
FT_STATUS FT_ResetDevice(FT_HANDLE h) { std::lock_guard<std::mutex> l(mutex);int i=index(h);if(i<0)return FT_INVALID_HANDLE;dev[i].rx.clear();dev[i].pending.clear();return FT_OK; }
FT_STATUS FT_SetUSBParameters(FT_HANDLE h,DWORD,DWORD) { return index(h)<0?FT_INVALID_HANDLE:FT_OK; }
FT_STATUS FT_SetChars(FT_HANDLE h,UCHAR,UCHAR,UCHAR,UCHAR) { return index(h)<0?FT_INVALID_HANDLE:FT_OK; }
FT_STATUS FT_SetTimeouts(FT_HANDLE h,DWORD,DWORD) { return index(h)<0?FT_INVALID_HANDLE:FT_OK; }
FT_STATUS FT_SetBitMode(FT_HANDLE h,UCHAR,UCHAR mode) { std::lock_guard<std::mutex> l(mutex);int i=index(h);if(i<0)return FT_INVALID_HANDLE;if(!mode){dev[i].pending.clear();dev[i].rx.clear();}return FT_OK; }
FT_STATUS FT_SetLatencyTimer(FT_HANDLE h,UCHAR value) { std::lock_guard<std::mutex> l(mutex);int i=index(h);if(i<0)return FT_INVALID_HANDLE;if(fail_write)return fail_write;dev[i].latency=value;return FT_OK; }
FT_STATUS FT_GetLatencyTimer(FT_HANDLE h,PUCHAR value) { std::lock_guard<std::mutex> l(mutex);int i=index(h);if(i<0)return FT_INVALID_HANDLE;*value=dev[i].latency;return FT_OK; }
}
