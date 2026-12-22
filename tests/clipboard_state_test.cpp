// Deterministic window-state regressions. The Win32 clipboard is replaced by a fake and Qt runs
// on the "offscreen" platform, so these tests never read or change the user's clipboard.
#define PASS_UI_TEST
#include <QtWidgets>
#include <windows.h>
#include <ole2.h>
#include <map>
#include <string>
#include <utility>
#include "../src/generation.h"

// Lets a worker finish exactly between two reads of the flag, if the code reads it twice.
struct ObservedBusy {
    std::function<void()> afterBusyRead;
    bool load() {
        const bool value=generationBusy.load();
        if(value && afterBusyRead)std::exchange(afterBusyRead,{})();
        return value;
    }
};
inline ObservedBusy observedBusy;

namespace fake {
std::map<UINT,HGLOBAL> data;
std::map<std::wstring,UINT> formats;
HWND owner=nullptr, opener=nullptr;
DWORD sequence=1;
bool locked=false, setFails=false, emptyFails=false;
void discard(){for(auto& item:data)GlobalFree(item.second);data.clear();}
BOOL WINAPI open(HWND window){if(locked)return FALSE;opener=window;return TRUE;}
BOOL WINAPI close(){return TRUE;}
BOOL WINAPI empty(){if(emptyFails)return FALSE;discard();owner=opener;++sequence;return TRUE;}
HANDLE WINAPI set(UINT format,HANDLE memory){if(setFails && format==CF_UNICODETEXT)return nullptr;data[format]=memory;++sequence;return memory;}
HANDLE WINAPI get(UINT format){const auto found=data.find(format);return found==data.end()?nullptr:found->second;}
DWORD WINAPI number(){return sequence;}
HWND WINAPI currentOwner(){return owner;}
UINT WINAPI registerFormat(LPCWSTR name){auto& id=formats[name];if(!id)id=0xC000+static_cast<UINT>(formats.size());return id;}
HRESULT WINAPI flush(){return S_OK;}
// Another application copied something.
void replace(){discard();owner=nullptr;++sequence;}
QString text(){
    const HANDLE memory=get(CF_UNICODETEXT);if(!memory)return {};
    const auto value=static_cast<const wchar_t*>(GlobalLock(memory));const QString result=QString::fromWCharArray(value);
    GlobalUnlock(memory);return result;
}
bool excludedFromHistory(){
    for(auto name:{L"ExcludeClipboardContentFromMonitorProcessing",L"CanIncludeInClipboardHistory",L"CanUploadToCloudClipboard"}){
        const HANDLE memory=get(registerFormat(name));if(!memory)return false;
        const DWORD value=*static_cast<const DWORD*>(GlobalLock(memory));GlobalUnlock(memory);if(value)return false;
    }
    return true;
}
void reset(){discard();owner=opener=nullptr;++sequence;locked=setFails=emptyFails=false;}
}
#define generationBusy observedBusy
#define OpenClipboard fake::open
#define CloseClipboard fake::close
#define EmptyClipboard fake::empty
#define SetClipboardData fake::set
#define GetClipboardData fake::get
#define GetClipboardSequenceNumber fake::number
#define GetClipboardOwner fake::currentOwner
#define RegisterClipboardFormatW fake::registerFormat
#define OleFlushClipboard fake::flush
#include "../src/main.cpp"
#undef generationBusy
#include <QtTest>

namespace {
std::atomic_bool finishWorker{false}, workerStarted{false};
QString blockingGenerator(const pass::Rules&,const std::function<bool()>&){
    workerStarted=true;while(!finishWorker.load())std::this_thread::sleep_for(std::chrono::milliseconds(1));
    return QStringLiteral("Abc!2345");
}
QPushButton* button(Window& w,const QString& text){for(auto b:w.findChildren<QPushButton*>())if(b->text()==pass::uiText(text))return b;return nullptr;}
QCheckBox* box(Window& w,const QString& text){for(auto b:w.findChildren<QCheckBox*>())if(b->text()==pass::uiText(text))return b;return nullptr;}
// The status label is the only other label next to the result length.
QString status(Window& w){auto length=w.findChild<QLabel*>("resultLength");for(auto l:length->parentWidget()->findChildren<QLabel*>(Qt::FindDirectChildrenOnly))if(l!=length)return l->text();return {};}
QTimer* clearTimer(Window& w){return w.findChild<QTimer*>("clipboardTimer");}
QCheckBox* autoClear(Window& w){return box(w,QStringLiteral("複製後 30 秒清除剪貼簿"));}
void setLanguage(Window& w,const char* code){auto combo=w.findChild<QComboBox*>("uiLanguage");combo->setCurrentIndex(combo->findData(code));}
bool generate(Window& w,int count=1){
    w.findChild<QSpinBox*>("characterBatch")->setValue(count);auto output=w.findChild<QPlainTextEdit*>();
    w.findChild<QPushButton*>("primary")->click();return QTest::qWaitFor([&]{return !output->toPlainText().isEmpty();},5000);
}
void copyAll(Window& w){button(w,QStringLiteral("複製全部"))->click();}
// Qt reports changes made by other applications through this signal.
void notifyReplaced(){fake::replace();emit QApplication::clipboard()->dataChanged();}
const QString Countdown=QStringLiteral("已複製；%1 秒後安全清除。"), NotAutomatic=QStringLiteral("已複製；不會自動清除。"),
    Replaced=QStringLiteral("剪貼簿已由其他複製取代。"), Retrying=QStringLiteral("剪貼簿使用中，正在重試清除…"),
    ClearFailed=QStringLiteral("無法清除剪貼簿；密碼可能仍在剪貼簿，請自行清除。"), CopyFailed=QStringLiteral("無法複製；剪貼簿目前無法存取。"),
    CopyFailedEarlierKept=QStringLiteral("這次複製失敗；剪貼簿仍是前一次複製的內容，會照原定時間清除。");
bool showsCountdown(Window& w){
    const QStringList parts=pass::uiText(Countdown).split("%1");const QString text=status(w);
    return text.startsWith(parts[0]) && text.endsWith(parts[1]) && text.size()>parts[0].size()+parts[1].size();
}
}

