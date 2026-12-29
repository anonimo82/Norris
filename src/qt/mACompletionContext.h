// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <QJsonArray>
#include <QJsonObject>
#include <QRegularExpression>
#include <QSet>
#include <QMap>
#include <algorithm>

// A tolerant outline for unfinished documents. Offsets are QString indices.
// Native API metadata and document classes use the same member representation.
class CompletionContext
{
    struct Binding {
        int start, end;
        bool editable;
        QString type;
    };
    QHash<QString, QList<Binding>> bindings;

    struct ClassRange { int start, end; QString name; };
    QList<ClassRange> classes;
    QHash<int,QString> declarations;
    QSet<QString> localClasses;

    const Binding *bindingAt(const QString &name, int offset) const
    {
        auto it = bindings.constFind(name);
        if(it == bindings.cend()) return nullptr;
        const Binding *best = nullptr;
        for(const auto &binding : it.value())
            if(binding.start <= offset && offset < binding.end && (!best || best->start < binding.start))
                best = &binding;
        return best;
    }

    struct Scope {
        int start = 0;
        QString owner;
        bool classBody = false;
        bool loopHeader = false;
        QHash<QString, QString> variables;
        QHash<QString, int> locations;
        QSet<QString> restricted;
    };
    QList<Scope> scopes;
    QHash<QString, QString> variables;
    QHash<QString, int> locations;
    QJsonObject functions;
    QHash<QString,QString> liveGlobals;
    QHash<QString, QPair<QString,int>> external;
    QString owner;

    void declare(Scope &scope, QString name, QString type, int offset)
    {
        if(scope.locations.contains(name)) scope.restricted.insert(name);
        scope.variables.insert(name, type);
        scope.locations.insert(name, offset);
    }

    void closeScope(const Scope &scope, int end)
    {
        if(scope.classBody)
        {
            classes.append({scope.start,end,scope.owner});
            return;
        }
        for(auto it = scope.locations.cbegin(); it != scope.locations.cend(); ++it)
            bindings[it.key()].append({it.value(), end,
                                      !scope.restricted.contains(it.key()), scope.variables.value(it.key())});
    }

    void addMember(QString type, QString name, QString result, bool shared, QString signature)
    {
        auto info = types.value(type).toObject();
        QString key = shared ? "static" : "instance";
        auto group = info.value(key).toObject();
        auto tips = group.value(name).toArray();
        if(!signature.isEmpty()) tips.append(signature);
        group.insert(name, tips);
        info.insert(key, group);
        auto fields = info.value("fields").toObject();
        fields.insert(name, result);
        info.insert("fields", fields);
        types.insert(type, info);
    }

public:
    QJsonObject types;
    QMap<int, QString> outline;
    explicit CompletionContext(const QJsonObject &api) : types(api) {}
    void setGlobals(const QHash<QString,QString> &values)
    {
        liveGlobals = values;
        variables = values;
    }

