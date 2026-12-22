#include "seyir/cli.hpp"

#include <cmath>
#include <exception>
#include <filesystem>
#include <optional>
#include <set>
#include <stdexcept>
#include <system_error>

#include "parse_number.hpp"
#include "seyir/mission.hpp"
#include "seyir/output.hpp"
#include "seyir/simulator.hpp"
#include "seyir/version.hpp"

namespace seyir {
namespace {

namespace fs = std::filesystem;

constexpr const char* kHelp =
    "Kullanım: seyir --mission DOSYA [seçenekler]\n"
    "\n"
    "Görev dosyasındaki rotanın bir İHA tarafından uçulmasını simüle eder.\n"
    "\n"
    "  --mission DOSYA     Görev dosyası (CSV: name,lat,lon,alt)\n"
    "  --speed M/S         Hava hızı (varsayılan 20)\n"
    "  --wind-speed M/S    Rüzgâr hızı (varsayılan 0)\n"
    "  --wind-from DERECE  Rüzgârın estiği yön, 0-360 (varsayılan 0, kuzey)\n"
    "  --max-time SANİYE   Simülasyon süre sınırı (varsayılan 3600)\n"
    "  --csv DOSYA         Telemetriyi CSV olarak yazar\n"
    "  --kml DOSYA         Rotayı ve uçulan izi KML olarak yazar\n"
    "  --help              Bu yardımı gösterir\n"
    "  --version           Sürümü gösterir\n"
    "\n"
    "Var olan çıktı dosyalarının üzerine yazılır.\n"
    "Çıkış kodları: 0 tamamlandı, 1 hata, 2 zaman aşımı\n";

class UsageError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

struct Options {
    bool help = false;
    bool version = false;
    std::optional<fs::path> mission;
    std::optional<fs::path> csv;
    std::optional<fs::path> kml;
    SimulationConfig simulation;
};

double parse_value(const std::string& option, const std::string& text) {
    const auto value = parse_number(text);
    if (!value) {
        throw UsageError(option + " için sayı bekleniyordu: '" + text + "'");
    }
    return *value;
}

Options parse_options(const std::vector<std::string>& args) {
    Options options;
    std::set<std::string> seen;
    for (std::size_t i = 0; i < args.size(); ++i) {
        const std::string& option = args[i];
        if (option == "--help") {
            options.help = true;
            continue;
        }
        if (option == "--version") {
            options.version = true;
            continue;
        }
        static const std::set<std::string> kWithValue = {
            "--mission", "--speed", "--wind-speed", "--wind-from",
            "--max-time", "--csv",  "--kml"};
        if (kWithValue.count(option) == 0) {
            throw UsageError("bilinmeyen seçenek: '" + option + "'");
        }
        if (!seen.insert(option).second) {
            throw UsageError(option + " birden fazla verildi");
        }
        if (i + 1 == args.size() || args[i + 1].empty() || args[i + 1].rfind("--", 0) == 0) {
            throw UsageError(option + " bir değer bekliyor");
        }
        const std::string& value = args[++i];
        if (option == "--mission") {
            options.mission = fs::u8path(value);
        } else if (option == "--csv") {
            options.csv = fs::u8path(value);
        } else if (option == "--kml") {
            options.kml = fs::u8path(value);
        } else if (option == "--speed") {
            options.simulation.limits.airspeed = parse_value(option, value);
        } else if (option == "--wind-speed") {
            options.simulation.wind.speed = parse_value(option, value);
        } else if (option == "--max-time") {
            options.simulation.max_time_s = parse_value(option, value);
        } else {
            const double degrees = parse_value(option, value);
            if (degrees < 0.0 || degrees > 360.0) {
                throw UsageError("--wind-from 0 ile 360 arasında olmalı: " + value);
            }
            options.simulation.wind.from = deg_to_rad(degrees);
        }
    }
    return options;
}

bool same_file(const fs::path& a, const fs::path& b) {
    std::error_code error;
    if (fs::equivalent(a, b, error)) {
        return true;
    }
    const fs::path full_a = fs::weakly_canonical(a, error);
    if (error) {
        return false;
    }
    const fs::path full_b = fs::weakly_canonical(b, error);
    return !error && full_a == full_b;
}

// Çıktının görev dosyasını veya diğer çıktıyı ezmesini önler.
void check_paths(const Options& options) {
    for (const auto& output : {options.csv, options.kml}) {
        if (output && same_file(*output, *options.mission)) {
            throw UsageError("çıktı dosyası görev dosyasıyla aynı olamaz");
        }
    }
    if (options.csv && options.kml && same_file(*options.csv, *options.kml)) {
        throw UsageError("--csv ve --kml aynı dosya olamaz");
    }
}

void warn_about_short_legs(const Mission& mission, const VehicleLimits& limits,
                           std::ostream& err) {
    const double turn_diameter =
        2.0 * limits.airspeed * limits.airspeed / (kGravity * std::tan(limits.max_bank));
    for (std::size_t i = 1; i < mission.size(); ++i) {
        const double length = distance(mission[i - 1].position, mission[i].position);
        if (length < turn_diameter) {
            err << "Uyarı: " << mission[i - 1].name << " - " << mission[i].name << " bacağı ("
                << std::lround(length) << " m) en küçük dönüş çapından ("
                << std::lround(turn_diameter) << " m) kısa; rotadan sapma büyüyebilir\n";
        }
    }
}

// Yakalama yarıçapı ve tırmanma gecikmesi küçük farklara yol açar; bunlar normaldir.
constexpr double kAltitudeToleranceM = 20.0;

void warn_about_missed_altitudes(const Mission& mission, const SimulationResult& result,
                                 std::ostream& err) {
    for (std::size_t i = 0; i < result.telemetry.size(); ++i) {
        const TelemetrySample& sample = result.telemetry[i];
        const bool last = i + 1 == result.telemetry.size();
        const bool passed = last ? result.status == SimulationStatus::completed
                                 : result.telemetry[i + 1].active_waypoint !=
                                       sample.active_waypoint;
        const Waypoint& waypoint = mission[sample.active_waypoint];
        if (passed &&
            std::abs(sample.vehicle.altitude_m - waypoint.altitude_m) > kAltitudeToleranceM) {
            err << "Uyarı: " << waypoint.name << " irtifasına ulaşılamadı (hedef "
                << std::lround(waypoint.altitude_m) << " m, geçiş "
                << std::lround(sample.vehicle.altitude_m)
                << " m); bacak, tırmanma sınırına göre çok dik\n";
        }
    }
}

int run(const std::vector<std::string>& args, std::ostream& out, std::ostream& err) {
    const Options options = parse_options(args);
    if (options.help) {
        out << kHelp;
        return kExitCompleted;
    }
    if (options.version) {
        out << "Seyir v" << version() << '\n';
        return kExitCompleted;
    }
    if (!options.mission) {
        throw UsageError("--mission gerekli");
    }
    check_paths(options);

    const Mission mission = load_mission(*options.mission);
    const SimulationResult result = simulate(mission, options.simulation);
    warn_about_short_legs(mission, options.simulation.limits, err);
    warn_about_missed_altitudes(mission, result, err);
    if (options.csv) {
        save_csv(*options.csv, result);
    }
    if (options.kml) {
        save_kml(*options.kml, mission, result);
    }
    write_summary(out, summarize(result));
    return result.status == SimulationStatus::completed ? kExitCompleted : kExitTimedOut;
}

}  // namespace

int run_cli(const std::vector<std::string>& args, std::ostream& out, std::ostream& err) {
    try {
        return run(args, out, err);
    } catch (const UsageError& error) {
        err << "Hata: " << error.what() << "\nSeçenekler için: seyir --help\n";
    } catch (const std::exception& error) {
        err << "Hata: " << error.what() << '\n';
    }
    return kExitError;
}

}  // namespace seyir
