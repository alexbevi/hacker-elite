// SPDX-License-Identifier: GPL-3.0-or-later

#include "i18n/text_buffer.h"
#include "resources/detail.h"

#include <nlohmann/json.hpp>

#include <charconv>
#include <iostream>
#include <stdexcept>

namespace {

std::string readText(const std::filesystem::path &path) {
    const auto bytes = HackerElite::Detail::readFile(path, 1024 * 1024);
    return {bytes.begin(), bytes.end()};
}

std::size_t index(std::string_view value) {
    std::size_t result = 0;
    const auto parsed = std::from_chars(value.data(), value.data() + value.size(), result);
    if (parsed.ec != std::errc{} || parsed.ptr != value.data() + value.size())
        throw std::runtime_error("Expected an unsigned grapheme index/count");
    return result;
}

} // namespace

#ifdef _WIN32
int wmain(int argc, wchar_t *argv[]) {
#else
int main(int argc, char *argv[]) {
#endif
    try {
        if (argc < 3) {
            std::cerr << "Usage: hacker-elite-text-probe ICU_DATA_FILE UTF8_FILE [operations...]\n"
                         "Operations: --caret INDEX, --previous, --next, --backspace, --delete,\n"
                         "            --insert UTF8_FILE, --replace FIRST LAST UTF8_FILE, --reveal COUNT\n";
            return 2;
        }
        const auto argument = [&](int i) { return HackerElite::Detail::pathString(std::filesystem::path(argv[i])); };
        const HackerElite::IcuData data{std::filesystem::path(argv[1])};
        HackerElite::TextBuffer text(data, readText(std::filesystem::path(argv[2])));
        auto reveals = nlohmann::json::array();
        for (int i = 3; i < argc;) {
            const auto op = argument(i++);
            const auto next = [&]() {
                if (i == argc) throw std::runtime_error("Missing operation argument");
                return i++;
            };
            if (op == "--caret") text.setCaret(index(argument(next())));
            else if (op == "--previous") text.movePrevious();
            else if (op == "--next") text.moveNext();
            else if (op == "--backspace") text.erasePrevious();
            else if (op == "--delete") text.eraseNext();
            else if (op == "--insert") text.insert(readText(std::filesystem::path(argv[next()])));
            else if (op == "--replace") {
                const auto first = index(argument(next()));
                const auto last = index(argument(next()));
                text.replace(first, last, readText(std::filesystem::path(argv[next()])));
            } else if (op == "--reveal") {
                if (reveals.size() == 16) throw std::runtime_error("At most 16 reveal queries are supported");
                const auto count = index(argument(next()));
                reveals.push_back({{"count", count}, {"text", text.reveal(count)}});
            } else {
                throw std::runtime_error("Unknown text operation");
            }
        }
        nlohmann::json output{{"text", text.text()}, {"graphemes", text.graphemes()},
            {"caret", text.caret()}, {"caret_byte", text.byteOffsets()[text.caret()]},
            {"byte_offsets", text.byteOffsets()}, {"reveals", std::move(reveals)}};
        std::cout << output.dump(2) << '\n';
        return 0;
    } catch (const std::exception &error) {
        std::cerr << "Text probe: " << error.what() << '\n';
        return 1;
    }
}
