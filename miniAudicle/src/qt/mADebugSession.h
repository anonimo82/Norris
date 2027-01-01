// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include "mACompletion.h"
#include <Qsci/qsciscintilla.h>
#include <QCoreApplication>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMenu>
#include <QProcess>
#include <QSet>
#include <QTimer>
#include <QToolTip>
#include <QTreeWidget>
#include <QHeaderView>

// One child and one immutable source snapshot per editor. The child owns
// the VM, so a busy shred cannot block the GUI or the live audio callback.
class mADebugSession : public QObject
{
    using Editor = QsciScintilla;
    Editor *editor;
    QProcess child;
    QString program;
    int point, unbound, arrow;
    int stopId = 0;
    QString mainId;
    OpenDefinition openSource;
    QJsonArray frames, shreds;
    qint64 focusId = 0;
    double sampleTime = 0;
    int depth = 0;
    QJsonArray variables;
    QTreeWidget *inspector = nullptr;

    void refreshInspector()
    {
        if(!inspector) return;
        inspector->clear();
        for(const auto &item : variables)
        {
            auto var = item.toObject();
            auto row = new QTreeWidgetItem(inspector,{var.value("name").toString(),
                var.value("type").toString(),var.value("value").toString(),var.value("scope").toString()});
            row->setToolTip(2,row->text(2).toHtmlEscaped());
        }
        if(variables.isEmpty())
        {
            auto row = new QTreeWidgetItem(inspector,{stopId ? "No values at this stop" : "Running…"});
            row->setFirstColumnSpanned(true);
        }
    }
    bool stopping = false;
    bool ready = false;
    QTimer deadline;

    void message(const QString &text)
    {
        QToolTip::showText(editor->mapToGlobal(QPoint(32,32)),text.toHtmlEscaped(),editor);
    }

    void markBindings(const QSet<int> &bound, bool reset = false)
    {
        int mask = (1 << point) | (1 << unbound);
        for(int i = editor->markerFindNext(0,mask); i>=0; i = editor->markerFindNext(i+1,mask))
        {
            editor->markerDelete(i,point);
            editor->markerDelete(i,unbound);
            editor->markerAdd(i,reset || bound.contains(i+1) ? point : unbound);
        }
    }

    void events()
    {
        while(child.canReadLine())
        {
            auto line = child.readLine();
            if(stopping || !line.startsWith("MA-DEBUG ")) continue;
            auto data = QJsonDocument::fromJson(line.mid(9)).object();
            if(data.contains("error"))
            {
                message(data.value("source").toString()+" "+data.value("error").toString());
                continue;
            }
            auto event = data.value("event").toString();
            if(event=="running")
            {
                ready = true;
                if(data.contains("bound"))
                {
                    QSet<int> bound;
                    for(auto n : data.value("bound").toArray()) bound.insert(n.toInt());
                    markBindings(bound);
                }
                message("Debug VM running");
            }
            else if(event=="paused")
            {
                editor->markerDeleteAll(arrow);
                stopId = data.value("stop").toInt();
                shreds = data.value("shreds").toArray();
                focusId = data.value("shred").toInteger();
                sampleTime = data.value("now").toDouble();
                int row = data.value("line").toInt()-1;
                frames = data.value("frames").toArray();
                depth = data.value("depth").toInt();
                variables = data.value("variables").toArray();
                refreshInspector();
                auto source = data.value("source").toString();
                if(source==mainId && row>=0 && row<editor->lines())
                {
                    editor->markerAdd(row,arrow);
                    editor->setCursorPosition(row,0);
                    editor->ensureLineVisible(row);
                }
                message(row>=0 ? QString("Paused in %1 at %2:%3, shred %4")
                                  .arg(frames.isEmpty() ? QString() : frames.first().toObject().value("name").toString())
                                  .arg(QFileInfo(source).fileName()).arg(row+1).arg(data.value("shred").toInteger())
                               : focusId ? QString("Selected shred #%1. Step to its next statement.").arg(focusId)
                                         : "Debug VM paused between statements");
            }
            else if(event=="finished") message("Debug VM finished");
        }
    }

public:
    mADebugSession(Editor *view, OpenDefinition open) : QObject(view), editor(view), openSource(open)
    {
        program = QCoreApplication::applicationDirPath()+"/ma-debug";
        point = editor->markerDefine(Editor::Circle);
        unbound = editor->markerDefine(Editor::Circle);
        arrow = editor->markerDefine(Editor::RightArrow);
        editor->setMarkerBackgroundColor(QColor("#d73546"),point);
        editor->setMarkerBackgroundColor(QColor("#999999"),unbound);
        editor->setMarkerBackgroundColor(QColor("#ffb000"),arrow);
        editor->setMarginType(0,Editor::SymbolMargin);
        editor->setMarginWidth(0,18);
        editor->setMarginMarkerMask(0,(1<<point)|(1<<unbound)|(1<<arrow));
        editor->setMarginSensitivity(0,true);
        connect(editor,&Editor::marginClicked,this,[this](int margin,int line) {
            if(margin==0) toggle(line);
        });
        deadline.setSingleShot(true);
        connect(&deadline,&QTimer::timeout,&child,&QProcess::kill);
        child.setParent(this);
        child.setObjectName("debugWorker");
        child.setProcessChannelMode(QProcess::ForwardedErrorChannel);
        connect(&child,&QProcess::readyReadStandardOutput,this,&mADebugSession::events);
        connect(&child,&QProcess::errorOccurred,this,[this](QProcess::ProcessError) {
            if(!stopping) message(child.errorString());
        });
        connect(&child,&QProcess::finished,this,[this] {
            deadline.stop();
            events();
            editor->markerDeleteAll(arrow);
            markBindings({},true);
            stopId = 0;
            frames = {};
            shreds = {};
            variables = {};
            if(inspector)
            {
                inspector->clear();
                inspector->hide();
            }
            ready = stopping = false;
        });
    }

