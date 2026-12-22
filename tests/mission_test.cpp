#include "seyir/mission.hpp"

#include <gtest/gtest.h>

#include <sstream>
#include <string>

using namespace seyir;

namespace {

Mission parse(const std::string& text) {
    std::istringstream input(text);
    return parse_mission(input);
}

void expect_error(const std::string& text, std::size_t line, const std::string& part) {
    SCOPED_TRACE(text);
    try {
        parse(text);
        FAIL() << "MissionError bekleniyordu";
    } catch (const MissionError& error) {
        EXPECT_EQ(error.line(), line);
        const std::string message = error.what();
        EXPECT_NE(message.find(part), std::string::npos) << message;
        if (line != 0) {
            EXPECT_EQ(message.rfind("Satır " + std::to_string(line) + ":", 0), 0u) << message;
        }
    }
}

const std::string kHeader = "name,lat,lon,alt\n";

}  // namespace

TEST(Mission, ReadsWaypoints) {
    const Mission mission = parse(kHeader + "WP1,39.9,32.8,100\nWP2,-10,-20.5,120.5");
    ASSERT_EQ(mission.size(), 2u);
    EXPECT_EQ(mission[0].name, "WP1");
    EXPECT_DOUBLE_EQ(mission[0].position.lat, deg_to_rad(39.9));
    EXPECT_DOUBLE_EQ(mission[0].position.lon, deg_to_rad(32.8));
    EXPECT_DOUBLE_EQ(mission[0].altitude_m, 100.0);
    EXPECT_DOUBLE_EQ(mission[1].position.lat, deg_to_rad(-10.0));
    EXPECT_DOUBLE_EQ(mission[1].position.lon, deg_to_rad(-20.5));
    EXPECT_DOUBLE_EQ(mission[1].altitude_m, 120.5);
}

TEST(Mission, AcceptsBomCrlfSpacesAndBlankLines) {
    const Mission mission = parse(
        "\xEF\xBB\xBFname, lat, lon, alt\r\n\r\n Kalkış , 1 , 2 , 3 \r\nB,2,2,3\r\n\r\n");
    ASSERT_EQ(mission.size(), 2u);
    EXPECT_EQ(mission[0].name, "Kalkış");
    EXPECT_DOUBLE_EQ(mission[1].altitude_m, 3.0);
}

TEST(Mission, AcceptsRangeLimits) {
    EXPECT_EQ(parse(kHeader + "A,90,0,0\nB,-90,0,0\nC,0,180,0\nD,1,-180,0\n").size(), 4u);
}

TEST(Mission, ReportsWrongHeader) {
    expect_error("WP1,1,2,3\nWP2,2,2,3\n", 1, "başlık");
    expect_error("\nname,lon,lat,alt\n", 2, "başlık");
    expect_error(",name,lat,lon,alt\nA,1,2,3\nB,2,2,3\n", 1, "başlık");
    expect_error("name,lat,lon,alt,\nA,1,2,3\nB,2,2,3\n", 1, "başlık");
}

TEST(Mission, ReportsWrongColumnCount) {
    expect_error(kHeader + "A,1,2,3\nB,1,2\n", 3, "3 bulundu");
    expect_error(kHeader + "A,1,2,3,4\n", 2, "5 bulundu");
}

TEST(Mission, ReportsInvalidValues) {
    expect_error(kHeader + "A,abc,2,3\n", 2, "lat sayı değil: 'abc'");
    expect_error(kHeader + "A,1,2x,3\n", 2, "lon sayı değil");
    expect_error(kHeader + "A,1,2,\n", 2, "alt sayı değil");
    expect_error(kHeader + "A,nan,2,3\n", 2, "lat sayı değil");
    expect_error(kHeader + "A,1,2,inf\n", 2, "alt sayı değil");
    expect_error(kHeader + ",1,2,3\n", 2, "name boş");
}

TEST(Mission, ReportsOutOfRangeCoordinates) {
    expect_error(kHeader + "A,90.1,2,3\n", 2, "lat -90 ile 90");
    expect_error(kHeader + "\nA,1,-180.1,3\n", 3, "lon -180 ile 180");
}

TEST(Mission, RejectsTooFewWaypoints) {
    expect_error("", 0, "en az iki");
    expect_error(kHeader, 0, "en az iki");
    expect_error(kHeader + "A,1,2,3\n", 0, "en az iki");
}

TEST(Mission, RejectsConsecutiveSamePosition) {
    expect_error(kHeader + "A,1,2,3\nB,1,2,50\n", 3, "aynı konumda");
    expect_error(kHeader + "A,1,180,3\nB,1,-180,3\n", 3, "aynı konumda");
    EXPECT_EQ(parse(kHeader + "A,1,2,3\nB,2,2,3\nA,1,2,3\n").size(), 3u);
}

TEST(Mission, LoadsExampleFile) {
    const auto examples = std::filesystem::u8path(SEYIR_EXAMPLES_DIR);
    EXPECT_EQ(load_mission(examples / "gorev.csv").size(), 5u);
}

TEST(Mission, ReportsMissingFile) {
    EXPECT_THROW(load_mission("olmayan-gorev.csv"), MissionError);
}