    // Parse public classes from a local imported .ck file or the entire
    // current buffer. Only scopes containing the cursor contribute locals.
    void parse(const QString &code, int cursor, const QString &path = {})
    {
        bool imported = !path.isEmpty();
        static const QRegularExpression classPattern(
            R"(\b(public\s+)?class\s+(\w+)(?:\s+extends\s+(\w+))?[^;{}]*\{)");
        auto headers = classPattern.globalMatch(code);
        QHash<int, QString> bodies;
        while(headers.hasNext())
        {
            auto m = headers.next();
            if(imported && m.captured(1).isEmpty()) continue;
            QString name = m.captured(2);
            types.insert(name, QJsonObject{{"parent", m.captured(3).isEmpty() ? QString("Object") : m.captured(3)}});
            bodies.insert(m.capturedEnd()-1, name);
            if(imported) external.insert(name, {path, m.capturedStart(2)});
            else
            {
                localClasses.insert(name);
                declarations.insert(m.capturedStart(2),name);
                locations.insert(name, m.capturedStart(2));
                outline.insert(m.capturedStart(2), "class " + name);
            }
        }
        static const QRegularExpression tokens(
            R"((\b(?:(?:public|private|protected|static)\s+)*(?:fun|function)\s+(?:static\s+)?)(\w+(?:\[\])*)\s+(\w+)\s*\(([^(){};]*)\)\s*\{|[{}]|\bfor\s*\(|\b(?:global\s+|public\s+|private\s+|protected\s+)?(static\s+)?(\w+)\s+@?\s*(\w+)((?:\s*\[[^;{}\]]*\])*))");
        static const QRegularExpression param(R"((\w+)\s+@?\s*(\w+)((?:\s*\[\])*))");
        scopes = {Scope()};
        scopes.first().variables = {{"me","Shred"}, {"adc","ADC"}, {"dac","DAC"}, {"blackhole","UGen"}};
        auto matches = tokens.globalMatch(code);
        bool captured = false;
        auto capture = [&] {
            for(const auto &scope : scopes)
            {
                variables.insert(scope.variables);
                locations.insert(scope.locations);
            }
            owner = scopes.last().owner;
            if(!owner.isEmpty()) variables.insert("this", owner);
            captured = true;
        };
        while(matches.hasNext())
        {
            auto m = matches.next();
            if(!imported && !captured && m.capturedStart() >= cursor) capture();
            auto &scope = scopes.last();
            if(m.captured().endsWith('('))
            {
                int pos = m.capturedEnd(), depth = 1;
                while(pos < code.size() && depth)
                {
                    if(code[pos] == '(') ++depth;
                    if(code[pos] == ')') --depth;
                    ++pos;
                }
                while(pos < code.size() && code[pos].isSpace()) ++pos;
                if(!depth && pos < code.size() && code[pos] == '{')
                {
                    Scope header;
                    header.loopHeader = true;
                    header.owner = scope.owner;
                    scopes.append(header);
                }
            }
            else if(m.captured() == "}")
            {
                if(scopes.size() > 1)
                {
                    if(!imported) closeScope(scope, m.capturedStart());
                    scopes.removeLast();
                    if(scopes.last().loopHeader)
                    {
                        if(!imported) closeScope(scopes.last(),m.capturedStart());
                        scopes.removeLast();
                    }
                }
            }
            else if(m.captured() == "{")
            {
                Scope next;
                next.start = m.capturedStart();
                next.classBody = bodies.contains(m.capturedStart());
                next.owner = bodies.value(m.capturedStart(), scope.owner);
                scopes.append(next);
            }
            else if(!m.captured(1).isEmpty())
            {
                QString name = m.captured(3);
                QString signature = m.captured(2) + " " + name + "(" + m.captured(4).simplified() + ")";
                if(scope.classBody)
                    addMember(scope.owner, name, m.captured(2), m.captured(1).contains("static"), signature);
                else if(!imported && scopes.size() == 1)
                {
                    auto tips = functions.value(name).toArray();
                    tips.append(signature);
                    functions.insert(name, tips);
                }
                if(imported && scope.classBody)
                    external.insert(scope.owner+"."+name, {path, m.capturedStart(3)});
                if(!imported)
                {
                    QString key = scope.owner.isEmpty() ? name : scope.owner+"."+name;
                    declarations.insert(m.capturedStart(3),key);
                    locations.insert(key, m.capturedStart(3));
                    outline.insert(m.capturedStart(3), key+"("+m.captured(4).simplified()+")");
                }
                Scope next;
                next.owner = scope.owner;
                auto params = param.globalMatch(m.captured(4));
                while(params.hasNext())
                {
                    auto p = params.next();
                    declare(next, p.captured(2), p.captured(1) + QString("[]").repeated(p.captured(3).count('[')),
                            m.capturedStart(4) + p.capturedStart(2));
                }
                scopes.append(next);
            }
            else if(types.contains(m.captured(6)))
            {
                QString type = m.captured(6);
                if(type == "auto")
                {
                    int end = m.capturedStart();
                    auto prefix = code.mid(qMax(0,end-2048), qMin(2048,end)).trimmed();
                    if(prefix.endsWith("=>"))
                    {
                        prefix.chop(prefix.endsWith("@=>") ? 3 : 2);
                        prefix = prefix.trimmed();
                        static const QRegularExpression boundary("[;{}]|=>");
                        auto value = prefix.section(boundary,-1).trimmed();
                        auto saved = variables;
                        for(const auto &frame : scopes) variables.insert(frame.variables);
                        auto inferred = infer(value, 0);
                        if(inferred.isEmpty()) inferred = infer(trailingExpression(prefix),0);
                        variables = saved;
                        if(!inferred.isEmpty()) type = inferred;
                    }
                }
                if(!type.endsWith("[]")) type += QString("[]").repeated(m.captured(8).count('['));
                QString name = m.captured(7);
                if(scope.classBody)
                {
                    addMember(scope.owner, name, type, !m.captured(5).isEmpty(), {});
                    if(imported) external.insert(scope.owner+"."+name, {path, m.capturedStart(7)});
                    else
                    {
                        declarations.insert(m.capturedStart(7),scope.owner+"."+name);
                        locations.insert(scope.owner+"."+name, m.capturedStart(7));
                    }
                }
                // A loop header has a lifetime different from its enclosing braces.
                static const QRegularExpression loop(R"(\bfor\s*\([^)]*$)");
                if(m.captured().startsWith("global ") || m.captured().startsWith("static ") ||
                   (!scope.loopHeader && loop.match(code.mid(qMax(0, int(m.capturedStart())-512),
                                       qMin(512, int(m.capturedStart())))).hasMatch()))
                    scope.restricted.insert(name);
                declare(scope, name, type, m.capturedStart(7));
                // Only consume a comma list in a standalone local declaration.
                int prev = m.capturedStart();
                while(prev && code[prev-1].isSpace()) --prev;
                if(imported || scope.classBody || scope.restricted.contains(name) ||
                   (prev && !QString(";{}").contains(code[prev-1]))) continue;
                static const QRegularExpression extra(R"(\s*,\s*@?\s*([A-Za-z_]\w*)((?:\s*\[[^;{}\]]*\])*))");
                int at = m.capturedEnd();
                QList<QRegularExpressionMatch> siblings;
                while(at < code.size())
                {
                    auto next = extra.match(code,at,QRegularExpression::NormalMatch,
                                            QRegularExpression::AnchorAtOffsetMatchOption);
                    if(!next.hasMatch()) break;
                    siblings.append(next);
                    at = next.capturedEnd();
                }
                while(at < code.size() && code[at].isSpace()) ++at;
                if(at < code.size() && code[at] == ';')
                    for(const auto &item : siblings)
                        declare(scope,item.captured(1),m.captured(6) +
                                QString("[]").repeated(item.captured(2).count('[')),item.capturedStart(1));
            }
        }
        if(!imported)
        {
            if(!captured) capture();
            for(const auto &scope : scopes) closeScope(scope, code.size());
        }
    }

