// POC-05 isolated model: owner-thread only, no Qt/GLFW/VM.
#include <array>
#include <cstdint>
#include <cstdio>
#include <functional>
#include <stdexcept>
#include <thread>
#include <utility>
#include <exception>
class Coordinator {
public:
    enum class State { empty, active, closing, closed, failed };
    struct Token { unsigned slot; std::uint64_t generation; };
    using Callback = std::function<void()>;
    Coordinator() = default;
    Coordinator(const Coordinator&) = delete;
    Coordinator& operator=(const Coordinator&) = delete;
    Token attach(unsigned i, Callback tick, Callback stop) {
        owner_check(); auto& c = clients.at(i);
        if (stopping || pumping || !tick || !stop ||
            (c.state != State::empty && c.state != State::closed))
            throw std::logic_error("invalid attachment");
        if (c.generation == UINT64_MAX) throw std::overflow_error("generation");
        ++c.generation; c.tick = std::move(tick); c.stop = std::move(stop);
        c.state = State::active; c.error = nullptr;
        return {i,c.generation};
    }
    bool close(Token t) {
        owner_check(); auto& c = clients.at(t.slot);
        if (c.generation != t.generation || c.state != State::active) return false;
        c.state = State::closing; return true;
    }
    void request_shutdown() {
        owner_check(); stopping = true;
        for (auto& c: clients) if (c.state == State::active) c.state = State::closing;
    }
    void pump() {
        owner_check(); if (pumping) throw std::logic_error("recursive pump");
        pumping = true;
        for (unsigned j=0;j<clients.size();++j) {
            auto& c=clients[(first+j)%clients.size()];
            if (c.state==State::active) {
                try { c.tick(); } catch (...) { c.error=std::current_exception(); c.state=State::closing; }
            }
            if (c.state==State::closing) finish(c);
        }
        // A callback can request shutdown after an earlier client was visited.
        if (stopping) for (auto& c: clients) if (c.state==State::closing) finish(c);
        first=(first+1)%clients.size(); pumping=false;
    }
    State state(unsigned i) const { owner_check(); return clients.at(i).state; }
    bool failed(unsigned i) const { owner_check(); return bool(clients.at(i).error); }
private:
    struct Client { Callback tick,stop; State state=State::empty; std::uint64_t generation=0; std::exception_ptr error; };
    void owner_check() const { if (std::this_thread::get_id()!=owner) throw std::logic_error("wrong thread"); }
    static void finish(Client& c) {
        c.state=State::closed;
        try { c.stop(); } catch (...) { if (!c.error) c.error=std::current_exception(); }
        if (c.error) c.state=State::failed;
        c.tick=nullptr; c.stop=nullptr;
    }
    const std::thread::id owner=std::this_thread::get_id();
    std::array<Client,2> clients{};
    unsigned first=0; bool pumping=false,stopping=false;
};
static unsigned count=0;
static void check(bool b) { if (!b) throw std::runtime_error("check failed"); ++count; }
int main() {
    using S=Coordinator::State;
    for (unsigned first=0;first<2;++first) {
        Coordinator c; unsigned ticks[2]={},stops[2]={};
        auto a=c.attach(0,[&]{++ticks[0];},[&]{++stops[0];});
        auto b=c.attach(1,[&]{++ticks[1];},[&]{++stops[1];});
        for(int i=0;i<1000;++i){c.pump();} check(ticks[0]==1000&&ticks[1]==1000);
        auto old=first?b:a; check(c.close(old)); c.pump(); check(stops[first]==1&&stops[1-first]==0);
        auto fresh=c.attach(first,[&]{++ticks[first];},[&]{++stops[first];});
        check(fresh.generation!=old.generation); check(!c.close(old)); c.pump(); check(c.state(first)==S::active);
        c.request_shutdown(); c.pump(); c.pump(); check(stops[first]==2&&stops[1-first]==1);
    }
    { Coordinator c; unsigned other=0,stops=0; c.attach(0,[]{throw std::runtime_error("tick");},[&]{++stops;});
      c.attach(1,[&]{++other;},[]{}); c.pump(); check(c.failed(0)&&c.state(0)==S::failed); check(stops==1&&other==1); c.pump();check(other==2&&stops==1); c.request_shutdown();c.pump(); }
    { Coordinator c; unsigned stops=0; c.attach(0,[]{},[]{throw std::runtime_error("stop");}); c.attach(1,[]{},[&]{++stops;});
      c.request_shutdown();c.pump();check(c.failed(0)&&c.state(0)==S::failed);check(stops==1&&c.state(1)==S::closed);c.pump();check(stops==1); }
    { Coordinator c; unsigned ticks=0,stops=0; c.attach(0,[&]{++ticks;},[&]{++stops;});c.attach(1,[&]{c.request_shutdown();},[&]{++stops;});
      c.pump();check(ticks==1&&stops==2);check(c.state(0)==S::closed&&c.state(1)==S::closed);c.pump();check(stops==2); }
    { Coordinator c; bool wrong=false,recursive=false; c.attach(0,[&]{try{c.pump();}catch(const std::logic_error&){recursive=true;}},[]{});
      std::thread t([&]{try{c.pump();}catch(const std::logic_error&){wrong=true;}});t.join();check(wrong);c.pump();check(recursive);c.request_shutdown();c.pump(); }
    std::printf("POC-05 MODEL V2 PASS %u checks\n",count);
}
