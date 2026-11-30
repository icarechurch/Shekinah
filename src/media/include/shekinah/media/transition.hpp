#pragma once

#include <chrono>
#include <cstddef>

namespace shekinah::media {

enum class TransitionType {
    instant_cut,
    fade,
    crossfade,
    slide_left,
    slide_right,
    slide_up,
    slide_down,
    scale_in,
    scale_out,
};

struct TransitionSpec {
    TransitionType type{TransitionType::instant_cut};
    std::chrono::milliseconds duration{0};
};

struct TransitionSample {
    TransitionType type{TransitionType::instant_cut};
    double progress{1.0};
    std::size_t generation{0};
    bool active{false};
};

class TransitionController final {
public:
    using Clock = std::chrono::steady_clock;
    using TimePoint = Clock::time_point;

    void start(TransitionSpec spec, TimePoint now);
    void cancel() noexcept;
    void complete() noexcept;

    [[nodiscard]] TransitionSample sample(TimePoint now) const noexcept;
    [[nodiscard]] bool active() const noexcept { return active_; }
    [[nodiscard]] std::size_t generation() const noexcept { return generation_; }
    [[nodiscard]] TransitionSpec spec() const noexcept { return spec_; }

private:
    TransitionSpec spec_{};
    TimePoint started_at_{};
    std::size_t generation_{0};
    bool active_{false};
};

}  // namespace shekinah::media
