// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Kaido-MSVC
#define PASS_UI_TEST
#include "../src/main.cpp"
#include <QtTest>
#include <future>
#include <thread>

namespace {
const QString Secret = QStringLiteral("Fixture-<Secret>&123");
QString fixture(const pass::Rules&, const std::function<bool()>&) { return Secret; }
QString clipboardText() { return QApplication::clipboard()->text(); }
QPushButton* button(Window& w, const QString& caption) {
    for (auto b : w.findChildren<QPushButton*>()) if (b->text() == caption) return b;
    return nullptr;
}
QCheckBox* autoClearBox(Window& w) {
    for (auto b : w.findChildren<QCheckBox*>()) if (b->text().contains(QStringLiteral("30 秒"))) return b;
    return nullptr;
}
bool shows(Window& w, const QString& text) {
    for (auto l : w.findChildren<QLabel*>()) if (l->text().contains(text)) return true;
    return false;
}
void generate(Window& w) {
    w.findChild<QPushButton*>("primary")->click();
    QTRY_VERIFY(!w.findChild<QPlainTextEdit*>()->toPlainText().isEmpty());
}
void copyAll(Window& w) { button(w, QStringLiteral("複製全部"))->click(); }

// Acts as another program: owns its own window on its own thread and either
// replaces the clipboard, or keeps it open until released.
void onOtherThread(const std::function<void(HWND)>& work) {
    std::thread([&] {
        HWND hwnd = CreateWindowExW(0, L"STATIC", L"", 0, 0, 0, 0, 0, HWND_MESSAGE, nullptr, nullptr, nullptr);
        work(hwnd);
        DestroyWindow(hwnd);
    }).join();
}
class ClipboardHolder {
    std::promise<void> release;
    std::thread thread;
    bool released = false;
public:
    bool holding = false;
    ClipboardHolder() {
        std::promise<bool> opened;
        auto ready = opened.get_future();
        thread = std::thread([this, &opened, done = release.get_future()]() mutable {
            HWND hwnd = CreateWindowExW(0, L"STATIC", L"", 0, 0, 0, 0, 0, HWND_MESSAGE, nullptr, nullptr, nullptr);
            const bool ok = pass::clipboard::open(hwnd, 20);
            opened.set_value(ok);
            done.wait();
            if (ok) CloseClipboard();
            DestroyWindow(hwnd);
        });
        holding = ready.get();
    }
    void letGo() { if (!released) { released = true; release.set_value(); thread.join(); } }
    ~ClipboardHolder() { letGo(); }
};
}

