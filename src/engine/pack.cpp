// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/pack.h"
#include "engine/entry_script.h"
#include "engine/state_key.h"
#include "content/json_detail.h"
#include "content/manifest_detail.h"
#include "content/sha256.h"
#include "scripts/contract.h"
#include <algorithm>
#include <fstream>
#include <cstdio>
#include <set>
#include <stdexcept>

namespace HackerElite::Engine {
namespace {
namespace fs = std::filesystem;
using Json = nlohmann::json;
constexpr std::string_view scriptRuntimeContract = "pack-engine.lua-5.5.1.v8";
constexpr std::size_t maxRecordBytes = 1024 * 1024;

void require(bool condition, const char *message) {
    if (!condition) throw std::runtime_error(message);
}

std::string read(const fs::path &path, std::size_t limit) {
    require(fs::is_regular_file(fs::symlink_status(path)), "Expected a regular file");
    const auto size = fs::file_size(path);
    require(size <= limit, "Pack file exceeds size limit");
    std::ifstream input(path, std::ios::binary);
    std::string bytes(size, '\0');
    require(input.read(bytes.data(), size) && input.peek() == EOF && !input.bad(), "Cannot read stable file");
    return bytes;
}

Json parse(const std::string &bytes, std::string_view label) {
    return ContentDetail::parseJson({reinterpret_cast<const std::uint8_t *>(bytes.data()), bytes.size()}, label);
}

std::int64_t integer(const Json &value) {
    require(value.is_number_integer() && (!value.is_number_unsigned() || value.get<std::uint64_t>() <= INT64_MAX),
            "Expected a signed integer");
    return value.get<std::int64_t>();
}

std::uint32_t number(const Json &value, std::uint32_t minimum = 1, std::uint32_t maximum = UINT32_MAX) {
    const auto n = integer(value);
    require(n >= minimum && n <= maximum, "Integer outside supported range");
    return static_cast<std::uint32_t>(n);
}

fs::path packFile(const fs::path &root, const std::string &path, std::string_view directory,
                  std::string_view extension) {
    require(path.starts_with(directory) && path.ends_with(extension) && path.size() <= 256 &&
            path.find_first_of("\\:") == path.npos && path.find("//") == path.npos,
            "Invalid pack file path");
    fs::path file = root;
    for (const auto &part : fs::path(path)) {
        const auto name = part.string();
        require(validStateKey(name) && name.front() != '.' && name.back() != '.', "Invalid pack file path");
        file /= part;
        require(!fs::is_symlink(fs::symlink_status(file)), "Pack file path contains a link");
    }
    return file;
}

Source source(const fs::path &root, const std::string &path) {
    return {path, read(packFile(root, path, "src/", ".lua"), maxScriptSourceBytes)};
}

void loadImages(Pack &pack, const fs::path &root, const Json &declarations) {
    require(declarations.is_object() && declarations.size() <= 32, "Expected at most 32 entry images");
    std::size_t remainingBytes = 12 * 1024 * 1024;
    for (const auto &[id, value] : declarations.items()) {
        require(validStateKey(id), "Invalid entry image ID");
        const auto path = packFile(root, value.get<std::string>(), "assets/", ".bmp");
        auto bytes = read(path, remainingBytes);
        remainingBytes -= bytes.size();
        pack.images.emplace(id, std::move(bytes));
    }
}

void loadFonts(Pack &pack, const fs::path &root, const Json &declarations) {
    require(declarations.is_object() && declarations.size() <= 4, "Expected at most four entry fonts");
    std::size_t remainingBytes = 4 * 1024 * 1024;
    for (const auto &[id, value] : declarations.items()) {
        require(validStateKey(id) && value.is_object() && value.size() == 2, "Invalid entry font");
        const auto pixels = number(value.at("pixels"), 1, 128);
        const auto path = packFile(root, value.at("file").get<std::string>(), "assets/", ".ttf");
        const auto bytes = read(path, remainingBytes);
        remainingBytes -= bytes.size();
        try {
            auto font = std::make_unique<const Font>(
                std::vector<std::uint8_t>(bytes.begin(), bytes.end()), pixels, 72, 2 * 1024 * 1024);
            font->shapeRun("", {TextDirection::LeftToRight, "Latn", "und"});
            pack.fonts.emplace(id, std::move(font));
        } catch (const std::exception &error) {
            throw std::runtime_error("Entry font " + id + ": " + error.what());
        }
    }
}

ContentDetail::Catalog loadCatalog(const fs::path &root, const std::string &path, const fs::path &icuDataPath) {
    const auto file = packFile(root, path, "locales/", ".json");
    const auto label = "Entry catalog '" + path + "'";
    const auto data = parse(read(file, 1024 * 1024), label);
    std::optional<IcuData> icu;
    auto catalog = ContentDetail::readCatalog(data, "en", label, true, [&]() -> const IcuData * {
        if (!icu) icu.emplace(icuDataPath);
        return &*icu;
    });
    require(!catalog.empty(), "Entry catalog must contain messages");
    return catalog;
}

std::shared_ptr<const EntryScript> entryScript(const fs::path &root, const Json &entry) {
    auto script = source(root, entry.at("script").get<std::string>());
    std::vector<EntryScript::Import> imports;
    if (entry.contains("imports")) {
        const auto &declarations = entry.at("imports");
        require(declarations.is_object() && declarations.size() <= 16, "Expected at most 16 entry imports");
        std::set<std::string> paths{script.path};
        std::size_t totalBytes = script.code.size();
        for (const auto &[name, value] : declarations.items()) {
            require(scriptIdentifier(name), "Invalid entry import name");
            const auto path = value.get<std::string>();
            require(paths.insert(path).second, "Duplicate entry source path");
            auto module = source(root, path);
            totalBytes += module.code.size();
            require(totalBytes <= maxScriptSourceBytes, "Entry source and imports exceed byte limit");
            imports.push_back({name, std::move(module)});
        }
    }
    return std::make_shared<const EntryScript>(std::move(script), std::move(imports));
}

std::optional<std::string> snapshot(const fs::path &path) {
    if (!fs::exists(fs::symlink_status(path))) return {};
    return read(path, maxRecordBytes);
}

std::string encode(const Pack &pack, const World &world) {
    Json fields = Json::object(), events = Json::array();
    for (const auto &[key, field] : world.record.fields)
        std::visit([&](const auto &value) { fields[key] = value; }, field);
    for (const auto &event : world.events)
        events.push_back({{"name", event.name}, {"payload", event.payload}, {"deadline", event.deadline}});
    const Json data{{"format", 1}, {"owner", pack.id}, {"gameplay", pack.gameplay}, {"schema", world.record.schema},
                    {"now", world.now}, {"fields", std::move(fields)}, {"events", std::move(events)}};
    auto bytes = data.dump();
    require(bytes.size() <= maxRecordBytes, "Save exceeds byte limit");
    return bytes;
}
}

Pack loadPack(const fs::path &root, const fs::path &icuDataPath) {
    const auto manifest = parse(read(root / "manifest.json", 65536), "pack manifest");
    require(manifest.is_object() && manifest.size() == 4 && integer(manifest.at("format_version")) == 1,
            "Invalid application manifest");
    const auto &entry = manifest.at("entry");
    const auto &simulation = manifest.at("simulation");
    const auto entryFields = 3u + entry.contains("imports") + entry.contains("images") +
                             entry.contains("fonts") + entry.contains("catalog");
    require(entry.is_object() && entry.size() == entryFields && simulation.is_object() && simulation.size() == 2,
            "Invalid entry or simulation");
    Pack pack;
    pack.id = manifest.at("id").get<std::string>();
    require(validStateKey(pack.id) && pack.id.front() >= 'a' && pack.id.front() <= 'z', "Invalid application ID");
    pack.width = number(entry.at("width"), 1, 4096);
    pack.height = number(entry.at("height"), 1, 4096);
    pack.schema = number(simulation.at("state_schema"));
    pack.entry = entryScript(root, entry);
    if (entry.contains("images")) loadImages(pack, root, entry.at("images"));
    if (entry.contains("fonts")) loadFonts(pack, root, entry.at("fonts"));
    if (entry.contains("catalog")) pack.catalog = loadCatalog(root, entry.at("catalog").get<std::string>(), icuDataPath);
    pack.simulation = source(root, simulation.at("script").get<std::string>());
    const Json identity{{"runtime", scriptRuntimeContract}, {"id", pack.id}, {"simulation", simulation},
                        {"source", ContentDetail::sha256(pack.simulation.code)}};
    pack.gameplay = ContentDetail::sha256(identity.dump());
    return pack;
}

SaveFile::SaveFile(fs::path path) : _path(std::move(path)), _original(snapshot(_path)) {}

World SaveFile::restore(const Pack &pack) const {
    if (!_original) return {};
    const auto data = parse(*_original, "pack save");
    require(data.is_object() && data.size() == 7 && integer(data.at("format")) == 1 && data.at("owner") == pack.id &&
            data.at("gameplay").is_string(), "Invalid save or wrong pack");
    const auto &digest = data.at("gameplay").get_ref<const std::string &>();
    require(digest.size() == 64 && digest.find_first_not_of("0123456789abcdef") == digest.npos, "Invalid gameplay digest");
    World world;
    world.record.schema = number(data.at("schema"), 1, pack.schema);
    world.now = number(data.at("now"), 0);
    const auto &fields = data.at("fields");
    require(fields.is_object() && fields.size() <= PackRecord::maxFields, "Invalid record fields");
    for (const auto &[name, value] : fields.items()) {
        require(validStateKey(name), "Invalid field name");
        if (value.is_string()) {
            auto text = value.get<std::string>();
            require(text.size() <= PackRecord::maxTextBytes, "Field exceeds text limit");
            world.record.fields.emplace(name, std::move(text));
        } else world.record.fields.emplace(name, integer(value));
    }
    const auto &events = data.at("events");
    require(events.is_array() && events.size() <= World::maxEvents, "Invalid event queue");
    for (const auto &item : events) {
        Event event{item.at("name").get<std::string>(), item.at("payload").get<std::string>(), number(item.at("deadline"))};
        require(item.size() == 3 && validStateKey(event.name) && event.payload.size() <= PackRecord::maxTextBytes &&
                (world.events.empty() || event.deadline >= world.events.back().deadline), "Invalid scheduled event");
        world.events.push_back(std::move(event));
    }
    return world;
}

void SaveFile::commit(const Pack &pack, const World &world) {
    auto bytes = encode(pack, world);
    if (_original == bytes && snapshot(_path) == _original) return;
    auto staging = _path;
    staging += ".writing";
    require(fs::create_directory(staging), "Save already in progress");
    struct Cleanup {
        fs::path directory;
        ~Cleanup() {
            std::error_code ignored;
            fs::remove(directory / "record", ignored);
            fs::remove(directory, ignored);
        }
    } cleanup{staging};
    const auto file = staging / "record";
    std::ofstream output(file, std::ios::binary);
    output.write(bytes.data(), bytes.size());
    output.close();
    require(!output.fail(), "Cannot write save");
    require(snapshot(_path) == _original, "Save changed since opening");
    fs::rename(file, _path);
    _original = std::move(bytes);
}
}
