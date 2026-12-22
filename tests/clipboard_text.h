// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Kaido-MSVC
#pragma once
#include <QApplication>
#include <QClipboard>
#include <windows.h>
// Qt returns an empty string while another program (often Explorer) holds the
// clipboard. Only report "empty" when there really is no text.
inline QString clipboardText() {
    for (int i = 0; ; ++i) {
        const QString text = QApplication::clipboard()->text();
        if (!text.isEmpty() || !IsClipboardFormatAvailable(CF_UNICODETEXT) || i == 100) return text;
        Sleep(10);
    }
}
