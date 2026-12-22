// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Kaido-MSVC
#pragma once
#include <QClipboard>
#include <QGuiApplication>
#include <QString>
#include <windows.h>
#include <ole2.h>
#include <cstring>
// Native clipboard access: text and privacy markers are published together,
// and only content still owned by our own window is ever cleared.
namespace pass::clipboard {
enum class ClearResult { Cleared, NotOurs, Busy };

// https://learn.microsoft.com/windows/win32/dataxchg/clipboard-formats
inline constexpr const wchar_t* PrivacyFormats[] = {
    L"ExcludeClipboardContentFromMonitorProcessing",
    L"CanIncludeInClipboardHistory",
    L"CanUploadToCloudClipboard",
};

// Another program may hold the clipboard briefly, so retry a few times.
inline bool open(HWND owner, int attempts) {
    for (int i = 0; i < attempts; ++i) {
        if (i) Sleep(20);
        if (OpenClipboard(owner)) return true;
    }
    return false;
}

// Transfers ownership to Windows on success; wipes and frees the block otherwise.
inline bool publish(UINT format, const void* bytes, SIZE_T size) {
    HGLOBAL memory = GlobalAlloc(GMEM_MOVEABLE, size);
    if (!memory) return false;
    if (void* data = GlobalLock(memory)) {
        std::memcpy(data, bytes, size);
        GlobalUnlock(memory);
        if (SetClipboardData(format, memory)) return true;
        if ((data = GlobalLock(memory)) != nullptr) { SecureZeroMemory(data, size); GlobalUnlock(memory); }
    }
    GlobalFree(memory);
    return false;
}

inline bool copy(HWND owner, const QString& text) {
    // Settle any earlier Qt/OLE copy first, or its delayed rendering could replace ours.
    if (QGuiApplication::clipboard()->ownsClipboard() && FAILED(OleFlushClipboard())) return false;
    if (!open(owner, 5)) return false;
    bool ok = EmptyClipboard() != 0;
    // Markers go first: never publish a password that history could record.
    const DWORD no = 0;
    for (const wchar_t* name : PrivacyFormats) {
        const UINT format = ok ? RegisterClipboardFormatW(name) : 0;
        ok = format && publish(format, &no, sizeof(no));
    }
    // QString data is always null-terminated.
    ok = ok && publish(CF_UNICODETEXT, text.utf16(), (static_cast<SIZE_T>(text.size()) + 1) * sizeof(wchar_t));
    if (!ok) EmptyClipboard();
    CloseClipboard();
    return ok;
}

// Cheap enough to poll: does not open the clipboard.
inline bool owned(HWND owner) { return GetClipboardOwner() == owner; }

inline ClearResult clear(HWND owner, const QString& expected, int attempts = 1) {
    if (!open(owner, attempts)) return ClearResult::Busy;
    ClearResult result = ClearResult::NotOurs;
    // Checked while the clipboard is open, so nobody can replace it in between.
    // Any other program that copies, even identical text, takes ownership away.
    if (owned(owner)) {
        if (HANDLE handle = GetClipboardData(CF_UNICODETEXT)) {
            const SIZE_T bytes = (static_cast<SIZE_T>(expected.size()) + 1) * sizeof(wchar_t);
            const void* data = GlobalSize(handle) >= bytes ? GlobalLock(handle) : nullptr;
            const bool same = data && std::memcmp(data, expected.utf16(), bytes) == 0;
            if (data) GlobalUnlock(handle);
            if (same) result = EmptyClipboard() ? ClearResult::Cleared : ClearResult::Busy;
        }
    }
    CloseClipboard();
    return result;
}
}
