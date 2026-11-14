// SPDX-License-Identifier: GPL-3.0-or-later

#include "resources/resources.h"
#include "resources/detail.h"
#include "debug/log.h"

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
    HE_DEBUG(1, Debug::Component::Resources, "Mounting dataset root=%s variant=%s",
             Detail::pathString(directory).c_str(), variant == ResourceVariant::MacOS ? "macos" : "windows-linux");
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
        HE_DEBUG(2, Debug::Component::Resources, "Mounted archive index=%zu name=%s", i, archiveNames[i]);
    }
    _directory = root;
    _looseFiles = std::move(looseFiles);
    _archives = std::move(archives);
    HE_DEBUG(1, Debug::Component::Resources, "Dataset ready archives=%zu indexed-files=%zu", _archives.size(), _looseFiles.size());
}

std::vector<std::uint8_t> Resources::read(std::string_view name) const {
    if (_archives.empty())
        throw std::runtime_error("No resource dataset loaded");
    const auto normalized = Detail::normalizeResourceName(name, Detail::pathString(_directory));
    const auto loose = _looseFiles.find(normalized);
    if (loose != _looseFiles.end()) {
        if (!std::filesystem::is_regular_file(std::filesystem::symlink_status(loose->second)))
            throw std::runtime_error(Detail::pathString(loose->second) + ": Loose resource is no longer a regular file");
        auto bytes = Detail::readFile(loose->second, Detail::maxResourceBytes);
        HE_DEBUG(3, Debug::Component::Resources, "Read key=%s origin=loose bytes=%zu", normalized.c_str(), bytes.size());
        return bytes;
    }
    for (std::size_t i = 0; i < _archives.size(); ++i) {
        const auto &archive = _archives[i];
        if (archive->contains(normalized)) {
            auto bytes = archive->read(normalized);
            HE_DEBUG(3, Debug::Component::Resources, "Read key=%s origin=%s bytes=%zu", normalized.c_str(), archiveNames[i], bytes.size());
            return bytes;
        }
    }
    HE_DEBUG(1, Debug::Component::Resources, "Resource lookup missed key=%s", normalized.c_str());
    throw std::runtime_error(Detail::pathString(_directory) + ": Resource not found: " + std::string(name));
}

} // namespace HackerElite
