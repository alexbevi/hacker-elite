// SPDX-License-Identifier: GPL-3.0-or-later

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

GatewayDefinition parseDefinition(Reader &reader) {
    GatewayDefinition entry;
    entry.name = reader.nonEmptyLine();
    if (entry.name.size() > 127)
        reader.fail("gateway name exceeds 127 bytes");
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
    return entry;
}

Reader definitionReader(std::span<const std::uint8_t> bytes) {
    if (bytes.empty() || bytes.size() > Detail::maxResourceBytes)
        throw std::runtime_error("Gateway definitions: expected 1 byte to 64 MiB");
    const std::string_view text(reinterpret_cast<const char *>(bytes.data()), bytes.size());
    if (text.find('\0') != std::string_view::npos)
        throw std::runtime_error("Gateway definitions: embedded NUL byte");
    return Reader(text);
}

constexpr std::size_t maxDefinitionArtworkStem = 255;

bool validArtworkStem(std::string_view stem, std::size_t limit) {
    return !stem.empty() && stem.size() <= limit && std::ranges::none_of(stem, [](unsigned char c) {
        return c < 32 || c == 127 || c == '/' || c == '\\' || c == '.' || c == ':';
    });
}

} // namespace

bool GatewayDefinition::validSnapshot() const {
    const auto validPoint = [](GatewayPoint point) {
        return point.x >= 0 && point.x <= 32767 && point.y >= 0 && point.y <= 32767;
    };
    return !name.empty() && name.size() <= 127 && name.find_first_of("\r\n") == name.npos &&
           name.find('\0') == name.npos && description.size() <= 255 &&
           description.find_first_of("\r\n") == description.npos && description.find('\0') == description.npos &&
           cost >= 0 && cost <= 999999999 && maxUpgrades >= 0 && maxUpgrades <= 999999999 &&
           bandwidth > 0 && bandwidth <= 999999999 && width > 0 && width <= 4096 && height > 0 && height <= 4096 &&
           !cpus.empty() && cpus.size() <= 32 && !memory.empty() && memory.size() <= 1024 && security.size() <= 64 &&
           std::ranges::all_of(cpus, validPoint) && std::ranges::all_of(memory, validPoint) &&
           std::ranges::all_of(security, validPoint) && validPoint(modem) && validPoint(power) &&
           imageIndex < 128 && (artworkStem.empty() ||
                                (imageIndex == 0 && validArtworkStem(artworkStem, maxDefinitionArtworkStem)));
}

std::string GatewayDefinition::artworkPath(std::string_view stem) {
    if (!validArtworkStem(stem, maxDefinitionArtworkStem + 2))
        throw std::runtime_error("Invalid gateway artwork stem");
    return "graphics/gateway/" + std::string(stem) + ".tif";
}

void GatewayDefinitions::load(const Resources &resources) {
    load(resources.reader());
}

void GatewayDefinitions::load(const Resources::Reader &resources) {
    GatewayDefinitions candidate;
    candidate.load(resources.read("data/gatewaydefs.txt"));
    for (const auto &path : resources.list("data/gateways", ".txt")) {
        if (candidate._entries.size() == 128)
            break;
        const auto leaf = std::string_view(path).substr(path.rfind('/') + 1);
        const auto dot = leaf.find('.');
        if (dot == 0 || dot == leaf.npos)
            continue;
        try {
            const auto bytes = resources.read(path);
            auto reader = definitionReader(bytes);
            auto entry = parseDefinition(reader);
            if (entry.cpus.empty() || entry.cpus.size() > 32 || entry.memory.empty() || candidate.find(entry.name))
                continue;
            entry.artworkStem = leaf.substr(0, dot);
            if (entry.validSnapshot()) candidate._entries.push_back(std::move(entry));
        } catch (const std::runtime_error &) {
            // Individual optional definitions do not invalidate the stock table.
        }
    }
    _entries.swap(candidate._entries);
}

void GatewayDefinitions::load(std::span<const std::uint8_t> bytes) {
    auto reader = definitionReader(bytes);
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
        auto entry = parseDefinition(reader);
        entry.imageIndex = static_cast<std::size_t>(i);
        if (std::any_of(entries.begin(), entries.end(), [&](const auto &old) { return old.name == entry.name; }))
            reader.fail("duplicate gateway name");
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
