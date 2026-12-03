#include "linux_platform.h"
#include <algorithm>
#include <vector>

namespace {
struct Handle { FTC_HANDLE token; FT_HANDLE native; pid_t owner; };
Handle handles[100] = {};
FTC_HANDLE next_token = 1;

char suffix(const char *s) {
    size_t n = std::strlen(s);
    if (!n) return 0;
    char c = static_cast<char>(std::toupper(static_cast<unsigned char>(s[n - 1])));
    return c >= 'A' && c <= 'D' ? c : 0;
}
DWORD location(const FT_DEVICE_LIST_INFO_NODE& n) {
    if (n.LocId) return n.LocId;
    uint32_t h = 2166136261u;
    for (const char *s : {n.SerialNumber, n.Description}) {
        for (; *s; ++s) h = (h ^ static_cast<unsigned char>(*s)) * 16777619u;
        h = (h ^ 0xffu) * 16777619u;
    }
    h = (h ^ n.Type) * 16777619u;
    return h | 0x80000000u;
}
bool eligible(const FT_DEVICE_LIST_INFO_NODE& n, bool high) {
    char c = ftc_channel(n);
    return high ? ((n.Type == FT_DEVICE_2232H || n.Type == FT_DEVICE_4232H) && (c == 'A' || c == 'B'))
                : (n.Type == FT_DEVICE_2232C && c == 'A');
}
FT_STATUS snapshot(std::vector<FT_DEVICE_LIST_INFO_NODE>& list) {
    DWORD n = 0;
    FT_STATUS s = FT_CreateDeviceInfoList(&n);
    if (s || !n) return s;
    if (n > 100000) return FT_INSUFFICIENT_RESOURCES;
    list.resize(n);
    DWORD capacity = n;
    s = FT_GetDeviceInfoList(list.data(), &n);
    if (s) return s;
    if (n > capacity) return FT_IO_ERROR;
    list.resize(n);
    for (auto& node : list) {
        node.SerialNumber[sizeof(node.SerialNumber) - 1] = 0;
        node.Description[sizeof(node.Description) - 1] = 0;
        node.LocId = location(node);
    }
    return FT_OK;
}
}

FT_HANDLE ftc_native_handle(FTC_HANDLE token) {
    for (const auto& h : handles) if (h.token == token && h.owner == getpid()) return h.native;
    return nullptr;
}
FTC_HANDLE ftc_register_handle(FT_HANDLE native) {
    if (!next_token) return 0; // never reuse a stale public handle after counter wrap
    for (auto& h : handles) if (!h.token) {
        h = {next_token++, native, getpid()};
        return h.token;
    }
    return 0;
}
FTC_STATUS ftc_close_handle(FTC_HANDLE token) {
    for (auto& h : handles) if (h.token == token && h.owner == getpid()) {
        FT_STATUS s = FT_Close(h.native);
        if (!s) h = {};
        return s;
    }
    return FTC_INVALID_HANDLE;
}
void ftc_close_all() {
    for (auto& h : handles) if (h.token && h.owner == getpid()) { FT_Close(h.native); h = {}; }
}
char ftc_channel(const FT_DEVICE_LIST_INFO_NODE& node) {
    const size_t n = std::strlen(node.Description);
    char d = n >= 2 && node.Description[n - 2] == ' ' ? suffix(node.Description) : 0;
    char s = suffix(node.SerialNumber);
    if (d && s && d != s) return 0;
    return d ? d : s;
}
FT_STATUS ftc_device_list(FT_DEVICE_LIST_INFO_NODE *nodes, LPDWORD count) {
    FT_STATUS s = FT_GetDeviceInfoList(nodes, count);
    if (!s) for (DWORD i = 0; i < *count; ++i) nodes[i].LocId = location(nodes[i]);
    return s;
}
FT_STATUS ftc_device_detail(DWORD index, LPDWORD flags, LPDWORD type, LPDWORD id,
                           LPDWORD loc, void *serial, void *description, FT_HANDLE *native) {
    FT_STATUS s = FT_GetDeviceInfoDetail(index, flags, type, id, loc, serial, description, native);
    if (!s) {
        FT_DEVICE_LIST_INFO_NODE node = {};
        node.LocId = *loc; node.Type = *type;
        std::memcpy(node.SerialNumber, serial, sizeof(node.SerialNumber));
        std::memcpy(node.Description, description, sizeof(node.Description));
        node.SerialNumber[15] = 0; node.Description[63] = 0;
        *loc = location(node);
    }
    return s;
}
FTC_STATUS ftc_enumerate(bool high, LPDWORD count, DWORD *indices, bool unopened) {
    *count = 0;
    std::vector<FT_DEVICE_LIST_INFO_NODE> list;
    FT_STATUS s = snapshot(list);
    if (s) return s;
    for (DWORD i = 0; i < list.size(); ++i) {
        if (!eligible(list[i], high) || (unopened && (list[i].Flags & FT_FLAGS_OPENED))) continue;
        if (*count == 50) { *count = 0; return FTC_INSUFFICIENT_RESOURCES; }
        indices[(*count)++] = i;
    }
    return FTC_SUCCESS;
}
FTC_STATUS ftc_name(bool high, DWORD index, LPSTR name, DWORD capacity,
                    LPDWORD loc, LPSTR channel, DWORD channel_capacity, LPDWORD type) {
    if (!name) return FTC_NULL_DEVICE_NAME_BUFFER_POINTER;
    if (high && !channel) return FTC_NULL_CHANNEL_BUFFER_POINTER;
    std::vector<FT_DEVICE_LIST_INFO_NODE> list;
    FT_STATUS s = snapshot(list);
    if (s) return s;
    DWORD found = 0;
    for (const auto& n : list) if (eligible(n, high)) {
        if (found++ != index) continue;
        if (std::strlen(n.Description) >= capacity) return FTC_DEVICE_NAME_BUFFER_TOO_SMALL;
        if (high && channel_capacity < 5) return FTC_CHANNEL_BUFFER_TOO_SMALL; // AN_110
        std::strcpy(name, n.Description);
        *loc = n.LocId;
        if (high) { channel[0] = ftc_channel(n); channel[1] = 0; *type = n.Type; }
        return FTC_SUCCESS;
    }
    return found ? FTC_INVALID_DEVICE_NAME_INDEX : FTC_DEVICE_NOT_FOUND;
}
FTC_STATUS ftc_open_selected(LPSTR name, DWORD loc, const char *channel,
                            bool high, FT_HANDLE *native, LPDWORD type) {
    *native = nullptr;
    std::vector<FT_DEVICE_LIST_INFO_NODE> list;
    FT_STATUS s = snapshot(list);
    if (s) return s;
    const FT_DEVICE_LIST_INFO_NODE *selected = nullptr;
    bool name_found = false;
    for (const auto& n : list) if (eligible(n, high) && !std::strcmp(n.Description, name)) {
        name_found = true;
        if (n.LocId != loc) continue;
        if (channel && ftc_channel(n) != channel[0]) return FTC_INVALID_CHANNEL;
        if (selected) return FTC_DEVICE_IN_USE; // identity collision: never guess
        selected = &n;
    }
    if (!selected) return name_found ? FTC_INVALID_LOCATION_ID : (list.empty() ? FTC_DEVICE_NOT_FOUND : FTC_INVALID_DEVICE_NAME);
    if (selected->Flags & FT_FLAGS_OPENED) return FTC_DEVICE_IN_USE;
    bool serial = selected->SerialNumber[0] != 0;
    const char *key = serial ? selected->SerialNumber : selected->Description;
    size_t matches = 0;
    for (const auto& n : list) if (!std::strcmp(serial ? n.SerialNumber : n.Description, key)) ++matches;
    if (matches != 1) return FTC_DEVICE_IN_USE;
    s = FT_OpenEx(const_cast<char *>(key), serial ? FT_OPEN_BY_SERIAL_NUMBER : FT_OPEN_BY_DESCRIPTION, native);
    if (s) return s;
    s = FT_SetTimeouts(*native, 5000, 5000);
    if (s) { FT_Close(*native); *native = nullptr; return s; }
    FT_DEVICE actual_type;
    DWORD id;
    char actual_serial[16] = {}, actual_desc[64] = {};
    s = FT_GetDeviceInfo(*native, &actual_type, &id, actual_serial, actual_desc, nullptr);
    if (s || actual_type != selected->Type || id != selected->ID ||
        std::strcmp(actual_serial, selected->SerialNumber) || std::strcmp(actual_desc, selected->Description)) {
        FT_Close(*native); *native = nullptr;
        return s ? s : FTC_DEVICE_NOT_FOUND;
    }
    *type = selected->Type;
    return FTC_SUCCESS;
}

