// SPDX-License-Identifier: GPL-2.0-or-later
#include "mADiagnostics.h"
#include <Qsci/qsciscintilla.h>
#include <QHeaderView>
#include <QMainWindow>
#include <QMenu>
#include <QTabWidget>
#include <QTimer>
#include <QFileInfo>
#include <memory>

mADiagnostics::mADiagnostics(QMainWindow *window, QTabWidget *pages, QMenu *menu)
    : QDockWidget("Problems",window), tabs(pages), tree(new QTreeWidget(this))
{
    setObjectName("problemsDock");
    tree->setObjectName("problemsList");
    tree->setRootIsDecorated(false);
    tree->setAlternatingRowColors(true);
    tree->setHeaderLabels({"Document","Line","Column","Message","Suggestion"});
    for(int col = 0; col < 3; ++col)
        tree->header()->setSectionResizeMode(col,QHeaderView::ResizeToContents);
    tree->header()->setStretchLastSection(false);
    tree->header()->setSectionResizeMode(3,QHeaderView::Stretch);
    tree->header()->setSectionResizeMode(4,QHeaderView::ResizeToContents);
    setFeatures(QDockWidget::DockWidgetClosable);
    setWidget(tree);
    window->addDockWidget(Qt::BottomDockWidgetArea,this);
    auto toggle = toggleViewAction();
    toggle->setShortcut(QKeySequence("Ctrl+Shift+M"));
    menu->addAction(toggle);
    connect(tree,&QTreeWidget::itemActivated,this,[this](QTreeWidgetItem *item,int) {
        activate(tree->indexOfTopLevelItem(item));
    });
    auto fix = new QAction("Apply Suggested Correction",tree);
    fix->setShortcut(QKeySequence("Ctrl+."));
    fix->setShortcutContext(Qt::WidgetShortcut);
    tree->addAction(fix);
    tree->setContextMenuPolicy(Qt::ActionsContextMenu);
    connect(fix,&QAction::triggered,this,[this] {
        int row = tree->indexOfTopLevelItem(tree->currentItem());
        if(row >= 0 && !tree->currentItem()->text(4).isEmpty()) activate(row,true);
    });
    for(int direction : {-1,1})
    {
        auto action = new QAction(direction == 1 ? "Next Problem" : "Previous Problem",tree);
        action->setShortcut(direction == 1 ? QKeySequence("F8") : QKeySequence("Shift+F8"));
        action->setShortcutContext(Qt::WidgetShortcut);
        tree->addAction(action);
        connect(action,&QAction::triggered,this,[this,direction] { moveBy(direction); });
    }
    hide();
}

// A newly opened dependency may replace a disk snapshot. Track path
// changes as well so Save As and closing a tab restore the previous source.
void mADiagnostics::track(QsciScintilla *editor, std::function<QString()> path)
{
    if(!path) return;
    auto last = std::make_shared<QString>();
    auto update = [this,last,path] {
        const auto file = path();
        auto current = file.isEmpty() ? QString() : QFileInfo(file).canonicalFilePath();
        if(!last->isEmpty() && current != *last) emit sourceChanged(*last);
        *last = current;
        if(!current.isEmpty()) emit sourceChanged(current);
    };
    connect(editor,&QsciScintilla::textChanged,this,update);
    connect(editor,&QsciScintilla::modificationChanged,this,[update](bool modified) {
        if(!modified) update();
    });
    connect(editor,&QObject::destroyed,this,[this,last] {
        if(!last->isEmpty()) emit sourceChanged(*last);
    });
    update();
}

void mADiagnostics::publish(QsciScintilla *editor, const QList<EditorDiagnostic> &issues,
                           Activate activate)
{
    if(!tabs) return;
    if(!reports.contains(editor))
    {
        if(issues.isEmpty()) return;
        connect(editor,&QObject::destroyed,this,[this,editor] {
            reports.remove(editor);
            QTimer::singleShot(0,this,&mADiagnostics::rebuild);
        });
    }
    QWidget *page = editor;
    while(page && tabs->indexOf(page) < 0) page = page->parentWidget();
    if(!page) return;
    if(selected.editor == editor) selected = {nullptr,-1};
    reports[editor] = {page,issues,activate};
    rebuild();
}

void mADiagnostics::rebuild()
{
    rows.clear();
    tree->clear();
    if(!tabs) return;
    for(int i = 0; i < tabs->count(); ++i)
    {
        auto page = tabs->widget(i);
        auto editor = qobject_cast<QsciScintilla *>(page);
        if(!editor) editor = page->findChild<QsciScintilla *>();
        auto report = reports.constFind(editor);
        if(report == reports.cend()) continue;
        for(int n = 0; n < report->issues.size(); ++n)
        {
            const auto &issue = report->issues[n];
            rows.append({editor,n});
            bool imported = !issue.module.isEmpty();
            auto title = QString("%1. %2").arg(i+1).arg(tabs->tabText(i));
            if(imported) title += " → " + issue.module;
            int line = imported ? issue.moduleLine : issue.line;
            int column = imported ? issue.moduleColumn : issue.column;
            auto item = new QTreeWidgetItem(tree,{title,QString::number(line+1),
                QString::number(column+1),issue.message,issue.replacement});
            if(selected.editor == editor && selected.index == n) tree->setCurrentItem(item);
            item->setToolTip(3,issue.message.toHtmlEscaped());
            if(!issue.replacement.isEmpty()) item->setToolTip(4,"Apply with Ctrl+.");
        }
    }
    setWindowTitle(tr("Problems (%1)").arg(tree->topLevelItemCount()));
}

void mADiagnostics::activate(int row, bool fix)
{
    if(!tabs || row < 0 || row >= rows.size()) return;
    auto target = rows[row];
    if(!target.editor) return;
    auto report = reports.value(target.editor);
    if(!report.page || tabs->indexOf(report.page) < 0 || target.index >= report.issues.size()) return;
    selected = target;
    tree->setCurrentItem(tree->topLevelItem(row));
    tabs->setCurrentWidget(report.page);
    report.activate(report.issues[target.index],fix);
}

void mADiagnostics::moveBy(int direction)
{
    if(rows.isEmpty()) return;
    int row = selected.editor || tree->hasFocus() ? tree->indexOfTopLevelItem(tree->currentItem()) : -1;
    if(row < 0) row = direction > 0 ? -1 : 0;
    activate((row + direction + rows.size()) % rows.size());
}
