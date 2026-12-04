// SPDX-License-Identifier: GPL-3.0-or-later

#include "resources/lan_definition.h"
#include "debug/log.h"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <locale>
#include <sstream>
#include <stdexcept>

namespace HackerElite {
namespace {

constexpr std::string_view whitespace = " \t\f\v";

std::string_view trimLeading(std::string_view text) {
    const auto start = text.find_first_not_of(whitespace);
    return start == text.npos ? std::string_view{} : text.substr(start);
}

class LanFile {
public:
    LanFile(std::string_view bytes, std::string_view source) : _bytes(bytes), _source(source) {
        if (_bytes.find('\0') != _bytes.npos) fail("embedded NUL");
    }

    std::string_view token() {
        _row = trimLeading(_row);
        const auto result = _row.substr(0, _row.find_first_of(whitespace));
        _row.remove_prefix(result.size());
        return result;
    }

    std::string_view remainder() const { return trimLeading(_row); }

    void keyword(std::string_view expected) {
        if (token() != expected) fail("expected " + std::string(expected));
    }

    std::int32_t integer() {
        auto field = token();
        if (field.starts_with('+')) {
            field.remove_prefix(1);
            if (field.starts_with('-')) fail("expected a signed decimal integer");
        }
        if (field.empty()) fail("expected a signed decimal integer");
        std::int32_t value;
        const auto [end, error] = std::from_chars(field.data(), field.data() + field.size(), value);
        if (error != std::errc{} || end != field.data() + field.size()) fail("expected a signed decimal integer");
        return value;
    }

    float fraction() {
        std::istringstream field{std::string(token())};
        field.imbue(std::locale::classic());
        float value;
        if (!(field >> value) || !field.eof() || !std::isfinite(value)) fail("expected a finite link offset");
        return value;
    }

    void endOfFields() const {
        const auto rest = remainder();
        if (!rest.empty() && rest.front() != ';') fail("unexpected trailing field");
    }

    std::string header(std::string_view tag, std::size_t maximum) {
        startHeader(tag);
        const auto value = remainder();
        if (value.empty() || value.size() > maximum) fail("missing or oversized header value");
        return std::string(value);
    }

    std::int32_t coordinate(std::string_view tag) {
        startHeader(tag);
        const auto value = integer();
        endOfFields();
        return value;
    }

    template<class ReadRow> void section(ReadRow readRow, bool final = false) {
        while (nextRow()) {
            if (_row.front() == '.') return;
            readRow();
        }
        if (!final) fail("missing section terminator");
    }

    [[noreturn]] void fail(const std::string &reason) const {
        throw std::runtime_error(std::string(_source) + ':' + std::to_string(_line) + ": " + reason);
    }

private:
    bool nextRow() {
        while (!_bytes.empty()) {
            ++_line;
            const auto line = _bytes.substr(0, _bytes.find_first_of("\r\n"));
            _bytes.remove_prefix(line.size());
            if (!_bytes.empty()) {
                const auto delimiter = _bytes.front();
                _bytes.remove_prefix(1);
                if (delimiter == '\r' && _bytes.starts_with('\n')) _bytes.remove_prefix(1);
            }
            if (line.size() > 255) fail("line exceeds 255 bytes");
            _row = trimLeading(line);
            if (!_row.empty() && _row.front() != ';') return true;
        }
        return false;
    }

    void startHeader(std::string_view tag) {
        if (!nextRow()) fail("incomplete header");
        keyword(tag);
    }

    std::string_view _bytes, _source, _row;
    std::size_t _line = 0;
};

std::string_view nodeKind(std::string_view token) {
    constexpr std::array<std::string_view, 13> tags{
        "ROUTER", "HUB", "TERMINAL", "MAINSERVER", "AUTHENTICATION", "LOCK", "ISOLATIONBRIDGE",
        "SESSIONKEYSERVER", "RADIOTRANSMITTER", "RADIORECEIVER", "FAXPRINTER", "MODEM", "LOGSERVER"
    };
    const auto match = std::ranges::find_if(tags, [token](auto tag) { return token.find(tag) != token.npos; });
    return match == tags.end() ? std::string_view{} : *match;
}

} // namespace

LanDefinition decodeLanDefinition(std::span<const std::uint8_t> bytes, std::string_view source) {
    const auto text = bytes.empty() ? std::string_view{} :
        std::string_view(reinterpret_cast<const char *>(bytes.data()), bytes.size());
    LanFile file(text, source);
    LanDefinition result{};
    result.source = source;
    result.name = file.header("NAME", 63);
    result.company = file.header("COMPANY", 63);
    result.address = file.header("IP", 23);
    result.x = file.coordinate("XPOS");
    result.y = file.coordinate("YPOS");

    file.section([&] {
        const auto label = file.integer();
        const auto token = file.token();
        if (token.empty()) file.fail("missing LAN node type");
        const auto kind = nodeKind(token);
        if (kind.empty()) {
            HE_DEBUG(1, Debug::Component::Resources, "Skipping unsupported LAN node source=%s label=%d type=%s",
                     std::string(source).c_str(), label, std::string(token).c_str());
            return;
        }
        LanDefinitionNode node{label, file.integer(), file.integer(), file.integer(), kind,
            {file.integer(), file.integer(), file.integer()}, {}};
        if (kind == "MODEM") node.phone = file.remainder();
        else file.endOfFields();
        result.nodes.push_back(std::move(node));
    });
    file.section([&] {
        file.keyword("LINK");
        const LanDefinitionLink::Endpoint from{file.integer(), file.fraction(), file.fraction()};
        const LanDefinitionLink::Endpoint to{file.integer(), file.fraction(), file.fraction()};
        const auto security = file.integer();
        file.endOfFields();
        result.links.push_back({from, to, security});
    });
    file.section([&] {
        file.keyword("VALIDSUBNET");
        const LanDefinition::Subnet subnet{file.integer(), file.integer()};
        file.endOfFields();
        result.subnets.push_back(subnet);
    });
    file.section([&] {
        file.keyword("DATA");
        const auto slot = file.integer();
        result.notes.push_back({slot, std::string(file.remainder())});
    }, true);
    return result;
}

std::vector<LanDefinition> loadLanDefinitions(const Resources::Reader &resources) {
    const auto keys = resources.list("data/lans/", ".txt");
    std::vector<LanDefinition> definitions;
    definitions.reserve(keys.size());
    for (const auto &key : keys)
        definitions.push_back(decodeLanDefinition(resources.read(key), key));
    return definitions;
}

} // namespace HackerElite
