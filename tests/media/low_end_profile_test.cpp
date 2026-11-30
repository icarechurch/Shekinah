#include <catch2/catch_test_macros.hpp>

#include "shekinah/media/low_end_profile.hpp"
#include "shekinah/media/transition.hpp"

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
