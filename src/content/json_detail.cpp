// SPDX-License-Identifier: GPL-3.0-or-later

#include "content/json_detail.h"

#include <set>
#include <stdexcept>
#include <vector>

namespace HackerElite::ContentDetail {

nlohmann::json parseJson(std::span<const std::uint8_t> bytes, std::string_view context) {
    using Json = nlohmann::json;
    std::vector<std::set<std::string>> keys;
    try {
        return Json::parse(bytes.begin(), bytes.end(), [&](int depth, Json::parse_event_t event, Json &parsed) {
            if (depth > 32)
                throw std::runtime_error("JSON nesting exceeds 32 levels");
            if (event == Json::parse_event_t::object_start)
                keys.emplace_back();
            else if (event == Json::parse_event_t::object_end)
                keys.pop_back();
            else if (event == Json::parse_event_t::key && !keys.back().insert(parsed.get<std::string>()).second)
                throw std::runtime_error("duplicate JSON key '" + parsed.get<std::string>() + "'");
            return true;
        });
    } catch (const Json::parse_error &error) {
        throw std::runtime_error(std::string(context) + ": invalid JSON or UTF-8 at byte " + std::to_string(error.byte)
                                 + " (parse_error " + std::to_string(error.id) + ")");
    } catch (const std::exception &error) {
        throw std::runtime_error(std::string(context) + ": " + error.what());
    }
}

} // namespace HackerElite::ContentDetail
