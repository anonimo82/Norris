// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <QObject>
#include <QJsonObject>
#include <QHash>
#include <memory>

class ChucK;
struct Chuck_Env;
struct Chuck_VM_Status;

QJsonObject completionTypes(Chuck_Env *env);

// Host-side snapshots shared by all editors in one miniAudicle window.
class mAVMContext : public QObject
{
    Q_OBJECT
public:
    explicit mAVMContext(QObject *parent);
    ~mAVMContext() override;
    void compiled(ChucK *chuck);
    void updateStatus(const Chuck_VM_Status &status);
    void collectGlobals();
    bool active() const { return engine != nullptr; }
    QJsonObject types;
    QHash<QString,QString> globals;
    QString summary;
    QStringList shreds;

signals:
    void symbolsChanged();
    void statusChanged();

private:
    struct Mailbox;
    std::unique_ptr<Mailbox> mailbox;
    ChucK *engine = nullptr;
    bool refreshPending = false;
    QList<quint64> shredIds;
    qint64 lastSecond = -1;
    void requestGlobals();
};
