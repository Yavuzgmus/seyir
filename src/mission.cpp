#include "seyir/mission.hpp"

#include <charconv>
#include <cmath>
#include <fstream>
#include <string_view>
#include <system_error>
#include <utility>

namespace seyir {
namespace {

constexpr std::string_view kHeader = "name,lat,lon,alt";
constexpr std::size_t kColumnCount = 4;
// Bundan yakın iki nokta arasında anlamlı bir yön hesaplanamaz.
constexpr double kMinLegM = 0.01;

std::string_view trim(std::string_view text) {
    constexpr std::string_view kSpace = " \t\r";
    const auto first = text.find_first_not_of(kSpace);
    if (first == std::string_view::npos) {
        return {};
    }
    return text.substr(first, text.find_last_not_of(kSpace) - first + 1);
}

std::vector<std::string_view> split(std::string_view line) {
    std::vector<std::string_view> fields;
    while (true) {
        const auto comma = line.find(',');
        fields.push_back(trim(line.substr(0, comma)));
        if (comma == std::string_view::npos) {
            return fields;
        }
        line.remove_prefix(comma + 1);
    }
}

double parse_number(std::string_view text, const std::string& column, std::size_t line) {
    double value = 0.0;
    const char* const end = text.data() + text.size();
    const auto [parsed_to, error] = std::from_chars(text.data(), end, value);
    if (error != std::errc{} || parsed_to != end || !std::isfinite(value)) {
        throw MissionError(column + " sayı değil: '" + std::string(text) + "'", line);
    }
    return value;
}

double parse_degrees(std::string_view text, const std::string& column, int limit,
                     std::size_t line) {
    const double value = parse_number(text, column, line);
    if (std::abs(value) > limit) {
        throw MissionError(column + " -" + std::to_string(limit) + " ile " +
                               std::to_string(limit) + " arasında olmalı: " +
                               std::string(text),
                           line);
    }
    return deg_to_rad(value);
}

bool is_header(std::string_view line) {
    std::string joined;
    for (const auto field : split(line)) {
        joined.append(joined.empty() ? "" : ",").append(field);
    }
    return joined == kHeader;
}

Waypoint parse_waypoint(std::string_view line, std::size_t number) {
    const auto fields = split(line);
    if (fields.size() != kColumnCount) {
        throw MissionError("4 sütun bekleniyordu, " + std::to_string(fields.size()) +
                               " bulundu",
                           number);
    }
    if (fields[0].empty()) {
        throw MissionError("name boş olamaz", number);
    }
    return {std::string(fields[0]),
            {parse_degrees(fields[1], "lat", 90, number),
             parse_degrees(fields[2], "lon", 180, number)},
            parse_number(fields[3], "alt", number)};
}

}  // namespace

MissionError::MissionError(const std::string& message, std::size_t line)
    : std::runtime_error(line == 0 ? message
                                   : "Satır " + std::to_string(line) + ": " + message),
      line_(line) {}

Mission parse_mission(std::istream& input) {
    constexpr std::string_view kBom = "\xEF\xBB\xBF";
    Mission mission;
    bool header_seen = false;
    std::string raw;
    for (std::size_t number = 1; std::getline(input, raw); ++number) {
        std::string_view line = raw;
        if (number == 1 && line.substr(0, kBom.size()) == kBom) {
            line.remove_prefix(kBom.size());
        }
        line = trim(line);
        if (line.empty()) {
            continue;
        }
        if (!header_seen) {
            if (!is_header(line)) {
                throw MissionError("başlık '" + std::string(kHeader) + "' olmalı", number);
            }
            header_seen = true;
            continue;
        }
        Waypoint waypoint = parse_waypoint(line, number);
        if (!mission.empty() &&
            distance(mission.back().position, waypoint.position) < kMinLegM) {
            throw MissionError("'" + waypoint.name + "' önceki waypoint ile aynı konumda",
                               number);
        }
        mission.push_back(std::move(waypoint));
    }
    if (input.bad()) {
        throw MissionError("görev dosyası okunamadı");
    }
    if (mission.size() < 2) {
        throw MissionError("görevde en az iki waypoint olmalı");
    }
    return mission;
}

Mission load_mission(const std::filesystem::path& path) {
    std::ifstream file(path, std::ios::binary);
    if (!file) {
        throw MissionError("görev dosyası açılamadı: " + path.u8string());
    }
    return parse_mission(file);
}

}  // namespace seyir
