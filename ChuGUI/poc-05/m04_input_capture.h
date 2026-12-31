#ifndef CHUGUI_POC05_INPUT_CAPTURE_H
#define CHUGUI_POC05_INPUT_CAPTURE_H
#include <array>
#include <cstddef>
#include <cstdint>
namespace chugui_poc05 {
// Main-thread-only experiment. One window, key and mouse button subset.
// Capture the effective modifier state at arrival, not at replay.
struct InputRecord {
    enum class Kind { key, mouse_button };
    Kind kind;
    int code, scancode, action, native_mods;
    std::uint8_t effective_mods;
};
template<std::size_t N> class InputCapture {
    static_assert(N > 0, "nonempty capacity required");
public:
    bool push(InputRecord record) noexcept {
        if (failed_ || size_ == N) { failed_ = true; return false; }
        records_[(head_ + size_) % N] = record;
        ++size_;
        return true;
    }
    bool pop(InputRecord& out) noexcept {
        // After overflow, the stream is incomplete. Do not silently replay it.
        if (failed_ || size_ == 0) return false;
        out = records_[head_];
        head_ = (head_ + 1) % N;
        --size_;
        return true;
    }
    bool failed() const noexcept { return failed_; }
    std::size_t size() const noexcept { return size_; }
private:
    std::array<InputRecord, N> records_{};
    std::size_t head_ = 0, size_ = 0;
    bool failed_ = false;
};
}
#endif
