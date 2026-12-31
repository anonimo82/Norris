// Isolated toolkit probe: no ChucK, ImGui, WebGPU or native input injection.
#include <QApplication>
#include <QCoreApplication>
#include <QEventLoop>
#include <QPushButton>
#include <QTimer>
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include <cstdio>
#include <cstdlib>
#include <chrono>
#include <thread>
static unsigned checks=0;
static void check(bool ok,const char* label) {
    if(!ok){std::fprintf(stderr,"FAIL %s\n",label);std::exit(1);}
    ++checks;std::printf("PASS %s\n",label);
}
static unsigned sizes=0;
static void size_cb(GLFWwindow*,int,int){++sizes;}
template<class P> static bool until(P done) {
    auto deadline=std::chrono::steady_clock::now()+std::chrono::seconds(5);
    while(!done() && std::chrono::steady_clock::now()<deadline){
        QCoreApplication::processEvents(QEventLoop::AllEvents);
        glfwPollEvents();
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    return done();
}
int main(int argc,char** argv){
    QApplication app(argc,argv);
    app.setQuitOnLastWindowClosed(false);
    check(glfwInit()==GLFW_TRUE,"GLFW initialized");
    glfwWindowHint(GLFW_CLIENT_API,GLFW_NO_API);
    GLFWwindow* w=glfwCreateWindow(240,120,"POC05 GLFW",nullptr,nullptr);
    check(w!=nullptr,"GLFW window created");
    glfwSetWindowSizeCallback(w,size_cb);
    QPushButton button("POC05 Qt");
    unsigned clicks=0;
    QObject::connect(&button,&QPushButton::clicked,[&]{++clicks;});
    button.show();
    check(button.isVisible(),"Qt widget visible");
    // No render frame is generated anywhere in this probe.
    QTimer::singleShot(0,&button,&QPushButton::click);
    glfwSetWindowSize(w,320,180);
    check(until([&]{return clicks==1 && sizes>0;}),"Qt click and GLFW resize without render frame");
    glfwDestroyWindow(w);
    QTimer::singleShot(0,&button,&QPushButton::click);
    check(until([&]{return clicks==2;}),"Qt continues after GLFW destruction");
    w=glfwCreateWindow(240,120,"POC05 GLFW reopened",nullptr,nullptr);
    check(w!=nullptr,"GLFW reopened");
    glfwSetWindowSizeCallback(w,size_cb);
    button.close();
    unsigned before=sizes;
    glfwSetWindowSize(w,350,190);
    check(until([&]{return sizes>before;}),"GLFW resize after Qt close");
    glfwDestroyWindow(w);
    glfwTerminate();
    std::printf("M04 TOOLKIT PARTIAL PASS %u checks\n",checks);
}
