#include "seyir/simulator.hpp"

#include <gtest/gtest.h>

#include <cmath>
#include <limits>
#include <stdexcept>
#include <string>

using namespace seyir;

namespace {

Mission example() {
    return load_mission(std::filesystem::u8path(SEYIR_EXAMPLES_DIR) / "gorev.csv");
}

Mission straight_north(double meters) {
    const GeoPoint start{deg_to_rad(39.9), deg_to_rad(32.8)};
    return {{"A", start, 100.0}, {"B", destination(start, 0.0, meters), 130.0}};
}

double route_length(const Mission& mission) {
    double total = 0.0;
    for (std::size_t i = 1; i < mission.size(); ++i) {
        total += distance(mission[i - 1].position, mission[i].position);
    }
    return total;
}

}  // namespace

TEST(Simulator, CompletesExampleWithoutWind) {
    const Mission mission = example();
    const SimulationConfig config;
    const SimulationResult result = simulate(mission, config);
    ASSERT_EQ(result.status, SimulationStatus::completed);
    const TelemetrySample& last = result.telemetry.back();
    EXPECT_EQ(last.active_waypoint, mission.size() - 1);
    EXPECT_LE(distance(last.vehicle.position, mission.back().position),
              config.capture_radius_m);
    EXPECT_NEAR(last.vehicle.altitude_m, mission.back().altitude_m, 2.0);
    const double ideal_s = route_length(mission) / config.limits.airspeed;
    EXPECT_NEAR(last.time_s, ideal_s, 0.1 * ideal_s);
}

TEST(Simulator, StaysWithinLimitsAndVisitsWaypointsInOrder) {
    const SimulationConfig config;
    const SimulationResult result = simulate(example(), config);
    for (std::size_t i = 1; i < result.telemetry.size(); ++i) {
        const TelemetrySample& previous = result.telemetry[i - 1];
        const TelemetrySample& sample = result.telemetry[i];
        ASSERT_LE(std::abs(sample.vehicle.bank), config.limits.max_bank);
        ASSERT_LE(std::abs(sample.vehicle.altitude_m - previous.vehicle.altitude_m),
                  config.limits.max_climb_rate * config.time_step_s + 1e-9);
        ASSERT_GE(sample.active_waypoint, previous.active_waypoint);
        ASSERT_LE(sample.active_waypoint, previous.active_waypoint + 1);
        ASSERT_NEAR(sample.time_s, static_cast<double>(i) * config.time_step_s, 1e-9);
    }
}

TEST(Simulator, ReturnsToTheLineInCrosswind) {
    SimulationConfig config;
    config.wind = {5.0, deg_to_rad(270)};
    const SimulationResult result = simulate(straight_north(3000), config);
    ASSERT_EQ(result.status, SimulationStatus::completed);
    const TelemetrySample& last = result.telemetry.back();
    EXPECT_LT(std::abs(last.cross_track_m), 5.0);
    // Batı rüzgârında rotada kalmak için burun batıya dönük olmalı: asin(5/20).
    EXPECT_NEAR(wrap_pi(last.vehicle.heading), -std::asin(5.0 / 20.0), 0.02);
    EXPECT_NEAR(wrap_pi(last.course), 0.0, 0.02);
    EXPECT_NEAR(last.ground_speed, std::sqrt(20.0 * 20.0 - 5.0 * 5.0), 0.1);
}

TEST(Simulator, IsDeterministic) {
    SimulationConfig config;
    config.wind = {4.0, 1.0};
    const SimulationResult a = simulate(example(), config);
    const SimulationResult b = simulate(example(), config);
    ASSERT_EQ(a.telemetry.size(), b.telemetry.size());
    for (std::size_t i = 0; i < a.telemetry.size(); ++i) {
        const TelemetrySample& x = a.telemetry[i];
        const TelemetrySample& y = b.telemetry[i];
        ASSERT_EQ(x.time_s, y.time_s);
        ASSERT_EQ(x.vehicle.position.lat, y.vehicle.position.lat);
        ASSERT_EQ(x.vehicle.position.lon, y.vehicle.position.lon);
        ASSERT_EQ(x.vehicle.altitude_m, y.vehicle.altitude_m);
        ASSERT_EQ(x.vehicle.heading, y.vehicle.heading);
        ASSERT_EQ(x.vehicle.bank, y.vehicle.bank);
        ASSERT_EQ(x.course, y.course);
        ASSERT_EQ(x.ground_speed, y.ground_speed);
        ASSERT_EQ(x.cross_track_m, y.cross_track_m);
        ASSERT_EQ(x.active_waypoint, y.active_waypoint);
    }
}

TEST(Simulator, StopsAtTimeLimit) {
    SimulationConfig config;
    config.max_time_s = 10.0;
    const SimulationResult result = simulate(example(), config);
    EXPECT_EQ(result.status, SimulationStatus::timed_out);
    EXPECT_NEAR(result.telemetry.back().time_s, 10.0, config.time_step_s + 1e-9);
    EXPECT_LE(result.telemetry.back().time_s, 10.0);
}

TEST(Simulator, CompletesWhenWaypointsAreTighterThanTurnRadius) {
    const GeoPoint start{deg_to_rad(39.9), deg_to_rad(32.8)};
    Mission mission{{"0", start, 100.0}};
    for (int i = 1; i <= 8; ++i) {
        const double bearing = deg_to_rad(i % 2 == 0 ? 180.0 : 45.0);
        mission.push_back({std::to_string(i),
                           destination(mission.back().position, bearing, 40.0), 100.0});
    }
    SimulationConfig config;
    config.capture_radius_m = 5.0;
    EXPECT_EQ(simulate(mission, config).status, SimulationStatus::completed);
}

TEST(Simulator, RejectsInvalidConfig) {
    const auto rejects = [](auto change) {
        SimulationConfig config;
        change(config);
        EXPECT_THROW(simulate(straight_north(1000), config), std::invalid_argument);
    };
    rejects([](SimulationConfig& c) { c.wind.speed = c.limits.airspeed; });
    rejects([](SimulationConfig& c) { c.wind.speed = c.limits.airspeed + 1.0; });
    rejects([](SimulationConfig& c) { c.time_step_s = 0.0; });
    rejects([](SimulationConfig& c) { c.time_step_s = 1e-9; });
    rejects([](SimulationConfig& c) { c.max_time_s = -1.0; });
    rejects([](SimulationConfig& c) {
        c.max_time_s = std::numeric_limits<double>::infinity();
    });
    rejects([](SimulationConfig& c) { c.altitude_gain = -1.0; });
    rejects([](SimulationConfig& c) { c.lookahead_time_s = 0.0; });
    EXPECT_THROW(simulate({}, {}), std::invalid_argument);
}