class ClipboardTests : public QObject {
    Q_OBJECT
    QTemporaryDir settings;
private slots:
    void initTestCase() {
        QVERIFY(settings.isValid()); QSettings::setDefaultFormat(QSettings::IniFormat);
        QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, settings.path());
        QCoreApplication::setOrganizationName("PassClipboardTests"); QCoreApplication::setApplicationName("Clipboard");
    }
    void init() { QSettings().clear(); }
    void cleanupTestCase() { QApplication::clipboard()->clear(); }

    void privacyMarkers() {
        Window w(fixture); generate(w); copyAll(w);
        QCOMPARE(clipboardText(), Secret);
        QVERIFY(pass::clipboard::open(nullptr, 20));
        QStringList wrong;
        for (const wchar_t* name : {L"ExcludeClipboardContentFromMonitorProcessing", L"CanIncludeInClipboardHistory", L"CanUploadToCloudClipboard"}) {
            HANDLE handle = GetClipboardData(RegisterClipboardFormatW(name));
            const auto value = handle && GlobalSize(handle) >= sizeof(DWORD) ? static_cast<const DWORD*>(GlobalLock(handle)) : nullptr;
            if (!value || *value != 0) wrong += QString::fromWCharArray(name);
            if (value) GlobalUnlock(handle);
        }
        CloseClipboard();
        QVERIFY2(wrong.isEmpty(), qPrintable(wrong.join(' ')));
    }
    void copyAfterQtCopy() {
        // A pending Qt/OLE copy from an input field must not replace ours.
        Window w(fixture); generate(w);
        QApplication::clipboard()->setText("earlier Qt copy"); copyAll(w);
        QCoreApplication::processEvents(); QCOMPARE(clipboardText(), Secret);
    }
    void failedCopyIsReported() {
        Window w(fixture); generate(w);
        QApplication::clipboard()->setText("before");
        {
            ClipboardHolder other; QVERIFY(other.holding);
            copyAll(w);
        }
        QVERIFY(shows(w, QStringLiteral("無法複製"))); QVERIFY(!shows(w, QStringLiteral("已複製")));
        QVERIFY(!w.findChild<QTimer*>("clipboardTimer")->isActive());
        QCOMPARE(clipboardText(), QString("before"));
    }
    void foreignContentSurvives_data() {
        QTest::addColumn<QString>("content");
        QTest::newRow("different") << QStringLiteral("other program");
        QTest::newRow("identical") << Secret;
    }
    void foreignContentSurvives() {
        QFETCH(QString, content);
        {
            Window w(fixture); generate(w); copyAll(w);
            onOtherThread([&](HWND hwnd) {
                if (!pass::clipboard::open(hwnd, 20)) return;
                EmptyClipboard();
                pass::clipboard::publish(CF_UNICODETEXT, content.utf16(), (static_cast<SIZE_T>(content.size()) + 1) * sizeof(wchar_t));
                CloseClipboard();
            });
            w.findChild<QTimer*>("clipboardTimer")->start(1); QTest::qWait(50);
            QCOMPARE(clipboardText(), content);
        }
        QCOMPARE(clipboardText(), content);
    }
    void busyClipboardIsRetried() {
        Window w(fixture); generate(w); copyAll(w);
        auto timer = w.findChild<QTimer*>("clipboardTimer");
        {
            ClipboardHolder other; QVERIFY(other.holding);
            timer->start(1); QTest::qWait(250);
            QVERIFY(timer->isActive());
        }
        QTRY_VERIFY(clipboardText().isEmpty());
        QTRY_VERIFY(!timer->isActive());
    }
    void retriesAreBounded() {
        Window w(fixture); generate(w); copyAll(w);
        auto timer = w.findChild<QTimer*>("clipboardTimer");
        ClipboardHolder other; QVERIFY(other.holding);
        timer->start(1);
        QTRY_VERIFY_WITH_TIMEOUT(!timer->isActive(), 9000);
        QVERIFY(shows(w, QStringLiteral("無法清除剪貼簿")));
    }
    void toggleAutoClearAfterCopy() {
        Window w(fixture); generate(w); copyAll(w);
        auto timer = w.findChild<QTimer*>("clipboardTimer"); auto box = autoClearBox(w); QVERIFY(box);
        QVERIFY(timer->isActive());
        box->setChecked(false); QVERIFY(!timer->isActive()); QCOMPARE(clipboardText(), Secret);
        box->setChecked(true); QVERIFY(timer->isActive()); QCOMPARE(timer->interval(), 30000); QVERIFY(timer->remainingTime() > 29000);
        timer->start(1); QTRY_VERIFY(clipboardText().isEmpty());
        // Nothing is tracked any more, so toggling must not start another countdown.
        box->setChecked(false); box->setChecked(true); QVERIFY(!timer->isActive());
    }
    void closing_data() {
        QTest::addColumn<bool>("automatic");
        QTest::newRow("auto-clear on") << true;
        QTest::newRow("auto-clear off") << false;
    }
    void closing() {
        QFETCH(bool, automatic);
        {
            Window w(fixture); generate(w); autoClearBox(w)->setChecked(automatic); copyAll(w);
            QCOMPARE(clipboardText(), Secret);
        }
        QCOMPARE(clipboardText(), automatic ? QString() : Secret);
    }
    void explicitClearIgnoresAutoClear_data() {
        QTest::addColumn<bool>("switchTab");
        QTest::newRow("clear button") << false;
        QTest::newRow("tab switch") << true;
    }
    void explicitClearIgnoresAutoClear() {
        QFETCH(bool, switchTab);
        Window w(fixture); generate(w); autoClearBox(w)->setChecked(false); copyAll(w);
        QCOMPARE(clipboardText(), Secret);
        if (switchTab) w.findChild<QTabWidget*>("modeTabs")->setCurrentIndex(1);
        else button(w, QStringLiteral("清除結果"))->click();
        QVERIFY(clipboardText().isEmpty());
    }
};
QTEST_MAIN(ClipboardTests)
#include "clipboard_test.moc"
