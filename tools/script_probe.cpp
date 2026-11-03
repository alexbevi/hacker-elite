// SPDX-License-Identifier: GPL-3.0-or-later

#include "scripts/program.h"
#include "script_values.h"
#include "resources/detail.h"

#include <iostream>

#ifdef _WIN32
int wmain(int argc, wchar_t *argv[]) {
#else
int main(int argc, char *argv[]) {
#endif
    try {
        if (argc != 4) {
            std::cerr << "Usage: hacker-elite-script-probe SOURCE_FILE EXPORT ARGUMENTS_JSON\n";
            return 2;
        }
        using namespace HackerElite;
        const std::filesystem::path source(argv[1]);
        const auto bytes = Detail::readFile(source, 1024 * 1024);
        const auto values = Probe::scriptArguments(std::filesystem::path(argv[3]));
        ScriptProgram program(std::string_view(reinterpret_cast<const char *>(bytes.data()), bytes.size()), Detail::pathString(source.filename()));
        const auto result = program.invoke(Detail::pathString(std::filesystem::path(argv[2])), values);
        std::cout << Probe::scriptResult(result).dump(-1, ' ', false, nlohmann::json::error_handler_t::strict) << '\n';
        return 0;
    } catch (const std::exception &error) {
        std::cerr << "Script probe: " << error.what() << '\n';
        return 1;
    }
}
