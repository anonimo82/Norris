#include "mACompletion.h"
#include "mADiagnostics.h"
#include <QMainWindow>
#include <QProcess>
#include <QMenuBar>
#include <QTabWidget>
#include "mAPreferencesWindow.h"
#include "ZSettings.h"
#include <QApplication>
#include <QMenu>
#include <QInputDialog>
#include <QListWidget>
#include <QTimer>
#include <QToolTip>
#include <Qsci/qsciscintilla.h>
#include <QtTest/QTest>
#include <QTemporaryDir>

static void checkProblems(QTemporaryDir &home)
{
    QMainWindow window;
    auto tabs = new QTabWidget;
    window.setCentralWidget(tabs);
    auto panel = new mADiagnostics(&window,tabs,window.menuBar()->addMenu("Window"));
    auto list = panel->findChild<QTreeWidget *>("problemsList");
    auto first = new QsciScintilla;
    auto second = new QsciScintilla;
    tabs->addTab(first,"main.ck");
    tabs->addTab(second,"Library.ck");
    QFile lib(home.filePath("Library.ck"));
    if(!lib.open(QIODevice::WriteOnly)) qFatal("Cannot write test library");
    lib.write("public class Library { fun void ping() {} }");
    lib.close();
    installCompletion(first,[&] { return home.filePath("main.ck"); },{},
                      [&](QString path) { return path == lib.fileName() ? second : nullptr; });
    installCompletion(second,[&] { return lib.fileName(); });
    window.show();
    window.activateWindow();
    first->setFocus();
    QTest::qWait(100);
    QTest::keyClick(first,Qt::Key_M,Qt::ControlModifier | Qt::ShiftModifier);
    if(!panel->isVisible()) qFatal("Problems shortcut did not show panel");
    auto expect = [&](int n) {
        if(!QTest::qWaitFor([&] { return list->topLevelItemCount() == n; },5000))
            qFatal("Expected %d diagnostics, got %d",n,list->topLevelItemCount());
    };
    QFile broken(home.filePath("Broken.ck"));
    if(!broken.open(QIODevice::WriteOnly)) qFatal("Cannot write broken dependency");
    broken.write("<<< `[(` >>>;\n  ]\n/* unfinished");
    broken.close();
    first->setText("@import \"Broken.ck\"\n(\n\"unfinished");
    expect(4);
    if(list->topLevelItem(1)->text(3) != "Unterminated string literal" ||
       !list->topLevelItem(2)->text(0).contains("Broken.ck") ||
       list->topLevelItem(2)->text(1) != "2" || list->topLevelItem(2)->text(2) != "3" ||
       list->topLevelItem(3)->text(3) != "Unterminated block comment")
        qFatal("Wrong local or dependency diagnostics");
    first->setText("<<< `[(` >>>;\n'X");
    expect(1);
    if(list->topLevelItem(0)->text(3) != "Unterminated character literal")
        qFatal("Missing character literal diagnostic");
    first->setText(QString(110,')'));
    expect(100);
    first->setText("// }\n(\n[\n<<< \"}\" >>>;");
    second->setText("SinOsc osc;\nosc.freg(440);");
    expect(3);
    if(list->topLevelItem(0)->text(1)!="2" || list->topLevelItem(2)->text(2)!="5")
        qFatal("Problem coordinates or order incorrect");
    list->itemActivated(list->topLevelItem(1),0);
    int line, col;
    first->getCursorPosition(&line,&col);
    if(line != 2) qFatal("Problem activation missed source");
    QTest::keyClick(first,Qt::Key_F8);
    if(tabs->currentWidget()!=second) qFatal("F8 missed second tab");
    QTest::keyClick(second,Qt::Key_F8,Qt::ShiftModifier);
    if(tabs->currentWidget()!=first) qFatal("Shift+F8 missed first tab");
    if(list->topLevelItem(2)->text(4)!="freq") qFatal("Missing frequency suggestion");
    list->setCurrentItem(list->topLevelItem(2));
    list->setFocus();
    QTest::keyClick(list,Qt::Key_Period,Qt::ControlModifier);
    if(!second->text().contains("osc.freq(440)")) qFatal("Problem action did not fix the member");
    expect(2);
    second->undo();
    if(!second->text().contains("osc.freg(440)")) qFatal("Fix not undoable");
    second->setText("SinOcs tone;");
    expect(3);
    if(list->topLevelItem(2)->text(4)!="SinOsc") qFatal("Missing transposed type suggestion");
    second->setCursorPosition(0,0);
    QTest::keyClick(second,Qt::Key_Period,Qt::ControlModifier);
    if(second->text()!="SinOsc tone;") qFatal("Editor shortcut did not fix type");
    second->setText("int tone; int timeX; tonee++;");
    expect(3);
    if(list->topLevelItem(2)->text(4)!="tone") qFatal("Missing variable suggestion");
    second->setText("int voiceA; int voiceB; voiceC++;");
    expect(3);
    if(!list->topLevelItem(2)->text(4).isEmpty()) qFatal("Ambiguous suggestion offered");
    first->setText("@import \"Library.ck\"\nLibrary lib; lib.ping();");
    second->setText("public class Library { fun void pong() {} }");
    second->setModified(true);
    expect(1);
    if(!list->topLevelItem(0)->text(3).contains("ping")) qFatal("Unsaved import ignored");
    second->setText("public class Library { fun void ping() {} }");
    expect(0);
    QTest::qWait(1200);
    expect(0);
    second->setText("1 => int broken; broken.missing();");
    if(!QTest::qWaitFor([&] { return list->topLevelItemCount()>0; },5000))
        qFatal("Missing second tab report");
    tabs->removeTab(1);
    delete second;
    expect(0);
    qInfo("Problems checks passed");
}