    // Keys combine the defining file with a class, function or Type.member.
    // Overloads share a key. Overrides have a different declaring class.
    using Symbol = QPair<QString,QString>;
    Symbol symbolAt(const QString &code, int offset, const QString &name, const QString &path)
    {
        if(declarations.contains(offset)) return {path, declarations.value(offset)};
        int end = offset;
        while(end && code[end-1].isSpace()) --end;
        bool qualified = end && code[end-1] == '.';
        if(!qualified && bindingAt(name, offset)) return {};

        QString enclosing;
        for(const auto &range : classes)
            if(range.start < offset && offset < range.end) enclosing = range.name;
        QString type = enclosing;
        if(qualified)
        {
            auto expr = trailingExpression(code.mid(qMax(0,end-2049),qMin(end-1,2048)));
            if(expr.isEmpty()) return {};
            // Resolve the receiver in the scope of this occurrence, not at
            // the cursor used to build the completion list.
            variables.clear();
            if(!enclosing.isEmpty()) variables.insert("this", enclosing);
            static const QRegularExpression names(R"(\b\w+\b)");
            auto tokens = names.globalMatch(expr);
            while(tokens.hasNext())
            {
                auto word = tokens.next().captured();
                if(auto binding = bindingAt(word,offset)) variables.insert(word,binding->type);
            }
            bool shared;
            type = resolve(expr,shared);
        }
        QSet<QString> seen;
        while(!type.isEmpty() && !seen.contains(type))
        {
            seen.insert(type);
            auto key = type+"."+name;
            if(locations.contains(key)) return {path,key};
            if(external.contains(key)) return {external.value(key).first,key};
            type = types.value(type).toObject().value("parent").toString();
        }
        if(qualified) return {};
        if(functions.contains(name) || localClasses.contains(name)) return {path,name};
        if(external.contains(name)) return {external.value(name).first,name};
        return {};
    }

