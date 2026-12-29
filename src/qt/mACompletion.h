#pragma once
#include <functional>
#include <QString>

class QsciScintilla;
using OpenDefinition = std::function<void(const QString &, int, int)>;
using LookupEditor = std::function<QsciScintilla *(const QString &)>;
void installCompletion(QsciScintilla *editor, std::function<QString()> path = {}, OpenDefinition open = {}, LookupEditor lookup = {});
int writeCompletionIndex();
