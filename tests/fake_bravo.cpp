// Test stand-in for the real Bravo runtime (bravo.exe). Only the tests use it:
// test_ui points BRAVO_RUNTIME at this executable to drive Check and Run
// without opening a game window.
//
// Usage:
//   fake_bravo --check <script>   fails when the script contains "fail-check"
//                                 (exit 1), otherwise prints a checked line
//                                 and returns 0
//   fake_bravo --dev <script>     prints a started line and returns 0

#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>

int main(int argc, char **argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    const std::string script = argc > 2 ? argv[2] : "";

    std::ifstream file(script, std::ios::binary);
    std::ostringstream buffer;
    buffer << file.rdbuf();
    const std::string text = buffer.str();

    if (mode == "--check") {
        if (text.find("fail-check") != std::string::npos) {
            std::fprintf(stderr, "Bravo: %s:2:5 - test failure\n", script.c_str());
            return 1;
        }
        std::printf("Bravo: checked \"%s\"\n", script.c_str());
        return 0;
    }
    if (mode == "--dev") {
        std::printf("fake bravo started %s\n", script.c_str());
        return 0;
    }
    std::fprintf(stderr, "fake bravo: unexpected arguments\n");
    return 2;
}
