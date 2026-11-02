// SPDX-License-Identifier: GPL-3.0-or-later

#include "i18n/message.h"
#include "resources/detail.h"

#include <miniz.h>
#include <unicode/locid.h>
#include <unicode/messagepattern.h>
#include <unicode/msgfmt.h>
#include <unicode/uclean.h>
#include <unicode/udata.h>
#include <unicode/ustring.h>

#include <algorithm>
#include <cmath>
#include <cstring>
#include <mutex>
#include <set>
#include <stdexcept>
#include <vector>

namespace HackerElite {
namespace {

constexpr std::size_t maxTextBytes = 65536;
constexpr std::int64_t maxExactInteger = 9007199254740991LL;
std::mutex runtimeMutex;
bool runtimeActive = false;

void checked(UErrorCode status, std::string_view operation) {
    if (U_FAILURE(status))
        throw std::runtime_error(std::string(operation) + ": " + u_errorName(status));
}

icu::UnicodeString unicode(std::string_view text, std::string_view label) {
    if (text.size() > maxTextBytes || text.find('\0') != std::string_view::npos)
        throw std::runtime_error(std::string(label) + ": Expected at most 65536 UTF-8 bytes without NUL");
    std::vector<UChar> buffer(text.size() + 1);
    int32_t length = 0;
    UErrorCode status = U_ZERO_ERROR;
    u_strFromUTF8(buffer.data(), static_cast<int32_t>(buffer.size()), &length,
                  text.data(), static_cast<int32_t>(text.size()), &status);
    checked(status, label);
    return {buffer.data(), length};
}

std::string utf8(const icu::UnicodeString &text) {
    std::string result;
    text.toUTF8String(result);
    return result;
}

bool argumentName(std::string_view name) {
    return !name.empty() && name.size() <= 64 && name.front() >= 'a' && name.front() <= 'z'
        && std::all_of(name.begin(), name.end(), [](char c) {
            return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z')
                || (c >= '0' && c <= '9') || c == '_';
        });
}

icu::Locale messageLocale(std::string_view tag) {
    if (tag.empty() || tag.size() > 32 || !std::all_of(tag.begin(), tag.end(), [](char c) {
            return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-';
        }))
        throw std::runtime_error("Message locale: Expected a lowercase language tag of at most 32 bytes");
    UErrorCode status = U_ZERO_ERROR;
    auto locale = icu::Locale::forLanguageTag(icu::StringPiece(tag.data(), static_cast<int32_t>(tag.size())), status);
    checked(status, "Message locale");
    int32_t count = 0;
    const auto *available = icu::Locale::getAvailableLocales(count);
    const bool supported = std::any_of(available, available + count, [&](const auto &entry) {
        return std::strcmp(entry.getLanguage(), locale.getLanguage()) == 0;
    });
    if (locale.isBogus() || !*locale.getLanguage() || !supported)
        throw std::runtime_error("Message locale: Language is absent from the pinned ICU data");
    return locale;
}

void validatePattern(const icu::UnicodeString &pattern, const MessageSignature &signature) {
    if (signature.size() > 64)
        throw std::runtime_error("Message signature: At most 64 arguments are supported");
    for (const auto &[name, type] : signature) {
        if (!argumentName(name) || (type != ArgumentType::String && type != ArgumentType::Integer
                                   && type != ArgumentType::Number))
            throw std::runtime_error("Message signature: Invalid argument name or type");
    }
    UErrorCode status = U_ZERO_ERROR;
    UParseError error{};
    icu::MessagePattern parsed(pattern, &error, status);
    if (U_FAILURE(status))
        throw std::runtime_error("Message pattern at UTF-16 offset " + std::to_string(error.offset)
                                 + ": " + u_errorName(status));
    std::set<std::string, std::less<>> used;
    int references = 0;
    for (int32_t i = 0; i < parsed.countParts(); ++i) {
        const auto &part = parsed.getPart(i);
        if (part.getType() == UMSGPAT_PART_TYPE_ARG_INT || part.getType() == UMSGPAT_PART_TYPE_ARG_DOUBLE) {
            const auto value = parsed.getNumericValue(part);
            if (!std::isfinite(value) || std::abs(value) > static_cast<double>(maxExactInteger))
                throw std::runtime_error("Message pattern: Numeric selector/offset exceeds the exact integer range");
        }
        if (part.getType() == UMSGPAT_PART_TYPE_MSG_START && part.getValue() > 16)
            throw std::runtime_error("Message pattern: Nesting exceeds 16 levels");
        if (part.getType() != UMSGPAT_PART_TYPE_ARG_START)
            continue;
        if (++references > 256)
            throw std::runtime_error("Message pattern: More than 256 argument references");
        const auto &namePart = parsed.getPart(i + 1);
        if (namePart.getType() != UMSGPAT_PART_TYPE_ARG_NAME)
            throw std::runtime_error("Message pattern: Positional arguments are unsupported");
        const auto name = utf8(parsed.getSubstring(namePart));
        const auto declared = signature.find(name);
        if (declared == signature.end())
            throw std::runtime_error("Message pattern: Undeclared argument " + name);
        used.insert(name);
        const auto type = part.getArgType();
        const bool numeric = declared->second != ArgumentType::String;
        if (type == UMSGPAT_ARG_TYPE_NONE)
            continue;
        if (type == UMSGPAT_ARG_TYPE_SELECT && !numeric)
            continue;
        if ((type == UMSGPAT_ARG_TYPE_PLURAL || type == UMSGPAT_ARG_TYPE_SELECTORDINAL) && numeric)
            continue;
        if (type == UMSGPAT_ARG_TYPE_SIMPLE && numeric
            && parsed.getSubstring(parsed.getPart(i + 2)) == icu::UnicodeString(u"number")) {
            const auto &style = parsed.getPart(i + 3);
            if (style.getType() == UMSGPAT_PART_TYPE_ARG_LIMIT)
                continue;
            auto value = parsed.getSubstring(style);
            value.trim();
            if (value == icu::UnicodeString(u"integer") || value == icu::UnicodeString(u"percent"))
                continue;
        }
        throw std::runtime_error("Message pattern: Unsupported format or incompatible type for " + name);
    }
    if (used.size() != signature.size())
        throw std::runtime_error("Message pattern: Every declared argument must be used");
}

} // namespace

struct IcuData::Impl {
    // ICU borrows this buffer until all cached services have been cleaned up.
    struct alignas(16) Block { std::uint8_t bytes[16]; };
    std::vector<Block> storage;