class ClipboardStateTests:public QObject {
    Q_OBJECT
    QTemporaryDir settingsDir;
private slots:
    void initTestCase(){
        // Never continue on a platform that could reach the real clipboard.
        QCOMPARE(QGuiApplication::platformName(),QStringLiteral("offscreen"));QVERIFY(settingsDir.isValid());
        QSettings::setDefaultFormat(QSettings::IniFormat);QSettings::setPath(QSettings::IniFormat,QSettings::UserScope,settingsDir.path());
        QCoreApplication::setOrganizationName("PassTests");QCoreApplication::setApplicationName("ClipboardState");applyAppearance(*qApp);
    }
    void init(){
        QTRY_VERIFY_WITH_TIMEOUT(!generationBusy.load(),12000);
        observedBusy.afterBusyRead={};fake::reset();QSettings().clear();QSettings().setValue("ui/language","zh-TW");QSettings().sync();
    }
    void buttonRecovers_data(){
        QTest::addColumn<QString>("action");
        for(auto action:{"cancel","tab","algorithm","clear","timeout"})QTest::newRow(action)<<QString(action);
    }
    void buttonRecovers(){
        QFETCH(QString,action);finishWorker=workerStarted=false;Window w(blockingGenerator);
        const auto release=qScopeGuard([]{finishWorker=true;});
        auto generate=w.findChild<QPushButton*>("primary");auto cancel=button(w,QStringLiteral("取消產生"));
        generate->click();QTRY_VERIFY(workerStarted.load());
        if(action=="cancel")cancel->click();
        else if(action=="tab")w.findChild<QTabWidget*>("modeTabs")->setCurrentIndex(1);
        else if(action=="algorithm")w.findChild<QComboBox*>("randomAlgorithm")->setCurrentIndex(2);
        else if(action=="clear")button(w,QStringLiteral("清除結果"))->click();
        else QTRY_VERIFY_WITH_TIMEOUT(!cancel->isEnabled(),12000);
        QVERIFY(!generate->isEnabled());
        observedBusy.afterBusyRead=[]{finishWorker=true;while(generationBusy.load())std::this_thread::yield();};
        QTRY_VERIFY(!observedBusy.afterBusyRead);
        QTRY_VERIFY_WITH_TIMEOUT(generate->isEnabled(),1000);
    }
    void autoClearToggleMessages(){
        Window w;QVERIFY(generate(w));copyAll(w);QTRY_VERIFY(showsCountdown(w));QVERIFY(clearTimer(w)->isActive());
        autoClear(w)->setChecked(false);QVERIFY(!clearTimer(w)->isActive());QCOMPARE(status(w),NotAutomatic);
        QTest::qWait(300);QCOMPARE(status(w),NotAutomatic);QVERIFY(!fake::text().isEmpty());
        autoClear(w)->setChecked(true);QVERIFY(showsCountdown(w));QVERIFY(clearTimer(w)->isActive());QCOMPARE(clearTimer(w)->interval(),30000);
        clearTimer(w)->start(1);QTRY_COMPARE(status(w),QStringLiteral("剪貼簿已安全清除。"));QVERIFY(fake::text().isEmpty());
    }
    void replacementIsReported(){
        Window w;QVERIFY(generate(w));
        autoClear(w)->setChecked(false);copyAll(w);QCOMPARE(status(w),QStringLiteral("已複製。"));
        notifyReplaced();QCOMPARE(status(w),Replaced);
        // Toggling must not claim that the replaced password is still being tracked.
        autoClear(w)->setChecked(true);QCOMPARE(status(w),Replaced);QVERIFY(!clearTimer(w)->isActive());
        copyAll(w);QTRY_VERIFY(showsCountdown(w));fake::replace();QTRY_COMPARE(status(w),Replaced);QVERIFY(!clearTimer(w)->isActive());
    }
    void persistentLockWarns(){
        Window w;QVERIFY(generate(w));copyAll(w);fake::locked=true;clearTimer(w)->start(1);
        QTRY_COMPARE(status(w),Retrying);
        for(auto code:{"en","ja","zh-TW"}){setLanguage(w,code);QCOMPARE(status(w),pass::uiText(Retrying));}
        QTRY_COMPARE_WITH_TIMEOUT(status(w),ClearFailed,8000);QVERIFY(!clearTimer(w)->isActive());QVERIFY(!fake::text().isEmpty());
        for(auto code:{"en","ja","zh-TW"}){setLanguage(w,code);QCOMPARE(status(w),pass::uiText(ClearFailed));}
        QTest::qWait(300);QCOMPARE(status(w),ClearFailed);
    }
    void failedCopyKeepsEarlierSchedule(){
        Window w;QVERIFY(generate(w));copyAll(w);const QString first=fake::text();QVERIFY(!first.isEmpty());
        QTest::qWait(700);QVERIFY(generate(w));
        fake::locked=true;copyAll(w);fake::locked=false;
        const QString kept=status(w);QTest::qWait(500);
        // Neither the countdown nor "replaced" may hide the failure, and the 30 seconds are not restarted.
        QCOMPARE(status(w),kept);QVERIFY(!showsCountdown(w));QVERIFY(status(w)!=Replaced);
        QCOMPARE(fake::text(),first);QVERIFY(clearTimer(w)->isActive());QCOMPARE(clearTimer(w)->interval(),30000);
        QVERIFY(clearTimer(w)->remainingTime()<29000);
        QCOMPARE(status(w),pass::uiText(CopyFailedEarlierKept));
        for(auto code:{"en","ja","zh-TW"}){setLanguage(w,code);QCOMPARE(status(w),pass::uiText(CopyFailedEarlierKept));}
        // Toggling keeps the failure visible instead of claiming "copied".
        autoClear(w)->setChecked(false);QCOMPARE(status(w),CopyFailed);autoClear(w)->setChecked(true);QCOMPARE(status(w),CopyFailedEarlierKept);
        clearTimer(w)->start(1);QTRY_VERIFY(fake::text().isEmpty());QCOMPARE(status(w),QStringLiteral("剪貼簿已安全清除。"));
        // The next copy works normally.
        copyAll(w);QVERIFY(!fake::text().isEmpty());QTRY_VERIFY(showsCountdown(w));
    }
    void failedCopyEndsLostTracking_data(){
        QTest::addColumn<bool>("emptied");QTest::newRow("emptied-but-not-written")<<true;QTest::newRow("replaced-by-another-app")<<false;
    }
    void failedCopyEndsLostTracking(){
        QFETCH(bool,emptied);Window w;QVERIFY(generate(w));copyAll(w);QVERIFY(clearTimer(w)->isActive());
        if(emptied)fake::setFails=true;else {fake::replace();fake::locked=true;}
        copyAll(w);
        QVERIFY(!clearTimer(w)->isActive());QVERIFY(!w.findChild<QTimer*>("clipboardCountdown")->isActive());
        QCOMPARE(status(w),CopyFailed);QTest::qWait(400);QCOMPARE(status(w),CopyFailed);QVERIFY(fake::text().isEmpty());
    }
    void messagesFollowLanguage_data(){
        QTest::addColumn<QString>("source");
        for(const auto& source:{Countdown,QStringLiteral("已複製。"),NotAutomatic,Replaced,QStringLiteral("剪貼簿已安全清除。"),CopyFailed})
            QTest::newRow(source.toUtf8().constData())<<source;
    }
    void messagesFollowLanguage(){
        QFETCH(QString,source);Window w;QVERIFY(generate(w));
        if(source==QStringLiteral("已複製。"))autoClear(w)->setChecked(false);
        if(source==CopyFailed)fake::locked=true;
        copyAll(w);
        if(source==NotAutomatic)autoClear(w)->setChecked(false);
        if(source==Replaced)notifyReplaced();
        if(source==QStringLiteral("剪貼簿已安全清除。")){clearTimer(w)->start(1);QTRY_COMPARE(status(w),source);}
        for(auto code:{"en","ja","zh-TW"}){
            setLanguage(w,code);
            if(QString(code)!="zh-TW")QVERIFY(pass::uiText(source)!=source);
            if(source==Countdown)QVERIFY2(showsCountdown(w),code);else QCOMPARE(status(w),pass::uiText(source));
        }
    }
};
int main(int argc,char** argv){
    qputenv("QT_QPA_PLATFORM","offscreen");
    QApplication app(argc,argv);ClipboardStateTests tests;return QTest::qExec(&tests,argc,argv);
}
#include "clipboard_state_test.moc"
