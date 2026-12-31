// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "content/catalog.h"
#include "engine/record.h"
#include "ui/font.h"
#include <filesystem>
#include <map>
#include <memory>
#include <optional>
#include <vector>

namespace HackerElite::Engine {
class EntryScript;
struct Source {
    std::string path, code;
};
struct Pack {
    std::string id;
    int width, height;
    std::uint32_t schema;
    std::shared_ptr<const EntryScript> entry;
    Source simulation;
    std::map<std::string, std::string, std::less<>> images;
    std::map<std::string, std::unique_ptr<const Font>, std::less<>> fonts;
    ContentDetail::Catalog catalog;
    std::string gameplay;
};
struct Event {
    std::string name, payload;
    std::uint32_t deadline;
};
struct World {
    static constexpr std::size_t maxEvents = 64;
    PackRecord record;
    std::uint32_t now = 0;
    std::vector<Event> events;
};

Pack loadPack(const std::filesystem::path &root, const std::filesystem::path &icuDataPath);

class SaveFile {
public:
    explicit SaveFile(std::filesystem::path path);
    World restore(const Pack &pack) const;
    void commit(const Pack &pack, const World &world);
private:
    std::filesystem::path _path;
    std::optional<std::string> _original;
};
}