    // Bind unqualified occurrences to the innermost active declaration.
    // The masked buffer has the same UTF-16 offsets as the document.
    QList<int> references(const QString &code, const QString &name, int cursor) const
    {
        auto defs = bindings.value(name);
        if(defs.isEmpty() || types.contains(name) || functions.contains(name)) return {};
        std::sort(defs.begin(), defs.end(), [](const Binding &a, const Binding &b) {
            return a.start < b.start;
        });
        QRegularExpression token("\\b" + QRegularExpression::escape(name) + "\\b");
        auto matches = token.globalMatch(code);
        QList<Binding> active;
        QHash<int, QList<int>> uses;
        int next = 0, selected = -1;
        while(matches.hasNext())
        {
            auto m = matches.next();
            int offset = m.capturedStart();
            while(next < defs.size() && defs[next].start <= offset) active.append(defs[next++]);
            while(!active.isEmpty() && active.last().end <= offset) active.removeLast();
            if(active.isEmpty() || !active.last().editable) continue;
            int prev = offset;
            while(prev && code[prev-1].isSpace()) --prev;
            if(prev && code[prev-1] == '.') continue;
            int declaration = active.last().start;
            uses[declaration].append(offset);
            if(offset <= cursor && cursor <= m.capturedEnd()) selected = declaration;
        }
        return uses.value(selected);
    }

    QJsonObject members(QString type, bool shared, QString group = {}) const
    {
        QJsonObject result;
        QSet<QString> seen;
        if(group.isEmpty()) group = shared ? "static" : "instance";
        while(types.contains(type) && !seen.contains(type))
        {
            seen.insert(type);
            auto info = types.value(type).toObject();
            auto entries = info.value(group).toObject();
            for(auto it = entries.begin(); it != entries.end(); ++it)
                if(it.key() != type && !result.contains(it.key())) result.insert(it.key(), it.value());
            type = info.value("parent").toString();
        }
        return result;
    }

    // Work on masked source. Strings are represented by empty quotes, so
    // punctuation inside a literal cannot change the nesting depth.
    static int opening(const QString &text, int close)
    {
        int depth = 1;
        for(int i = close-1; i >= 0; --i)
        {
            auto c = text[i];
            if(c == ')' || c == ']') ++depth;
            if((c == '(' || c == '[') && --depth == 0) return i;
        }
        return -1;
    }

    static QString trailingExpression(const QString &text)
    {
        int end = text.size(), i = end;
        while(i > 0)
        {
            while(i && text[i-1].isSpace()) --i;
            while(i && (text[i-1] == ')' || text[i-1] == ']'))
            {
                i = opening(text, i-1);
                if(i < 0) return {};
                while(i && text[i-1].isSpace()) --i;
            }
            while(i && (text[i-1].isLetterOrNumber() || text[i-1] == '_')) --i;
            while(i && text[i-1].isSpace()) --i;
            if(!i || text[i-1] != '.') break;
            --i;
        }
        return text.mid(i, end-i).trimmed();
    }

    static QStringList splitOuter(const QString &text, QChar separator)
    {
        QStringList result;
        int depth = 0, start = 0;
        for(int i = 0; i < text.size(); ++i)
        {
            auto c = text[i];
            if(c == '(' || c == '[') ++depth;
            else if(c == ')' || c == ']') --depth;
            else if(!depth && c == separator)
            {
                result.append(text.mid(start, i-start).trimmed());
                start = i+1;
            }
        }
        result.append(text.mid(start).trimmed());
        return result;
    }

