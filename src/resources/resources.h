// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "resources/archive.h"

#include <map>
#include <string>

namespace HackerElite {

enum class ResourceVariant { WindowsLinux, MacOS };

class Resources {
public:
    Resources() = default;
    Resources(const Resources &) = delete;
    Resources &operator=(const Resources &) = delete;

    // A failed load leaves no active dataset. The variant describes the assets, not the host OS.
    void load(const std::filesystem::path &directory, ResourceVariant variant);
    std::vector<std::uint8_t> read(std::string_view name) const;

private:
    std::filesystem::path _directory;
    std::map<std::string, std::filesystem::path> _looseFiles;
    std::vector<std::unique_ptr<ResourceArchive>> _archives;
};

} // namespace HackerElite
