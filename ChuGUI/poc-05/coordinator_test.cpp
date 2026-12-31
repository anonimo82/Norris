// POC-05: isolated cooperative scheduling model, not a Chugin.
#include <array>
#include <cassert>
#include <cstdio>
#include <functional>
#include <stdexcept>
#include <thread>

class Coordinator {
public:
    enum class State { empty, active, closing, closed };
    struct Client {
        std::function<void()> tick, stop;
        State state = State::empty;
    };
    Coordinator() = default;
    Coordinator(const Coordinator&) = delete;
    Coordinator& operator=(const Coordinator&) = delete;
    void attach(unsigned i, std::function<void()> tick, std::function<void()> stop) {
        check_thread(); auto& c = clients.at(i);
        if (stopped || pumping || c.state != State::empty || !tick || !stop)
            throw std::logic_error("invalid attachment");
        c = {std::move(tick), std::move(stop), State::active};
    }
    void close(unsigned i) {
        check_thread(); auto& c = clients.at(i);
        if (c.state == State::active) c.state = State::closing;
    }
    void pump() {
        check_thread();
        if (pumping) throw std::logic_error("recursive pump");
        if (stopped) return;
        pumping = true;
        try {
            for (unsigned j = 0; j < clients.size(); ++j) {
                auto& c = clients[(first + j) % clients.size()];
                if (c.state == State::active) c.tick();
                if (c.state == State::closing) finish(c);
            }
            first = (first + 1) % clients.size();
        } catch (...) { pumping = false; throw; }
        pumping = false;
    }
    void shutdown() {
        check_thread();
        if (pumping) throw std::logic_error("shutdown during callback");
        stopped = true;
        // Retry any remaining clients if a previous stop threw.
        for (auto& c : clients) {
            if (c.state == State::active) c.state = State::closing;
            if (c.state == State::closing) finish(c);
        }
    }
private:
    void check_thread() const {
        if (std::this_thread::get_id() != owner) throw std::logic_error("wrong thread");
    }
    static void finish(Client& c) {
        // Mark before invocation: never invoke teardown twice, even if it throws.
        c.state = State::closed;
        c.stop();
    }
    const std::thread::id owner = std::this_thread::get_id();
    std::array<Client,2> clients{};
    unsigned first = 0;
    bool pumping = false, stopped = false;
};

static unsigned checks = 0;
static void check(bool result) {
    if (!result) throw std::runtime_error("check failed");
    ++checks;
}
static void scenario(unsigned close_first) {
    Coordinator c;
    unsigned qt = 0, frames = 0, attempts = 0, stop[2] = {};
    bool ready = false;
    c.attach(0,[&]{++qt;},[&]{++stop[0];});
    c.attach(1,[&]{++attempts; if (ready) {++frames; ready=false;}},[&]{++stop[1];});
    for (unsigned i=0;i<1000;++i) c.pump();
    check(qt==1000 && attempts==1000 && frames==0);
    ready=true; c.pump(); check(frames==1 && !ready);
    c.pump(); check(frames==1 && qt==1002);
    c.close(close_first); c.pump(); check(stop[close_first]==1 && stop[1-close_first]==0);
    unsigned before_qt=qt,before_attempts=attempts;
    for(unsigned i=0;i<100;++i)c.pump();
    check(qt==before_qt+(close_first==1?100:0));
    check(attempts==before_attempts+(close_first==0?100:0));
    c.shutdown(); c.shutdown(); c.pump(); check(stop[0]==1 && stop[1]==1);
}
int main() {
    scenario(0); scenario(1);
    Coordinator c; unsigned stops=0, ticks=0; bool wrong=false, recursive=false;
    c.attach(0,[&]{++ticks; try{c.pump();}catch(const std::logic_error&){recursive=true;} c.close(0);},[&]{++stops;});
    std::thread t([&]{try{c.pump();}catch(const std::logic_error&){wrong=true;}});t.join();
    check(wrong && ticks==0);
    bool duplicate=false;try{c.attach(0,[]{},[]{});}catch(const std::logic_error&){duplicate=true;}
    check(duplicate);c.pump();check(recursive && ticks==1 && stops==1);c.shutdown();check(stops==1);
    bool late=false;try{c.attach(1,[]{},[]{});}catch(const std::logic_error&){late=true;}check(late);
    std::printf("POC-05 MODEL PASS %u/%u (no Qt/GLFW/WebGPU/VM)\n",checks,checks);
}
