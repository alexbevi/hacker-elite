// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <cstdint>
#include <filesystem>
#include <memory>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace HackerElite {

enum class ResourceVariant { WindowsLinux, MacOS };

class Resources {
    struct Dataset;
public:
    class Reader {
    public:
        Reader() = default;
        bool mounted() const { return bool(_dataset); }
        std::vector<std::uint8_t> read(std::string_view name) const;
        // Archived keys below the directory, then loose-only direct children. Names
        // are normalized and unique. Read each resulting key through this reader.
        std::vector<std::string> list(std::string_view directory, std::string_view fragment) const;
    private:
        friend class Resources;
        explicit Reader(std::shared_ptr<const Dataset> dataset) : _dataset(std::move(dataset)) {}
        std::shared_ptr<const Dataset> _dataset;
    };
    Resources() = default;
    Resources(const Resources &) = delete;
    Resources &operator=(const Resources &) = delete;

    // A failed load leaves no active dataset. The variant describes the assets, not the host OS.
    void load(const std::filesystem::path &directory, ResourceVariant variant);
    std::vector<std::uint8_t> read(std::string_view name) const;
    // Retains this mount across reload/destruction. Loose bytes remain on-demand.
    Reader reader() const { return Reader(_dataset); }

private:
    std::shared_ptr<const Dataset> _dataset;
};

} // namespace HackerElite
