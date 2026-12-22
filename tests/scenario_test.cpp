// Uçtan uca senaryolar: örnek görevler varsayılan ayarlarla uçurulur.
#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <string>
#include <vector>

#include "seyir/simulator.hpp"

using namespace seyir;

namespace {

Mission example(const std::string& name) {
    return load_mission(std::filesystem::u8path(SEYIR_EXAMPLES_DIR) / name);
}

SimulationResult fly(const Mission& mission, double wind_speed, double wind_from_deg,
                     double airspeed = 20.0) {
    SimulationConfig config;
    config.limits.airspeed = airspeed;
    config.wind = {wind_speed, deg_to_rad(wind_from_deg)};
    return simulate(mission, config);
}

// Bacağın son yarısındaki en büyük mutlak sapma: araç rotaya oturmuş olmalıdır.
double settled_cross_track(const SimulationResult& result, std::size_t waypoint) {
    std::vector<double> leg;
    for (const TelemetrySample& sample : result.telemetry) {
        if (sample.active_waypoint == waypoint) {
            leg.push_back(std::abs(sample.cross_track_m));
        }
    }
    if (leg.empty()) {
        ADD_FAILURE() << "bacak uçulmadı: " << waypoint;
        return 0.0;
    }
    return *std::max_element(leg.begin() + static_cast<std::ptrdiff_t>(leg.size() / 2),
                             leg.end());
}

}  // namespace

TEST(Scenario, NoWind) {
    const Mission mission = example("gorev.csv");
    const SimulationResult result = fly(mission, 0.0, 0.0);
    ASSERT_EQ(result.status, SimulationStatus::completed);
    for (std::size_t waypoint = 1; waypoint < mission.size(); ++waypoint) {
        EXPECT_LT(settled_cross_track(result, waypoint), 1.0) << waypoint;
    }
}

TEST(Scenario, CrosswindOnStraightLeg) {
    for (const double from : {90.0, 270.0}) {
        const SimulationResult result = fly(example("duz-bacak.csv"), 5.0, from);
        ASSERT_EQ(result.status, SimulationStatus::completed);
        EXPECT_LT(settled_cross_track(result, 1), 5.0) << from;
    }
}

TEST(Scenario, SharpTurns) {
    const Mission mission = example("keskin-donus.csv");
    for (const double wind : {0.0, 5.0}) {
        const SimulationResult result = fly(mission, wind, 270.0);
        ASSERT_EQ(result.status, SimulationStatus::completed);
        for (std::size_t waypoint = 1; waypoint < mission.size(); ++waypoint) {
            EXPECT_LT(settled_cross_track(result, waypoint), 5.0) << wind << " " << waypoint;
        }
    }
}

// Rota takibi yalnızca varsayılan hızda değil, farklı hızlarda da oturmalı.
TEST(Scenario, SettlesAtDifferentAirspeeds) {
    for (const double airspeed : {12.0, 20.0, 35.0, 60.0}) {
        const GeoPoint start{deg_to_rad(39.9), deg_to_rad(32.8)};
        const GeoPoint corner = destination(start, 0.0, 150.0 * airspeed);
        const Mission mission{
            {"A", start, 100.0},
            {"B", corner, 100.0},
            {"C", destination(corner, deg_to_rad(90.0), 150.0 * airspeed), 100.0}};
        for (const double from : {0.0, 90.0, 180.0, 270.0}) {
            const SimulationResult result = fly(mission, 0.25 * airspeed, from, airspeed);
            ASSERT_EQ(result.status, SimulationStatus::completed);
            EXPECT_LT(settled_cross_track(result, 2), 5.0)
                << airspeed << " m/s, rüzgâr " << from;
        }
    }
}
