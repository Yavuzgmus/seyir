#include "seyir/output.hpp"

#include <gtest/gtest.h>

#include <sstream>
#include <string>

using namespace seyir;

namespace {

TelemetrySample sample(double time_s, double lat_deg, double cross_track_m) {
    TelemetrySample result;
    result.time_s = time_s;
    result.vehicle.position = {deg_to_rad(lat_deg), deg_to_rad(32.8)};
    result.vehicle.altitude_m = 100.0;
    result.vehicle.heading = deg_to_rad(359.9999);
    result.vehicle.bank = deg_to_rad(-12.5);
    result.course = deg_to_rad(90.0);
    result.ground_speed = 20.0;
    result.cross_track_m = cross_track_m;
    result.active_waypoint = 1;
    return result;
}

SimulationResult two_samples() {
    return {SimulationStatus::completed, {sample(0.0, 39.0, -1e-9), sample(0.05, 40.0, -3.0)}};
}

Mission mission_named(const std::string& name) {
    return {{name, {deg_to_rad(39.0), deg_to_rad(32.8)}, 100.0},
            {"B", {deg_to_rad(40.0), deg_to_rad(32.8)}, 120.0}};
}

std::string kml(const Mission& mission) {
    std::ostringstream out;
    write_kml(out, mission, two_samples());
    return out.str();
}

bool contains(const std::string& text, const std::string& part) {
    return text.find(part) != std::string::npos;
}

}  // namespace

TEST(Output, CsvMatchesDocumentedFormat) {
    std::ostringstream out;
    write_csv(out, two_samples());
    EXPECT_EQ(out.str(),
              "t,lat,lon,alt,heading,course,ground_speed,bank,cross_track,active_wp\n"
              "0.000,39.00000000,32.80000000,100.00,0.000,90.000,20.000,-12.500,0.000,2\n"
              "0.050,40.00000000,32.80000000,100.00,0.000,90.000,20.000,-12.500,-3.000,2\n");
}

TEST(Output, SummaryValues) {
    const FlightSummary summary = summarize(two_samples());
    EXPECT_EQ(summary.status, SimulationStatus::completed);
    EXPECT_DOUBLE_EQ(summary.duration_s, 0.05);
    EXPECT_NEAR(summary.distance_m, 111'195.0, 1.0);
    EXPECT_NEAR(summary.mean_cross_track_m, 1.5, 1e-6);
    EXPECT_DOUBLE_EQ(summary.max_cross_track_m, 3.0);
}

TEST(Output, SummaryTextShowsStatus) {
    std::ostringstream completed;
    write_summary(completed, summarize(two_samples()));
    for (const char* part : {"tamamlandı", "111195 m", "1.5 m", "3.0 m"}) {
        EXPECT_TRUE(contains(completed.str(), part)) << part << "\n" << completed.str();
    }
    std::ostringstream timed_out;
    write_summary(timed_out, {});
    EXPECT_TRUE(contains(timed_out.str(), "zaman aşımı"));
}

TEST(Output, KmlContainsPlanTrackAndWaypoints) {
    const std::string text = kml(mission_named("A"));
    EXPECT_TRUE(contains(text, "Planlanan rota"));
    EXPECT_TRUE(contains(text, "Uçulan iz"));
    // KML sırası boylam, enlem, irtifadır.
    EXPECT_TRUE(contains(text, "32.80000000,40.00000000,120.00"));  // plan
    EXPECT_TRUE(contains(text, "32.80000000,40.00000000,100.00"));  // iz
    EXPECT_TRUE(contains(text, "<name>B</name>"));
}

TEST(Output, KmlEscapesWaypointNames) {
    EXPECT_TRUE(contains(kml(mission_named("Kalkış <1> & \"2\"")),
                         "<name>Kalkış &lt;1&gt; &amp; \"2\"</name>"));
}

TEST(Output, KmlReplacesInvalidCharacters) {
    const std::string replacement = "\xEF\xBF\xBD";
    // Windows-1254 "ş", denetim karakteri, yarım kalmış UTF-8 ve fazla uzun kodlama.
    EXPECT_TRUE(contains(kml(mission_named("a\xFE" "b")), "<name>a" + replacement + "b</name>"));
    EXPECT_TRUE(contains(kml(mission_named("a\x01")), "<name>a" + replacement + "</name>"));
    EXPECT_TRUE(contains(kml(mission_named("a\xC5")), "<name>a" + replacement + "</name>"));
    EXPECT_TRUE(contains(kml(mission_named("\xE0\x80\x80")),
                         "<name>" + replacement + replacement + replacement + "</name>"));
}

TEST(Output, SaveReportsUnwritableFile) {
    const std::filesystem::path missing = "olmayan-klasor/ucus";
    EXPECT_THROW(save_csv(missing, two_samples()), OutputError);
    EXPECT_THROW(save_kml(missing, mission_named("A"), two_samples()), OutputError);
}

#ifdef __linux__
TEST(Output, SaveReportsFullDisk) {
    EXPECT_THROW(save_csv("/dev/full", two_samples()), OutputError);
}
#endif
