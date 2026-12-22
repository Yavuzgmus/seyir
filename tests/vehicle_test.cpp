#include "seyir/vehicle.hpp"

#include <gtest/gtest.h>

#include <cmath>
#include <limits>
#include <stdexcept>

using namespace seyir;

namespace {

constexpr double kDt = 0.05;

VehicleState start_heading(double heading_deg) {
    return {{deg_to_rad(39.9), deg_to_rad(32.8)}, 100.0, deg_to_rad(heading_deg), 0.0};
}

void fly(Vehicle& vehicle, double bank, double climb, int steps) {
    for (int i = 0; i < steps; ++i) {
        vehicle.step(bank, climb, kDt);
    }
}

}  // namespace

TEST(Vehicle, StraightFlightCoversSpeedTimesTime) {
    const VehicleState start = start_heading(90);
    Vehicle vehicle({}, {}, start);
    fly(vehicle, 0.0, 0.0, 1200);  // 60 s
    EXPECT_NEAR(distance(start.position, vehicle.state().position), 1200.0, 0.01);
    EXPECT_NEAR(rad_to_deg(initial_bearing(start.position, vehicle.state().position)), 90.0,
                0.01);
    EXPECT_DOUBLE_EQ(vehicle.state().altitude_m, 100.0);
}

TEST(Vehicle, TurnRadiusMatchesFormula) {
    const VehicleLimits limits;
    const double bank = deg_to_rad(30.0);
    const double radius = limits.airspeed * limits.airspeed / (kGravity * std::tan(bank));
    const double half_turn_s = kPi * radius / limits.airspeed;
    const int steps = static_cast<int>(std::lround(half_turn_s / kDt));
    for (const double sign : {1.0, -1.0}) {
        const VehicleState start = start_heading(0);
        Vehicle vehicle(limits, {}, start);
        fly(vehicle, sign * bank, 0.0, steps);
        // Yarım tur sonunda başlangıca uzaklık çap kadardır.
        EXPECT_NEAR(distance(start.position, vehicle.state().position), 2.0 * radius,
                    0.01 * 2.0 * radius);
        // Pozitif yatış sağa (doğuya) döndürür.
        EXPECT_GT(sign * (vehicle.state().position.lon - start.position.lon), 0.0);
    }
}

TEST(Vehicle, CrosswindDriftMatchesVectorSum) {
    const VehicleState start = start_heading(0);
    Vehicle vehicle({}, {5.0, deg_to_rad(270)}, start);  // batıdan esiyor, doğuya iter
    const GroundVelocity velocity = vehicle.ground_velocity();
    EXPECT_NEAR(velocity.north, 20.0, 1e-9);
    EXPECT_NEAR(velocity.east, 5.0, 1e-9);
    fly(vehicle, 0.0, 0.0, 200);  // 10 s
    EXPECT_NEAR(distance(start.position, vehicle.state().position),
                10.0 * std::hypot(20.0, 5.0), 0.01);
    EXPECT_NEAR(initial_bearing(start.position, vehicle.state().position),
                std::atan2(5.0, 20.0), 1e-4);
    EXPECT_DOUBLE_EQ(vehicle.state().heading, 0.0);
}

TEST(Vehicle, HeadwindAndTailwindChangeGroundSpeed) {
    EXPECT_NEAR(Vehicle({}, {5.0, 0.0}, start_heading(0)).ground_velocity().speed(), 15.0,
                1e-9);
    EXPECT_NEAR(Vehicle({}, {5.0, kPi}, start_heading(0)).ground_velocity().speed(), 25.0,
                1e-9);
}

TEST(Vehicle, CommandsAreClamped) {
    const VehicleLimits limits;
    Vehicle vehicle(limits, {}, start_heading(0));
    vehicle.step(10.0, 100.0, 1.0);
    EXPECT_DOUBLE_EQ(vehicle.state().bank, limits.max_bank);
    EXPECT_DOUBLE_EQ(vehicle.state().altitude_m, 100.0 + limits.max_climb_rate);
    EXPECT_NEAR(vehicle.state().heading,
                kGravity * std::tan(limits.max_bank) / limits.airspeed, 1e-12);
    vehicle.step(-10.0, -100.0, 1.0);
    EXPECT_DOUBLE_EQ(vehicle.state().bank, -limits.max_bank);
    EXPECT_DOUBLE_EQ(vehicle.state().altitude_m, 100.0);
}

TEST(Vehicle, HeadingStaysInRange) {
    Vehicle vehicle({}, {}, start_heading(1));
    vehicle.step(-0.5, 0.0, 1.0);
    EXPECT_GT(vehicle.state().heading, kPi);
    EXPECT_LT(vehicle.state().heading, 2.0 * kPi);
}

TEST(Vehicle, RejectsInvalidInput) {
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const VehicleState start = start_heading(0);
    VehicleState bad_start = start;
    bad_start.altitude_m = nan;
    EXPECT_THROW(Vehicle({0.0, 0.5, 3.0}, {}, start), std::invalid_argument);
    EXPECT_THROW(Vehicle({20.0, kPi / 2.0, 3.0}, {}, start), std::invalid_argument);
    EXPECT_THROW(Vehicle({20.0, nan, 3.0}, {}, start), std::invalid_argument);
    EXPECT_THROW(Vehicle({20.0, 0.5, -1.0}, {}, start), std::invalid_argument);
    EXPECT_THROW(Vehicle({}, {20.0, 0.0}, start), std::invalid_argument);
    EXPECT_THROW(Vehicle({}, {-1.0, 0.0}, start), std::invalid_argument);
    EXPECT_THROW(Vehicle({}, {}, bad_start), std::invalid_argument);
    Vehicle vehicle({}, {}, start);
    EXPECT_THROW(vehicle.step(0.0, 0.0, 0.0), std::invalid_argument);
    EXPECT_THROW(vehicle.step(nan, 0.0, 0.1), std::invalid_argument);
}
