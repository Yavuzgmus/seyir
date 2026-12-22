#pragma once

#include <ostream>
#include <string>
#include <vector>

namespace seyir {

enum ExitCode : int { kExitCompleted = 0, kExitError = 1, kExitTimedOut = 2 };

// Programı çalıştırır. args, program adını içermez ve UTF-8'dir. Sonuç out'a,
// hata ve uyarılar err'e yazılır. İstisna fırlatmaz; çıkış kodunu döndürür.
int run_cli(const std::vector<std::string>& args, std::ostream& out, std::ostream& err);

}  // namespace seyir