namespace {
int64_t monotonic_ms() {
    timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return int64_t(t.tv_sec) * 1000 + t.tv_nsec / 1000000;
}
struct Reader { FT_HANDLE native; BYTE *data; DWORD count, received; FTC_STATUS status; };
void *read_worker(void *arg) {
    auto *r = static_cast<Reader *>(arg);
    r->status = ftc_read_exact(r->native, r->data, r->count, &r->received);
    return nullptr;
}
}
FTC_STATUS ftc_write_exact(FT_HANDLE native, const BYTE *data, DWORD count) {
    const int64_t deadline = monotonic_ms() + 5000;
    DWORD done = 0;
    while (done < count) {
        DWORD n = 0, request = std::min<DWORD>(4096, count - done);
        FT_STATUS s = FT_Write(native, const_cast<BYTE *>(data + done), request, &n);
        if (s) return s;
        if (n > request) return FTC_IO_ERROR;
        done += n;
        if (done < count && monotonic_ms() >= deadline) return FTC_FAILED_TO_COMPLETE_COMMAND;
        if (!n) Sleep(1);
    }
    return FTC_SUCCESS;
}
FTC_STATUS ftc_read_exact(FT_HANDLE native, BYTE *data, DWORD count, LPDWORD received) {
    const int64_t deadline = monotonic_ms() + 5000;
    *received = 0;
    while (*received < count) {
        DWORD n = 0, request = std::min<DWORD>(32768, count - *received);
        FT_STATUS s = FT_Read(native, data + *received, request, &n);
        if (s) return s;
        if (n > request) return FTC_IO_ERROR;
        *received += n;
        if (*received < count && monotonic_ms() >= deadline) return FTC_FAILED_TO_COMPLETE_COMMAND;
        if (!n) Sleep(1);
    }
    return FTC_SUCCESS;
}
FTC_STATUS ftc_duplex(FT_HANDLE native, const BYTE *out, DWORD out_count,
                      BYTE *in, DWORD in_count, LPDWORD received) {
    *received = 0;
    if (!in_count) return ftc_write_exact(native, out, out_count);
    Reader r = {native, in, in_count, 0, FTC_SUCCESS};
    pthread_t thread;
    if (pthread_create(&thread, nullptr, read_worker, &r)) return FTC_INSUFFICIENT_RESOURCES;
    FTC_STATUS status = ftc_write_exact(native, out, out_count);
    int joined = pthread_join(thread, nullptr);
    *received = r.received;
    return status ? status : (joined ? FTC_IO_ERROR : r.status);
}
