// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <QDockWidget>
#include <QPointer>
#include <QTreeWidget>
#include <functional>

class QMainWindow;
class QTabWidget;
class QMenu;
class QsciScintilla;

struct EditorDiagnostic
{
    int line = 0;
    int column = 0;
    QString message;
    QString module;
    int moduleLine = 0;
    int moduleColumn = 0;
    QString replacement;
    int start = -1;
    int length = 0;
};

class mADiagnostics : public QDockWidget
{
    Q_OBJECT
public:
    using Activate = std::function<void(const EditorDiagnostic &, bool)>;
    mADiagnostics(QMainWindow *window, QTabWidget *tabs, QMenu *menu);
    void moveBy(int direction);
    void track(QsciScintilla *editor, std::function<QString()> path);
signals:
    void sourceChanged(const QString &path);
public:
    void publish(QsciScintilla *editor, const QList<EditorDiagnostic> &issues, Activate activate);

private:
    struct Report {
        QPointer<QWidget> page;
        QList<EditorDiagnostic> issues;
        Activate activate;
    };
    QPointer<QTabWidget> tabs;
    QTreeWidget *tree;
    QHash<QsciScintilla *,Report> reports;
    struct Row {
        QPointer<QsciScintilla> editor;
        int index;
    };
    QList<Row> rows;
    Row selected{nullptr,-1};
    void activate(int row, bool fix = false);
    void rebuild();
};
