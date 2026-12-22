#include <iostream>
#include <string>
#include <vector>

#include "seyir/cli.hpp"

#ifdef _WIN32

#define NOMINMAX
#include <windows.h>

namespace {

std::string to_utf8(const wchar_t* text) {
    const int size = WideCharToMultiByte(CP_UTF8, 0, text, -1, nullptr, 0, nullptr, nullptr);
    if (size <= 1) {
        return {};
    }
    std::string result(static_cast<std::size_t>(size), '\0');
    WideCharToMultiByte(CP_UTF8, 0, text, -1, result.data(), size, nullptr, nullptr);
    result.pop_back();  // sondaki sıfır
    return result;
}

// Türkçe karakterler için konsolu UTF-8'e geçirir, çıkışta eski haline getirir.
class Utf8Console {
public:
    Utf8Console() : previous_(GetConsoleOutputCP()) { SetConsoleOutputCP(CP_UTF8); }
    ~Utf8Console() {
        std::cout.flush();
        if (previous_ != 0) {
            SetConsoleOutputCP(previous_);
        }
    }
    Utf8Console(const Utf8Console&) = delete;
    Utf8Console& operator=(const Utf8Console&) = delete;

private:
    UINT previous_;
};

}  // namespace

int wmain(int argc, wchar_t* argv[]) {
    const Utf8Console console;
    std::vector<std::string> args;
    for (int i = 1; i < argc; ++i) {
        args.push_back(to_utf8(argv[i]));
    }
    return seyir::run_cli(args, std::cout, std::cerr);
}

#else

int main(int argc, char* argv[]) {
    return seyir::run_cli({argv + 1, argv + argc}, std::cout, std::cerr);
}

#endif
