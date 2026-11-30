#include "shekinah/media/render_metrics.hpp"

#include <algorithm>
#include <cmath>

namespace shekinah::media {

RenderMetrics::SampleRing::SampleRing(std::size_t capacity) {
    values_.reserve(capacity);
}

void RenderMetrics::SampleRing::record(double value) noexcept {
    if (!std::isfinite(value) || value < 0.0 || values_.capacity() == 0) {
        return;
    }
    if (full_) {
        values_[next_] = value;
        next_ = (next_ + 1) % values_.capacity();
        return;
    }
    values_.push_back(value);
    if (values_.size() == values_.capacity()) {
        full_ = true;
        next_ = 0;
    }
}

TimingSummary RenderMetrics::SampleRing::summary() const {
    if (values_.empty()) {
        return {};
    }
    auto sorted = values_;
    std::sort(sorted.begin(), sorted.end());
    const auto percentile = [&sorted](double fraction) {
        const auto index = static_cast<std::size_t>(
            std::ceil(fraction * static_cast<double>(sorted.size())));
        return sorted[std::min(sorted.size() - 1, index == 0 ? 0U : index - 1)];
    };
    return TimingSummary{
        sorted.size(),
        percentile(0.50),
        percentile(0.95),
        percentile(0.99),
        sorted.back(),
    };
}

void RenderMetrics::SampleRing::clear() noexcept {
    values_.clear();
    next_ = 0;
    full_ = false;
}

RenderMetrics::RenderMetrics(std::size_t sample_capacity)
    : frame_times_(sample_capacity),
      transition_latencies_(sample_capacity),
      input_latencies_(sample_capacity) {}

void RenderMetrics::record_frame(double frame_time_ms, bool dropped) noexcept {
    ++frame_count_;
    if (dropped) {
        ++dropped_frames_;
    }
    frame_times_.record(frame_time_ms);
}

void RenderMetrics::record_transition_latency(double latency_ms) noexcept {
    transition_latencies_.record(latency_ms);
}

void RenderMetrics::record_input_latency(double latency_ms) noexcept {
    input_latencies_.record(latency_ms);
}

void RenderMetrics::record_system_sample(double cpu_percent,
                                         double gpu_percent,
                                         std::size_t working_set_bytes,
                                         std::size_t private_bytes) noexcept {
    cpu_utilization_percent_ = cpu_percent;
    gpu_utilization_percent_ = gpu_percent;
    working_set_bytes_ = working_set_bytes;
    private_bytes_ = private_bytes;
}

RenderMetricsSnapshot RenderMetrics::snapshot() const {
    return RenderMetricsSnapshot{
        frame_times_.summary(),
        transition_latencies_.summary(),
        input_latencies_.summary(),
        frame_count_,
        dropped_frames_,
        cpu_utilization_percent_,
        gpu_utilization_percent_,
        working_set_bytes_,
        private_bytes_,
    };
}

void RenderMetrics::reset() noexcept {
    frame_times_.clear();
    transition_latencies_.clear();
    input_latencies_.clear();
    frame_count_ = 0;
    dropped_frames_ = 0;
    cpu_utilization_percent_ = 0.0;
    gpu_utilization_percent_ = -1.0;
    working_set_bytes_ = 0;
    private_bytes_ = 0;
}

}  // namespace shekinah::media
