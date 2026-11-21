// SPDX-License-Identifier: GPL-3.0-or-later

#include "resources/resources.h"
#include "resources/archive.h"
#include "resources/detail.h"
#include "debug/log.h"

#include <algorithm>
#include <array>
#include <map>
#include <set>
#include <stdexcept>

namespace HackerElite {
namespace {
struct LooseFile {
    std::filesystem::path path;
    std::size_t discoveryOrder;
};
}

struct Resources::Dataset {
    std::filesystem::path directory;
    std::map<std::string, LooseFile> looseFiles;
    std::vector<std::unique_ptr<ResourceArchive>> archives;
};
namespace {

constexpr std::array archiveNames = {
    "data.dat", "graphics.dat", "loading.dat", "sounds.dat", "music.dat", "fonts.dat",
    "patch.dat", "patch2.dat", "patch3.dat"};

void indexDirectory(const std::filesystem::path &root, const std::filesystem::path &directory,
                    int depth, std::set<std::string> &names,
                    std::map<std::string, LooseFile> &files) {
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
            files.emplace(name, LooseFile{entry.path(), files.size()});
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
        dataset->archives.push_back(std::make_unique<ResourceArchive>(file->second.path));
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
        if (!std::filesystem::is_regular_file(std::filesystem::symlink_status(loose->second.path)))
            throw std::runtime_error(Detail::pathString(loose->second.path) + ": Loose resource is no longer a regular file");
        auto bytes = Detail::readFile(loose->second.path, Detail::maxResourceBytes);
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

std::vector<std::string> Resources::Reader::list(std::string_view directory, std::string_view fragment) const {
    if (!_dataset)
        throw std::runtime_error("No resource dataset loaded");
    const auto &dataset = *_dataset;
    const auto label = Detail::pathString(dataset.directory);
    auto prefix = Detail::normalizeResourceName(directory, label);
    if (prefix.back() != '/') prefix += '/';
    const auto needle = Detail::normalizeResourceName(fragment, label);

    struct ArchiveKey {
        std::size_t insertionOrder;
        std::string_view name;
        ArchiveKey *left = nullptr, *right = nullptr;
    };
    std::map<std::string_view, ArchiveKey> keys;
    for (const auto &archive : dataset.archives)
        for (const auto name : archive->membersWithPrefix(prefix))
            keys.try_emplace(name, ArchiveKey{keys.size(), name});

    // The native index visits parent, left, right. Inside the requested key
    // interval, the first inserted key is the root of each subtree. Rebuild
    // those links from sorted keys without repeated walks down an unbalanced tree.
    std::vector<ArchiveKey *> rightSpine;
    for (auto &[name, key] : keys) {
        while (!rightSpine.empty() && rightSpine.back()->insertionOrder > key.insertionOrder) {
            key.left = rightSpine.back();
            rightSpine.pop_back();
        }
        if (!rightSpine.empty()) rightSpine.back()->right = &key;
        rightSpine.push_back(&key);
    }

    std::vector<std::string> names;
    std::vector<const ArchiveKey *> pending;
    if (!rightSpine.empty()) pending.push_back(rightSpine.front());
    while (!pending.empty()) {
        const auto *key = pending.back();
        pending.pop_back();
        if (key->name.find(needle) != std::string_view::npos) names.emplace_back(key->name);
        if (key->right) pending.push_back(key->right);
        if (key->left) pending.push_back(key->left);
    }

    using LooseMatch = std::pair<std::size_t, std::string_view>;
    std::vector<LooseMatch> looseMatches;
    for (auto it = dataset.looseFiles.lower_bound(prefix);
         it != dataset.looseFiles.end() && it->first.starts_with(prefix); ++it) {
        const auto leaf = std::string_view(it->first).substr(prefix.size());
        if (leaf.find('/') == leaf.npos && leaf.find(needle) != leaf.npos && !keys.contains(it->first))
            looseMatches.emplace_back(it->second.discoveryOrder, it->first);
    }
    std::ranges::sort(looseMatches, {}, &LooseMatch::first);
    for (const auto &match : looseMatches) names.emplace_back(match.second);
    return names;
}

} // namespace HackerElite
