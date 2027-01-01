// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include "chuck_frame.h"
#include "chuck_globals.h"
#include "chuck_oo.h"
#include <cstring>

// Private to the single-request worker. Copy descriptors while the compiler
// owns the locals. Never retain a Chuck_Local after its scope closes.
struct DebugVariable
{
    QString name, type;
    t_CKUINT offset, size;
    bool object;
    const void *allocation;
};

using Scope = QList<DebugVariable>;
using Slots = QHash<t_CKUINT,const void *>;
static QHash<Chuck_Local *,DebugVariable> declarations;
static QHash<const void *,t_CKUINT> allocations;
static QHash<const void *,Scope> statementScopes;
static QHash<const void *,Scope> visible;

void maDebugVariable(Chuck_Local *local, const char *type, const void *allocation)
{
    if(local->is_global) return;
    declarations.insert(local,{QString::fromStdString(local->name),QString::fromUtf8(type),
                               local->offset,local->size,bool(local->is_obj),allocation});
    if(allocation) allocations.insert(allocation,local->offset);
}

void maDebugForget(Chuck_Local *local)
{
    declarations.remove(local);
}

void maDebugScope(const void *statement, Chuck_Frame *frame)
{
    Scope scope;
    QSet<QString> seen;
    for(auto it=frame->stack.rbegin(); it!=frame->stack.rend() && scope.size()<128; ++it)
    {
        auto var = declarations.constFind(*it);
        if(var==declarations.cend() || seen.contains(var->name)) continue;
        seen.insert(var->name);
        scope.append(*var);
    }
    statementScopes.insert(statement,scope);
}

static QString objectPreview(const QString &type, Chuck_Object *object)
{
    if(!object) return "null";
    if(type=="string")
    {
        const auto &text = static_cast<Chuck_String *>(object)->str();
        auto sample = QString::fromUtf8(text.data(),qMin<size_t>(text.size(),256));
        return "\"" + sample + (text.size()>256 ? "…\"" : "\"");
    }
    if(type!="int[]" && type!="float[]") return "<"+type+">";
    auto array = static_cast<Chuck_Array *>(object);
    auto count = array->size();
    QStringList items;
    for(t_CKINT i=0; i<count && i<8; ++i)
    {
        if(type=="int[]")
        {
            t_CKINT x = 0;
            static_cast<Chuck_ArrayInt *>(array)->get(i,&x);
            items.append(QString::number(x));
        }
        else
        {
            t_CKFLOAT x = 0;
            static_cast<Chuck_ArrayFloat *>(array)->get(i,&x);
            items.append(QString::number(x,'g',15));
        }
    }
    if(count>8) items.append("…");
    return "["+items.join(", ")+"]";
}

template<class T> static T readSlot(const void *address)
{
    T result;
    std::memcpy(&result,address,sizeof(result));
    return result;
}

static QString preview(const DebugVariable &var, const void *address)
{
    if(var.type=="int" && var.size==sizeof(t_CKINT))
        return QString::number(readSlot<t_CKINT>(address));
    if((var.type=="float" || var.type=="dur" || var.type=="time") && var.size==sizeof(t_CKFLOAT))
        return QString::number(readSlot<t_CKFLOAT>(address),'g',15);
    if(var.object && var.size==sizeof(Chuck_Object *))
        return objectPreview(var.type,readSlot<Chuck_Object *>(address));
    return "<unavailable>";
}

// Inspect only at a mapped statement boundary, on the VM thread. The active
// allocation must match the declaration even if sibling scopes reused a slot.
static QJsonArray inspectVariables(Chuck_VM_Shred *shred, const void *instruction, const Slots &live)
{
    QJsonArray result;
    if(!shred || !instruction) return result;
    auto mem = shred->mem;
    if(mem->sp < mem->stack || mem->sp > mem->sp_max) return result;
    auto space = static_cast<t_CKUINT>(mem->sp_max-mem->sp);
    for(const auto &var : visible.value(instruction))
    {
        if(var.allocation && live.value(var.offset)!=var.allocation) continue;
        if(var.offset>space || var.size>space-var.offset) continue;
        result.append(QJsonObject{{"scope",var.allocation ? "Local" : "Argument"},
            {"name",var.name},{"type",var.type},{"value",preview(var,mem->sp+var.offset)}});
    }
    auto globals = shred->vm_ref->globals_manager();
    std::vector<Chuck_Globals_TypeValue> names;
    globals->get_all_global_variables(names);
    for(const auto &entry : names)
    {
        if(result.size()>=256) break;
        auto name = QString::fromStdString(entry.name);
        auto type = QString::fromStdString(entry.type);
        QString value = "<"+type+">";
        if(type=="int") value = QString::number(globals->get_global_int_value(entry.name));
        else if(type=="float") value = QString::number(globals->get_global_float_value(entry.name),'g',15);
        else if(type=="string") value = objectPreview(type,globals->get_global_string(entry.name));
        else if(type=="int[]" || type=="float[]") value = objectPreview(type,globals->get_global_array(entry.name));
        result.append(QJsonObject{{"scope","Global"},{"name",name},{"type",type},{"value",value}});
    }
    return result;
}
