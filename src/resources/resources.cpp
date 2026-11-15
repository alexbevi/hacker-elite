// SPDX-License-Identifier: GPL-3.0-or-later

#include "resources/resources.h"
#include "resources/archive.h"
#include "resources/detail.h"
#include "debug/log.h"

#include <array>
#include <map>
#include <set>
#include <stdexcept>

namespace HackerElite {
struct Resources::Dataset {
    std::filesystem::path directory;
    std::map<std::string, std::filesystem::path> looseFiles;
    std::vector<std::unique_ptr<ResourceArchive>> archives;
};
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
    _dataset.reset();

    const auto root = std::filesystem::canonical(directory);
    auto dataset = std::make_shared<Dataset>();
    dataset->directory = root;
    std::set<std::string> names;
    indexDirectory(root, root, 4, names, dataset->looseFiles);

    const std::size_t count = variant == ResourceVariant::MacOS ? 6 : archiveNames.size();
    for (std::size_t i = 0; i < count; ++i) {
        const auto file = dataset->looseFiles.find(archiveNames[i]);
        if (file == dataset->looseFiles.end())
            throw std::runtime_error(Detail::pathString(root) + ": Missing required archive: " + archiveNames[i]);
        dataset->archives.push_back(std::make_unique<ResourceArchive>(file->second));
        HE_DEBUG(2, Debug::Component::Resources, "Mounted archive index=%zu name=%s", i, archiveNames[i]);
    }
    HE_DEBUG(1, Debug::Component::Resources, "Dataset ready archives=%zu indexed-files=%zu", dataset->archives.size(), dataset->looseFiles.size());
    _dataset = std::move(dataset);
}

std::vector<std::uint8_t> Resources::read(std::string_view name) const {
    return reader().read(name);
}

std::vector<std::uint8_t> Resources::Reader::read(std::string_view name) const {
    if (!_dataset)
        throw std::runtime_error("No resource dataset loaded");
    const auto &dataset = *_dataset;
    const auto normalized = Detail::normalizeResourceName(name, Detail::pathString(dataset.directory));
    const auto loose = dataset.looseFiles.find(normalized);
    if (loose != dataset.looseFiles.end()) {
        if (!std::filesystem::is_regular_file(std::filesystem::symlink_status(loose->second)))
            throw std::runtime_error(Detail::pathString(loose->second) + ": Loose resource is no longer a regular file");
        auto bytes = Detail::readFile(loose->second, Detail::maxResourceBytes);
        HE_DEBUG(3, Debug::Component::Resources, "Read key=%s origin=loose bytes=%zu", normalized.c_str(), bytes.size());
        return bytes;
    }
    for (std::size_t i = 0; i < dataset.archives.size(); ++i) {
        const auto &archive = dataset.archives[i];
        if (archive->contains(normalized)) {
            auto bytes = archive->read(normalized);
            HE_DEBUG(3, Debug::Component::Resources, "Read key=%s origin=%s bytes=%zu", normalized.c_str(), archiveNames[i], bytes.size());
            return bytes;
        }
    }
    HE_DEBUG(1, Debug::Component::Resources, "Resource lookup missed key=%s", normalized.c_str());
    throw std::runtime_error(Detail::pathString(dataset.directory) + ": Resource not found: " + std::string(name));
}

} // namespace HackerElite
