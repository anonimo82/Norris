// POC-05 M01: experimental single-VM, two-client activation mailbox.
// NOT included by the ChucK build. No change to public Chugin ABI.
#ifndef CHUGUI_POC05_HOOK_MAILBOX_H
#define CHUGUI_POC05_HOOK_MAILBOX_H
#include <atomic>
#include <cstdint>

namespace chugui_poc05 {
class HookMailbox {
public:
    using Word = std::uint32_t;
    static constexpr unsigned slots = 2;
    static constexpr Word stop_bit = Word{1} << 4;
    static_assert(std::atomic<Word>::is_always_lock_free,
                  "POC-05 requires lock-free 32-bit atomics");

    // Slots are fixed for the lifetime of the experiment. Retirement is
    // permanent; window reopen is a client operation, not a new hook.
    // These methods may be called on a VM thread; no callback or allocation.
    bool activate(unsigned slot) noexcept {
        if (slot >= slots) return false;
        const Word old = bits_.fetch_or(active_bit(slot), std::memory_order_acq_rel);
        return !(old & (retired_bit(slot) | stop_bit));
    }
    bool retire(unsigned slot) noexcept {
        if (slot >= slots) return false;
        const Word old = bits_.fetch_or(retired_bit(slot), std::memory_order_acq_rel);
        return (old & active_bit(slot)) && !(old & (retired_bit(slot) | stop_bit));
    }
    void request_stop() noexcept {
        bits_.fetch_or(stop_bit, std::memory_order_acq_rel);
    }
    Word snapshot() const noexcept {
        return bits_.load(std::memory_order_acquire);
    }
    static bool stopped(Word word) noexcept { return (word & stop_bit) != 0; }
    static bool active(Word word, unsigned slot) noexcept {
        return slot < slots && !stopped(word) &&
               (word & active_bit(slot)) && !(word & retired_bit(slot));
    }
private:
    static constexpr Word active_bit(unsigned slot) noexcept { return Word{1} << slot; }
    static constexpr Word retired_bit(unsigned slot) noexcept { return Word{1} << (slot + slots); }
    std::atomic<Word> bits_{0};
};
} // namespace chugui_poc05
#endif
