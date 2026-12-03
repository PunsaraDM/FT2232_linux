/* POSIX adaptation for FTDI FTC MPSSE source; FTDI notices remain in upstream/. */
#pragma once
#include <sys/time.h>
#include <time.h>
#include <unistd.h>
#include <sched.h>
#include <pthread.h>
#include <errno.h>
#include <stdint.h>
#include <cstring>
#include <cstdlib>
#include <cstdio>
#include <cctype>
#include <new>
#include <stdexcept>
#include <algorithm>
#include "ftd2xx.h"
#include "FTCJTAG.h"

typedef pthread_mutex_t CRITICAL_SECTION;
inline void InitializeCriticalSection(CRITICAL_SECTION *m) {
    pthread_mutexattr_t attr;
    if (pthread_mutexattr_init(&attr)) throw std::runtime_error("mutex attr");
    int err = pthread_mutexattr_settype(&attr, PTHREAD_MUTEX_RECURSIVE);
    if (!err) err = pthread_mutex_init(m, &attr);
    pthread_mutexattr_destroy(&attr);
    if (err) throw std::runtime_error("mutex init");
}
inline void DeleteCriticalSection(CRITICAL_SECTION *m) { pthread_mutex_destroy(m); }
class FtcLock {
    CRITICAL_SECTION *mutex;
public:
    explicit FtcLock(CRITICAL_SECTION *m): mutex(m) {
        if (pthread_mutex_lock(m)) throw std::runtime_error("mutex lock");
    }
    ~FtcLock() { pthread_mutex_unlock(mutex); }
    FtcLock(const FtcLock&) = delete;
    FtcLock& operator=(const FtcLock&) = delete;
};
inline DWORD GetCurrentProcessId() { return static_cast<DWORD>(getpid()); }
inline void Sleep(DWORD ms) {
    if (!ms) { sched_yield(); return; }
    timespec t = {static_cast<time_t>(ms / 1000), static_cast<long>(ms % 1000) * 1000000L};
    while (nanosleep(&t, &t) && errno == EINTR) {}
}
/* SYSTEMTIME is a timeval in FTDI's Linux WinTypes.h. Store monotonic time. */
inline void GetLocalTime(SYSTEMTIME *t) {
    timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);
    t->tv_sec = now.tv_sec; t->tv_usec = now.tv_nsec / 1000;
}
inline char *strupr(char *s) {
    for (char *p = s; *p; ++p) *p = static_cast<char>(std::toupper(static_cast<unsigned char>(*p)));
    return s;
}
template<size_t N> inline void strcpy_s(char (&dst)[N], const char *s) {
    size_t n = std::strlen(s);
    if (n >= N) throw std::length_error("string bounds");
    std::memcpy(dst, s, n + 1);
}
FT_HANDLE ftc_native_handle(FTC_HANDLE token);
FTC_HANDLE ftc_register_handle(FT_HANDLE native);
FTC_STATUS ftc_close_handle(FTC_HANDLE token);
void ftc_close_all();
char ftc_channel(const FT_DEVICE_LIST_INFO_NODE& node);
FT_STATUS ftc_device_list(FT_DEVICE_LIST_INFO_NODE *nodes, LPDWORD count);
FT_STATUS ftc_device_detail(DWORD index, LPDWORD flags, LPDWORD type, LPDWORD id,
                           LPDWORD loc, void *serial, void *description, FT_HANDLE *native);
FTC_STATUS ftc_enumerate(bool high, LPDWORD count, DWORD *indices, bool unopened = false);
FTC_STATUS ftc_name(bool high, DWORD index, LPSTR name, DWORD capacity,
                    LPDWORD loc, LPSTR channel, DWORD channel_capacity, LPDWORD type);
FTC_STATUS ftc_open_selected(LPSTR name, DWORD location, const char *channel,
                            bool high, FT_HANDLE *native, LPDWORD type);
FTC_STATUS ftc_write_exact(FT_HANDLE native, const BYTE *data, DWORD count);
FTC_STATUS ftc_read_exact(FT_HANDLE native, BYTE *data, DWORD count, LPDWORD received);
FTC_STATUS ftc_duplex(FT_HANDLE native, const BYTE *out, DWORD out_count,
                      BYTE *in, DWORD in_count, LPDWORD received);
