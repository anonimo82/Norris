#include "poc05_hook_mailbox.h"
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <thread>
using chugui_poc05::HookMailbox;
static unsigned count = 0;
static void check(bool ok, const char* label) {
    if (!ok) { std::fprintf(stderr, "FAIL %s\n", label); std::exit(1); }
    ++count; std::printf("PASS %s\n", label);
}
int main() {
    HookMailbox m;
    check(!HookMailbox::active(m.snapshot(), 0) && !HookMailbox::active(m.snapshot(), 1), "initially inactive");
    check(!m.activate(2) && !m.retire(2) && !HookMailbox::active(m.snapshot(), 2), "invalid slot rejected");
    std::atomic<bool> a{false}, b{false};
    std::thread producer0([&]{ a.store(m.activate(0)); });
    std::thread producer1([&]{ b.store(m.activate(1)); });
    producer0.join(); producer1.join();
    check(a.load() && b.load(), "both producer activations accepted");
    check(HookMailbox::active(m.snapshot(), 0) && HookMailbox::active(m.snapshot(), 1), "neither activation overwrites peer");
    check(m.activate(0), "duplicate activation idempotent");
    check(m.retire(0), "first retirement accepted");
    check(!HookMailbox::active(m.snapshot(), 0) && HookMailbox::active(m.snapshot(), 1), "retirement does not disable peer");
    check(!m.retire(0) && !m.activate(0), "retired slot cannot be reactivated");
    m.request_stop(); m.request_stop();
    check(HookMailbox::stopped(m.snapshot()), "shutdown latched");
    check(!HookMailbox::active(m.snapshot(), 0) && !HookMailbox::active(m.snapshot(), 1), "shutdown masks both slots");
    check(!m.activate(1) && !m.retire(1), "requests after shutdown rejected");
    bool race_ok = true;
    for (unsigned i=0; i<1000; ++i) {
        HookMailbox r;
        std::thread x([&]{ r.activate(0); r.retire(0); });
        std::thread y([&]{ r.activate(1); r.request_stop(); });
        x.join(); y.join();
        const auto w = r.snapshot();
        race_ok &= HookMailbox::stopped(w) && !HookMailbox::active(w, 0) && !HookMailbox::active(w, 1);
    }
    check(race_ok, "1000 concurrent activation/retirement/shutdown races");
    std::printf("POC-05 M01 MAILBOX PASS %u checks\n", count);
}
