#define PASS_UI_TEST
#include "../src/main.cpp"
#include <QtTest>
#include <cmath>

namespace {
const QString symbols="!@#$%^&*()-_=+[]{};:,.?/~<>|";
QString clipboardFixture(const pass::Rules&,const std::function<bool()>&) { return symbols; }
int serial=0;
QString numberedFixture(const pass::Rules&,const std::function<bool()>&) { return QStringLiteral("Item-%1").arg(++serial,3,10,QChar('0')); }
QPushButton* namedButton(Window& w,const QString& caption) {
    for(auto b:w.findChildren<QPushButton*>())if(b->text()==caption)return b;
    return nullptr;
}
}
class PlusTests:public QObject {
    Q_OBJECT
    QTemporaryDir settings;
private slots:
    void initTestCase(){
        QVERIFY(settings.isValid());QSettings::setDefaultFormat(QSettings::IniFormat);
        QSettings::setPath(QSettings::IniFormat,QSettings::UserScope,settings.path());
        QCoreApplication::setOrganizationName("PassPlusTests");QCoreApplication::setApplicationName("Plus");
    }
    void init(){QSettings().clear();}
    void asciiPolicy(){
        QCOMPARE(symbols.size(),28);
        pass::Rules r;r.upper=r.lower=r.digits=false;r.excludeAmbiguous=false;r.minSymbols=0;r.length=4;
        for(int c=0;c<=127;++c){const QString text(4,QChar(c));QCOMPARE(pass::matches(text,r),symbols.contains(QChar(c)));}
        QVERIFY(qAbs(pass::entropy(r)-4*std::log2(28.0))<1e-9);
        r.custom=symbols+symbols;QVERIFY(qAbs(pass::entropy(r)-4*std::log2(28.0))<1e-9);
        r.excludeAmbiguous=true;QVERIFY(!pass::matches("||||",r));
        QVERIFY(qAbs(pass::entropy(r)-4*std::log2(27.0))<1e-9);
        r.excludeAmbiguous=false;r.excluded="~<>|";
        QVERIFY(qAbs(pass::entropy(r)-4*std::log2(24.0))<1e-9);
        r.excluded.clear();r.minSymbols=8;r.length=8;
        for(int i=0;i<50;++i)QVERIFY(pass::matches(pass::generate(r),r));
    }
    void customCompatibility(){
        pass::Rules r;r.upper=r.lower=r.digits=r.symbols=false;r.excludeAmbiguous=false;r.length=4;
        for(int c=33;c<=126;++c)r.custom+=QChar(c);
        for(int c=33;c<=126;++c)QVERIFY(pass::matches(QString(4,QChar(c)),r));
        QVERIFY(qAbs(pass::entropy(r)-4*std::log2(94.0))<1e-9);
    }
    void clipboardRoundTrip(){
        Window w(clipboardFixture);w.findChild<QSpinBox*>("characterLength")->setValue(symbols.size());w.findChild<QSpinBox*>("characterBatch")->setValue(2);
        w.findChild<QPushButton*>("primary")->click();
        auto out=w.findChild<QPlainTextEdit*>();QTRY_VERIFY(!out->toPlainText().isEmpty());
        // Copy from masked results; no HTML interpretation of < > or punctuation.
        QVERIFY(out->toPlainText()!=symbols+"\n"+symbols);
        auto copy=namedButton(w,QStringLiteral("複製全部"));QVERIFY(copy);copy->click();
        QCOMPARE(QApplication::clipboard()->text(),symbols+"\n"+symbols);
        namedButton(w,QStringLiteral("清除結果"))->click();QVERIFY(QApplication::clipboard()->text().isEmpty());
    }
    void copySingleResult(){
        serial=0;Window w(numberedFixture);auto batch=w.findChild<QSpinBox*>("characterBatch");batch->setValue(5);
        auto index=w.findChild<QSpinBox*>("singleIndex");auto single=w.findChild<QPushButton*>("copySingle");QVERIFY(index);QVERIFY(single);
        auto generate=w.findChild<QPushButton*>("primary");auto out=w.findChild<QPlainTextEdit*>();
        QVERIFY(single->isHidden() || single->parentWidget()->isHidden());
        generate->click();QTRY_VERIFY(!out->toPlainText().isEmpty());
        QVERIFY(!single->parentWidget()->isHidden());QCOMPARE(index->minimum(),1);QCOMPARE(index->maximum(),5);
        for(int i:{1,3,5}){index->setValue(i);single->click();QCOMPARE(QApplication::clipboard()->text(),QStringLiteral("Item-%1").arg(i,3,10,QChar('0')));}
        QVERIFY(w.findChild<QTimer*>("clipboardTimer")->isActive());
        // Revealing the results keeps the chosen entry; a new batch resets it.
        for(auto box:w.findChildren<QCheckBox*>())if(box->text()==QStringLiteral("顯示密碼"))box->setChecked(true);
        QCOMPARE(index->value(),5);
        batch->setValue(2);generate->click();QTRY_VERIFY(!out->toPlainText().isEmpty());
        QCOMPARE(index->maximum(),2);QCOMPARE(index->value(),1);
        batch->setValue(1);generate->click();QTRY_VERIFY(!out->toPlainText().isEmpty());QVERIFY(single->parentWidget()->isHidden());
        batch->setValue(2);generate->click();QTRY_VERIFY(!out->toPlainText().isEmpty());QVERIFY(!single->parentWidget()->isHidden());
        namedButton(w,QStringLiteral("清除結果"))->click();QVERIFY(single->parentWidget()->isHidden());
    }
    void resultsCannotBeSelected(){
        serial=0;Window w(numberedFixture);w.findChild<QSpinBox*>("characterBatch")->setValue(100);w.show();QVERIFY(QTest::qWaitForWindowExposed(&w));
        auto out=w.findChild<QPlainTextEdit*>();w.findChild<QPushButton*>("primary")->click();QTRY_VERIFY(!out->toPlainText().isEmpty());
        for(auto box:w.findChildren<QCheckBox*>())if(box->text()==QStringLiteral("顯示密碼"))box->setChecked(true);
        QApplication::clipboard()->setText("untouched");
        auto view=out->viewport();const QPoint from(12,12),to(60,60);
        QTest::mousePress(view,Qt::LeftButton,{},from);QTest::mouseMove(view,to);QTest::mouseRelease(view,Qt::LeftButton,{},to);QVERIFY(!out->textCursor().hasSelection());
        QTest::mouseDClick(view,Qt::LeftButton,{},from);QVERIFY(!out->textCursor().hasSelection());
        out->setFocus();QTest::keyClick(out,Qt::Key_A,Qt::ControlModifier);QTest::keyClick(out,Qt::Key_C,Qt::ControlModifier);QTest::keyClick(out,Qt::Key_Insert,Qt::ControlModifier);
        QVERIFY(!out->textCursor().hasSelection());QCOMPARE(QApplication::clipboard()->text(),QString("untouched"));
        // Still scrollable by wheel and by keyboard.
        auto bar=out->verticalScrollBar();QVERIFY(bar->maximum()>0);bar->setValue(0);
        QWheelEvent wheel(QPointF(from),view->mapToGlobal(QPointF(from)),{},QPoint(0,-120),Qt::NoButton,Qt::NoModifier,Qt::NoScrollPhase,false);
        QApplication::sendEvent(view,&wheel);QVERIFY(bar->value()>0);
        bar->setValue(0);QTest::keyClick(out,Qt::Key_PageDown);QVERIFY(bar->value()>0);
        QVERIFY(w.grab().save(QCoreApplication::applicationDirPath()+"/ui-plus-single.png"));
    }
    void checkFieldCannotBeCopied(){
        Window w;w.show();QVERIFY(QTest::qWaitForWindowExposed(&w));
        auto check=w.findChildren<QLineEdit*>().last();QCOMPARE(check->maxLength(),128);
        for(auto box:w.findChildren<QCheckBox*>())if(box->text()==QStringLiteral("顯示密碼"))box->setChecked(true);
        QCOMPARE(check->echoMode(),QLineEdit::Normal);check->setFocus();QTest::keyClicks(check,"typed");QCOMPARE(check->text(),QString("typed"));
        QApplication::clipboard()->setText("untouched");
        const QList<std::pair<Qt::Key,Qt::KeyboardModifier>> keys={{Qt::Key_C,Qt::ControlModifier},{Qt::Key_X,Qt::ControlModifier},{Qt::Key_Insert,Qt::ControlModifier},{Qt::Key_Delete,Qt::ShiftModifier}};
        for(const auto& key:keys){
            check->selectAll();QTest::keyClick(check,key.first,key.second);
            QCOMPARE(check->text(),QString("typed"));QCOMPARE(QApplication::clipboard()->text(),QString("untouched"));
        }
        // The menu keeps paste but offers neither copy nor cut.
        check->selectAll();QContextMenuEvent request(QContextMenuEvent::Mouse,check->rect().center(),check->mapToGlobal(check->rect().center()));
        QApplication::sendEvent(check,&request);QPointer<QMenu> menu=check->findChild<QMenu*>("checkMenu");QVERIFY(menu);
        QStringList names;for(auto action:menu->actions())names+=action->objectName()+"|"+action->text();
        const QString all=names.join('\n');qInfo().noquote()<<all;
        QVERIFY(all.contains("paste",Qt::CaseInsensitive));QVERIFY(!all.contains("copy",Qt::CaseInsensitive));QVERIFY(!all.contains("cut",Qt::CaseInsensitive));
        menu->close();
        check->clear();QTest::keyClick(check,Qt::Key_V,Qt::ControlModifier);QCOMPARE(check->text(),QString("untouched"));
        QApplication::clipboard()->clear();
    }
    void appearanceAndIdentity(){
        Window w;QVERIFY(w.windowTitle().contains("Pass v2.0.1 Plus"));
        QVERIFY(!w.findChild<QComboBox*>("randomAlgorithm"));
        auto dark=w.findChild<QAction*>("theme_dark");auto light=w.findChild<QAction*>("theme_light");QVERIFY(dark);QVERIFY(light);
        dark->trigger();QVERIFY(qApp->palette().color(QPalette::Window).lightness()<128);
        QCOMPARE(QSettings().value("ui/appearance").toString(),QString("dark"));
        w.show();QVERIFY(QTest::qWaitForWindowExposed(&w));
        QVERIFY(w.grab().save(QCoreApplication::applicationDirPath()+"/ui-plus-dark.png"));
        light->trigger();QVERIFY(qApp->palette().color(QPalette::Window).lightness()>128);
        QVERIFY(w.grab().save(QCoreApplication::applicationDirPath()+"/ui-plus-light.png"));
        auto spin=w.findChild<QSpinBox*>("characterLength");spin->setValue(20);spin->stepUp();QCOMPARE(spin->value(),21);
        auto tabs=w.findChild<QTabWidget*>("modeTabs");tabs->setCurrentIndex(1);QCOMPARE(tabs->count(),2);
    }
};
QTEST_MAIN(PlusTests)
#include "plus_test.moc"
