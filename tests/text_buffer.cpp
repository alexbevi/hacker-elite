// SPDX-License-Identifier: GPL-3.0-or-later

#include "i18n/text_buffer.h"
#include "i18n/message.h"

#include <charconv>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <limits>
#include <optional>
#include <sstream>
#include <stdexcept>

namespace {

using namespace HackerElite;

void require(bool condition, const char *reason) {
    if (!condition) throw std::runtime_error(reason);
}

void state(const TextBuffer &text, std::string_view expected, std::vector<std::size_t> offsets, std::size_t caret) {
    require(text.text() == expected && text.byteOffsets() == offsets && text.caret() == caret,
            "Text, grapheme boundaries or caret differ from the expected edit");
}

template<class F> void rejects(TextBuffer &text, F operation, std::string_view diagnostic) {
    const auto before = text;
    try { operation(); }
    catch (const std::exception &error) {
        require(std::string_view(error.what()).find(diagnostic) != std::string_view::npos,
                "Rejection did not identify the expected contract");
        state(text, before.text(), before.byteOffsets(), before.caret());
        return;
    }
    throw std::runtime_error("Invalid text edit was accepted");
}

void edits(const IcuData &data) {
    TextBuffer text(data, "e\u0301👩🏽‍💻🇨🇦");
    state(text, "e\u0301👩🏽‍💻🇨🇦", {0, 3, 18, 26}, 3);
    for (std::size_t i = 0; i <= text.graphemes(); ++i)
        require(text.reveal(i).size() == text.byteOffsets()[i], "Reveal split a grapheme");
    require(text.reveal(std::numeric_limits<std::size_t>::max()) == text.text(), "Reveal did not clamp");
    text.movePrevious(); text.erasePrevious();
    state(text, "e\u0301🇨🇦", {0, 3, 11}, 1);
    text.eraseNext();
    state(text, "e\u0301", {0, 3}, 1);
    text.erasePrevious(); text.erasePrevious(); text.eraseNext(); text.movePrevious();
    state(text, "", {0}, 0);
    text.insert("a"); text.insert("\u0301");
    state(text, "a\u0301", {0, 3}, 1);
    text.setCaret(0); text.insert(text.text());
    state(text, "a\u0301a\u0301", {0, 3, 6}, 1);
    text.replace(0, 2, "é");
    state(text, "é", {0, 2}, 1);
    text.moveNext();
    rejects(text, [&] { text.setCaret(2); }, "Caret exceeds");
    rejects(text, [&] { text.replace(1, 0, "x"); }, "range exceeds");
    rejects(text, [&] { text.replace(0, 2, "x"); }, "range exceeds");
    for (const auto &invalid : {std::string("\xc0\xaf", 2), std::string("\xed\xa0\x80", 3),
                               std::string("\xf4\x90\x80\x80", 4), std::string("\xe2\x82", 2)})
        rejects(text, [&] { text.insert(invalid); }, "Invalid UTF-8");
    rejects(text, [&] { text.insert(std::string("a\0b", 3)); }, "NUL");
    rejects(text, [&] { text.insert(std::string(1024 * 1024, 'x')); }, "1 MiB");

    TextBuffer joined(data, "👩💻");
    joined.setCaret(1); joined.insert("\u200d");
    state(joined, "👩‍💻", {0, 11}, 1);
    TextBuffer flags(data, "🇨x🇦");
    flags.setCaret(1); flags.eraseNext();
    state(flags, "🇨🇦", {0, 8}, 1);
    TextBuffer prepend(data, "a\u0301");
    prepend.setCaret(0); prepend.insert("\u0600");
    state(prepend, "\u0600a\u0301", {0, 5}, 1);
    TextBuffer newline(data, "A\r\nB");
    newline.setCaret(2); newline.erasePrevious();
    state(newline, "AB", {0, 1, 2}, 1);
    const auto original = joined;
    auto copy = joined;
    copy.replace(0, 1, "changed");
    state(original, "👩‍💻", {0, 11}, 1);

    TextBuffer maximum(data, std::string(1024 * 1024, 'x'));
    require(maximum.graphemes() == 1024 * 1024, "Maximum supported text failed segmentation");
    rejects(maximum, [&] { maximum.insert("x"); }, "1 MiB");
    maximum.replace(0, maximum.graphemes(), "ok");
    state(maximum, "ok", {0, 1, 2}, 2);
}

// The test encoder is independent of ICU's UTF-8 reader.
void appendScalar(std::string &text, std::uint32_t scalar) {
    require(scalar <= 0x10ffff && !(scalar >= 0xd800 && scalar <= 0xdfff), "Invalid conformance scalar");
    if (scalar <= 0x7f) text += static_cast<char>(scalar);
    else {
        const int count = scalar <= 0x7ff ? 2 : scalar <= 0xffff ? 3 : 4;
        text += static_cast<char>((count == 2 ? 0xc0 : count == 3 ? 0xe0 : 0xf0) | (scalar >> (6 * (count - 1))));
        for (int i = count - 2; i >= 0; --i)
            text += static_cast<char>(0x80 | ((scalar >> (6 * i)) & 0x3f));
    }
}

void conformance(const IcuData &data, const std::filesystem::path &file) {
    std::ifstream input(file);
    require(static_cast<bool>(input), "Could not open pinned grapheme test data");
    std::size_t matched = 0, nulRejected = 0, lineNumber = 0;
    std::string line;
    while (std::getline(input, line)) {
        ++lineNumber;
        std::istringstream tokens(line.substr(0, line.find('#')));
        std::string token, bytes;
        std::vector<std::size_t> expected;
        while (tokens >> token) {
            if (token == "÷") expected.push_back(bytes.size());
            else if (token != "×") {
                std::uint32_t scalar = 0;
                const auto parsed = std::from_chars(token.data(), token.data() + token.size(), scalar, 16);
                require(parsed.ec == std::errc{} && parsed.ptr == token.data() + token.size(), "Invalid conformance token");
                appendScalar(bytes, scalar);
            }
        }
        if (expected.empty()) continue;
        if (bytes.find('\0') != bytes.npos) {
            TextBuffer original(data, "unchanged");
            rejects(original, [&] { original.replace(0, original.graphemes(), bytes); }, "NUL");
            ++nulRejected;
            continue;
        }
        const TextBuffer actual(data, bytes);
        if (actual.byteOffsets() != expected)
            throw std::runtime_error("Grapheme conformance failed at line " + std::to_string(lineNumber));
        ++matched;
    }
    require(input.eof() && matched > 500, "Incomplete grapheme conformance input");
    std::cout << matched << " Unicode grapheme vectors matched; " << nulRejected << " NUL vectors rejected by input policy\n";
}

void run(const std::filesystem::path &dataFile, const std::filesystem::path &vectors) {
    std::optional<TextBuffer> retained;
    std::optional<Message> message;
    {
        IcuData data(dataFile);
        edits(data);
        conformance(data, vectors);
        message.emplace(data, "en", "{name}", MessageSignature{{"name", ArgumentType::String}});
        retained.emplace(data, message->format({{"name", std::string("e\u0301")}}));
        auto moved = std::move(data);
        rejects(*retained, [&] { TextBuffer invalid(data, "x"); }, "Missing ICU data owner");
    }
    retained->insert(message->format({{"name", std::string("!")}}));
    message.reset();
    retained->insert("?");
    state(*retained, "e\u0301!?", {0, 3, 4, 5}, 3);
    retained.reset();
    const IcuData restarted(dataFile);
    const TextBuffer fresh(restarted, "fresh");
    require(fresh.graphemes() == 5, "Text segmentation failed after runtime cleanup");
}

} // namespace

#ifdef _WIN32
int wmain(int argc, wchar_t *argv[]) {
#else
int main(int argc, char *argv[]) {
#endif
    try {
        if (argc != 3) return 2;
        run(std::filesystem::path(argv[1]), std::filesystem::path(argv[2]));
        std::cout << "Text buffer contracts passed\n";
        return 0;
    } catch (const std::exception &error) {
        std::cerr << "Text buffer contract: " << error.what() << '\n';
        return 1;
    }
}
