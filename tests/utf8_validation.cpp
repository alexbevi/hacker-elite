// SPDX-License-Identifier: GPL-3.0-or-later
#include "i18n/utf8.h"
#include <nlohmann/json.hpp>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

using namespace HackerElite;
bool previousValidation(const std::string &value) {
    try { (void)nlohmann::json(value).dump(); return true; }
    catch (const nlohmann::json::exception &) { return false; }
}
int main() {
    try {
        const std::vector<std::string> valid{
            "", std::string(1, '\0'), "plain\r\n\t", "\x7f", "\xc2\x80", "\xdf\xbf",
            "\xe0\xa0\x80", "\xed\x9f\xbf", "\xee\x80\x80", "\xef\xbf\xbf",
            "\xf0\x90\x80\x80", "\xf4\x8f\xbf\xbf"};
        const std::vector<std::string> invalid{
            "\x80", "\xbf", "\xc0\x80", "\xc1\xbf", "\xc2", "\xe0\x80\x80",
            "\xed\xa0\x80", "\xed\xbf\xbf", "\xef\xbf", "\xf0\x80\x80\x80",
            "\xf4\x90\x80\x80", "\xf5\x80\x80\x80", "\xff", "\xf8\x88\x80\x80\x80"};
        for (const auto &value : valid)
            if (!validUtf8(value)) throw std::runtime_error("Valid Unicode scalar boundary rejected");
        for (const auto &value : invalid)
            if (validUtf8(value)) throw std::runtime_error("Malformed UTF-8 boundary accepted");
        for (unsigned first = 0; first < 256; ++first) {
            const std::string single(1, static_cast<char>(first));
            if (validUtf8(single) != previousValidation(single))
                throw std::runtime_error("Single-byte JSON acceptance changed");
            for (unsigned second = 0; second < 256; ++second) {
                const std::string pair{static_cast<char>(first), static_cast<char>(second)};
                if (validUtf8(pair) != previousValidation(pair))
                    throw std::runtime_error("Two-byte JSON acceptance changed");
            }
        }
        for (const auto &value : valid) for (std::size_t size = 0; size <= value.size(); ++size) {
            const auto prefix = value.substr(0, size);
            if (validUtf8(prefix) != previousValidation(prefix))
                throw std::runtime_error("Truncated scalar acceptance changed");
        }
        std::cout << "Strict UTF-8 boundaries and previous JSON acceptance passed\n";
        return 0;
    } catch (const std::exception &error) { std::cerr << error.what() << '\n'; return 1; }
}
