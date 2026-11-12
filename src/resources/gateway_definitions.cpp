/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

#include "resources/gateway_definitions.h"
#include "resources/detail.h"
#include "resources/resources.h"

#include <algorithm>
#include <array>
#include <stdexcept>

namespace HackerElite {
namespace {

constexpr std::string_view whitespace = " \t\r\n\f\v";

class Tokens {
public:
    explicit Tokens(std::string_view text) : _text(text) {}

    std::string_view next() {
        const auto start = _text.find_first_not_of(whitespace);
        if (start == std::string_view::npos) {
            _text = {};
            return {};
        }
        _text.remove_prefix(start);
        const auto end = _text.find_first_of(whitespace);
        const auto token = _text.substr(0, end);
        _text.remove_prefix(token.size());
        return token;
    }

    std::string_view remainder() const {
        const auto start = _text.find_first_not_of(whitespace);
        return start == std::string_view::npos ? std::string_view{} : _text.substr(start);
    }

    bool empty() const { return remainder().empty(); }

private:
    std::string_view _text;
};

class Reader {
public:
    explicit Reader(std::string_view text) : _text(text) {}

    std::string_view line() {
        if (_text.empty())
            fail("unexpected end of file");
        ++_line;
        const auto end = _text.find_first_of("\r\n");
        const auto result = _text.substr(0, end);
        _text.remove_prefix(result.size());
        if (!_text.empty()) {
            const auto separator = _text.front();
            _text.remove_prefix(1);
            if (separator == '\r' && !_text.empty() && _text.front() == '\n')
                _text.remove_prefix(1);
        }
        return result;
    }

    std::string_view nonEmptyLine() {
        for (;;) {
            const auto result = line();
            if (!Tokens(result).empty())
                return result;
        }
    }

    int number(Tokens &tokens) const {
        const auto token = tokens.next();
        if (token.empty() || token.size() > 9)
            fail("expected an unsigned number of at most nine digits");
        int value = 0;
        for (const char c : token) {
            if (c < '0' || c > '9')
                fail("expected an unsigned number of at most nine digits");
            value = value * 10 + (c - '0');
        }
        return value;
    }

    std::vector<GatewayPoint> locations(std::string_view label, int count) {
        std::vector<GatewayPoint> result;
        if (!count)
            return result;
        Tokens tokens(nonEmptyLine());
        if (tokens.next() != label)
            fail("expected slot label " + std::string(label));
        result.reserve(static_cast<std::size_t>(count));
        for (int i = 0; i < count; ++i) {
            if (tokens.empty())
                tokens = Tokens(nonEmptyLine());
            const GatewayPoint point{number(tokens), number(tokens)};
            if (point.x > 32767 || point.y > 32767)
                fail("slot coordinate exceeds 32767");
            result.push_back(point);
        }
        if (!tokens.empty())
            fail("extra slot coordinates");
        return result;
    }

    [[noreturn]] void fail(const std::string &reason) const {
        throw std::runtime_error("Gateway definitions: line " + std::to_string(_line) + ": " + reason);
    }

private:
    std::string_view _text;
    std::size_t _line = 0;
};

} // namespace

void GatewayDefinitions::load(const Resources &resources) {
    const auto bytes = resources.read("data/gatewaydefs.txt");
    load(bytes);
}

void GatewayDefinitions::load(std::span<const std::uint8_t> bytes) {
    if (bytes.empty() || bytes.size() > Detail::maxResourceBytes)
        throw std::runtime_error("Gateway definitions: expected 1 byte to 64 MiB");
    const std::string_view text(reinterpret_cast<const char *>(bytes.data()), bytes.size());
    if (text.find('\0') != std::string_view::npos)
        throw std::runtime_error("Gateway definitions: embedded NUL byte");
    Reader reader(text);
    reader.line(); // Column headings precede the count, even when empty.
    Tokens header(reader.nonEmptyLine());
    if (header.next() != "numgateways")
        reader.fail("expected numgateways");
    const auto count = reader.number(header);
    if (count < 1 || count > 128 || !header.empty())
        reader.fail("expected 1..128 gateways and no extra count fields");

    std::vector<GatewayDefinition> entries;
    entries.reserve(static_cast<std::size_t>(count));
    for (int i = 0; i < count; ++i) {
        GatewayDefinition entry;
        entry.name = reader.nonEmptyLine();
        entry.imageIndex = static_cast<std::size_t>(i);
        if (entry.name.size() > 127)
            reader.fail("gateway name exceeds 127 bytes");
        if (std::any_of(entries.begin(), entries.end(), [&](const auto &old) { return old.name == entry.name; }))
            reader.fail("duplicate gateway name");
        Tokens values(reader.nonEmptyLine());
        std::array<int, 8> fields{};
        for (auto &field : fields)
            field = reader.number(values);
        if (fields[1] > 64 || fields[2] > 1024 || fields[4] > 64 || fields[5] < 1 || fields[6] < 1 || fields[7] < 1 ||
            fields[6] > 4096 || fields[7] > 4096)
            reader.fail("invalid slot count, bandwidth or dimensions");
        const auto description = values.remainder();
        if (description.size() > 255)
            reader.fail("gateway description exceeds 255 bytes");
        entry.description = description;
        entry.cost = fields[0];
        entry.maxUpgrades = fields[3];
        entry.bandwidth = fields[5];
        entry.width = fields[6];
        entry.height = fields[7];
        entry.cpus = reader.locations("cpu", fields[1]);
        entry.memory = reader.locations("mem", fields[2]);
        entry.security = reader.locations("sec", fields[4]);
        entry.modem = reader.locations("modem", 1).front();
        entry.power = reader.locations("power", 1).front();
        entries.push_back(std::move(entry));
    }
    _entries.swap(entries);
}

const GatewayDefinition *GatewayDefinitions::find(std::string_view name) const {
    const auto found =
        std::find_if(_entries.begin(), _entries.end(), [&](const auto &entry) { return entry.name == name; });
    return found == _entries.end() ? nullptr : &*found;
}

} // namespace HackerElite
