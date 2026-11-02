// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <cstdint>
#include <filesystem>
#include <map>
#include <memory>
#include <string>
#include <string_view>
#include <variant>

namespace HackerElite {

enum class ArgumentType { String, Integer, Number };
using MessageSignature = std::map<std::string, ArgumentType, std::less<>>;
using MessageArgument = std::variant<std::string, std::int64_t, double>;
using MessageArguments = std::map<std::string, MessageArgument, std::less<>>;

class IcuData {
public:
    // Engine-owned data, never a content-pack path. Copies/messages share its lifetime.
    explicit IcuData(const std::filesystem::path &file);

private:
    friend class Message;
    struct Impl;
    std::shared_ptr<const Impl> _impl;
};

class Message {
public:
    // Validates every branch before publication. Uses stable ICU MessageFormat 1.
    Message(const IcuData &data, std::string_view locale, std::string_view pattern,
            MessageSignature signature);
    std::string format(const MessageArguments &arguments) const;

private:
    struct Impl;
    std::shared_ptr<const Impl> _impl;
};

} // namespace HackerElite
