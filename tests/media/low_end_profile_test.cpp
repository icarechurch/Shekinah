#include <catch2/catch_test_macros.hpp>

#include "shekinah/media/low_end_profile.hpp"
#include "shekinah/media/performance_profile.hpp"
#include "shekinah/media/render_metrics.hpp"
#include "shekinah/media/video_playback.hpp"
#include "shekinah/media/transition.hpp"
#include "shekinah/media/transition_effects.hpp"

#include <chrono>

using namespace shekinah::domain;
using namespace shekinah::media;

TEST_CASE("N4000 profile rejects nonaccelerated video before output changes") {
    LowEndCompatibilityProfile profile;
    const auto result = profile.preflight(VideoInfo{1920, 1080, 30, false});

    REQUIRE_FALSE(result);
    REQUIRE(result.error().code == ErrorCode::unsupported_media);
}

TEST_CASE("N4000 profile accepts one accelerated 1080p30 video") {
    LowEndCompatibilityProfile profile;
    REQUIRE(profile.preflight(VideoInfo{1920, 1080, 30, true}));
}

TEST_CASE("N4000 profile rejects video above its resolution or frame-rate ceiling") {
    LowEndCompatibilityProfile profile;
    REQUIRE_FALSE(profile.preflight(VideoInfo{2560, 1440, 30, true}));
    REQUIRE_FALSE(profile.preflight(VideoInfo{1920, 1080, 60, true}));
}

TEST_CASE("transition controller reports deterministic progress and duration") {
    TransitionController controller;
    const auto start = TransitionController::TimePoint{};
    controller.start(TransitionSpec{TransitionType::fade, std::chrono::milliseconds{400}}, start);

    REQUIRE(controller.sample(start).progress == 0.0);
    REQUIRE(controller.sample(start + std::chrono::milliseconds{100}).progress == 0.25);
    REQUIRE(controller.sample(start + std::chrono::milliseconds{400}).progress == 1.0);
    REQUIRE_FALSE(controller.sample(start + std::chrono::milliseconds{401}).active);
}

TEST_CASE("instant cuts and zero duration transitions do not enter an active state") {
    TransitionController controller;
    const auto now = TransitionController::TimePoint{};

    controller.start(TransitionSpec{TransitionType::instant_cut, std::chrono::milliseconds{500}}, now);
    REQUIRE_FALSE(controller.active());
    REQUIRE(controller.sample(now).progress == 1.0);

    controller.start(TransitionSpec{TransitionType::fade, std::chrono::milliseconds{0}}, now);
    REQUIRE_FALSE(controller.active());
}

TEST_CASE("starting a new transition supersedes the previous generation") {
    TransitionController controller;
    const auto first = TransitionController::TimePoint{};
    controller.start(TransitionSpec{TransitionType::slide_left, std::chrono::milliseconds{1000}}, first);
    const auto first_generation = controller.generation();

    const auto second = first + std::chrono::milliseconds{250};
    controller.start(TransitionSpec{TransitionType::scale_in, std::chrono::milliseconds{200}}, second);

    REQUIRE(controller.generation() == first_generation + 1);
    REQUIRE(controller.sample(second).type == TransitionType::scale_in);
    REQUIRE(controller.sample(second).progress == 0.0);
}

TEST_CASE("transition cancellation stops animation without changing generation") {
    TransitionController controller;
    const auto start = TransitionController::TimePoint{};
    controller.start(TransitionSpec{TransitionType::crossfade, std::chrono::milliseconds{500}}, start);
    const auto generation = controller.generation();

    controller.cancel();

    REQUIRE_FALSE(controller.active());
    REQUIRE(controller.generation() == generation);
    REQUIRE_FALSE(controller.sample(start + std::chrono::milliseconds{50}).active);
}

TEST_CASE("slide transitions move the incoming layer from the requested edge") {
    const auto frame = transition_frame(TransitionType::slide_left, 0.0, 1280.0, 720.0);

    REQUIRE(frame.outgoing.translation_x == 0.0);
    REQUIRE(frame.incoming.translation_x == 1280.0);
    REQUIRE(frame.incoming.translation_y == 0.0);

    const auto complete = transition_frame(TransitionType::slide_left, 1.0, 1280.0, 720.0);
    REQUIRE(complete.outgoing.translation_x == -1280.0);
    REQUIRE(complete.incoming.translation_x == 0.0);
}

