// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Kaido-MSVC
#define PASS_UI_TEST
#include "../src/main.cpp"
#include "clipboard_text.h"
#include <QtTest>
#include <future>
#include <thread>

namespace {
const QString Secret = QStringLiteral("Fixture-<Secret>&123");
QString fixture(const pass::Rules&, const std::function<bool()>&) { return Secret; }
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
void copyOnce(Window& w) { button(w, QStringLiteral("複製全部"))->click(); }
// Windows itself may hold the clipboard for a moment after a change. Like a user, press again.
void copyAll(Window& w) {
    copyOnce(w);
    for (int i = 0; i < 20 && shows(w, QStringLiteral("無法複製")); ++i) { QTest::qWait(30); copyOnce(w); }
}

QString status(Window& w) { return w.findChild<QLabel*>("copyStatus")->text(); }
QString secondsLeft(int n) { return QStringLiteral("已複製；%1 秒後清除剪貼簿。").arg(n); }
bool timersIdle(Window& w) {
    return !w.findChild<QTimer*>("clipboardTimer")->isActive() && !w.findChild<QTimer*>("clipboardCountdown")->isActive();
}
// Replaces the clock of the countdown, so no test waits 30 seconds.
struct FakeClock {
    qint64 now = 1000;
    FakeClock() { Window::testClockMs = &now; }
    ~FakeClock() { Window::testClockMs = nullptr; }
};

// Acts as another program: owns its own window on its own thread and either
// replaces the clipboard, or keeps it open until released.
void onOtherThread(const std::function<void(HWND)>& work) {
    std::thread([&] {
        HWND hwnd = CreateWindowExW(0, L"STATIC", L"", 0, 0, 0, 0, 0, HWND_MESSAGE, nullptr, nullptr, nullptr);
        work(hwnd);
        DestroyWindow(hwnd);
    }).join();
}
void copyElsewhere(const QString& content) {
    onOtherThread([&](HWND hwnd) {
        if (!pass::clipboard::open(hwnd, 20)) return;
        EmptyClipboard();
        pass::clipboard::publish(CF_UNICODETEXT, content.utf16(), (static_cast<SIZE_T>(content.size()) + 1) * sizeof(wchar_t));
        CloseClipboard();
    });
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
            copyOnce(w);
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
            copyElsewhere(content);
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
            QCOMPARE(status(w), QStringLiteral("剪貼簿使用中，正在重試清除…"));
            QVERIFY(!w.findChild<QTimer*>("clipboardCountdown")->isActive());
        }
        QTRY_VERIFY(clipboardText().isEmpty());
        QTRY_COMPARE(status(w), QStringLiteral("剪貼簿已清除。"));
        QTRY_VERIFY(!timer->isActive());
    }
    void retriesAreBounded() {
        Window w(fixture); generate(w); copyAll(w);
        auto timer = w.findChild<QTimer*>("clipboardTimer");
        ClipboardHolder other; QVERIFY(other.holding);
        timer->start(1);
        QTRY_VERIFY_WITH_TIMEOUT(!timer->isActive(), 9000);
        QVERIFY(shows(w, QStringLiteral("無法清除剪貼簿")));
        QVERIFY(!shows(w, QStringLiteral("已清除"))); QVERIFY(timersIdle(w));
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
        QTRY_VERIFY(clipboardText().isEmpty());
    }

    void countdownFollowsTheClock() {
        FakeClock clock; Window w(fixture); generate(w); copyAll(w);
        QCOMPARE(status(w), secondsLeft(30));
        // Skipped seconds are skipped on screen too: nothing is counted tick by tick.
        clock.now += 1000; QTRY_COMPARE(status(w), secondsLeft(29));
        clock.now += 11300; QTRY_COMPARE(status(w), secondsLeft(18));
        clock.now += 17699; QTRY_COMPARE(status(w), secondsLeft(1));
        QCOMPARE(clipboardText(), Secret);
        clock.now += 1; QTRY_COMPARE(status(w), QStringLiteral("剪貼簿已清除。"));
        QVERIFY(clipboardText().isEmpty()); QVERIFY(timersIdle(w));
    }
    void copyingAgainRestartsCountdown() {
        FakeClock clock; Window w(fixture); generate(w); copyAll(w);
        clock.now += 20000; QTRY_COMPARE(status(w), secondsLeft(10));
        w.findChild<QPushButton*>("copySingle")->click(); QCOMPARE(status(w), secondsLeft(30));
        clock.now += 20000; QTRY_COMPARE(status(w), secondsLeft(10)); QCOMPARE(clipboardText(), Secret);
    }
    void togglingStopsAndRestartsCountdown() {
        FakeClock clock; Window w(fixture); generate(w); copyAll(w);
        clock.now += 20000; QTRY_COMPARE(status(w), secondsLeft(10));
        autoClearBox(w)->setChecked(false);
        QCOMPARE(status(w), QStringLiteral("已複製；不會自動清除。")); QVERIFY(timersIdle(w));
        clock.now += 60000; QTest::qWait(300); QCOMPARE(clipboardText(), Secret);
        autoClearBox(w)->setChecked(true); QCOMPARE(status(w), secondsLeft(30));
        clock.now += 30000; QTRY_COMPARE(status(w), QStringLiteral("剪貼簿已清除。")); QVERIFY(clipboardText().isEmpty());
    }
    void noCountdownWithoutAutoClear() {
        Window w(fixture); generate(w); autoClearBox(w)->setChecked(false); copyAll(w);
        QCOMPARE(status(w), QStringLiteral("已複製。")); QVERIFY(timersIdle(w));
    }
    void replacedDuringCountdown_data() { foreignContentSurvives_data(); }
    void replacedDuringCountdown() {
        QFETCH(QString, content);
        FakeClock clock; Window w(fixture); generate(w); copyAll(w); copyElsewhere(content);
        QTRY_COMPARE(status(w), QStringLiteral("剪貼簿已由其他複製取代。")); QVERIFY(timersIdle(w));
        clock.now += 60000; QTest::qWait(300); QCOMPARE(clipboardText(), content);
    }
    void explicitClearRemovesCountdown_data() { explicitClearIgnoresAutoClear_data(); }
    void explicitClearRemovesCountdown() {
        QFETCH(bool, switchTab);
        Window w(fixture); generate(w); copyAll(w); QVERIFY(!timersIdle(w));
        if (switchTab) w.findChild<QTabWidget*>("modeTabs")->setCurrentIndex(1);
        else button(w, QStringLiteral("清除結果"))->click();
        QTRY_VERIFY(timersIdle(w)); QVERIFY(clipboardText().isEmpty()); QVERIFY(status(w).isEmpty());
        QTest::qWait(300); QVERIFY(status(w).isEmpty());
    }
    void explicitClearIsRetriedQuietly() {
        Window w(fixture); generate(w); copyAll(w);
        {
            ClipboardHolder other; QVERIFY(other.holding);
            button(w, QStringLiteral("清除結果"))->click();
            QCOMPARE(status(w), QStringLiteral("剪貼簿使用中，正在重試清除…"));
        }
        QTRY_VERIFY(timersIdle(w)); QVERIFY(clipboardText().isEmpty()); QVERIFY(status(w).isEmpty());
    }
    void failedCopyKeepsItsMessage() {
        Window w(fixture); generate(w); copyAll(w);
        { ClipboardHolder other; QVERIFY(other.holding); copyOnce(w); }
        QTest::qWait(300); QVERIFY(status(w).startsWith(QStringLiteral("無法複製")));
        // The earlier copy is still cleared.
        auto timer = w.findChild<QTimer*>("clipboardTimer"); QVERIFY(timer->isActive()); timer->start(1);
        QTRY_COMPARE(status(w), QStringLiteral("剪貼簿已清除。")); QVERIFY(clipboardText().isEmpty());
    }
    void generatingKeepsCountdown() {
        FakeClock clock; Window w(fixture); generate(w); copyAll(w); clock.now += 5000;
        generate(w); QCOMPARE(status(w), secondsLeft(25));
    }
    void messagesDoNotMoveLayout_data() {
        QTest::addColumn<int>("width");
        for (int width : {400, 700, 1040}) QTest::addRow("%d", width) << width;
    }
    void messagesDoNotMoveLayout() {
        QFETCH(int, width);
        Window w(fixture); w.resize(width, 700); w.show(); generate(w); QCoreApplication::processEvents();
        auto label = w.findChild<QLabel*>("copyStatus"); auto out = w.findChild<QPlainTextEdit*>();
        label->clear(); QTest::qWait(20);
        const QRect labelBefore = label->geometry(), outBefore = out->geometry(); const QSize windowBefore = w.size();
        QStringList texts = copytext::All; for (int n : {1, 9, 10, 29}) texts += secondsLeft(n);
        for (const QString& text : texts) {
            label->setText(text); QTest::qWait(20);
            QCOMPARE(label->geometry(), labelBefore); QCOMPARE(out->geometry(), outBefore); QCOMPARE(w.size(), windowBefore);
            QVERIFY(label->fontMetrics().boundingRect(0, 0, label->width(), 10000, Qt::TextWordWrap, text).height() <= label->height());
        }
    }
};
QTEST_MAIN(ClipboardTests)
#include "clipboard_test.moc"
