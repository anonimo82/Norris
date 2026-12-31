// Qt integration test. Coordinator copied verbatim from V2 at 8ab1d57efd738a12b8172e13d4cb2c4cdbd1d0e9; historical source unchanged.
// No ChucK, GLFW or WebGPU; the second client is a deterministic stand-in.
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

#include <QApplication>
#include <QCoreApplication>
#include <QEvent>
#include <QEventLoop>
#include <QElapsedTimer>
#include <QPointer>
#include <QPushButton>
#include <QThread>
#include <QTimer>
#include <QWidget>
#include <memory>

static unsigned checks = 0;
static void check(bool ok, const char* label) {
    if (!ok) throw std::runtime_error(label);
    ++checks;
    std::printf("PASS %s\n", label);
}
static void qt_tick() {
    QCoreApplication::processEvents(QEventLoop::AllEvents);
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
}
template<class Predicate>
static void until(Coordinator& c, Predicate done, const char* label) {
    QElapsedTimer timer;
    timer.start();
    while (!done() && timer.elapsed() < 5000) {
        c.pump();
        QThread::msleep(1);
    }
    check(done(), label);
}

static void scenario(bool close_qt_first) {
    Coordinator c;
    unsigned clicks = 0, destroyed = 0, peer_ticks = 0, frames = 0, peer_stops = 0;
    bool ready = false;
    QPointer<QWidget> window;
    QPointer<QPushButton> button;
    auto open = [&] {
        auto w = std::make_unique<QWidget>();
        w->setWindowTitle("ChuGUI POC-05");
        w->resize(240, 100);
        auto* b = new QPushButton("Test", w.get());
        b->move(10, 10);
        QObject::connect(b, &QPushButton::clicked, [&]{ ++clicks; });
        QObject::connect(w.get(), &QObject::destroyed, [&]{ ++destroyed; });
        window = w.get();
        button = b;
        auto token = c.attach(0, qt_tick, [&] {
            if (window) {
                window->close();
                window->deleteLater();
            }
            QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
        });
        w.release()->show();
        return token;
    };
    auto qt = open();
    auto peer = c.attach(1, [&] {
        ++peer_ticks;
        if (ready) { ++frames; ready = false; }
    }, [&]{ ++peer_stops; });
    check(window && window->isVisible(), "Qt widget visible");
    QTimer::singleShot(0, button.data(), &QPushButton::click);
    until(c, [&]{return clicks == 1;}, "Qt queued click while peer frame not ready");
    check(peer_ticks > 0 && frames == 0, "peer advances without consuming frame");
    ready = true;
    until(c, [&]{return frames == 1;}, "peer consumes one ready frame");
    check(!ready, "frame consumed once");

    if (close_qt_first) {
        check(c.close(qt), "request Qt close");
        c.pump();
        check(window.isNull() && button.isNull() && destroyed == 1, "Qt deferred deletion");
        unsigned before = peer_ticks;
        c.pump();
        check(peer_ticks > before && peer_stops == 0, "peer continues after Qt close");
        auto fresh = open();
        check(fresh.generation != qt.generation && !c.close(qt), "Qt reopened; stale token rejected");
        QTimer::singleShot(0, button.data(), &QPushButton::click);
        until(c, [&]{return clicks == 2;}, "reopened Qt receives queued click");
    } else {
        check(c.close(peer), "request peer close");
        c.pump();
        check(peer_stops == 1 && window && window->isVisible(), "Qt survives peer close");
        QTimer::singleShot(0, button.data(), &QPushButton::click);
        until(c, [&]{return clicks == 2;}, "Qt receives queued click after peer close");
    }
    c.request_shutdown();
    c.pump();
    c.pump();
    check(window.isNull() && button.isNull(), "shutdown destroys Qt widget");
    check(destroyed == (close_qt_first ? 2u : 1u) && peer_stops == 1, "shutdown exactly once");
}

int main(int argc, char** argv) {
    QApplication app(argc, argv);
    app.setQuitOnLastWindowClosed(false);
    try {
        scenario(true);
        scenario(false);
        std::printf("POC-05 QT MODEL PASS %u checks; peer simulated\n", checks);
        return 0;
    } catch (const std::exception& e) {
        std::fprintf(stderr, "POC-05 QT MODEL FAIL: %s\n", e.what());
        return 1;
    }
}
