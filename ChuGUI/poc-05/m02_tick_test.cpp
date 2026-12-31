#include <cassert>
#include <cstdio>
static double clock_value=1;
static bool ready=false, closed=false;
static int attempts=0, renders=0;
static double glfwGetTime(){return clock_value;}
static bool glfwWindowShouldClose(void*){return closed;}
static bool Sync_TryConsumeUpdateDone(){++attempts; if(!ready)return false;ready=false;return true;}
struct App {
 void* window=this; bool should_wait_for_input=false; int stepper_fps=60;
 double cooperative_next_time=0; int cooperative_last_fps=-1;
 static void standaloneFrame(App*,bool acquired){assert(acquired);++renders;}
    enum class CooperativeResult { idle, rendered, closing, unsupported_input_wait };

    // Caller must have successfully prepared the window and own the main thread.
    // No idle GLFW polling: ImGui input callbacks must stay in the frame protocol.
    static CooperativeResult cooperativeFrame(App* app)
    {
        if (!app->window || glfwWindowShouldClose(app->window))
            return CooperativeResult::closing;
        if (app->should_wait_for_input)
            return CooperativeResult::unsupported_input_wait;
        const double now = glfwGetTime();
        const int fps = app->stepper_fps;
        if (fps == app->cooperative_last_fps && fps > 0 &&
            now < app->cooperative_next_time)
            return CooperativeResult::idle;
        if (!Sync_TryConsumeUpdateDone()) return CooperativeResult::idle;
        app->cooperative_last_fps = fps;
        app->cooperative_next_time = now + (fps > 0 ? 1.0 / fps : 0.0);
        standaloneFrame(app, true);
        return CooperativeResult::rendered;
    }

 };
int main(){
 using R=App::CooperativeResult; App a;
 assert(App::cooperativeFrame(&a)==R::idle && renders==0); puts("PASS unavailable");
 ready=true; assert(App::cooperativeFrame(&a)==R::rendered && !ready && renders==1); puts("PASS consume once");
 ready=true; int before=attempts; assert(App::cooperativeFrame(&a)==R::idle && ready && attempts==before); puts("PASS pacing preserves frame");
 clock_value+=0.1; assert(App::cooperativeFrame(&a)==R::rendered && renders==2); puts("PASS deadline");
 a.stepper_fps=0; ready=true; assert(App::cooperativeFrame(&a)==R::rendered && renders==3); puts("PASS fps change");
 ready=true; assert(App::cooperativeFrame(&a)==R::rendered && renders==4); puts("PASS unlimited");
 a.should_wait_for_input=true; ready=true; before=attempts; assert(App::cooperativeFrame(&a)==R::unsupported_input_wait && ready && attempts==before); puts("PASS unsupported wait preserves frame");
 closed=true; assert(App::cooperativeFrame(&a)==R::closing && ready); puts("PASS closing");
 a.window=nullptr; assert(App::cooperativeFrame(&a)==R::closing); puts("PASS no window");
 puts("M02 TICK PASS 9 checks");
}
