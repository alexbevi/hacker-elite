// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <filesystem>
#include <memory>

namespace HackerElite {

class IcuData {
public:
    // Engine-owned data, never a content-pack path. Copies retain the runtime.
    explicit IcuData(const std::filesystem::path &file);

private:
    friend class Message;
    friend class TextBuffer;
    struct Impl;
    std::shared_ptr<const Impl> _impl;
};

} // namespace HackerElite
