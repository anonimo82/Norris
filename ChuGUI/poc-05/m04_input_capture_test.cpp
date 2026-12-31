#include "m04_input_capture.h"
#include <cstdio>
#include <cstdlib>
using namespace chugui_poc05;
static unsigned count=0;
static void check(bool ok,const char* s){if(!ok){std::fprintf(stderr,"FAIL %s\n",s);std::exit(1);}++count;std::printf("PASS %s\n",s);}
int main(){
    using K=InputRecord::Kind;
    InputCapture<3> q;
    InputRecord out{};
    check(!q.pop(out),"empty");
    std::uint8_t mods=1;
    check(q.push({K::key,65,38,1,0,mods}),"capture key");
    mods=0;
    check(q.push({K::mouse_button,0,0,1,0,mods}),"capture mouse");
    check(q.pop(out)&&out.kind==K::key&&out.code==65&&out.scancode==38&&out.action==1&&out.native_mods==0&&out.effective_mods==1,"key snapshot survives modifier change");
    check(q.push({K::key,65,38,0,0,mods}),"capture release");
    check(q.push({K::mouse_button,0,0,0,0,mods}),"ring wrap");
    check(q.pop(out)&&out.kind==K::mouse_button&&out.action==1&&out.effective_mods==0,"FIFO mouse press");
    check(q.pop(out)&&out.kind==K::key&&out.action==0,"FIFO key release");
    check(q.pop(out)&&out.kind==K::mouse_button&&out.action==0&&!q.pop(out),"FIFO mouse release then empty");
    InputCapture<1> full;
    check(full.push({K::key,65,38,1,0,1}),"fill capacity");
    check(!full.push({K::key,65,38,0,0,0})&&full.failed(),"overflow explicitly latched");
    check(!full.pop(out)&&!full.push({K::key,66,56,1,0,0}),"incomplete stream cannot replay or resume");
    std::printf("M04 INPUT CAPTURE PASS %u checks\n",count);
}
