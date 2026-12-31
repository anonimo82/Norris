#include <cassert>
#include <cstdio>
#include <vector>
using f64=double;
static std::vector<int> calls;
static double time_now=10.0;
static double glfwGetTime() { calls.push_back(2); return time_now; }
struct Arena { static void clear(Arena*) { calls.push_back(4); } };
struct App {
    void* window=nullptr; bool show_fps_title=true; unsigned fc=0; double lastTime=0,dt=0; Arena frameArena;
    static void _calculateFPS(void*,bool) { calls.push_back(1); }
    static void _mainLoop(App* app) { calls.push_back(3); assert(app->fc>0); }
    static void standaloneFrame(App* app)
    {
        // frame metrics ----------------------------
        {
            _calculateFPS(app->window, app->show_fps_title);

            ++app->fc;
            f64 currentTime = glfwGetTime();

            // first frame prevent huge dt
            if (app->lastTime == 0) app->lastTime = currentTime;

            app->dt       = currentTime - app->lastTime;
            app->lastTime = currentTime;
        }

        _mainLoop(app); // chuck loop

        Arena::clear(&app->frameArena);
    }

};
int main() {
    App app;
    App::standaloneFrame(&app);
    assert((calls==std::vector<int>{1,2,3,4})); std::puts("PASS first frame order");
    assert(app.fc==1 && app.lastTime==10.0 && app.dt==0.0); std::puts("PASS initial metrics");
    calls.clear(); time_now=10.25;
    App::standaloneFrame(&app);
    assert((calls==std::vector<int>{1,2,3,4})); std::puts("PASS subsequent frame order");
    assert(app.fc==2 && app.lastTime==10.25 && app.dt==0.25); std::puts("PASS elapsed metrics");
    std::puts("M02 ISOLATED PASS 4 checks");
}
