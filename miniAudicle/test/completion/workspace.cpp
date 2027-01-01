// SPDX-License-Identifier: GPL-2.0-or-later
#include "mAMainWindow.h"
#include "mACompletion.h"
#include <QApplication>
#include <QDockWidget>
#include <QPlainTextEdit>
#include <QTabBar>
#include "madocumentview.h"
#include <QTabWidget>
#include <QTemporaryDir>
#include <QtTest/QTest>
#include <unistd.h>

int main(int argc, char **argv)
{
    if(argc==2 && QByteArray(argv[1])=="--completion-index") return writeCompletionIndex();
    QTemporaryDir home;
    if(!home.isValid()) return 1;
    qputenv("HOME",home.path().toUtf8());
    qputenv("TMPDIR",home.path().toUtf8());
    qputenv("XDG_CONFIG_HOME",home.path().toUtf8());
    QApplication app(argc,argv);
    // The console redirects both standard streams during construction.
    auto log = fdopen(dup(STDERR_FILENO),"w");
    mAMainWindow window;
    window.show();
    QTest::qWait(150);
    auto docs = window.findChild<QTabWidget *>("tabWidget");
    auto problems = window.findChild<QDockWidget *>();
    auto check = [log](bool ok,const char *what) {
        if(!ok) { fprintf(log,"Failed: %s\n",what); fflush(log); std::exit(1); }
    };
    check(docs && problems && docs->count()==3,"one tab bar with three pages");
    auto doc = docs->currentWidget();
    auto console = docs->widget(1);
    auto vm = docs->widget(2);
    check(qobject_cast<mADocumentView *>(doc) && docs->currentIndex()==0,"source selected on startup");
    check(problems->features()==QDockWidget::DockWidgetClosable,"fixed Problems panel");
    for(auto page : {console,vm})
    {
        check(page->window()==&window,"embedded monitor");
        for(auto side : {QTabBar::LeftSide,QTabBar::RightSide})
            check(!docs->tabBar()->tabButton(docs->indexOf(page),side),"no close button on monitor");
    }
    for(auto widget : QApplication::topLevelWidgets())
        check(!widget->isVisible() || widget==&window || widget->windowType()==Qt::ToolTip,"single startup window");
    QTest::keyClick(&window,Qt::Key_1,Qt::ControlModifier);
    check(docs->currentWidget()==vm,"VM shortcut");
    for(auto name : {"actionClose","actionSave","actionSave_As","actionExport_as_WAV","actionAdd_Shred"})
        check(!window.findChild<QAction *>(name)->isEnabled(),name);
    docs->tabCloseRequested(docs->indexOf(vm));
    check(docs->count()==3,"monitor ignores close request");
    fprintf(stderr,"workspace console check\n");
    fflush(stderr);
    auto output = console->findChild<QPlainTextEdit *>();
    check(output && QTest::qWaitFor([&] { return output->toPlainText().contains("workspace console check"); },2000),
          "background console output");
    QTest::keyClick(&window,Qt::Key_0,Qt::ControlModifier);
    check(docs->currentWidget()==console,"console shortcut");
    window.findChild<QAction *>("actionNew")->trigger();
    check(docs->count()==4 && docs->currentIndex()==1 && docs->widget(0)==doc,"new source before monitors");
    window.findChild<QAction *>("actionClose")->trigger();
    check(docs->count()==3 && docs->indexOf(doc)>=0,"close only the new source");
    docs->tabBar()->moveTab(docs->indexOf(vm),0);
    QTest::keyClick(&window,Qt::Key_1,Qt::ControlModifier);
    check(docs->currentWidget()==vm,"VM shortcut after reordering");
    docs->setCurrentWidget(doc);
    window.findChild<QAction *>("actionClose")->trigger();
    check(docs->count()==2 && docs->indexOf(console)>=0 && docs->indexOf(vm)>=0,"last source closed");
    check(window.close(),"close with only monitors");
    fprintf(log,"Workspace checks passed\n");
    fclose(log);
}