    explicit Impl(const std::filesystem::path &file) {
        const auto bytes = Detail::readFile(file, 64 * 1024 * 1024);
        // Integrity check for our trusted installed resource, not pack authentication.
        if (bytes.size() != 33558160
            || mz_crc32(MZ_CRC32_INIT, bytes.data(), bytes.size()) != 0x45c22bb2UL)
            throw std::runtime_error("ICU data: Expected the unmodified ICU 79.1 little-endian package");
        storage.resize((bytes.size() + 15) / 16);
        std::memcpy(storage.data(), bytes.data(), bytes.size());
        std::lock_guard lock(runtimeMutex);
        if (runtimeActive)
            throw std::runtime_error("ICU data: One runtime is already active; share the existing IcuData owner");
        UErrorCode status = U_ZERO_ERROR;
        udata_setCommonData(storage.data(), &status);
        u_init(&status);
        if (U_FAILURE(status)) {
            u_cleanup();
            checked(status, "ICU data initialization");
        }
        runtimeActive = true;
    }

    ~Impl() {
        std::lock_guard lock(runtimeMutex);
        u_cleanup();
        runtimeActive = false;
    }
};

IcuData::IcuData(const std::filesystem::path &file) : _impl(std::make_shared<Impl>(file)) {}

struct Message::Impl {
    std::shared_ptr<const IcuData::Impl> data;
    MessageSignature signature;
    icu::MessageFormat formatter;
    mutable std::mutex mutex;

    Impl(std::shared_ptr<const IcuData::Impl> owner, const icu::Locale &locale,
         const icu::UnicodeString &pattern, MessageSignature types, UErrorCode &status)
        : data(std::move(owner)), signature(std::move(types)), formatter(pattern, locale, status) {}
};

Message::Message(const IcuData &data, std::string_view locale, std::string_view pattern,
                 MessageSignature signature) {
    if (!data._impl)
        throw std::runtime_error("Message: Missing ICU data owner");
    const auto text = unicode(pattern, "Message pattern");
    validatePattern(text, signature);
    UErrorCode status = U_ZERO_ERROR;
    auto candidate = std::make_shared<Impl>(data._impl, messageLocale(locale), text, std::move(signature), status);
    checked(status, "Message compilation");
    _impl = std::move(candidate);
}

std::string Message::format(const MessageArguments &arguments) const {
    if (arguments.size() != _impl->signature.size())
        throw std::runtime_error("Message arguments: Names/types must match the declared signature");
    std::vector<icu::UnicodeString> names;
    std::vector<icu::Formattable> values;
    for (const auto &[name, type] : _impl->signature) {
        const auto found = arguments.find(name);
        if (found == arguments.end() || found->second.index() != static_cast<std::size_t>(type))
            throw std::runtime_error("Message arguments: Missing or wrong type for " + name);
        names.push_back(unicode(name, "Argument name"));
        switch (type) {
        case ArgumentType::String:
            values.emplace_back(unicode(std::get<std::string>(found->second), "String argument"));
            break;
        case ArgumentType::Integer: {
            const auto value = std::get<std::int64_t>(found->second);
            if (value < -maxExactInteger || value > maxExactInteger)
                throw std::runtime_error("Integer argument: Value exceeds the exact plural-number range");
            values.emplace_back(value);
            break;
        }
        case ArgumentType::Number: {
            const auto value = std::get<double>(found->second);
            if (!std::isfinite(value) || std::abs(value) > static_cast<double>(maxExactInteger))
                throw std::runtime_error("Number argument: Expected a finite value within the exact integer range");
            values.emplace_back(value);
            break;
        }
        }
    }
    icu::UnicodeString output;
    UErrorCode status = U_ZERO_ERROR;
    {
        // ICU formatters may cache internally. Copies of Message share this lock.
        std::lock_guard lock(_impl->mutex);
        _impl->formatter.format(names.data(), values.data(), static_cast<int32_t>(names.size()), output, status);
    }
    checked(status, "Message formatting");
    auto result = utf8(output);
    if (result.size() > 1024 * 1024)
        throw std::runtime_error("Message formatting: Output exceeds 1 MiB");
    return result;
}

} // namespace HackerElite
