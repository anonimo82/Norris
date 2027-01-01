// SPDX-License-Identifier: GPL-2.0-or-later
#include "chuck.h"
#include "chuck_vm.h"
#include <poll.h>
#include <unistd.h>
#include <cstdio>
#include "chuck_compile.h"
#include "chuck_errmsg.h"
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSet>
#include <QRegularExpression>
#include "variables.h"

// One compilation request per worker. Only the instrumented emitter calls
// these hooks. Instruction pointers stay local and never cross the protocol.
static QHash<const void *, QList<int>> pending;
static QJsonArray entries;
static QString sourceId;
static int block = 0;
static FILE *protocol = stdout;
static int control = -1;
static bool executing = false;
static QSet<int> requested;
struct Frame
{
    QString name, source;
    int line = 0;
    Slots live;
};
static QHash<const void *,Frame> locations;
static QSet<int> boundLines;
static QHash<Chuck_VM_Shred *,QList<Frame>> stacks;
enum class Step { None, Into, Over, Out };
static Step step = Step::None;
static Chuck_VM_Shred *selected = nullptr;
static int originDepth = 0;
static Chuck_VM_Shreduler *scheduler = nullptr;

static QJsonArray shredSnapshot(Chuck_VM_Shred *current)
{
    std::vector<Chuck_VM_Shred *> active;
    scheduler->get_all_shreds(active);
    QJsonArray result;
    for(auto *item : active)
    {
        QString state = item==current ? "Paused" : item->event ? "Event wait" :
                        item->wake_time>scheduler->now_system ? "Timed wait" : "Ready";
        result.append(QJsonObject{{"id",qint64(item->xid)},
            {"parent",item->parent ? qint64(item->parent->xid) : 0},
            {"state",state},{"name",QString::fromStdString(item->name)}});
    }
    return result;
}

// The debug interpreter records actual ChucK calls, including recursion.
// Native calls are atomic and leave no persistent ChucK frame.
void maDebugCall(Chuck_VM_Shred *shred, const char *name)
{
    if(!executing) return;
    auto &stack = stacks[shred];
    if(stack.isEmpty()) stack.append(Frame{QString::fromStdString(shred->code->name),{},0});
    stack.append(Frame{QString::fromUtf8(name),{},0});
}

void maDebugReturn(Chuck_VM_Shred *shred)
{
    if(!executing) return;
    auto it = stacks.find(shred);
    if(it!=stacks.end() && !it->isEmpty()) it->removeLast();
}

void maDebugRemove(Chuck_VM_Shred *shred)
{
    if(!executing) return;
    stacks.remove(shred);
    if(selected==shred)
    {
        selected = nullptr;
        // A step must still finish if its target exits before reaching
        // another statement. Stop at the next surviving shred's statement.
        if(step!=Step::None) step = Step::Into;
    }
}
static QString mainId;

void maDebugStatement(const void *instruction, unsigned long long line, const void *statement)
{
    auto scope = statementScopes.take(statement);
    if(!visible.contains(instruction) || requested.contains(int(line)))
        visible.insert(instruction,scope);
    auto &lines = pending[instruction];
    if(!lines.contains(int(line))) lines.append(int(line));
}

void maDebugInstruction(const void *instruction, const char *name, unsigned long long pc)
{
    if(!pc) ++block;
    for(int line : pending.take(instruction))
    {
        bool breakpoint = sourceId == mainId && requested.contains(line);
        if(breakpoint) boundLines.insert(line);
        if(breakpoint || !locations.contains(instruction))
            locations.insert(instruction,Frame{QString::fromUtf8(name),sourceId,line});
        entries.append(QJsonObject{{"source",sourceId},{"line",line},{"block",block},
                                   {"name",QString::fromUtf8(name)},{"pc",int(pc)}});
    }
}

