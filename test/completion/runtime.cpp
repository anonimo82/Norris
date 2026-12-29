// SPDX-License-Identifier: GPL-2.0-or-later
#include "chuck.h"
#include "chuck_vm.h"
#include "mACompletion.h"
#include "mAVMContext.h"
#include "mAPreferencesWindow.h"
#include "ZSettings.h"
#include <QApplication>
#include <QTemporaryDir>
#include <Qsci/qsciscintilla.h>
#include <QtTest/QTest>

int main(int argc, char **argv)
{
    if(argc == 2 && QByteArray(argv[1]) == "--completion-index") return writeCompletionIndex();
    QTemporaryDir home;
    if(!home.isValid()) return 1;
    qputenv("XDG_CONFIG_HOME",home.path().toUtf8());
    QApplication app(argc,argv);
    ZSettings settings;
    settings.set(mAPreferencesEnableChuGins,false);
    QsciScintilla editor;
    auto runtime = new mAVMContext(&editor);
    installCompletion(&editor);
    editor.show();
    editor.setFocus();
    QTest::qWait(500);
    auto type = [&](QString source, const char *keys, bool expected) {
        editor.SendScintilla(editor.SCI_AUTOCCANCEL);
        editor.setText(source);
        editor.SendScintilla(editor.SCI_DOCUMENTEND);
        QTest::keyClicks(&editor,keys);
        if(bool(editor.SendScintilla(editor.SCI_AUTOCACTIVE)) != expected)
            qFatal("Unexpected VM completion for %s",qPrintable(editor.text()));
    };
    type("","LiveVoi",false);
    ChucK chuck;
    chuck.setParam(CHUCK_PARAM_CHUGIN_ENABLE,(t_CKINT)0);
    chuck.setParam(CHUCK_PARAM_OTF_ENABLE,(t_CKINT)0);
    chuck.setParam(CHUCK_PARAM_VM_HALT,(t_CKINT)0);
    chuck.setParam(CHUCK_PARAM_INPUT_CHANNELS,(t_CKINT)0);
    chuck.setParam(CHUCK_PARAM_OUTPUT_CHANNELS,(t_CKINT)2);
    if(!chuck.init() || !chuck.start()) qFatal("VM failed to start");
    runtime->compiled(&chuck);
    auto tick = [&] {
        SAMPLE output[128] = {};
        chuck.run(nullptr,output,64);
        Chuck_VM_Status status;
        chuck.vm()->shreduler()->status(&status);
        runtime->updateStatus(status);
    };
    tick();
    if(!chuck.compileCode("public class LiveVoice { fun void triggerNote() {} } "
                          "global SinOsc liveOsc; int privateNumber; 1::second => now;"))
        qFatal("Test program failed to compile");
    runtime->compiled(&chuck);
    tick();
    tick();
    if(runtime->shreds.size()!=1 || !runtime->summary.contains("1 shred"))
        qFatal("Missing running shred");
    if(!runtime->types.contains("LiveVoice")) qFatal("Missing public class");
    if(runtime->globals.value("liveOsc")!="SinOsc" || runtime->globals.contains("privateNumber"))
        qFatal("Unexpected globals");
    type("","LiveVoi",true);
    type("LiveVoice v; v",".tri",true);
    type("liveOsc",".fr",true);
    type("liveOsc ", "=> da", true);
    type("SinOsc osc; Gain mixer; osc ", "=> mix", true);
    type("SinOsc osc; Event notice; osc ", "=> not", false);
    type("SinOsc osc; osc ", "=> Ev", false);
    type("SinOsc osc; osc ", "=> Ga", true);
    type("SinOsc osc; osc ", "=< Ga", false);
    type("SinOsc osc; Gain mixer; osc ", "=< mix", true);
    type("SinOsc osc; osc ", "@=>", false);
    type("1 ", "=>", false);
    type("// osc ", "=>", false);
    type("Event liveOsc; liveOsc",".fr",false);
    auto clear = new Chuck_Msg;
    clear->type = CK_MSG_CLEARVM;
    chuck.vm()->queue_msg(clear,1);
    tick();
    runtime->compiled(&chuck);
    tick();
    tick();
    type("","LiveVoi",false);
    type("liveOsc",".fr",false);
    if(!runtime->shreds.isEmpty()) qFatal("Stale shreds after clear");
    runtime->compiled(nullptr);
    if(runtime->active() || !runtime->summary.isEmpty() || !runtime->globals.isEmpty() || !runtime->types.isEmpty())
        qFatal("VM state survived shutdown");
    qInfo("Runtime checks passed");
}
