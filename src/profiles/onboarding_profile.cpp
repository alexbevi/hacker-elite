/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

#include "profiles/onboarding_profile.h"
#include "profiles/onboarding_detail.h"
#include "profiles/profile_name.h"

#include <miniz.h>
#include <algorithm>
#include <array>
#include <cerrno>
#include <fstream>
#include <stdexcept>
#include <utility>
#include <vector>

namespace HackerElite {
namespace {
namespace fs = std::filesystem;
constexpr std::size_t recordSize = 116, maxEncodedSize = 64 * 1024;
constexpr std::array<std::uint8_t, 8> magic{'U', 'P', 'L', 'K', 'O', 'N', 'B', 'D'};
OnboardingReadResult failure(OnboardingError error, std::error_code system = {}) { return {error, OnboardingPart::Profile, system}; }
std::error_code ioError() { return errno ? std::error_code(errno, std::generic_category()) : std::make_error_code(std::errc::io_error); }
std::uint32_t little32(const std::uint8_t *p) {
    return std::uint32_t{p[0]} | (std::uint32_t{p[1]} << 8) | (std::uint32_t{p[2]} << 16) | (std::uint32_t{p[3]} << 24);
}
bool identified(std::span<const std::uint8_t> bytes) { return bytes.size() >= magic.size() && std::equal(magic.begin(), magic.end(), bytes.begin()); }
bool gzip(std::span<const std::uint8_t> bytes) { return bytes.size() >= 2 && bytes[0] == 0x1f && bytes[1] == 0x8b; }
bool zlib(std::span<const std::uint8_t> bytes) {
    return bytes.size() >= 2 && (bytes[0] & 15) == 8 && ((unsigned{bytes[0]} << 8) | bytes[1]) % 31 == 0;
}
bool registrationName(std::string_view name) {
    return !name.empty() && name.size() <= 63 && name.find('\0') == name.npos
        && name.find_first_of(":/\\?.,\"<>|*") == name.npos;
}
bool sameName(std::string_view a, std::string_view b) {
    if (a.size() != b.size()) return false;
    const auto fold = [](unsigned char c) { return c >= 'A' && c <= 'Z' ? c + ('a' - 'A') : c; };
    for (std::size_t i = 0; i < a.size(); ++i) if (fold(a[i]) != fold(b[i])) return false;
    return true;
}
std::string field(std::span<const std::uint8_t> bytes) {
    const auto end = std::find(bytes.begin(), bytes.end(), 0);
    return {bytes.begin(), end};
}
OnboardingReadResult parse(std::span<const std::uint8_t> bytes, std::string_view expectedName, OnboardingProfile &output) {
    if (!identified(bytes)) return failure(OnboardingError::UnsupportedFormat);
    if (bytes.size() != recordSize) return failure(OnboardingError::InvalidSize);
    if (little32(bytes.data() + 112) != static_cast<std::uint32_t>(mz_crc32(MZ_CRC32_INIT, bytes.data(), 112)))
        return failure(OnboardingError::Checksum);
    if (little32(bytes.data() + 8) != 1) return failure(OnboardingError::Version);
    if ((bytes[12] != 1 && bytes[12] != 2) || bytes[13] >= 8 || bytes[14] > 1 || bytes[78] || bytes[111])
        return failure(OnboardingError::InvalidFields);
    OnboardingProfile loaded{{field(bytes.subspan(15, 64)), field(bytes.subspan(79, 33))},
        {bytes[13], bytes[14] != 0}, static_cast<OnboardingProfile::Stage>(bytes[12])};
    if (!registrationName(loaded.registration.name) || loaded.registration.password.empty()) return failure(OnboardingError::InvalidFields);
    if (!sameName(loaded.registration.name, expectedName)) return failure(OnboardingError::NameMismatch);
    output = std::move(loaded); return {};
}

OnboardingReadResult inflate(std::span<const std::uint8_t> bytes, std::string_view expectedName, OnboardingProfile &output) {
    if (bytes.size() > maxEncodedSize) return failure(OnboardingError::EncodedSizeLimit);
    std::size_t first = 0, end = bytes.size();
    const bool isGzip = gzip(bytes);
    if (isGzip) {
        if (bytes.size() < 18 || bytes[2] != 8 || (bytes[3] & 0xe0)) return failure(OnboardingError::InvalidCompression);
        end -= 8; first = 10;
        if (bytes[3] & 4) {
            if (end - first < 2) return failure(OnboardingError::InvalidCompression);
            const auto length = unsigned{bytes[first]} | (unsigned{bytes[first + 1]} << 8); first += 2;
            if (length > end - first) return failure(OnboardingError::InvalidCompression);
            first += length;
        }
        for (const auto flag : {8, 16}) if (bytes[3] & flag) {
            while (first < end && bytes[first]) ++first;
            if (first == end) return failure(OnboardingError::InvalidCompression);
            ++first;
        }
        if (bytes[3] & 2) {
            if (end - first < 2) return failure(OnboardingError::InvalidCompression);
            const auto crc = static_cast<std::uint32_t>(mz_crc32(MZ_CRC32_INIT, bytes.data(), first));
            if ((crc & 0xffff) != (unsigned{bytes[first]} | (unsigned{bytes[first + 1]} << 8))) return failure(OnboardingError::InvalidCompression);
            first += 2;
        }
    }
    if (first >= end) return failure(OnboardingError::InvalidCompression);
    std::array<std::uint8_t, recordSize + 1> decoded{};
    tinfl_decompressor inflater{}; tinfl_init(&inflater);
    std::size_t consumed = end - first, produced = decoded.size();
    const auto status = tinfl_decompress(&inflater, bytes.data() + first, &consumed, decoded.data(), decoded.data(), &produced,
        TINFL_FLAG_USING_NON_WRAPPING_OUTPUT_BUF | (isGzip ? 0 : TINFL_FLAG_PARSE_ZLIB_HEADER));
    const auto payload = std::span(decoded).first(produced);
    // A compressed foreign format is still unsupported, not an onboarding record.
    if (produced >= magic.size() && !identified(payload)) return failure(OnboardingError::UnsupportedFormat);
    if (status == TINFL_STATUS_HAS_MORE_OUTPUT) return failure(OnboardingError::InvalidSize);
    if (status != TINFL_STATUS_DONE || consumed != end - first) return failure(OnboardingError::InvalidCompression);
    if (isGzip && (little32(bytes.data() + end) != static_cast<std::uint32_t>(mz_crc32(MZ_CRC32_INIT, payload.data(), payload.size()))
        || little32(bytes.data() + end + 4) != produced)) return failure(OnboardingError::InvalidCompression);
    return parse(payload, expectedName, output);
}

OnboardingReadResult readFile(const fs::path &file, std::string_view name, OnboardingProfile &output) {
    std::error_code error; const auto info = fs::symlink_status(file, error);
    if (error) return failure(OnboardingError::Io, error);
    if (!fs::is_regular_file(info)) return failure(OnboardingError::NotRegular);
    const auto size = fs::file_size(file, error);
    if (error) return failure(OnboardingError::Io, error);
    errno = 0; std::ifstream input(file, std::ios::binary);
    if (!input) return failure(OnboardingError::Io, ioError());
    std::array<std::uint8_t, 8> header{}; input.read(reinterpret_cast<char *>(header.data()), header.size());
    if (input.bad()) return failure(OnboardingError::Io, ioError());
    const auto prefix = std::span(header).first(static_cast<std::size_t>(input.gcount()));
    if (!identified(prefix) && !ProfileDetail::standaloneRecord(prefix) && !gzip(prefix) && !zlib(prefix)) return failure(OnboardingError::UnsupportedFormat);
    if (identified(prefix) && size != recordSize) return failure(OnboardingError::InvalidSize);
    if (size > (ProfileDetail::standaloneRecord(prefix) ? ProfileDetail::maxStandaloneSize : maxEncodedSize)) return failure(OnboardingError::EncodedSizeLimit);
    input.clear(); errno = 0; input.seekg(0);
    if (!input) return failure(OnboardingError::Io, ioError());
    std::vector<std::uint8_t> bytes(static_cast<std::size_t>(size));
    errno = 0; input.read(reinterpret_cast<char *>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
    if (input.gcount() != static_cast<std::streamsize>(bytes.size()) || input.bad()) return failure(OnboardingError::Io, ioError());
    errno = 0; char extra; input.read(&extra, 1);
    if (input.gcount() || !input.eof() || input.bad()) return failure(OnboardingError::Io, ioError());
    input.clear(); errno = 0; input.close();
    if (input.fail()) return failure(OnboardingError::Io, ioError());
    return decodeOnboarding(bytes, name, output);
}
}

const char *onboardingErrorCode(OnboardingError error) {
    switch (error) {
    case OnboardingError::None: return "none";
    case OnboardingError::InvalidName: return "invalid_name";
    case OnboardingError::Io: return "io_error";
    case OnboardingError::NotRegular: return "not_regular";
    case OnboardingError::UnsupportedFormat: return "unsupported_format";
    case OnboardingError::EncodedSizeLimit: return "encoded_size_limit";
    case OnboardingError::InvalidCompression: return "invalid_compression";
    case OnboardingError::InvalidSize: return "invalid_size";
    case OnboardingError::Checksum: return "checksum_mismatch";
    case OnboardingError::Version: return "unsupported_version";
    case OnboardingError::InvalidFields: return "invalid_fields";
    case OnboardingError::NameMismatch: return "name_mismatch";
    case OnboardingError::CompletionMismatch: return "completion_mismatch";
    }
    throw std::logic_error("Unknown onboarding error");
}
OnboardingReadResult decodeOnboarding(std::span<const std::uint8_t> bytes, std::string_view expectedName, OnboardingProfile &output) {
    if (!registrationName(expectedName)) return failure(OnboardingError::InvalidName);
    if (ProfileDetail::standaloneRecord(bytes)) return ProfileDetail::decodeStandalone(bytes, expectedName, output);
    if (identified(bytes)) return parse(bytes, expectedName, output);
    if (gzip(bytes) || zlib(bytes)) return inflate(bytes, expectedName, output);
    return failure(OnboardingError::UnsupportedFormat);
}

OnboardingProfiles::OnboardingProfiles(fs::path activeDirectory) : _activeDirectory(fs::absolute(std::move(activeDirectory))) {}
OnboardingReadResult OnboardingProfiles::load(std::string_view name, OnboardingProfile &output) const {
    if (!registrationName(name) || !ProfileDetail::flatName(name)) return failure(OnboardingError::InvalidName);
    try {
        std::error_code error; const auto root = fs::canonical(_activeDirectory, error);
        if (error) return failure(OnboardingError::Io, error);
        if (!fs::is_directory(root, error)) return failure(OnboardingError::Io, error ? error : std::make_error_code(std::errc::not_a_directory));
        const auto path = [&](std::string_view suffix) {
            const auto encoded = std::string(name) + std::string(suffix);
            return root / fs::path(std::u8string(encoded.begin(), encoded.end()));
        };
        OnboardingProfile loaded;
        auto result = readFile(path(".usr"), name, loaded);
        if (!result.succeeded()) return result;
        const auto completion = path(".tmp"); const auto info = fs::symlink_status(completion, error);
        if (info.type() == fs::file_type::not_found) error.clear();
        if (error) return {OnboardingError::Io, OnboardingPart::Completion, error};
        if (fs::exists(info)) {
            OnboardingProfile completed;
            result = readFile(completion, name, completed);
            if (!result.succeeded()) { result.part = OnboardingPart::Completion; return result; }
            const bool sameIdentity = loaded.identity
                ? onboardingCompatibility(completed, *loaded.identity) == OnboardingCompatibility::Compatible
                : !completed.identity;
            if (completed.registration != loaded.registration || completed.gateway != loaded.gateway || !sameIdentity
                || completed.stage != OnboardingProfile::Stage::GatewayConnected)
                return {OnboardingError::CompletionMismatch, OnboardingPart::Completion, {}};
            loaded = std::move(completed);
        }
        output = std::move(loaded); return {};
    } catch (const fs::filesystem_error &failure) { return {OnboardingError::Io, OnboardingPart::Profile, failure.code()}; }
    catch (const std::range_error &) { return {OnboardingError::InvalidName, OnboardingPart::Profile, {}}; }
}

} // namespace HackerElite