int main(int argc, char **argv)
{
    if(argc == 2 && QByteArray(argv[1]) == "--completion-index") return writeCompletionIndex();
    QTemporaryDir home;
    if(!home.isValid()) return 1;
    qputenv("XDG_CONFIG_HOME", home.path().toUtf8());
    QApplication app(argc, argv);
    QString dir = app.arguments().value(1);
    ZSettings settings;
    settings.set(mAPreferencesEnableChuGins, !dir.isEmpty() && dir != "--problems-test");
    settings.set(mAPreferencesChuGinPaths, QStringList{dir});
    if(dir == "--debug-test")
    {
        QsciScintilla view;
        installCompletion(&view);
        view.show();
        view.setFocus();
        QTest::qWait(100);
        view.setText("repeat(2) {\n  1::ms => now;\n}");
        view.setCursorPosition(1,0);
        QTest::keyClick(&view,Qt::Key_F9);
        auto point = view.markersAtLine(1);
        if(!point) qFatal("Breakpoint missing");
        auto waitForStop = [&] {
            if(!QTest::qWaitFor([&] { return (view.markersAtLine(1) & ~point)!=0; },4000))
                qFatal("Missing stop arrow");
        };
        QTest::keyClick(&view,Qt::Key_F5);
        waitForStop();
        QTest::keyClick(&view,Qt::Key_F5);
        waitForStop();
        QTest::keyClick(&view,Qt::Key_F5,Qt::ShiftModifier);
        if(!QTest::qWaitFor([&] { return view.markersAtLine(1)==point; },2000))
            qFatal("Stop did not clear the arrow");
        QTest::keyClick(&view,Qt::Key_F5);
        waitForStop();
        view.append("\n// stale");
        if(!QTest::qWaitFor([&] { return view.markersAtLine(1)==point; },2000))
            qFatal("Editing did not invalidate the paused session");
        view.setText("fun void tick(int n) {\n  n++;\n  int x;\n}\ntick(41);\nint y;");
        view.markerDeleteAll();
        view.setCursorPosition(4,0);
        QTest::keyClick(&view,Qt::Key_F9);
        QTest::keyClick(&view,Qt::Key_F5);
        auto at = [&](int row) {
            if(!QTest::qWaitFor([&] { return (view.markersAtLine(row) & ~point)!=0; },4000))
                qFatal("Missing step at row %d",row);
        };
        at(4);
        QTest::keyClick(&view,Qt::Key_F11);
        at(1);
        QTest::keyClick(&view,Qt::Key_K,Qt::ControlModifier|Qt::AltModifier);
        auto stack = view.findChild<QMenu *>("debugCallStack");
        if(!stack || stack->actions().size()!=3 || !stack->actions()[1]->text().contains("tick"))
            qFatal("Missing call stack");
        stack->actions().last()->trigger();
        stack->close();
        int line, column;
        view.getCursorPosition(&line,&column);
        if(line!=4) qFatal("Wrong caller position");
        view.activateWindow();
        view.setFocus();
        QTest::qWait(50);
        QTest::keyClick(&view,Qt::Key_V,Qt::ControlModifier|Qt::AltModifier);
        auto variables = view.findChild<QTreeWidget *>("debugVariables");
        if(!variables || !variables->isVisible() || variables->topLevelItemCount()!=1 ||
           variables->topLevelItem(0)->text(0)!="n" || variables->topLevelItem(0)->text(2)!="41")
            qFatal("Missing argument in inspector");
        view.activateWindow();
        view.setFocus();
        QTest::qWait(50);
        QTest::keyClick(&view,Qt::Key_F10);
        at(2);
        if(variables->topLevelItem(0)->text(2)!="42") qFatal("Stale inspector after stepping");
        QTest::keyClick(&view,Qt::Key_F11,Qt::ShiftModifier);
        at(5);
        QTest::keyClick(&view,Qt::Key_F5);
        if(!QTest::qWaitFor([&] { return view.markersAtLine(5)==0; },2000))
            qFatal("Arrow remained after program exit");
        if(!QTest::qWaitFor([&] { return !variables->isVisible(); },2000))
            qFatal("Inspector still visible after exit");
        view.setText("Event go;\nfun void child(){\ngo => now;\nint x;\n}\n"
                     "spork ~ child();\nme.yield();\ngo.signal();\n2::ms => now;");
        view.markerDeleteAll();
        view.setCursorPosition(7,0);
        QTest::keyClick(&view,Qt::Key_F9);
        QTest::keyClick(&view,Qt::Key_F5);
        at(7);
        QTest::keyClick(&view,Qt::Key_J,Qt::ControlModifier|Qt::AltModifier);
        auto shreds = view.findChild<QMenu *>("debugShreds");
        if(!shreds || shreds->actions().size()!=3) qFatal("Missing debug shreds");
        for(auto action : shreds->actions())
            if(action->text().contains("Event wait")) action->trigger();
        shreds->close();
        if(!QTest::qWaitFor([&] { return view.markersAtLine(7)==point; },2000))
            qFatal("Child selection retained parent's execution arrow");
        view.activateWindow();
        view.setFocus();
        QTest::qWait(50);
        QTest::keyClick(&view,Qt::Key_F11);
        at(3);
        auto worker = view.findChild<QProcess *>("debugWorker");
        if(!worker || !worker->processId()) qFatal("Missing worker");
        worker->kill();
        if(!QTest::qWaitFor([&] { return view.markersAtLine(3)==0; },2000))
            qFatal("Worker crash left a stale arrow");
        QTest::keyClick(&view,Qt::Key_F5);
        at(7);
        QTest::keyClick(&view,Qt::Key_F5,Qt::ShiftModifier);
        if(!QTest::qWaitFor([&] { return worker->state()==QProcess::NotRunning; },2000))
            qFatal("Worker did not stop after restart");
        qInfo("Editor debug controls passed");
        return 0;
    }
    checkProblems(home);
    if(dir == "--problems-test") return 0;
    QsciScintilla editor, imported;
    QString destination;
    int targetLine = -1, targetColumn = -1;
    installCompletion(&editor, [&] { return home.filePath("main.ck"); },
                      [&](QString path, int line, int column) {
                          destination = path;
                          targetLine = line;
                          targetColumn = column;
                      }, [&](const QString &path) -> QsciScintilla * {
                          if(path == home.filePath("Caller.ck")) return editor.findChild<QsciScintilla *>();
                          return path == home.filePath("Lead.ck") ? &imported : nullptr;
                      });
    editor.show();
    editor.setFocus();
    auto type = [&](QString source, const char *keys) {
        editor.SendScintilla(editor.SCI_AUTOCCANCEL);
        editor.SendScintilla(editor.SCI_CALLTIPCANCEL);
        editor.setText(source);
        editor.SendScintilla(editor.SCI_DOCUMENTEND);
        QTest::qWait(source.contains("@import") || source.isEmpty() ? 850 : 80);
        QTest::keyClicks(&editor, keys);
    };
    auto check = [&](bool expected, bool tip = false) {
        bool active = editor.SendScintilla(tip ? editor.SCI_CALLTIPACTIVE : editor.SCI_AUTOCACTIVE);
        if(active != expected) qFatal("Unexpected popup state for %s", qPrintable(editor.text()));
    };
    type("", ""); QTest::keyClick(&editor, Qt::Key_Space, Qt::ControlModifier); check(true);
    type("", "SinO"); check(true);
    type("SinOsc osc => dac;\nosc", ".fr"); check(true);
    type("SinOsc osc; osc.freq", "("); check(true, true);
    type("Math", ".ra"); check(true);
    type("// Math", ".ra"); check(false);
    type("unknown", "."); check(false);
    type("fun void play(SinOsc voice) { voice", ".fr"); check(true);
    type("fun void play(SinOsc voice) {} voice", ".fr"); check(false);
    type("SinOsc osc; { Event osc; osc", ".fr"); check(false);
    type("SinOsc osc; { Event osc; } osc", ".fr"); check(true);
    type("new SinOsc @=> auto voice; voice", ".fr"); check(true);
    type("global SinOsc osc; osc", ".fr"); check(true);
    type("me", ".yi"); check(true);
    type("SinOsc bank[4]; bank[0]", ".fr"); check(true);
    type("fun SinOsc tone() { SinOsc s; return s; } tone()", ".fr"); check(true);
    const QString overloads =
        "fun Event pick(int n) { Event e; return e; } "
        "fun SinOsc pick(float n) { SinOsc s; return s; } "
        "fun Gain pick() { Gain g; return g; } ";
    type(overloads + "pick(1.5)", ".fr"); check(true);
    type(overloads + "pick(1)", ".sig"); check(true);
    type(overloads + "pick()", ".ga"); check(true);
    type(overloads + "float hz; pick(hz)", ".fr"); check(true);
    type(overloads + "pick(unknown)", ".sig"); check(false);
    const QString nested = overloads + "fun float mixHz(float a, float b) { return a+b; } ";
    type(nested + "pick(\n mixHz(2,\n 3)\n)", ".fr"); check(true);
    type(nested + "mixHz(\n 1", ","); check(true,true);
    type(overloads + "pick(now / 1::second)", ".fr"); check(true);
    type(overloads + "pick(1e-3 + 2)", ".fr"); check(true);
    type(overloads + "float hz; pick(2 + hz * 3)", ".fr"); check(true);
    type(overloads + "pick((1.0+2) $ int)", ".sig"); check(true);
    type(overloads + "2.0 * 4 => auto hz; pick(hz)", ".fr"); check(true);
    type(overloads + "[1.0,2.0] @=> auto hz[]; pick(hz[1])", ".fr"); check(true);
    type("fun void play(SinOsc grid[][]) { grid[0][1]", ".fr"); check(true);
    type(nested + "pick(mixHz(1, 2))", ".fr"); check(true);
    type(nested + "pick(mixHz(1, 2)) @=> auto voice; voice", ".fr"); check(true);
    type(nested + "pick(mixHz(1, 2))", ".sig"); check(false);
    type(overloads + "SinOsc s; pick(s.freq())", ".fr"); check(true);
    type(overloads + "pick((1))", ".sig"); check(true);
    type(overloads + "float hz[2][3]; pick(hz[1][0])", ".fr"); check(true);
    type("SinOsc grid[2][3]; grid[1][0]", ".fr"); check(true);
    type(overloads + "fun Gain pick(string text) { Gain g; return g; } pick(\"a,b).\")", ".ga"); check(true);
    const QString inherited =
        "class Parent {} class Child extends Parent {} class Leaf extends Child {} "
        "fun Event choose(Parent p) { Event e; return e; } "
        "fun SinOsc choose(Child p) { SinOsc s; return s; } ";
    type(inherited + "Leaf leaf; choose(leaf)", ".fr"); check(true);
    type(inherited + "Leaf leaf; choose(leaf)", ".sig"); check(false);
    type(inherited + "Parent p; choose(p)", ".sig"); check(true);
    type("class Factory { " + overloads + " } Factory f; f.pick(1.5)", ".fr"); check(true);
    type("fun float scale(float x, float y) { return x*y; } scale", "("); check(true, true);
    type("class Synth { SinOsc wave; fun void play() {} } Synth s; s", ".pl"); check(true);
    type("class Synth { SinOsc wave; } Synth s; s.wave", ".fr"); check(true);
    type("class Tone extends SinOsc {} Tone t; t", ".fr"); check(true);
    type("10", "::m"); check(true);
    type("SinOsc tone;\n", "to"); check(true);
    type("SinOsc tone;\ntone", "");
    QTest::keyClick(&editor, Qt::Key_F12);
    int line, col;
    editor.getCursorPosition(&line, &col);
    if(line != 0 || col != 7) qFatal("F12 went to %d,%d",line,col);
    QFile file(home.filePath("Lead.ck"));
    if(!file.open(QIODevice::WriteOnly)) return 1;
    file.write("public class Lead { fun void play() {} } class Hidden { fun void play() {} }");
    file.close();
    type("@import \"Lead.ck\"\nLead s; s", ".pl"); check(true);
    type("@import \"Lead.ck\"\nHidden s; s", ".pl"); check(false);
    type("@import \"", "Le"); check(true);
    auto save = [&](QString name, QByteArray code) {
        QFile module(home.filePath(name));
        if(!module.open(QIODevice::WriteOnly) || module.write(code) != code.size())
            qFatal("Could not save module");
    };
    save("Voice.ck", "@import \"Lead.ck\"\npublic class Voice extends Lead {}");
    type("@import \"Voice\"\nVoice v; v", ".pl"); check(true);
    type("@import \"Voice.ck\"\nVoice v; v.play", "");
    QTest::keyClick(&editor, Qt::Key_F12);
    if(destination != QFileInfo(file).canonicalFilePath() || targetLine != 0 || targetColumn != 29)
        qFatal("Wrong inherited definition: %s %d:%d", qPrintable(destination), targetLine, targetColumn);
    auto expectMark = [&](int pos) {
        if(!QTest::qWaitFor([&] { return editor.SendScintilla(editor.SCI_INDICATORALLONFOR, pos) != 0; }, 4000))
            qFatal("Missing import diagnostic: %s", qPrintable(editor.text()));
    };
    QString bad = "@import \"Voice.ck\"\nVoice v; v.unknown();";
    editor.setText(bad);
    expectMark(bad.indexOf("unknown"));
    editor.setText("@import \"Voice.ck\"\nVoice v; v.play();");
    QTest::qWait(1500);
    if(editor.SendScintilla(editor.SCI_INDICATORALLONFOR, 0)) qFatal("Valid import flagged");
    save("Lead.ck", "public class Lead { fun void play() { missing(); } }");
    expectMark(0);
    QTest::keyClick(&editor, Qt::Key_F8);
    if(destination != QFileInfo(file).canonicalFilePath() || targetLine != 0) qFatal("F8 missed imported source");
    if(!QToolTip::text().contains("Lead.ck")) qFatal("Lost dependency error location");
    save("Lead.ck", "@import \"Voice.ck\"\npublic class Lead { fun void play() {} }");
    type("@import \"Voice.ck\"\nVoice v; v", ".pl"); check(true);
    expectMark(0);
    QTest::keyClick(&editor, Qt::Key_F8);
    if(!QToolTip::text().contains("Circular import")) qFatal("Cycle not reported");
    editor.setText("// @import \"Voice.ck\"\nSinOsc x; x.missing();");
    expectMark(editor.text().indexOf("missing"));
    type("SinOsc x;\nx.unknown();", "");
    QTest::qWait(1400);
    if(!editor.SendScintilla(editor.SCI_INDICATORALLONFOR, 12)) qFatal("No diagnostic");
    QTest::keyClick(&editor, Qt::Key_F8);
    editor.getCursorPosition(&line, &col);
    if(line != 1 || col != 2) qFatal("F8 missed error");
    editor.setText("SinOsc x;\nx.freq(220);");
    QTest::qWait(1250);
    if(editor.SendScintilla(editor.SCI_INDICATORALLONFOR, 12)) qFatal("Stale diagnostic");
    if(!dir.isEmpty())
    {
        editor.setText("@import \"AudioIO\"\nAudioIO");
        editor.SendScintilla(editor.SCI_DOCUMENTEND);
        QTest::keyClicks(&editor, ".sa");
        if(!QTest::qWaitFor([&] { return editor.SendScintilla(editor.SCI_AUTOCACTIVE) != 0; }, 4000))
            qFatal("Completion did not refresh after import");
        type("@import \"AudioIO.chug\";\nAudioIO.channels", "("); check(true, true);
        type("// @import \"AudioIO\"\nAudioIO", ".sa"); check(false);
    }
    type("class Widget { fun void go() {} }\nWidget w; w.go();", "");
    auto popup = []() {
        auto menu = qobject_cast<QMenu *>(QApplication::activePopupWidget());
        if(!menu) qFatal("Expected an open menu");
        return menu;
    };
    qInfo("Testing outline");
    QTest::keyClick(&editor, Qt::Key_O, Qt::ControlModifier | Qt::ShiftModifier);
    if(popup()->actions().size() != 2) qFatal("Outline is incomplete");
    popup()->close();
    editor.activateWindow(); editor.setFocus();
    QTest::qWait(50);
    editor.setCursorPosition(1, 10);
    qInfo("Testing occurrences");
    QTest::keyClick(&editor, Qt::Key_F12, Qt::ShiftModifier);
    if(popup()->actions().size() != 2) qFatal("Occurrence count is wrong");
    popup()->close();
    editor.activateWindow(); editor.setFocus();
    QTest::qWait(50);
    const QString scoped = "int value; value++; // value\n"
                           "fun void change(int value) { value++; }\n"
                           "{ int value; value++; }\n"
                           "<<< \"value\", value, other.value >>>;";
    type(scoped, "");
    editor.setCursorPosition(0, 6);
    QTest::keyClick(&editor, Qt::Key_F12, Qt::ShiftModifier);
    if(popup()->actions().size() != 3) qFatal("Expected three outer references");
    popup()->close();
    editor.activateWindow(); editor.setFocus();
    QTest::qWait(50);
    auto rename = [&](QString name) {
        QTimer::singleShot(0, &editor, [name] {
            auto dialog = qobject_cast<QInputDialog *>(QApplication::activeModalWidget());
            if(!dialog) qFatal("Rename prompt missing");
            dialog->setTextValue(name);
            dialog->accept();
        });
        QTest::keyClick(&editor, Qt::Key_F2);
        editor.activateWindow(); editor.setFocus();
        QTest::qWait(50);
    };
    rename("counter");
    if(editor.text() != "int counter; counter++; // value\n"
                        "fun void change(int value) { value++; }\n"
                        "{ int value; value++; }\n"
                        "<<< \"value\", counter, other.value >>>;")
        qFatal("Rename crossed scope boundaries: %s", qPrintable(editor.text()));
    editor.undo();
    if(editor.text() != scoped) qFatal("Rename must undo in one step");
    editor.setCursorPosition(1, 21);
    rename("other");
    rename("while");
    if(editor.text() != scoped) qFatal("Conflicting name or keyword accepted");
    rename("delta");
    if(editor.text() != QString(scoped).replace("int value) { value++;", "int delta) { delta++;"))
        qFatal("Wrong parameter rename: %s", qPrintable(editor.text()));
    type("int i; for(0 => int i; i < 3; i++) { <<< i >>>; } i++;", "");
    editor.setCursorPosition(0,20);
    rename("stepIndex");
    if(editor.text() != "int i; for(0 => int stepIndex; stepIndex < 3; stepIndex++) { <<< stepIndex >>>; } i++;")
        qFatal("Loop rename escaped its scope: %s",qPrintable(editor.text()));
    type("int left, right; { int right; right++; } right++;", "");
    editor.setCursorPosition(0,11);
    rename("side");
    if(editor.text() != "int left, side; { int right; right++; } side++;")
        qFatal("Compound declaration lost its scope");
    type("SinOsc osc, bank[2]; bank[0]", ".fr"); check(true);
    auto previewRename = [&](QString name, int count, bool apply = true) {
        QTimer::singleShot(0, &editor, [&,name,count,apply] {
            auto input = qobject_cast<QInputDialog *>(QApplication::activeModalWidget());
            if(!input) qFatal("Expected symbol prompt");
            input->setTextValue(name);
            input->accept();
            QTimer::singleShot(0, &editor, [count,apply] {
                auto preview = qobject_cast<QDialog *>(QApplication::activeModalWidget());
                if(!preview) qFatal("Expected preview");
                auto list = preview->findChild<QListWidget *>();
                if(!list || list->count() != count) qFatal("Unexpected preview size: %d", list ? list->count() : -1);
                if(apply) preview->accept();
                else preview->reject();
            });
        });
        QTest::keyClick(&editor, Qt::Key_F2);
        editor.activateWindow(); editor.setFocus();
        QTest::qWait(50);
    };
    type("fun void ping() {} fun void ping(int x) {} ping(); ping(2);", "");
    editor.setCursorPosition(0,10);
    previewRename("sendPing",4);
    if(editor.text().count("sendPing") != 4) qFatal("Overload group not renamed");
    const QString library = "public class Lead { int level; fun void play() { level++; } }";
    save("Lead.ck",library.toUtf8());
    imported.setText(library);
    const QString client = "@import \"Lead.ck\"\nclass Other { fun void play() {} }\nLead v; v.play(); v.level++; Other o; o.play();";
    type(client,"");
    editor.setCursorPosition(2,11);
    previewRename("startVoice",2,false);
    if(editor.text()!=client || imported.text()!=library) qFatal("Cancel changed a file");
    imported.setText(library+" // unsaved");
    previewRename("startVoice",2);
    if(editor.text()!=client || !imported.text().endsWith("// unsaved")) qFatal("Stale target was edited");
    imported.setText(library);
    previewRename("startVoice",2);
    if(editor.text()!=QString(client).replace("v.play","v.startVoice") ||
       imported.text()!=QString(library).replace("play","startVoice")) qFatal("Wrong method rename");
    editor.undo(); imported.undo();
    if(editor.text()!=client || imported.text()!=library) qFatal("Undo failed");
    editor.setCursorPosition(2,21);
    previewRename("volume",3);
    if(imported.text().count("volume")!=2 || !editor.text().contains("v.volume")) qFatal("Wrong field rename");
    editor.undo(); imported.undo();
    editor.setCursorPosition(2,1);
    previewRename("Solo",2);
    if(!editor.text().contains("Solo v;") || !editor.text().contains("Lead.ck") ||
       !imported.text().contains("class Solo")) qFatal("Wrong class rename");
    if(!file.open(QIODevice::ReadOnly) || file.readAll()!=library.toUtf8()) qFatal("Rename wrote to disk");
    file.close();
    {
        QFile mainFile(home.filePath("main.ck"));
        if(!mainFile.open(QIODevice::WriteOnly)) qFatal("Cannot create main.ck");
        mainFile.write(library.toUtf8());
        mainFile.close();
        QFile caller(home.filePath("Caller.ck"));
        if(!caller.open(QIODevice::WriteOnly)) qFatal("Cannot create caller");
        caller.close();
        QsciScintilla consumer(&editor);
        consumer.hide();
        installCompletion(&consumer,[&] { return caller.fileName(); },{}, {});
        consumer.setText(QString(client).replace("Lead.ck","main.ck"));
        editor.setText(library);
        editor.setCursorPosition(0,library.indexOf("play"));
        previewRename("startVoice",2);
        if(!consumer.text().contains("v.startVoice()") || !consumer.text().contains("o.play()"))
            qFatal("Reverse import rename missed its target");
        editor.undo();
        consumer.undo();
        QFile bridge(home.filePath("Bridge.ck"));
        if(!bridge.open(QIODevice::WriteOnly)) qFatal("Cannot create bridge");
        bridge.write("@import \"main.ck\"\n");
        bridge.close();
        consumer.setText(QString(client).replace("Lead.ck","Bridge.ck"));
        editor.setCursorPosition(0,library.indexOf("play"));
        previewRename("triggerNote",2);
        if(!consumer.text().contains("v.triggerNote()")) qFatal("Indirect importer missed");
    }
    editor.customContextMenuRequested(QPoint(10,10));
    auto menu = popup();
    bool enabled = false;
    for(auto action : menu->findChildren<QAction *>())
        if(action->text().startsWith("Insert Parentheses"))
        {
            action->trigger();
            enabled = true;
        }
    if(!enabled) qFatal("Parentheses action missing");
    menu->close();
    editor.activateWindow(); editor.setFocus();
    QTest::qWait(50);
    type("SinOsc osc; osc", ".fre");
    QTest::keyClick(&editor, Qt::Key_Tab);
    if(!editor.text().endsWith("osc.freq()")) qFatal("No parentheses: %s", qPrintable(editor.text()));
    check(true, true);
    editor.SCN_DWELLSTART(17, 8, 8);
    if(!QToolTip::text().contains("freq")) qFatal("Missing frequency documentation");
    qInfo("Completion checks passed");
}
