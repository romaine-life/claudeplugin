// house: os
// claudeplugin's one OS call: reading its environment variable (Nelson, 2026-12-08: a small
// library whose Rust called the OS itself keeps those calls in one marked file, kb
// c-world-platforms). On Windows the wide environment, converted to UTF-8 (kb c-world-unicode).
#include "claudeplugin_os.h"

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

void claudeplugin_os_getenv(str name, struct buf *out) {
    struct allocator *a = alloc_heap();
    int wide_name_len = MultiByteToWideChar(CP_UTF8, 0, name.ptr, (int)name.len, nullptr, 0);
    if (wide_name_len <= 0) {
        return;
    }
    wchar_t *wide_name = ALLOC(a, wchar_t, (size_t)wide_name_len + 1);
    MultiByteToWideChar(CP_UTF8, 0, name.ptr, (int)name.len, wide_name, wide_name_len);
    wide_name[wide_name_len] = L'\0';

    // The value's size, terminating zero included, or 0 when the variable isn't set; it is asked
    // again when it grew between the two calls.
    DWORD size = GetEnvironmentVariableW(wide_name, nullptr, 0);
    wchar_t *value = nullptr;
    DWORD got = 0;
    while (size > 0) {
        value = ALLOC(a, wchar_t, size);
        got = GetEnvironmentVariableW(wide_name, value, size);
        if (got < size) {
            break;
        }
        ALLOC_DROP(a, value, size);
        value = nullptr;
        size = got;
    }
    if (value != nullptr && got > 0) {
        int len = WideCharToMultiByte(CP_UTF8, 0, value, (int)got, nullptr, 0, nullptr, nullptr);
        if (len > 0) {
            char *utf8 = ALLOC(a, char, (size_t)len);
            WideCharToMultiByte(CP_UTF8, 0, value, (int)got, utf8, len, nullptr, nullptr);
            buf_put(out, (str){utf8, (size_t)len});
            ALLOC_DROP(a, utf8, (size_t)len);
        }
    }
    if (value != nullptr) {
        ALLOC_DROP(a, value, size);
    }
    ALLOC_DROP(a, wide_name, (size_t)wide_name_len + 1);
}

#else
#include <stdlib.h>

void claudeplugin_os_getenv(str name, struct buf *out) {
    struct allocator *a = alloc_heap();
    char *zero_terminated = ALLOC(a, char, name.len + 1);
    for (size_t i = 0; i < name.len; i++) {
        zero_terminated[i] = name.ptr[i];
    }
    zero_terminated[name.len] = '\0';
    const char *value = getenv(zero_terminated);
    if (value != nullptr) {
        buf_put(out, str_from(value));
    }
    ALLOC_DROP(a, zero_terminated, name.len + 1);
}

#endif
