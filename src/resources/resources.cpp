// SPDX-License-Identifier: GPL-3.0-or-later

#include "resources/resources.h"
#include "resources/detail.h"

#include <array>
#include <set>
#include <stdexcept>

namespace HackerElite {
namespace {

constexpr std::array archiveNames = {
    "data.dat", "graphics.dat", "loading.dat", "sounds.dat", "music.dat", "fonts.dat",
    "patch.dat", "patch2.dat", "patch3.dat"};

void indexDirectory(const std::filesystem::path &root, const std::filesystem::path &directory,
                    int depth, std::set<std::string> &names,
                    std::map<std::string, std::filesystem::path> &files) {
    for (const auto &entry : std::filesystem::directory_iterator(directory)) {
        const auto status = entry.symlink_status();
        if (!std::filesystem::is_regular_file(status) && !std::filesystem::is_directory(status))
            continue;
        const auto relative = entry.path().lexically_relative(root).generic_u8string();
        const auto name = Detail::normalizeResourceName(std::string(relative.begin(), relative.end()),
                                                        Detail::pathString(root));
        if (!names.insert(name).second)
            throw std::runtime_error(Detail::pathString(root) + ": Ambiguous loose resource name: " + name);
        if (std::filesystem::is_directory(status)) {
            if (depth > 1)
                indexDirectory(root, entry.path(), depth - 1, names, files);
        } else {
            files.emplace(name, entry.path());
        }
    }
}

} // namespace

void Resources::load(const std::filesystem::path &directory, ResourceVariant variant) {
    _archives.clear();
    _looseFiles.clear();
    _directory.clear();

    const auto root = std::filesystem::canonical(directory);
    std::map<std::string, std::filesystem::path> looseFiles;
    std::set<std::string> names;
    indexDirectory(root, root, 4, names, looseFiles);

    const std::size_t count = variant == ResourceVariant::MacOS ? 6 : archiveNames.size();
    std::vector<std::unique_ptr<ResourceArchive>> archives;
    for (std::size_t i = 0; i < count; ++i) {
        const auto file = looseFiles.find(archiveNames[i]);
        if (file == looseFiles.end())
            throw std::runtime_error(Detail::pathString(root) + ": Missing required archive: " + archiveNames[i]);
        archives.push_back(std::make_unique<ResourceArchive>(file->second));
    }
    _directory = root;
    _looseFiles = std::move(looseFiles);
    _archives = std::move(archives);
}

std::vector<std::uint8_t> Resources::read(std::string_view name) const {
    if (_archives.empty())
        throw std::runtime_error("No resource dataset loaded");
    const auto normalized = Detail::normalizeResourceName(name, Detail::pathString(_directory));
    const auto loose = _looseFiles.find(normalized);
    if (loose != _looseFiles.end()) {
        if (!std::filesystem::is_regular_file(std::filesystem::symlink_status(loose->second)))
            throw std::runtime_error(Detail::pathString(loose->second) + ": Loose resource is no longer a regular file");
        return Detail::readFile(loose->second, Detail::maxResourceBytes);
    }
    for (const auto &archive : _archives) {
        if (archive->contains(normalized))
            return archive->read(normalized);
    }
    throw std::runtime_error(Detail::pathString(_directory) + ": Resource not found: " + std::string(name));
}

} // namespace HackerElite
