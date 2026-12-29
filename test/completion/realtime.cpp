// SPDX-License-Identifier: GPL-2.0-or-later
#include "miniAudicle.h"
#include "chuck_vm.h"
#include "mAVMContext.h"
#include <QCoreApplication>
#include <QtTest/QTest>

int main(int argc, char **argv)
{
    QCoreApplication app(argc,argv);
    if(qgetenv("PULSE_SINK") != "miniAudicleTest") qFatal("Run via virtual-audio.sh");
    mAVMContext runtime(nullptr);
    miniAudicle host;
    host.set_driver("pulse");
    host.set_num_inputs(0);
    host.set_num_outputs(2);
    host.on_symbols_changed = [&](ChucK *engine) { runtime.compiled(engine); };
    if(!host.start_vm() || !runtime.active()) qFatal("Audio VM failed to start");
    Chuck_VM_Status status;
    auto poll = [&] {
        host.status(&status);
        runtime.updateStatus(status);
    };
    if(!QTest::qWaitFor([&] { poll(); return status.srate && status.now_system > status.srate/4; },5000))
        qFatal("Audio clock did not advance");
    auto doc = host.allocate_document_id();
    t_CKUINT id = 0;
    std::string name = "test.ck", path, output;
    std::vector<std::string> args;
    std::string source = "public class PulseVoice {} global SinOsc testOsc; "
                         "testOsc => dac; 0 => testOsc.gain; 1::minute => now;";
    auto accepted = [&](t_OTF_RESULT result) {
        if(result != OTF_SUCCESS)
            qFatal("VM rejected request: %s",output.c_str());
    };
    accepted(host.run_code(source,name,args,path,doc,id,output));
    if(!QTest::qWaitFor([&] {
        poll();
        return runtime.shreds.size()==1 && runtime.types.contains("PulseVoice") &&
               runtime.globals.value("testOsc")=="SinOsc";
    },3000)) qFatal("Missing live VM symbols");
    source = "global Gain replacementGain; 1::minute => now;";
    accepted(host.replace_code(source,name,args,path,doc,id,output));
    if(!QTest::qWaitFor([&] {
        poll();
        return runtime.shreds.size()==1 && runtime.globals.value("replacementGain")=="Gain";
    },3000)) qFatal("Missing replacement symbols");
    qInfo() << runtime.summary;
    accepted(host.clearvm(doc,output));
    if(!QTest::qWaitFor([&] {
        poll();
        return runtime.shreds.isEmpty() && runtime.globals.isEmpty() && !runtime.types.contains("PulseVoice");
    },3000)) qFatal("Stale symbols after clear");
    host.free_document_id(doc);
    if(!host.stop_vm() || runtime.active() || !runtime.summary.isEmpty()) qFatal("VM did not stop");
    qInfo("Real-time audio checks passed");
}