    QString infer(QString value, int depth) const
    {
        if(depth > 24) return {};
        static const QRegularExpression integer(R"(^[+-]?\d+$)");
        static const QRegularExpression decimal(R"(^[+-]?(?:(?:\d+\.\d*|\.\d+)(?:[eE][+-]?\d+)?|\d+[eE][+-]?\d+)$)");
        if(value == "\"\"") return "string";
        if(integer.match(value).hasMatch()) return "int";
        if(decimal.match(value).hasMatch()) return "float";
        if(value.startsWith('[') && value.endsWith(']') && opening(value,value.size()-1) == 0)
        {
            QString element;
            for(const auto &item : splitOuter(value.mid(1,value.size()-2),','))
            {
                auto next = infer(item,depth+1);
                if(next.isEmpty() || (!element.isEmpty() && element != next)) return {};
                element = next;
            }
            return element+"[]";
        }
        // Split at the rightmost operator of the lowest precedence, skipping
        // balanced calls, indexing, signs and scientific notation.
        static const QString operators = "+-*/%";
        int split = -1;
        for(int i = value.size()-1; i > 0; --i)
        {
            auto ch = value[i];
            if(ch == ')' || ch == ']')
            {
                i = opening(value,i);
                if(i < 0) return {};
                continue;
            }
            if(!operators.contains(ch)) continue;
            int prev = i-1;
            while(prev >= 0 && value[prev].isSpace()) --prev;
            if(prev < 0 || operators.contains(value[prev])) continue;
            if((ch == '+' || ch == '-') && prev > 0 && value[prev].toLower() == 'e' &&
               value[prev-1].isDigit() && i+1 < value.size() && value[i+1].isDigit()) continue;
            if(ch == '+' || ch == '-') { split = i; break; }
            if(split < 0) split = i;
        }
        if(split > 0)
        {
            auto a = infer(value.left(split).trimmed(),depth+1);
            auto b = infer(value.mid(split+1).trimmed(),depth+1);
            if(a.isEmpty() || b.isEmpty()) return {};
            auto op = value[split];
            if(op == '+' && (a == "string" || b == "string")) return "string";
            if((a == "float" || a == "int") && (b == "float" || b == "int"))
                return a == "float" || b == "float" ? "float" : "int";
            if((a == "time" || a == "dur") && b == "dur")
            {
                if(op == '/') return "float";
                if(op == '%') return "dur";
                if(op == '+' || op == '-') return a;
            }
            if(a == "time" && b == "time" && op == '-') return "dur";
            if(a == "dur" && b == "time" && op == '+') return "time";
            if(a == "dur" && (b == "float" || b == "int") && (op == '*' || op == '/')) return "dur";
            if(b == "dur" && (a == "float" || a == "int") && op == '*') return "dur";
            return {};
        }
        if(value.startsWith('-') || value.startsWith('+')) return infer(value.mid(1).trimmed(),depth+1);
        auto cast = splitOuter(value,'$');
        if(cast.size() > 1 && types.contains(cast.last())) return cast.last();
        if(value.contains("::") && splitOuter(value,':').size() == 3) return "dur";
        if(value == "now") return "time";
        if(value == "pi") return "float";
        if(value.startsWith("new ")) value = value.mid(4).trimmed();
        bool shared;
        return resolve(value, shared, depth+1);
    }

    // Mirror ChucK's find_func_match passes, then minimize inheritance distance.
    QString callType(const QJsonArray &tips, const QString &arguments, int depth) const
    {
        if(tips.size() == 1) return tips.first().toString().section(' ', 0, 0);
        QStringList actual;
        if(!arguments.trimmed().isEmpty())
            for(auto arg : splitOuter(arguments, ',')) actual.append(infer(arg, depth));

        QPair<int,int> best{4,0};
        QSet<QString> results;
        for(auto tip : tips)
        {
            QString signature = tip.toString();
            QString params = signature.section('(',1).section(')',0,0).trimmed();
            auto formal = params.split(',', Qt::SkipEmptyParts);
            if(formal.size() != actual.size()) continue;
            int pass = 0, distance = 0;
            bool valid = true;
            for(int i = 0; i < actual.size(); ++i)
            {
                QString expected = formal[i].trimmed().section(' ',0,0);
                if(!expected.contains('[')) expected += QString("[]").repeated(formal[i].count("[]"));
                QString type = actual[i];
                if(type.isEmpty() || type == expected) continue;
                if(type == "int" && expected == "float") { pass |= 1; continue; }
                pass |= 2;
                QSet<QString> seen;
                while(type != expected && !type.isEmpty() && !seen.contains(type))
                {
                    seen.insert(type);
                    type = types.value(type).toObject().value("parent").toString();
                    ++distance;
                }
                if(type != expected) { valid = false; break; }
            }
            QPair<int,int> score{pass,distance};
            if(!valid || score > best) continue;
            if(score < best) results.clear();
            best = score;
            results.insert(signature.section(' ',0,0));
        }
        return results.size() == 1 ? *results.begin() : QString();
    }

