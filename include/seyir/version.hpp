#pragma once

#include <string_view>

namespace seyir {

// CMakeLists.txt içindeki proje sürümü, örneğin "0.1.0".
std::string_view version() noexcept;

}  // namespace seyir
