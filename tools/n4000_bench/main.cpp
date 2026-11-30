#include "shekinah/media/memory_diagnostics.hpp"
#include "shekinah/media/render_metrics.hpp"
#include "shekinah/media/transition_effects.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

namespace {

using Clock = std::chrono::steady_clock;

struct Workload {
    const char* id;
    shekinah::media::TransitionType transition;
    int output_count;
    bool moving_background;
    bool rapid_changes;
};

constexpr Workload kWorkloads[] = {
    {"static-lyrics-static-background", shekinah::media::TransitionType::instant_cut, 1, false, false},
    {"animated-lyrics-static-background", shekinah::media::TransitionType::crossfade, 1, false, false},
    {"static-lyrics-moving-video-background", shekinah::media::TransitionType::instant_cut, 1, true, false},
    {"animated-lyrics-moving-video-background", shekinah::media::TransitionType::crossfade, 1, true, false},
    {"rapid-lyrics-fast-video", shekinah::media::TransitionType::slide_left, 1, true, true},
    {"simultaneous-multi-display", shekinah::media::TransitionType::crossfade, 4, true, false},
    {"continuous-playback-stress", shekinah::media::TransitionType::crossfade, 1, true, true},
};

std::string transition_name(shekinah::media::TransitionType type) {
    switch (type) {
    case shekinah::media::TransitionType::instant_cut:
        return "instant_cut";
    case shekinah::media::TransitionType::fade:
        return "fade";
    case shekinah::media::TransitionType::crossfade:
        return "crossfade";
    case shekinah::media::TransitionType::slide_left:
        return "slide_left";
    case shekinah::media::TransitionType::slide_right:
        return "slide_right";
    case shekinah::media::TransitionType::slide_up:
        return "slide_up";
    case shekinah::media::TransitionType::slide_down:
        return "slide_down";
    case shekinah::media::TransitionType::scale_in:
        return "scale_in";
    case shekinah::media::TransitionType::scale_out:
        return "scale_out";
    }
    return "unknown";
}

nlohmann::json run_synthetic_workload(const Workload& workload, int duration_seconds) {
    using namespace shekinah::media;
    const auto frame_count = static_cast<std::size_t>(std::max(1, duration_seconds)) * 30U;
    RenderMetrics metrics;
    TransitionController controller;
    const auto started = Clock::now();
    double transform_accumulator = 0.0;

    for (std::size_t frame = 0; frame < frame_count; ++frame) {
        const auto frame_started = Clock::now();
        const auto now = Clock::now();
        if (workload.rapid_changes && frame % 3 == 0) {
            controller.start(
                TransitionSpec{workload.transition, std::chrono::milliseconds{350}}, now);
        } else if (!workload.rapid_changes && frame % 30 == 0 && frame != 0) {
            controller.start(
                TransitionSpec{workload.transition, std::chrono::milliseconds{350}}, now);
        }

        const auto sample = controller.sample(now);
        const auto frame_transform = transition_frame(
            sample.type,
            sample.progress,
            1280.0,
            720.0);
        transform_accumulator += frame_transform.incoming.opacity +
                                 frame_transform.incoming.translation_x +
                                 static_cast<double>(workload.output_count);
        metrics.record_frame(
            std::chrono::duration<double, std::milli>{Clock::now() - frame_started}.count(),
            false);
        if (sample.active && frame % 30 == 0) {
            metrics.record_transition_latency(
                std::chrono::duration<double, std::milli>{Clock::now() - started}.count());
        }
    }

    const auto snapshot = metrics.snapshot();
    return nlohmann::json{
        {"id", workload.id},
        {"measurement_scope", "synthetic_transition_policy_only"},
        {"status", "not_hardware_validation"},
        {"transition", transition_name(workload.transition)},
        {"output_count", workload.output_count},
        {"moving_background_requested", workload.moving_background},
        {"rapid_changes_requested", workload.rapid_changes},
        {"frame_count", snapshot.frame_count},
        {"dropped_frames", snapshot.dropped_frames},
        {"frame_time_median_ms", snapshot.frame_times.median_ms},
        {"frame_time_p95_ms", snapshot.frame_times.p95_ms},
        {"frame_time_p99_ms", snapshot.frame_times.p99_ms},
        {"frame_time_max_ms", snapshot.frame_times.maximum_ms},
        {"transition_latency_p95_ms", snapshot.transition_latencies.p95_ms},
        {"transform_accumulator", transform_accumulator},
    };
}

void write_summary(const std::filesystem::path& path, const nlohmann::json& report) {
    std::ofstream output{path, std::ios::binary | std::ios::trunc};
    if (!output) {
        return;
    }
    output << "Shekinah transition benchmark summary\n";
    output << "Measurement scope: synthetic transition policy only\n";
    output << "Hardware acceptance: not established\n\n";
    for (const auto& workload : report.at("workloads")) {
        output << workload.at("id").get<std::string>() << ": "
               << "median=" << workload.at("frame_time_median_ms")
               << " ms, p95=" << workload.at("frame_time_p95_ms")
               << " ms, p99=" << workload.at("frame_time_p99_ms") << " ms\n";
    }
}

}  // namespace

int main(int argc, char* argv[]) {
    std::filesystem::path json_path;
    std::filesystem::path summary_path;
    std::filesystem::path video_path;
    int duration_seconds = 1;
    for (int index = 1; index < argc; ++index) {
        const std::string argument{argv[index]};
        if (argument == "--json" && index + 1 < argc) {
            json_path = argv[++index];
        } else if (argument == "--summary" && index + 1 < argc) {
            summary_path = argv[++index];
        } else if (argument == "--video" && index + 1 < argc) {
            video_path = argv[++index];
        } else if (argument == "--duration-seconds" && index + 1 < argc) {
            duration_seconds = std::max(1, std::stoi(argv[++index]));
        } else if (argument == "--help") {
            std::cout << "Usage: shekinah_n4000_bench [--json PATH] [--summary PATH] "
                         "[--video PATH] [--duration-seconds N]\n";
            return 0;
        }
    }

    nlohmann::json workloads = nlohmann::json::array();
    for (const auto& workload : kWorkloads) {
        workloads.push_back(run_synthetic_workload(workload, duration_seconds));
    }
    const auto working_set = shekinah::media::MemoryDiagnostics::working_set_bytes();
    const nlohmann::json report{
        {"schema_version", 2},
        {"measurement_scope", "synthetic_transition_policy_only"},
        {"hardware_acceptance", "not_established"},
        {"duration_seconds", duration_seconds},
        {"video_input", video_path.empty() ? "not_provided" : video_path.string()},
        {"video_input_verified", !video_path.empty() && std::filesystem::is_regular_file(video_path)},
        {"working_set_bytes_after_run", working_set},
        {"cpu_utilization_percent", nullptr},
        {"gpu_utilization_percent", nullptr},
        {"operator_responsiveness", "not_measured"},
        {"workloads", workloads},
    };

    if (!json_path.empty()) {
        std::ofstream output{json_path, std::ios::binary | std::ios::trunc};
        if (!output) {
            std::cerr << "unable to open JSON benchmark output\n";
            return 2;
        }
        output << report.dump(2) << '\n';
    } else {
        std::cout << report.dump(2) << '\n';
    }
    if (!summary_path.empty()) {
        write_summary(summary_path, report);
    }
    return 0;
}
