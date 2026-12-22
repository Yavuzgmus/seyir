#pragma once

#include <filesystem>
#include <ostream>
#include <stdexcept>

#include "seyir/mission.hpp"
#include "seyir/simulator.hpp"

namespace seyir {

struct FlightSummary {
    SimulationStatus status = SimulationStatus::timed_out;
    double duration_s = 0.0;
    double distance_m = 0.0;
    double mean_cross_track_m = 0.0;
    double max_cross_track_m = 0.0;
};

class OutputError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

FlightSummary summarize(const SimulationResult& result);

void write_summary(std::ostream& out, const FlightSummary& summary);

void write_csv(std::ostream& out, const SimulationResult& result);

void write_kml(std::ostream& out, const Mission& mission, const SimulationResult& result);

void save_csv(const std::filesystem::path& path, const SimulationResult& result);
void save_kml(const std::filesystem::path& path, const Mission& mission,
              const SimulationResult& result);

}  // namespace seyir
