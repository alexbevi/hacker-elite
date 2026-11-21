// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <cstdint>
#include <filesystem>
#include <memory>
#include <string_view>
#include <vector>

namespace HackerElite {

class ResourceArchive {
public:
    explicit ResourceArchive(const std::filesystem::path &path);
    ~ResourceArchive();
    ResourceArchive(const ResourceArchive &) = delete;
    ResourceArchive &operator=(const ResourceArchive &) = delete;

    bool contains(std::string_view name) const;
    std::vector<std::uint8_t> read(std::string_view name) const;
    // Borrowed normalized names in physical member order.
    std::vector<std::string_view> membersWithPrefix(std::string_view normalizedPrefix) const;

private:
    struct Impl;
    std::unique_ptr<Impl> _impl;
};

} // namespace HackerElite
