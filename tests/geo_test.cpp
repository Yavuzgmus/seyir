#include "seyir/geo.hpp"

#include <gtest/gtest.h>

#include <cmath>

using namespace seyir;

namespace {

GeoPoint point_deg(double lat, double lon) { return {deg_to_rad(lat), deg_to_rad(lon)}; }

double bearing_deg(const GeoPoint& from, const GeoPoint& to) {
    return rad_to_deg(initial_bearing(from, to));
}

}  // namespace

TEST(GeoDistance, OneDegreeOfLatitude) {
    EXPECT_NEAR(distance(point_deg(39, 32), point_deg(40, 32)), 111'195.0, 1.0);
}

TEST(GeoDistance, LongitudeShrinksWithLatitude) {
    EXPECT_NEAR(distance(point_deg(0, 0), point_deg(0, 1)), 111'195.0, 1.0);
    // 60 derecede cos(60) = 0.5; büyük daire paralelden biraz kısadır.
    EXPECT_NEAR(distance(point_deg(60, 0), point_deg(60, 1)), 55'597.0, 3.0);
}

TEST(GeoDistance, SymmetricAndZeroForSamePoint) {
    const GeoPoint a = point_deg(39.9, 32.8);
    const GeoPoint b = point_deg(41.0, 29.0);
    EXPECT_DOUBLE_EQ(distance(a, b), distance(b, a));
    EXPECT_EQ(distance(a, a), 0.0);
}

TEST(GeoDistance, AntipodesAndDateLine) {
    EXPECT_NEAR(distance(point_deg(0, 0), point_deg(0, 180)), kPi * kEarthRadiusM, 1.0);
    EXPECT_NEAR(distance(point_deg(0, 179.5), point_deg(0, -179.5)), 111'195.0, 1.0);
}

TEST(GeoBearing, CardinalDirections) {
    const GeoPoint origin = point_deg(0, 0);
    EXPECT_NEAR(bearing_deg(origin, point_deg(1, 0)), 0.0, 1e-9);
    EXPECT_NEAR(bearing_deg(origin, point_deg(0, 1)), 90.0, 1e-9);
    EXPECT_NEAR(bearing_deg(origin, point_deg(-1, 0)), 180.0, 1e-9);
    EXPECT_NEAR(bearing_deg(origin, point_deg(0, -1)), 270.0, 1e-9);
}

TEST(GeoBearing, SamePointIsZero) {
    const GeoPoint a = point_deg(39.9, 32.8);
    EXPECT_EQ(initial_bearing(a, a), 0.0);
}

TEST(GeoDestination, ConsistentWithDistanceAndBearing) {
    const GeoPoint start = point_deg(39.9, 32.8);
    for (int deg = 0; deg < 360; deg += 15) {
        for (const double meters : {10.0, 1'000.0, 250'000.0}) {
            SCOPED_TRACE(testing::Message() << deg << " derece, " << meters << " m");
            const double bearing = deg_to_rad(deg);
            const GeoPoint end = destination(start, bearing, meters);
            EXPECT_NEAR(distance(start, end), meters, 1e-3);
            EXPECT_NEAR(wrap_pi(initial_bearing(start, end) - bearing), 0.0, 1e-6);
        }
    }
}

TEST(GeoDestination, CrossesDateLine) {
    const GeoPoint end = destination(point_deg(0, 179.5), deg_to_rad(90), 111'194.93);
    EXPECT_NEAR(rad_to_deg(end.lon), -179.5, 1e-6);
}

TEST(GeoAngle, WrapPiBoundaries) {
    EXPECT_DOUBLE_EQ(wrap_pi(0.0), 0.0);
    EXPECT_DOUBLE_EQ(wrap_pi(kPi), kPi);
    EXPECT_DOUBLE_EQ(wrap_pi(-kPi), kPi);
    EXPECT_NEAR(rad_to_deg(wrap_pi(deg_to_rad(181))), -179.0, 1e-9);
    EXPECT_NEAR(rad_to_deg(wrap_pi(deg_to_rad(-181))), 179.0, 1e-9);
    // 350 dereceden 10 dereceye en kısa dönüş +20 derecedir.
    EXPECT_NEAR(rad_to_deg(wrap_pi(deg_to_rad(10 - 350))), 20.0, 1e-9);
    EXPECT_NEAR(rad_to_deg(wrap_pi(deg_to_rad(725))), 5.0, 1e-9);
}

TEST(GeoAngle, WrapTwoPiBoundaries) {
    EXPECT_DOUBLE_EQ(wrap_two_pi(0.0), 0.0);
    EXPECT_DOUBLE_EQ(wrap_two_pi(2.0 * kPi), 0.0);
    EXPECT_NEAR(rad_to_deg(wrap_two_pi(deg_to_rad(-90))), 270.0, 1e-9);
    EXPECT_NEAR(rad_to_deg(wrap_two_pi(deg_to_rad(725))), 5.0, 1e-9);
    EXPECT_LT(wrap_two_pi(-1e-20), 2.0 * kPi);
}
