#include <iostream>

#include "seyir/version.hpp"

int main() {
    std::cout << "Seyir v" << seyir::version() << '\n';
    return 0;
}
