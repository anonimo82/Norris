// SPDX-License-Identifier: GPL-2.0-or-later
#include "mAVMContext.h"
#include "chuck.h"
#include "chuck_compile.h"
#include "chuck_globals.h"
#include "chuck_vm.h"
#include <atomic>
#include <cstring>

// One outstanding request. ChucK owns the input vector. The callback only
// copies bounded data into preallocated storage and never calls Qt.
struct mAVMContext::Mailbox
{
    struct Entry { char name[256], type[256]; };
    Entry entries[512];
    size_t count = 0;
    bool pending = false;
    std::atomic<bool> ready{false};

    static void receive(const std::vector<Chuck_Globals_TypeValue> &values, void *data)
    {
        auto &box = *static_cast<Mailbox *>(data);
        box.count = 0;
        for(const auto &value : values)
        {
            if(box.count == 512) break;
            auto &entry = box.entries[box.count];
            if(value.name.size() >= sizeof(entry.name) || value.type.size() >= sizeof(entry.type)) continue;
            std::memcpy(entry.name,value.name.c_str(),value.name.size()+1);
            std::memcpy(entry.type,value.type.c_str(),value.type.size()+1);
            ++box.count;
        }
        box.ready.store(true,std::memory_order_release);
    }
};

mAVMContext::mAVMContext(QObject *parent) : QObject(parent), mailbox(new Mailbox) {}
mAVMContext::~mAVMContext() = default;

void mAVMContext::compiled(ChucK *chuck)
{
    engine = chuck;
    if(!engine)
    {
        // Called only after the engine has stopped processing callbacks.
        mailbox->ready.store(false);
        mailbox->pending = refreshPending = false;
        types = {};
        globals.clear();
        summary.clear();
        shreds.clear();
        shredIds.clear();
        lastSecond = -1;
        emit statusChanged();
    }
    else
    {
        types = completionTypes(engine->compiler()->env());
        refreshPending = true;
        requestGlobals();
    }
    emit symbolsChanged();
}

void mAVMContext::requestGlobals()
{
    if(!engine || mailbox->pending || !refreshPending) return;
    mailbox->pending = engine->globals()->getAllGlobalVariables(Mailbox::receive,mailbox.get());
    refreshPending = !mailbox->pending;
}

void mAVMContext::collectGlobals()
{
    if(mailbox->ready.exchange(false,std::memory_order_acquire))
    {
        mailbox->pending = false;
        QHash<QString,QString> result;
        for(size_t i = 0; i < mailbox->count; ++i)
        {
            const auto &entry = mailbox->entries[i];
            result.insert(QString::fromUtf8(entry.name),QString::fromUtf8(entry.type));
        }
        if(!refreshPending && result != globals)
        {
            globals = result;
            emit symbolsChanged();
        }
    }
    requestGlobals();
}

void mAVMContext::updateStatus(const Chuck_VM_Status &status)
{
    if(!engine) return;
    collectGlobals();
    if(!status.srate) return;
    QList<quint64> ids;
    for(const auto *shred : status.list) ids.append(shred->xid);
    auto seconds = qint64(status.now_system/status.srate);
    if(seconds == lastSecond && ids == shredIds) return;
    if(ids != shredIds)
    {
        shredIds = ids;
        refreshPending = true;
        requestGlobals();
    }
    lastSecond = seconds;
    shreds.clear();
    for(const auto *shred : status.list)
    {
        if(shreds.size() == 12) { shreds.append("…"); break; }
        shreds.append(QString("#%1  %2  (%3 s)").arg(shred->xid)
            .arg(QString::fromStdString(shred->name))
            .arg(qMax<qint64>(0,qint64((status.now_system-shred->start)/status.srate))));
    }
    summary = QString("VM  %1 Hz  ·  %2 s  ·  %3 %4").arg(status.srate).arg(seconds)
        .arg(ids.size()).arg(ids.size() == 1 ? "shred" : "shreds");
    emit statusChanged();
}
