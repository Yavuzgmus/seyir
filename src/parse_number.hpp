#pragma once

#include <charconv>
#include <cmath>
#include <optional>
#include <string_view>
#include <system_error>

namespace seyir {

// Metnin tamamı sonlu bir sayıysa değerini verir. Dil ayarından bağımsızdır.
inline std::optional<double> parse_number(std::string_view text) {
    double value = 0.0;
    const char* const end = text.data() + text.size();
    const auto [parsed_to, error] = std::from_chars(text.data(), end, value);
    if (error != std::errc{} || parsed_to != end || !std::isfinite(value)) {
        return std::nullopt;
    }
    return value;
}

}  // namespace seyir
