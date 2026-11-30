#pragma once

#include <cstddef>
#include <vector>

namespace shekinah::media {

struct TimingSummary {
    std::size_t sample_count{0};
    double median_ms{0.0};
    double p95_ms{0.0};
    double p99_ms{0.0};
    double maximum_ms{0.0};
};

struct RenderMetricsSnapshot {
    TimingSummary frame_times;
    TimingSummary transition_latencies;
    TimingSummary input_latencies;
    std::size_t frame_count{0};
    std::size_t dropped_frames{0};
    double cpu_utilization_percent{0.0};
    double gpu_utilization_percent{-1.0};
    std::size_t working_set_bytes{0};
    std::size_t private_bytes{0};
};

class RenderMetrics final {
public:
    explicit RenderMetrics(std::size_t sample_capacity = 4096);

    void record_frame(double frame_time_ms, bool dropped) noexcept;
    void record_transition_latency(double latency_ms) noexcept;
    void record_input_latency(double latency_ms) noexcept;
    void record_system_sample(double cpu_percent,
                              double gpu_percent,
                              std::size_t working_set_bytes,
                              std::size_t private_bytes) noexcept;
    [[nodiscard]] RenderMetricsSnapshot snapshot() const;
    void reset() noexcept;

private:
    class SampleRing {
    public:
        explicit SampleRing(std::size_t capacity);
        void record(double value) noexcept;
        [[nodiscard]] TimingSummary summary() const;
        void clear() noexcept;

    private:
        std::vector<double> values_;
        std::size_t next_{0};
        bool full_{false};
    };

    SampleRing frame_times_;
    SampleRing transition_latencies_;
    SampleRing input_latencies_;
    std::size_t frame_count_{0};
    std::size_t dropped_frames_{0};
    double cpu_utilization_percent_{0.0};
    double gpu_utilization_percent_{-1.0};
    std::size_t working_set_bytes_{0};
    std::size_t private_bytes_{0};
};

}  // namespace shekinah::media