TEST_CASE("crossfade preserves total opacity while fade exposes a black midpoint") {
    const auto crossfade = transition_frame(TransitionType::crossfade, 0.5, 1280.0, 720.0);
    REQUIRE(crossfade.outgoing.opacity == 0.5);
    REQUIRE(crossfade.incoming.opacity == 0.5);

    const auto fade = transition_frame(TransitionType::fade, 0.5, 1280.0, 720.0);
    REQUIRE(fade.outgoing.opacity == 0.0);
    REQUIRE(fade.incoming.opacity == 0.0);
}

TEST_CASE("scale transitions keep transforms bounded and end on the incoming layer") {
    const auto initial = transition_frame(TransitionType::scale_in, 0.0, 1280.0, 720.0);
    REQUIRE(initial.incoming.scale == 0.8);
    REQUIRE(initial.incoming.opacity == 0.0);

    const auto complete = transition_frame(TransitionType::scale_in, 1.0, 1280.0, 720.0);
    REQUIRE(complete.incoming.scale == 1.0);
    REQUIRE(complete.incoming.opacity == 1.0);
}

TEST_CASE("low-resource performance mode keeps explicit bounded settings") {
    const auto profile = PerformanceProfile::low_resource_profile();

    REQUIRE(profile.mode == PerformanceMode::low_resource);
    REQUIRE(profile.operator_preview_width == 640);
    REQUIRE(profile.operator_preview_height == 360);
    REQUIRE(profile.video_width == 1280);
    REQUIRE(profile.video_height == 720);
    REQUIRE(profile.transition_cache_bytes == 16ULL * 1024ULL * 1024ULL);
    REQUIRE(profile.frame_interval() == std::chrono::milliseconds{41});
}

TEST_CASE("frame-rate limits are clamped instead of producing an invalid timer") {
    auto profile = PerformanceProfile::balanced_profile();
    profile.set_target_frame_rate(0);
    REQUIRE(profile.target_frame_rate == 1);
    REQUIRE(profile.frame_interval() == std::chrono::milliseconds{1000});

    profile.set_target_frame_rate(120);
    REQUIRE(profile.target_frame_rate == 60);
    REQUIRE(profile.frame_interval() == std::chrono::milliseconds{16});
}

TEST_CASE("render metrics retain bounded samples and report tail latency") {
    RenderMetrics metrics{3};
    metrics.record_frame(10.0, false);
    metrics.record_frame(20.0, false);
    metrics.record_frame(30.0, true);
    metrics.record_frame(40.0, false);
    metrics.record_transition_latency(12.0);
    metrics.record_input_latency(4.0);
    metrics.record_system_sample(18.0, -1.0, 1234, 5678);

    const auto snapshot = metrics.snapshot();
    REQUIRE(snapshot.frame_count == 4);
    REQUIRE(snapshot.dropped_frames == 1);
    REQUIRE(snapshot.frame_times.sample_count == 3);
    REQUIRE(snapshot.frame_times.median_ms == 30.0);
    REQUIRE(snapshot.frame_times.p95_ms == 40.0);
    REQUIRE(snapshot.frame_times.p99_ms == 40.0);
    REQUIRE(snapshot.transition_latencies.p95_ms == 12.0);
    REQUIRE(snapshot.input_latencies.median_ms == 4.0);
    REQUIRE(snapshot.cpu_utilization_percent == 18.0);
    REQUIRE(snapshot.working_set_bytes == 1234);
    REQUIRE(snapshot.private_bytes == 5678);
}

TEST_CASE("video decode policy prefers hardware and falls back to software") {
    const auto hardware = choose_video_decode_path(VideoDecodePolicy{}, true);
    REQUIRE(hardware.has_value());
    REQUIRE(*hardware == VideoDecodePath::hardware_accelerated);

    const auto fallback = choose_video_decode_path(VideoDecodePolicy{}, false);
    REQUIRE(fallback.has_value());
    REQUIRE(*fallback == VideoDecodePath::software_fallback);

    const auto rejected = choose_video_decode_path(VideoDecodePolicy{true, false}, false);
    REQUIRE_FALSE(rejected.has_value());
}

TEST_CASE("video playback state transitions remain nonblocking and explicit") {
    VideoPlaybackStateMachine state;
    REQUIRE(state.state() == VideoPlaybackState::empty);

    state.request_load();
    REQUIRE(state.state() == VideoPlaybackState::loading);
    state.report_playing();
    state.request_pause();
    REQUIRE(state.state() == VideoPlaybackState::paused);
    state.request_play();
    REQUIRE(state.state() == VideoPlaybackState::playing);
    state.report_error();
    REQUIRE(state.state() == VideoPlaybackState::error);
    state.clear();
    REQUIRE(state.state() == VideoPlaybackState::empty);
}