    QString resolve(const QString &expression, bool &shared, int depth = 0) const
    {
        shared = false;
        if(depth > 24) return {};
        QString type;
        bool first = true;
        for(auto part : splitOuter(expression, '.'))
        {
            int indices = 0;
            while(part.endsWith(']'))
            {
                int open = opening(part, part.size()-1);
                if(open < 0) return {};
                part = part.left(open).trimmed();
                ++indices;
            }
            bool call = part.endsWith(')');
            int open = call ? opening(part, part.size()-1) : part.size();
            if(open < 0) return {};
            QString name = part.left(open).trimmed();
            QString args = call ? part.mid(open+1,part.size()-open-2) : QString();
            if(first)
            {
                first = false;
                shared = types.contains(name) && !variables.contains(name) && !call && !indices;
                type = variables.value(name, types.contains(name) ? name : QString());
                if(call && name.isEmpty()) type = infer(args.trimmed(),depth);
                else if(call && functions.contains(name))
                    type = callType(functions.value(name).toArray(), args, depth);
            }
            else
            {
                auto tips = members(type, shared).value(name).toArray();
                type = tips.isEmpty() ? members(type, shared, "fields").value(name).toString()
                                      : callType(tips, args, depth);
                shared = false;
            }
            while(indices--)
            {
                if(!type.endsWith("[]")) return {};
                type.chop(2);
            }
        }
        return type;
    }

    // Match the compiler's nonzero source-output / destination-input test.
    // User subclasses inherit their nearest known UGen channel information.
    int channels(QString type, const QString &direction) const
    {
        QSet<QString> seen;
        while(types.contains(type) && !seen.contains(type))
        {
            seen.insert(type);
            auto info = types.value(type).toObject();
            if(info.contains(direction)) return info.value(direction).toInt();
            type = info.value("parent").toString();
        }
        return 0;
    }

    bool connectionTargets(const QString &source, bool disconnect, QStringList &names) const
    {
        bool shared;
        QString type = resolve(source,shared);
        if(shared || source == "blackhole" || !channels(type,"outputs")) return false;
        for(auto it = variables.cbegin(); it != variables.cend(); ++it)
        {
            if(it.key() == source || it.key() == "adc") continue;
            if(channels(it.value(),"inputs")) names.append(it.key());
        }
        if(!disconnect)
            for(auto it = types.constBegin(); it != types.constEnd(); ++it)
                if(it.key() != "ADC" && it.key() != "DAC" && channels(it.key(),"inputs"))
                    names.append(it.key());
        return true;
    }

    QJsonObject options(const QString &expression) const
    {
        if(!expression.isEmpty())
        {
            bool shared;
            QString type = resolve(expression, shared);
            return members(type, shared);
        }
        auto result = functions;
        if(!owner.isEmpty())
        {
            auto local = members(owner, false);
            for(auto it = local.begin(); it != local.end(); ++it) result.insert(it.key(), it.value());
        }
        for(auto it = types.begin(); it != types.end(); ++it) result.insert(it.key(), QJsonArray());
        for(auto it = variables.begin(); it != variables.end(); ++it) result.insert(it.key(), QJsonArray());
        static const QStringList words = QString("fun class public private static extends if else for while until repeat return break continue new spork global true false null now dac adc blackhole me this").split(' ');
        for(auto &word : words) if(!result.contains(word)) result.insert(word, QJsonArray());
        return result;
    }

    QPair<QString,int> definition(const QString &expr, const QString &name) const
    {
        if(expr.isEmpty() && locations.contains(name)) return {{}, locations.value(name)};
        bool shared;
        QString type = expr.isEmpty() ? owner : resolve(expr, shared);
        QSet<QString> seen;
        while(!type.isEmpty() && !seen.contains(type))
        {
            seen.insert(type);
            QString key = type+"."+name;
            if(locations.contains(key)) return {{}, locations.value(key)};
            if(external.contains(key)) return external.value(key);
            type = types.value(type).toObject().value("parent").toString();
        }
        if(expr.isEmpty() && external.contains(name)) return external.value(name);
        return {{}, -1};
    }

    QString description(const QString &expr, const QString &name) const
    {
        if(expr.isEmpty() && variables.contains(name))
        {
            QString prefix = liveGlobals.contains(name) && !locations.contains(name) ? "VM global: " : "";
            return prefix+variables.value(name)+" "+name;
        }
        QStringList lines;
        for(auto tip : options(expr).value(name).toArray()) lines.append(tip.toString());
        bool shared;
        QString type = resolve(expr, shared);
        QString doc = expr.isEmpty() ? types.value(name).toObject().value("doc").toString()
                                     : members(type, shared, "docs").value(name).toString();
        if(!doc.isEmpty()) lines.append(doc);
        return lines.join("\n");
    }
};