static int respond(QJsonObject result)
{
    auto bytes = QJsonDocument(result).toJson(QJsonDocument::Compact);
    if(fprintf(protocol,"MA-DEBUG %s\n",bytes.constData()) < 0) return 1;
    return fflush(protocol) != 0;
}

// Only the private, silent worker waits for commands. Check periodically
// even inside shreds that never yield to the scheduler.
static void commands(int line = 0, Chuck_VM_Shred *shred = nullptr, const void *instruction = nullptr)
{
    static int sequence = 0;
    static QByteArray buffer;
    bool paused = line != 0;
    auto stopped = [&](Chuck_VM_Shred *focus) {
        step = Step::None;
        selected = focus;
        auto stack = stacks.value(focus);
        originDepth = stack.size();
        QJsonArray frames;
        for(auto it=stack.crbegin(); it!=stack.crend() && frames.size()<128; ++it)
            frames.append(QJsonObject{{"name",it->name},{"source",it->source},{"line",it->line}});
        bool current = focus && focus==shred;
        respond({{"event","paused"},{"stop",++sequence},{"line",current ? line : 0},
                 {"shreds",shredSnapshot(shred)},{"now",double(scheduler->now_system)},
                 {"source",stack.isEmpty() ? QString() : stack.last().source},
                 {"shred",focus ? qint64(focus->xid) : 0},{"frames",frames},{"depth",originDepth},
                 {"variables",inspectVariables(focus,current ? instruction : nullptr,stack.isEmpty() ? Slots{} : stack.last().live)}});
    };
    if(paused) stopped(shred);
    for(;;)
    {
        int end = buffer.indexOf('\n');
        if(end < 0)
        {
            pollfd fd{control,POLLIN,0};
            int ready = poll(&fd,1,paused ? -1 : 0);
            if(!ready) return;
            if(ready < 0 && errno == EINTR) continue;
            char bytes[256];
            auto count = read(control,bytes,sizeof(bytes));
            if(count <= 0 || buffer.size()>4096) _exit(0);
            buffer.append(bytes,count);
            continue;
        }
        auto cmd = buffer.left(end);
        buffer.remove(0,end+1);
        if(cmd == "stop") _exit(0);
        if(cmd == "pause" && !paused)
        {
            paused = true;
            stopped(shred);
        }
        if(paused)
        {
            auto suffix = " " + QByteArray::number(sequence);
            if(cmd.startsWith("select ") && cmd.endsWith(suffix))
            {
                bool ok = false;
                auto id = cmd.mid(7,cmd.size()-7-suffix.size()).toULongLong(&ok);
                if(ok && id)
                    if(auto target = scheduler->lookup(id)) stopped(target);
                continue;
            }
            if(cmd == "into" + suffix) step = Step::Into;
            else if(cmd == "over" + suffix) step = originDepth ? Step::Over : Step::Into;
            else if(cmd == "out" + suffix) step = Step::Out;
            else if(cmd != "continue" + suffix) continue;
            respond({{"event","running"}});
            return;
        }
    }
}

void maDebugBefore(const void *instruction, Chuck_VM_Shred *shred)
{
    if(!executing) return;
    static unsigned ticks = 0;
    auto location = locations.constFind(instruction);
    if(location != locations.cend())
    {
        auto &stack = stacks[shred];
        if(stack.isEmpty()) stack.append(*location);
        else
        {
            stack.last().line = location->line;
            stack.last().name = location->name;
            stack.last().source = location->source;
        }
        bool hit = location->source == mainId && requested.contains(location->line);
        bool target = (!selected || shred==selected) &&
            (step==Step::Into || (step==Step::Over && stack.size()<=originDepth) ||
             (step==Step::Out && stack.size()<originDepth));
        if(hit || target) commands(location->line,shred,instruction);
    }
    auto allocation = allocations.constFind(instruction);
    if(allocation!=allocations.cend())
    {
        auto &stack = stacks[shred];
        if(stack.isEmpty()) stack.append(Frame{});
        stack.last().live.insert(*allocation,instruction);
    }
    if(!(++ticks % 1024)) commands(0,shred);
}

