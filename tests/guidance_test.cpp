#include "seyir/guidance.hpp"

#include <gtest/gtest.h>

#include <stdexcept>

using namespace seyir;

namespace {

const GeoPoint kStart{deg_to_rad(39.9), deg_to_rad(32.8)};

GeoPoint offset(const GeoPoint& from, double bearing_deg, double meters) {
    return destination(from, deg_to_rad(bearing_deg), meters);
}

// Önce 1000 m kuzey, sonra 1000 m doğu.
Mission l_shaped() {
    const GeoPoint corner = offset(kStart, 0, 1000);
    return {{"A", kStart, 100.0}, {"B", corner, 200.0}, {"C", offset(corner, 90, 1000), 200.0}};
}

double degrees_between(double a, double b) { return rad_to_deg(wrap_pi(a - b)); }

}  // namespace

TEST(Guidance, CrossTrackIsPositiveOnTheRight) {
    Guidance guidance(l_shaped(), {});
    const GeoPoint middle = offset(kStart, 0, 500);
    EXPECT_NEAR(guidance.update(offset(middle, 90, 40)).cross_track_m, 40.0, 0.01);
    EXPECT_NEAR(guidance.update(offset(middle, 270, 40)).cross_track_m, -40.0, 0.01);
}

TEST(Guidance, DesiredCourseEqualsLegCourseOnTheLine) {
    Guidance guidance(l_shaped(), {});
    for (const double along : {0.0, 100.0, 499.0, 501.0, 900.0}) {
        const GuidanceOutput output = guidance.update(offset(kStart, 0, along));
        EXPECT_NEAR(output.cross_track_m, 0.0, 1e-3);
        EXPECT_NEAR(degrees_between(output.desired_course, 0.0), 0.0, 0.01) << along;
    }
}

TEST(Guidance, SteersBackTowardsTheLine) {
    Guidance guidance(l_shaped(), {60.0, 30.0});
    const GeoPoint middle = offset(kStart, 0, 500);
    // Sapma ileri bakış mesafesine eşitse düzeltme 45 derecedir.
    EXPECT_NEAR(degrees_between(guidance.update(offset(middle, 90, 60)).desired_course, 0.0),
                -45.0, 0.05);
    EXPECT_NEAR(degrees_between(guidance.update(offset(middle, 270, 60)).desired_course, 0.0),
                45.0, 0.05);
}

TEST(Guidance, FollowsGreatCircleOnLongLegs) {
    const GeoPoint to{deg_to_rad(45), deg_to_rad(60)};
    Guidance guidance({{"A", kStart, 0.0}, {"B", to, 0.0}}, {});
    const double length = distance(kStart, to);
    const GeoPoint near_end = destination(kStart, initial_bearing(kStart, to), 0.9 * length);
    const GuidanceOutput output = guidance.update(near_end);
    EXPECT_NEAR(output.cross_track_m, 0.0, 0.01);
    EXPECT_NEAR(degrees_between(output.desired_course, initial_bearing(near_end, to)), 0.0,
                1e-4);
}

TEST(Guidance, CaptureRadiusSwitchesLeg) {
    Guidance guidance(l_shaped(), {60.0, 30.0});
    EXPECT_EQ(guidance.update(offset(kStart, 0, 969)).active_waypoint, 1u);
    const GuidanceOutput output = guidance.update(offset(kStart, 0, 971));
    EXPECT_EQ(output.active_waypoint, 2u);
    EXPECT_FALSE(output.finished);
}

TEST(Guidance, PerpendicularLineSwitchesLegWhenWaypointIsMissed) {
    Guidance guidance(l_shaped(), {60.0, 30.0});
    // Waypoint'in 200 m solunda: yarıçapın dışında.
    const GeoPoint corner = offset(kStart, 0, 1000);
    const GeoPoint left = offset(corner, 270, 200);
    EXPECT_EQ(guidance.update(offset(left, 180, 5)).active_waypoint, 1u);
    EXPECT_EQ(guidance.update(offset(left, 0, 5)).active_waypoint, 2u);
}

TEST(Guidance, DoesNotReturnToPreviousLeg) {
    Guidance guidance(l_shaped(), {});
    guidance.update(offset(kStart, 0, 990));
    EXPECT_EQ(guidance.update(kStart).active_waypoint, 2u);
}

TEST(Guidance, ReportsFinishAfterLastWaypoint) {
    const Mission mission = l_shaped();
    Guidance guidance(mission, {});
    EXPECT_FALSE(guidance.update(offset(kStart, 0, 990)).finished);
    EXPECT_TRUE(guidance.update(mission.back().position).finished);
    EXPECT_TRUE(guidance.update(kStart).finished);
}

TEST(Guidance, AltitudeIsInterpolatedAlongTheLeg) {
    Guidance guidance(l_shaped(), {});
    EXPECT_NEAR(guidance.update(kStart).target_altitude_m, 100.0, 1e-6);
    EXPECT_NEAR(guidance.update(offset(kStart, 0, 250)).target_altitude_m, 125.0, 0.01);
    EXPECT_NEAR(guidance.update(offset(kStart, 180, 250)).target_altitude_m, 100.0, 1e-6);
}

TEST(Guidance, RejectsInvalidInput) {
    EXPECT_THROW(Guidance({{"A", kStart, 0.0}}, {}), std::invalid_argument);
    EXPECT_THROW(Guidance(l_shaped(), {0.0, 30.0}), std::invalid_argument);
    EXPECT_THROW(Guidance(l_shaped(), {60.0, -1.0}), std::invalid_argument);
}