    ~mADebugSession() override
    {
        disconnect(&child,nullptr,this,nullptr);
        if(active())
        {
            child.kill();
            child.waitForFinished(500);
        }
    }

    bool active() const { return child.state()!=QProcess::NotRunning; }

    void toggle(int row = -1)
    {
        if(active()) return message("Stop debugging before changing breakpoints.");
        if(row<0) row = editor->SendScintilla(Editor::SCI_LINEFROMPOSITION,
                                            editor->SendScintilla(Editor::SCI_GETCURRENTPOS));
        if(editor->markersAtLine(row) & (1<<point)) editor->markerDelete(row,point);
        else editor->markerAdd(row,point);
    }

    void start(QJsonObject request)
    {
        if(active() || editor->isReadOnly()) return;
        QJsonArray points;
        for(int i=editor->markerFindNext(0,1<<point); i>=0; i=editor->markerFindNext(i+1,1<<point))
            points.append(i+1);
        mainId = request.value("main").toObject().value("id").toString();
        request.insert("command","run");
        request.insert("breakpoints",points);
        auto bytes = QJsonDocument(request).toJson(QJsonDocument::Compact)+'\n';
        if(bytes.size()>4*1024*1024) return message("Debug snapshot exceeds 4 MiB.");
        child.start(program,{"--run"});
        child.write(bytes);
    }

    void showVariables()
    {
        if(!stopId || stopping) return message("Pause on a statement to inspect variables.");
        if(!inspector)
        {
            inspector = new QTreeWidget(editor);
            inspector->setWindowFlags(Qt::Tool);
            inspector->setAttribute(Qt::WA_ShowWithoutActivating);
            inspector->setObjectName("debugVariables");
            inspector->setWindowTitle("Debug Variables");
            inspector->setHeaderLabels({"Name","Type","Value","Scope"});
            inspector->setRootIsDecorated(false);
            inspector->setAlternatingRowColors(true);
            inspector->setEditTriggers(QAbstractItemView::NoEditTriggers);
            inspector->header()->setStretchLastSection(false);
            inspector->header()->setSectionResizeMode(2,QHeaderView::Stretch);
            inspector->resize(580,280);
        }
        refreshInspector();
        inspector->show();
        inspector->raise();
        editor->setFocus();
    }

    void showShreds()
    {
        if(!stopId || stopping) return message("Pause the debug VM to select a shred.");
        auto menu = new QMenu(editor);
        menu->setAttribute(Qt::WA_DeleteOnClose);
        menu->setObjectName("debugShreds");
        menu->addSection(QString("Shreds (%1) at %2 samples").arg(shreds.size()).arg(sampleTime,0,'g',14));
        for(auto entry : shreds)
        {
            auto info = entry.toObject();
            auto id = info.value("id").toInteger();
            auto parent = info.value("parent").toInteger();
            auto text = QString("#%1   %2   %3").arg(id).arg(info.value("state").toString(),
                                                            info.value("name").toString());
            if(parent) text += QString("   (parent #%1)").arg(parent);
            auto action = menu->addAction(text.replace("&","&&"));
            action->setCheckable(true);
            action->setChecked(id==focusId);
            action->setData(id);
            connect(action,&QAction::triggered,this,[this,id,stop=stopId] {
                if(stopId!=stop || stopping || id==focusId) return;
                child.write("select "+QByteArray::number(id)+" "+QByteArray::number(stop)+"\n");
            });
        }
        menu->popup(editor->mapToGlobal(QPoint(32,32)));
    }

    void showStack()
    {
        if(!stopId || frames.isEmpty()) return message("Pause on a statement to inspect the call stack.");
        auto menu = new QMenu(editor);
        menu->setAttribute(Qt::WA_DeleteOnClose);
        menu->setObjectName("debugCallStack");
        menu->addSection(QString("Call stack (%1)").arg(depth));
        for(auto entry : frames)
        {
            auto frame = entry.toObject();
            auto source = frame.value("source").toString();
            int row = frame.value("line").toInt()-1;
            auto label = QString("%1    %2:%3").arg(frame.value("name").toString(),
                                                   QFileInfo(source).fileName()).arg(row+1);
            auto action = menu->addAction(label.replace("&","&&"));
            action->setEnabled(row>=0 && (source==mainId || bool(openSource)));
            connect(action,&QAction::triggered,this,[this,source,row,id=stopId] {
                if(stopId!=id || stopping) return;
                if(source!=mainId) return openSource(source,row,0);
                editor->setCursorPosition(row,0);
                editor->ensureLineVisible(row);
                editor->setFocus();
            });
        }
        if(depth>frames.size()) menu->addSection("Older frames omitted");
        menu->popup(editor->mapToGlobal(QPoint(32,32)));
    }

    void resume(QByteArray mode = "continue")
    {
        if(!stopId || stopping) return;
        editor->markerDeleteAll(arrow);
        child.write(mode+" "+QByteArray::number(stopId)+"\n");
        stopId = 0;
        variables = {};
        refreshInspector();
    }

    void pause()
    {
        if(ready && !stopId && !stopping) child.write("pause\n");
    }

    void stop()
    {
        if(!active() || stopping) return;
        stopping = true;
        child.write("stop\n");
        deadline.start(500);
        message("Stopping debug VM");
    }
};
