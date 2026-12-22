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
};
int main(int argc,char** argv){
    qputenv("QT_QPA_PLATFORM","offscreen");
    QApplication app(argc,argv);ClipboardStateTests tests;return QTest::qExec(&tests,argc,argv);
}
#include "clipboard_state_test.moc"
