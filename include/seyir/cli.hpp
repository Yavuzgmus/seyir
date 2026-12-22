#pragma once

#include <ostream>
#include <string>
#include <vector>

namespace seyir {

enum ExitCode : int { kExitCompleted = 0, kExitError = 1, kExitTimedOut = 2 };

int run_cli(const std::vector<std::string>& args, std::ostream& out, std::ostream& err);

}  // namespace seyir
