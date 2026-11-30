// Windhawk API replacement for the unit tests: settings read as defaults, and
// stored values live in memory.
#pragma once
#ifndef WINVER
#define WINVER 0x0A00
#define _WIN32_WINNT 0x0A00
#endif
#include <windows.h>

#include <algorithm>
#include <cwchar>
#include <map>
#include <string>

#define Wh_Log(...) ((void)0)

inline std::map<std::wstring, std::wstring>& TestStore() {
    static std::map<std::wstring, std::wstring> store;
    return store;
}

inline int Wh_GetIntSetting(PCWSTR, ...) {
    return 0;
}

inline PCWSTR Wh_GetStringSetting(PCWSTR, ...) {
    return L"";
}

inline void Wh_FreeStringSetting(PCWSTR) {}

inline size_t Wh_GetStringValue(PCWSTR name, PWSTR buffer, size_t chars) {
    const std::wstring& value = TestStore()[name];
    size_t n = std::min(value.size(), chars - 1);
    wmemcpy(buffer, value.c_str(), n);
    buffer[n] = L'\0';
    return n;
}

inline BOOL Wh_SetStringValue(PCWSTR name, PCWSTR value) {
    TestStore()[name] = value;
    return TRUE;
}

// Integers live in the same store, as text, like in Windhawk's INI storage.
inline int Wh_GetIntValue(PCWSTR name, int defaultValue) {
    auto it = TestStore().find(name);
    return it == TestStore().end() || it->second.empty() ? defaultValue : std::stoi(it->second);
}

inline BOOL Wh_SetIntValue(PCWSTR name, int value) {
    TestStore()[name] = std::to_wstring(value);
    return TRUE;
}

inline BOOL Wh_SetFunctionHook(void*, void*, void**) {
    return TRUE;
}

inline BOOL Wh_DeleteValue(PCWSTR name) {
    TestStore().erase(name);
    return TRUE;
}
