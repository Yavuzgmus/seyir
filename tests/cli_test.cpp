#include "seyir/cli.hpp"

#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>
#include <iterator>
#include <sstream>
#include <string>
#include <vector>

namespace fs = std::filesystem;

namespace {

struct CliResult {
    int code = -1;
    std::string out;
    std::string err;
};

CliResult run(const std::vector<std::string>& args) {
    std::ostringstream out;
    std::ostringstream err;
    const int code = seyir::run_cli(args, out, err);
    return {code, out.str(), err.str()};
}

std::string read(const fs::path& path) {
    std::ifstream file(path, std::ios::binary);
    return {std::istreambuf_iterator<char>(file), {}};
}

bool contains(const std::string& text, const std::string& part) {
    return text.find(part) != std::string::npos;
}

const std::string kExample = std::string(SEYIR_EXAMPLES_DIR) + "/gorev.csv";

// Her teste, adında Türkçe karakter olan boş bir klasör verir.
class Cli : public testing::Test {
protected:
    void SetUp() override {
        const std::string name =
            testing::UnitTest::GetInstance()->current_test_info()->name();
        folder_ = fs::temp_directory_path() / fs::u8path("seyir-uçuş-" + name);
        fs::remove_all(folder_);
        fs::create_directories(folder_);
    }
    void TearDown() override { fs::remove_all(folder_); }

    std::string file(const std::string& name) const {
        return (folder_ / fs::u8path(name)).u8string();
    }

    fs::path folder_;
};

void expect_usage_error(const std::vector<std::string>& args, const std::string& part) {
    const CliResult result = run(args);
    EXPECT_EQ(result.code, 1);
    EXPECT_TRUE(contains(result.err, part)) << result.err;
    EXPECT_TRUE(result.out.empty()) << result.out;
}

}  // namespace

TEST_F(Cli, FliesMissionAndWritesOutputs) {
    const CliResult result = run({"--mission", kExample, "--wind-speed", "5", "--wind-from", "270",
                            "--csv", file("uçuş.csv"), "--kml", file("uçuş.kml")});
    EXPECT_EQ(result.code, 0) << result.err;
    EXPECT_TRUE(result.err.empty()) << result.err;
    EXPECT_TRUE(contains(result.out, "tamamlandı"));
    EXPECT_EQ(read(fs::u8path(file("uçuş.csv"))).rfind("t,lat,lon,alt,", 0), 0u);
    EXPECT_TRUE(contains(read(fs::u8path(file("uçuş.kml"))), "<name>KALKIS</name>"));
}

TEST_F(Cli, OptionsReachTheSimulation) {
    const auto csv = [&](std::vector<std::string> extra) {
        std::vector<std::string> args{"--mission", kExample, "--csv", file("a.csv")};
        args.insert(args.end(), extra.begin(), extra.end());
        EXPECT_EQ(run(args).code, 0);
        return read(fs::u8path(file("a.csv")));
    };
    const std::string base = csv({});
    EXPECT_NE(csv({"--speed", "25"}), base);
    const std::string north = csv({"--wind-speed", "5"});
    EXPECT_NE(north, base);
    EXPECT_NE(csv({"--wind-speed", "5", "--wind-from", "90"}), north);
}

TEST_F(Cli, TimeoutStillWritesOutputs) {
    const CliResult result =
        run({"--mission", kExample, "--max-time", "5", "--csv", file("a.csv")});
    EXPECT_EQ(result.code, 2);
    EXPECT_TRUE(contains(result.out, "zaman aşımı"));
    EXPECT_FALSE(read(fs::u8path(file("a.csv"))).empty());
}

TEST_F(Cli, HelpAndVersion) {
    const CliResult help = run({"--help"});
    EXPECT_EQ(help.code, 0);
    for (const char* option : {"--mission", "--speed", "--wind-speed", "--wind-from",
                               "--max-time", "--csv", "--kml", "--version"}) {
        EXPECT_TRUE(contains(help.out, option)) << option;
    }
    const CliResult version = run({"--version"});
    EXPECT_EQ(version.code, 0);
    EXPECT_EQ(version.out, "Seyir v" SEYIR_EXPECTED_VERSION "\n");
}

