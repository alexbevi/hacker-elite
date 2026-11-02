// SPDX-License-Identifier: GPL-3.0-or-later

#include "i18n/message.h"
#include "resources/detail.h"

#include <charconv>
#include <iostream>
#include <locale>
#include <sstream>
#include <stdexcept>

#ifdef _WIN32
int wmain(int argc, wchar_t *argv[]) {
#else
int main(int argc, char *argv[]) {
#endif
    try {
        if (argc < 4 || (argc - 4) % 3 != 0) {
            std::cerr << "Usage: hacker-elite-message-probe ICU_DATA_FILE LOCALE PATTERN"
                         " [--string NAME VALUE | --integer NAME VALUE | --number NAME VALUE]...\n";
            return 2;
        }
        const auto argument = [&](int i) { return HackerElite::Detail::pathString(std::filesystem::path(argv[i])); };
        HackerElite::MessageSignature signature;
        HackerElite::MessageArguments arguments;
        for (int i = 4; i < argc; i += 3) {
            const auto kind = argument(i), name = argument(i + 1), value = argument(i + 2);
            HackerElite::ArgumentType type;
            HackerElite::MessageArgument parsed;
            if (kind == "--string") {
                type = HackerElite::ArgumentType::String;
                parsed = value;
            } else {
                if (kind == "--integer") {
                    type = HackerElite::ArgumentType::Integer;
                    std::int64_t number = 0;
                    const auto result = std::from_chars(value.data(), value.data() + value.size(), number);
                    if (result.ec != std::errc{} || result.ptr != value.data() + value.size())
                        throw std::runtime_error("Invalid numeric argument");
                    parsed = number;
                } else if (kind == "--number") {
                    type = HackerElite::ArgumentType::Number;
                    double number = 0;
                    std::istringstream input(value);
                    input.imbue(std::locale::classic());
                    input >> std::noskipws >> number;
                    if (!input || input.peek() != std::char_traits<char>::eof())
                        throw std::runtime_error("Invalid numeric argument");
                    parsed = number;
                } else {
                    throw std::runtime_error("Unknown argument type; use --string, --integer or --number");
                }
            }
            if (!signature.emplace(name, type).second)
                throw std::runtime_error("Duplicate argument name");
            arguments.emplace(name, std::move(parsed));
        }
        const HackerElite::IcuData data{std::filesystem::path(argv[1])};
        const HackerElite::Message message(data, argument(2), argument(3), std::move(signature));
        std::cout << message.format(arguments) << '\n';
        return 0;
    } catch (const std::exception &error) {
        std::cerr << "Message probe: " << error.what() << '\n';
        return 1;
    }
}