int main(int argc, char **argv)
{
    bool run = argc == 2 && QByteArray(argv[1]) == "--run";
    if(run)
    {
        protocol = fdopen(dup(STDOUT_FILENO),"w");
        control = dup(STDIN_FILENO);
        if(!protocol || control < 0 || dup2(STDERR_FILENO,STDOUT_FILENO)<0 ||
           !freopen("/dev/null","r",stdin)) return 1;
    }
    QFile input;
    if(!input.open(run ? control : STDIN_FILENO,QIODevice::ReadOnly)) return 1;
    constexpr int limit = 4*1024*1024;
    auto bytes = run ? input.readLine(limit+2) : input.read(limit+1);
    auto request = QJsonDocument::fromJson(bytes).object();
    if(bytes.size()>limit || request.value("command")!=(run ? "run" : "map") ||
       !request.value("main").isObject() ||
       (request.contains("modules") && !request.value("modules").isArray()))
        return respond({{"error","Invalid map request"}});
    auto sources = request.value("modules").toArray();
    sources.append(request.value("main"));
    QSet<QString> ids;
    for(auto value : sources)
    {
        auto source = value.toObject();
        auto id = source.value("id").toString();
        auto code = source.value("code");
        if(id.isEmpty() || ids.contains(id) || !code.isString() ||
           code.toString().contains("@import") || code.toString().contains(QChar::Null))
            return respond({{"error","Expected unique source IDs and resolved source text"}});
        ids.insert(id);
    }
    mainId = request.value("main").toObject().value("id").toString();
    for(auto line : request.value("breakpoints").toArray())
        if(line.toInt()>0) requested.insert(line.toInt());
    ChucK chuck;
    chuck.setParam(CHUCK_PARAM_VM_HALT,(t_CKINT)1);
    chuck.setParam(CHUCK_PARAM_INPUT_CHANNELS,(t_CKINT)0);
    chuck.setParam(CHUCK_PARAM_OUTPUT_CHANNELS,(t_CKINT)2);
    chuck.setParam(CHUCK_PARAM_OTF_ENABLE,(t_CKINT)0);
    chuck.setParam(CHUCK_PARAM_CHUGIN_ENABLE,(t_CKINT)0);
    if(!chuck.init()) return respond({{"error","ChucK initialization failed"}});
    for(int i=0; i<sources.size(); ++i)
    {
        auto source = sources.at(i).toObject();
        sourceId = source.value("id").toString();
        pending.clear();
        // ChucK rejects an empty translation unit. It has no executable lines.
        static const QRegularExpression empty(R"(\A(?:\s++|//[^\n]*+|/\*(?:[^*]++|\*(?!/))*+\*/)*+\z)");
        auto text = source.value("code").toString();
        if(empty.match(text).hasMatch())
        {
            if(run && sourceId == mainId) return respond({{"error","No program to run"}});
            continue;
        }
        auto code = text.toStdString();
        bool ok = i+1 == sources.size() ? chuck.compiler()->compileCode(code)
                                        : chuck.compiler()->importCode(code,"");
        if(!ok) return respond({{"error",QString::fromUtf8(EM_lasterror())},{"source",sourceId}});
    }
    if(run)
    {
        QJsonArray bound;
        for(int line : boundLines) bound.append(line);
        respond({{"event","running"},{"bound",bound}});
        if(!chuck.start() || !chuck.vm()->spork(chuck.compiler()->output(),nullptr,TRUE))
            return respond({{"error","Cannot start debug VM"}});
        scheduler = chuck.vm()->shreduler();
        executing = true;
        SAMPLE samples[128] = {};
        while(chuck.vm_running())
        {
            commands();
            chuck.run(nullptr,samples,64);
        }
        executing = false;
        return respond({{"event","finished"}});
    }
    return respond({{"entries",entries},{"revision",request.value("revision")}});
}