TEST_F(Cli, ReportsUsageErrors) {
    expect_usage_error({}, "--mission gerekli");
    expect_usage_error({"--misyon", "a.csv"}, "bilinmeyen seçenek: '--misyon'");
    expect_usage_error({"gorev.csv"}, "bilinmeyen seçenek");
    expect_usage_error({"--mission"}, "--mission bir değer bekliyor");
    expect_usage_error({"--csv", "--kml", "a.kml"}, "--csv bir değer bekliyor");
    expect_usage_error({"--speed", "hızlı"}, "--speed için sayı bekleniyordu: 'hızlı'");
    expect_usage_error({"--speed", "20", "--speed", "25"}, "birden fazla");
    expect_usage_error({"--wind-from", "361"}, "0 ile 360");
}

TEST_F(Cli, ReportsRuntimeErrors) {
    const auto expect_error = [](const std::vector<std::string>& args, const std::string& part) {
        const CliResult result = run(args);
        EXPECT_EQ(result.code, 1);
        EXPECT_TRUE(contains(result.err, part)) << result.err;
    };
    expect_error({"--mission", file("yok.csv")}, "açılamadı");
    expect_error({"--mission", kExample, "--wind-speed", "20"}, "Rüzgâr hızı");
    expect_error({"--mission", kExample, "--speed", "-5"}, "Hava hızı pozitif");
    expect_error({"--mission", kExample, "--csv", file("yok/a.csv")}, "açılamadı");
}

TEST_F(Cli, NeverOverwritesTheMissionFile) {
    const std::string mission = file("görev.csv");
    fs::copy_file(fs::u8path(kExample), fs::u8path(mission));
    const std::string before = read(fs::u8path(mission));
    expect_usage_error({"--mission", mission, "--csv", mission}, "aynı olamaz");
    expect_usage_error({"--mission", mission, "--kml", file("./görev.csv")}, "aynı olamaz");
    EXPECT_EQ(read(fs::u8path(mission)), before);
    expect_usage_error({"--mission", mission, "--csv", file("a"), "--kml", file("./a")},
                       "aynı dosya olamaz");
}

TEST_F(Cli, WarnsAboutLegsShorterThanTurnDiameter) {
    std::ofstream(fs::u8path(file("kisa.csv")))
        << "name,lat,lon,alt\nA,39.9,32.8,100\nB,39.9003,32.8,100\nC,39.91,32.8,100\n";
    const CliResult result = run({"--mission", file("kisa.csv")});
    EXPECT_EQ(result.code, 0) << result.err;
    EXPECT_TRUE(contains(result.err, "Uyarı: A - B bacağı (33 m)")) << result.err;
    EXPECT_FALSE(contains(result.err, "B - C")) << result.err;
}

TEST_F(Cli, WarnsAboutUnreachableAltitudes) {
    std::ofstream(fs::u8path(file("dik.csv")))
        << "name,lat,lon,alt\nA,39.9,32.8,0\nB,39.91,32.8,100\nC,39.92,32.8,2000\nD,39.93,32.8,2000\n";
    const CliResult result = run({"--mission", file("dik.csv")});
    EXPECT_EQ(result.code, 0) << result.err;
    EXPECT_TRUE(contains(result.err, "Uyarı: C irtifasına ulaşılamadı (hedef 2000 m"))
        << result.err;
    EXPECT_TRUE(contains(result.err, "Uyarı: D irtifasına")) << result.err;
    EXPECT_FALSE(contains(result.err, "B irtifasına")) << result.err;
    // Süre dolduğunda geçilmeyen waypoint için uyarı verilmez.
    const CliResult timed_out = run({"--mission", file("dik.csv"), "--max-time", "5"});
    EXPECT_EQ(timed_out.code, 2);
    EXPECT_FALSE(contains(timed_out.err, "irtifasına")) << timed_out.err;
}
