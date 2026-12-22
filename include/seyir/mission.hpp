#pragma once

#include <cstddef>
#include <filesystem>
#include <istream>
#include <stdexcept>
#include <string>
#include <vector>

#include "seyir/geo.hpp"

namespace seyir {

struct Waypoint {
    std::string name;
    GeoPoint position;
    double altitude_m = 0.0;
};

using Mission = std::vector<Waypoint>;

class MissionError : public std::runtime_error {
public:
    explicit MissionError(const std::string& message, std::size_t line = 0);

    std::size_t line() const noexcept { return line_; }

private:
    std::size_t line_;
};

Mission parse_mission(std::istream& input);

Mission load_mission(const std::filesystem::path& path);

}  // namespace seyir
