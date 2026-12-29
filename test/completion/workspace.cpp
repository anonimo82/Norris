// SPDX-License-Identifier: GPL-2.0-or-later
#include "mAMainWindow.h"
#include "mACompletion.h"
#include <QApplication>
#include <QDockWidget>
#include <QPlainTextEdit>
#include <QSplitter>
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
    auto monitors = window.findChild<QTabWidget *>("monitorTabs");
    auto splitter = window.findChild<QSplitter *>("workspaceSplitter");
    auto problems = window.findChild<QDockWidget *>();
    auto check = [log](bool ok,const char *what) {
        if(!ok) { fprintf(log,"Failed: %s\n",what); fflush(log); std::exit(1); }
    };
    check(docs && monitors && splitter && problems,"workspace widgets");
    check(docs->count()==1 && monitors->count()==2,"separate tab bars");
    check(docs->height()>monitors->height(),"editor gets most of the initial height");
    check(!monitors->tabsClosable() && !monitors->isMovable(),"fixed monitors");
    check(problems->features()==QDockWidget::DockWidgetClosable,"fixed Problems panel");
    for(auto page : {monitors->widget(0),monitors->widget(1),docs->widget(0)})
        check(page->window()==&window,"embedded page");
    for(auto widget : QApplication::topLevelWidgets())
        check(!widget->isVisible() || widget==&window || widget->windowType()==Qt::ToolTip,"single startup window");
    auto doc = docs->currentWidget();
    check(monitors->currentIndex()==0,"console first");
    QTest::keyClick(&window,Qt::Key_1,Qt::ControlModifier);
    check(monitors->currentIndex()==1,"VM shortcut");
    fprintf(stderr,"workspace console check\n");
    fflush(stderr);
    auto output = monitors->widget(0)->findChild<QPlainTextEdit *>();
    check(output && QTest::qWaitFor([&] { return output->toPlainText().contains("workspace console check"); },2000),
          "background console output");
    QTest::keyClick(&window,Qt::Key_0,Qt::ControlModifier);
    check(monitors->currentIndex()==0 && docs->currentWidget()==doc,"console shortcut preserves document");
    window.findChild<QAction *>("actionNew")->trigger();
    check(docs->count()==2,"new document");
    window.findChild<QAction *>("actionClose")->trigger();
    check(docs->count()==1 && monitors->count()==2,"close document");
    fprintf(log,"Workspace checks passed, editor %d px, monitors %d px\n",docs->height(),monitors->height());
    fclose(log);
}
