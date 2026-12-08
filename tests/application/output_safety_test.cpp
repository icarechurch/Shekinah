#include <catch2/catch_test_macros.hpp>

#include "shekinah/application/output_safety.hpp"

TEST_CASE("output safety allows normal operations until locked") {
    shekinah::application::OutputSafetyController safety;
    REQUIRE_FALSE(safety.state().locked);
    REQUIRE(safety.authorize(shekinah::domain::OutputSafetyOperation::blackout));
    REQUIRE(safety.authorize(shekinah::domain::OutputSafetyOperation::clear_screen));
}

TEST_CASE("output safety blocks destructive operations while locked") {
    shekinah::application::OutputSafetyController safety;
    safety.set_locked(true);
    REQUIRE(safety.state().locked);
    const auto result = safety.authorize(
        shekinah::domain::OutputSafetyOperation::blackout);
    REQUIRE_FALSE(result);
    REQUIRE(result.error().code == shekinah::domain::ErrorCode::output_locked);
    REQUIRE(result.error().message == "Output safety lock prevents blackout");
    safety.toggle();
    REQUIRE(safety.authorize(shekinah::domain::OutputSafetyOperation::blackout));
}
