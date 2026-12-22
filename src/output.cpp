#include "seyir/output.hpp"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <locale>
#include <sstream>
#include <string>
#include <string_view>

namespace seyir {
namespace {

// Bilgisayarın dil ayarından bağımsız olarak ondalık ayırıcı noktadır.
class Text {
public:
    Text() { stream_.imbue(std::locale::classic()); }

    Text& operator<<(std::string_view text) {
        stream_ << text;
        return *this;
    }
    Text& operator<<(std::size_t value) {
        stream_ << value;
        return *this;
    }
    Text& number(double value, int decimals) {
        const double scale = std::pow(10.0, decimals);
        // + 0.0, "-0.000" yazılmasını önler.
        const double rounded = std::round(value * scale) / scale + 0.0;
        stream_ << std::fixed << std::setprecision(decimals) << rounded;
        return *this;
    }
    // 359.9996 gibi değerler 360.000 yerine 0.000 yazılır.
    Text& direction(double radians) {
        const double degrees = rad_to_deg(radians);
        return number(degrees >= 359.9995 ? 0.0 : degrees, 3);
    }
    std::string str() const { return stream_.str(); }

private:
    std::ostringstream stream_;
};

// text[start] konumundaki geçerli UTF-8 karakterinin uzunluğu; geçersizse 0.
std::size_t utf8_length(std::string_view text, std::size_t start) {
    const auto byte = [&](std::size_t i) { return static_cast<unsigned char>(text[i]); };
    const unsigned char first = byte(start);
    if (first < 0x80) {
        return 1;
    }
    const std::size_t length = first >= 0xC2 && first <= 0xDF   ? 2
                               : first >= 0xE0 && first <= 0xEF ? 3
                               : first >= 0xF0 && first <= 0xF4 ? 4
                                                                : 0;
    if (length == 0 || start + length > text.size()) {
        return 0;
    }
    for (std::size_t i = start + 1; i < start + length; ++i) {
        if ((byte(i) & 0xC0) != 0x80) {
            return 0;
        }
    }
    const unsigned char second = byte(start + 1);
    const bool overlong_or_invalid =
        (first == 0xE0 && second < 0xA0) || (first == 0xED && second > 0x9F) ||
        (first == 0xF0 && second < 0x90) || (first == 0xF4 && second > 0x8F);
    return overlong_or_invalid ? 0 : length;
}

// XML'de yazılamayan karakterleri kaçırır, geçersiz baytları U+FFFD yapar.
std::string escape_xml(std::string_view text) {
    constexpr std::string_view kReplacement = "\xEF\xBF\xBD";
    std::string escaped;
    for (std::size_t i = 0; i < text.size();) {
        const std::size_t length = utf8_length(text, i);
        const char c = text[i];
        if (length == 0) {
            escaped += kReplacement;
        } else if (length > 1) {
            escaped += text.substr(i, length);
        } else if (c == '&') {
            escaped += "&amp;";
        } else if (c == '<') {
            escaped += "&lt;";
        } else if (c == '>') {
            escaped += "&gt;";
        } else if (static_cast<unsigned char>(c) < 0x20 && c != '\t') {
            escaped += kReplacement;
        } else {
            escaped += c;
        }
        i += std::max<std::size_t>(length, 1);
    }
    return escaped;
}

void append_coordinates(Text& text, const GeoPoint& position, double altitude_m) {
    text.number(rad_to_deg(position.lon), 8) << ",";
    text.number(rad_to_deg(position.lat), 8) << ",";
    text.number(altitude_m, 2);
}

void begin_line(Text& text, std::string_view name, std::string_view style) {
    text << "    <Placemark>\n      <name>" << name << "</name>\n      <styleUrl>#" << style
         << "</styleUrl>\n      <LineString>\n"
            "        <altitudeMode>relativeToGround</altitudeMode>\n"
            "        <coordinates>\n";
}

void end_line(Text& text) {
    text << "        </coordinates>\n      </LineString>\n    </Placemark>\n";
}

template <typename Writer>
void save(const std::filesystem::path& path, Writer write) {
    std::ofstream file(path, std::ios::binary);
    if (!file) {
        throw OutputError("çıktı dosyası açılamadı: " + path.u8string());
    }
    write(file);
    file.close();
    if (!file) {
        throw OutputError("çıktı dosyası yazılamadı: " + path.u8string());
    }
}

}  // namespace

FlightSummary summarize(const SimulationResult& result) {
    FlightSummary summary;
    summary.status = result.status;
    if (result.telemetry.empty()) {
        return summary;
    }
    summary.duration_s = result.telemetry.back().time_s;
    double total = 0.0;
    const TelemetrySample* previous = nullptr;
    for (const TelemetrySample& sample : result.telemetry) {
        const double cross_track = std::abs(sample.cross_track_m);
        total += cross_track;
        summary.max_cross_track_m = std::max(summary.max_cross_track_m, cross_track);
        if (previous != nullptr) {
            summary.distance_m += distance(previous->vehicle.position, sample.vehicle.position);
        }
        previous = &sample;
    }
    summary.mean_cross_track_m = total / static_cast<double>(result.telemetry.size());
    return summary;
}

void write_summary(std::ostream& out, const FlightSummary& summary) {
    Text text;
    text << "Durum            : "
         << (summary.status == SimulationStatus::completed ? "tamamlandı" : "zaman aşımı")
         << "\nSüre             : ";
    text.number(summary.duration_s, 1) << " s\nUçulan mesafe    : ";
    text.number(summary.distance_m, 0) << " m\nOrtalama sapma   : ";
    text.number(summary.mean_cross_track_m, 1) << " m\nEn büyük sapma   : ";
    text.number(summary.max_cross_track_m, 1) << " m\n";
    out << text.str();
}

void write_csv(std::ostream& out, const SimulationResult& result) {
    Text text;
    text << "t,lat,lon,alt,heading,course,ground_speed,bank,cross_track,active_wp\n";
    for (const TelemetrySample& sample : result.telemetry) {
        text.number(sample.time_s, 3) << ",";
        text.number(rad_to_deg(sample.vehicle.position.lat), 8) << ",";
        text.number(rad_to_deg(sample.vehicle.position.lon), 8) << ",";
        text.number(sample.vehicle.altitude_m, 2) << ",";
        text.direction(sample.vehicle.heading) << ",";
        text.direction(sample.course) << ",";
        text.number(sample.ground_speed, 3) << ",";
        text.number(rad_to_deg(sample.vehicle.bank), 3) << ",";
        text.number(sample.cross_track_m, 3) << ",";
        text << sample.active_waypoint + 1 << "\n";
    }
    out << text.str();
}

void write_kml(std::ostream& out, const Mission& mission, const SimulationResult& result) {
    Text text;
    text << "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
            "<kml xmlns=\"http://www.opengis.net/kml/2.2\">\n"
            "  <Document>\n"
            "    <name>Seyir</name>\n"
            "    <Style id=\"plan\"><LineStyle><color>ff00ffff</color><width>2</width>"
            "</LineStyle></Style>\n"
            "    <Style id=\"ucus\"><LineStyle><color>ff0000ff</color><width>3</width>"
            "</LineStyle></Style>\n";
    begin_line(text, "Planlanan rota", "plan");
    for (const Waypoint& waypoint : mission) {
        text << "          ";
        append_coordinates(text, waypoint.position, waypoint.altitude_m);
        text << "\n";
    }
    end_line(text);
    begin_line(text, "Uçulan iz", "ucus");
    for (const TelemetrySample& sample : result.telemetry) {
        text << "          ";
        append_coordinates(text, sample.vehicle.position, sample.vehicle.altitude_m);
        text << "\n";
    }
    end_line(text);
    for (const Waypoint& waypoint : mission) {
        text << "    <Placemark>\n      <name>" << escape_xml(waypoint.name)
             << "</name>\n      <Point>\n"
                "        <altitudeMode>relativeToGround</altitudeMode>\n"
                "        <coordinates>";
        append_coordinates(text, waypoint.position, waypoint.altitude_m);
        text << "</coordinates>\n      </Point>\n    </Placemark>\n";
    }
    text << "  </Document>\n</kml>\n";
    out << text.str();
}

void save_csv(const std::filesystem::path& path, const SimulationResult& result) {
    save(path, [&](std::ostream& out) { write_csv(out, result); });
}

void save_kml(const std::filesystem::path& path, const Mission& mission,
              const SimulationResult& result) {
    save(path, [&](std::ostream& out) { write_kml(out, mission, result); });
}

}  // namespace seyir
