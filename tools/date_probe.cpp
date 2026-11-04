// SPDX-License-Identifier: GPL-3.0-or-later

#include "game/game_date_text.h"
#include "resources/detail.h"

#include <nlohmann/json.hpp>

#include <charconv>
#include <iostream>

namespace {

template<class T> T decimal(std::string_view text) {
    T value{};
    const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), value);
    if (error != std::errc{} || end != text.data() + text.size())
        throw std::runtime_error("Invalid decimal calendar argument");
    return value;
}

nlohmann::json selection(const HackerElite::CatalogSelection &value) {
    return {{"text", value.message.text}, {"locale", value.message.locale},
            {"provider", value.provider}, {"fallback", value.message.usedFallback}};
}

} // namespace

#ifdef _WIN32
int wmain(int argc, wchar_t *argv[]) {
#else
int main(int argc, char *argv[]) {
#endif
    try {
        using namespace HackerElite;
        const auto argument = [&](int i) { return Detail::pathString(std::filesystem::path(argv[i])); };
        const bool encode = argc > 1 && argument(1) == "--encode";
        const bool decode = argc > 1 && argument(1) == "--decode";
        const int next = encode ? 8 : 3;
        if ((!encode && !decode) || argc < next
            || (argc != next && (argc < next + 4 || argument(next) != "--format"))) {
            std::cerr << "Usage: hacker-elite-date-probe --decode SECONDS\n"
                         "       hacker-elite-date-probe --encode YEAR MONTH DAY HOUR MINUTE SECOND\n"
                         "Append --format ICU_DATA_FILE LOCALE PACK_DIRECTORY... for catalog text.\n";
            return 2;
        }
        const auto date = [&] {
            if (decode) return GameDate(decimal<std::uint32_t>(argument(2)));
            const auto value = GameDate::fromFields({decimal<int>(argument(2)), decimal<int>(argument(3)),
                decimal<int>(argument(4)), decimal<int>(argument(5)), decimal<int>(argument(6)),
                decimal<int>(argument(7))});
            if (!value) throw std::runtime_error("Calendar fields are invalid or exceed the serial range");
            return *value;
        }();
        const auto f = date.fields();
        nlohmann::json output{{"calendar", "uplink-360"}, {"seconds", date.seconds()},
            {"fields", {{"year", f.year}, {"month", f.month}, {"day", f.day},
                        {"hour", f.hour}, {"minute", f.minute}, {"second", f.second}}}};
        if (argc != next) {
            const IcuData data{std::filesystem::path(argv[next + 1])};
            std::vector<std::filesystem::path> directories;
            for (int i = next + 3; i < argc; ++i) directories.emplace_back(argv[i]);
            const auto catalogs = CatalogSet::load(directories, &data);
            const auto text = formatGameDate(catalogs, argument(next + 2), date);
            output["formatted"] = {{"short", selection(text.shortText)},
                                   {"long", selection(text.longText)}, {"month", selection(text.month)}};
        }
        std::cout << output.dump(2) << '\n';
        return 0;
    } catch (const std::exception &error) {
        std::cerr << "Date probe: " << error.what() << '\n';
        return 1;
    }
}
