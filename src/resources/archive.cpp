// SPDX-License-Identifier: GPL-3.0-or-later

#include "resources/archive.h"

#include <miniz.h>

#include <cstring>
#include <fstream>
#include <map>
#include <stdexcept>
#include <string>

namespace HackerElite {
namespace {

constexpr std::streamoff maxArchiveBytes = 256 * 1024 * 1024;
constexpr std::uint64_t maxMemberBytes = 64 * 1024 * 1024;
constexpr char redshirt[] = "REDSHIRT";
constexpr char redshirt2[] = "REDSHRT2";

std::string normalize(std::string_view name, const std::string &archive) {
    if (name.empty() || name.find('\0') != std::string_view::npos)
        throw std::runtime_error(archive + ": Invalid archive member name");
    std::string result(name);
    for (char &c : result) {
        if (c == '\\')
            c = '/';
        else if (c >= 'A' && c <= 'Z')
            c += 'a' - 'A';
    }
    return result;
}

} // namespace

struct ResourceArchive::Impl {
    struct Entry {
        mz_uint index;
        mz_uint64 offset;
    };

    std::string label;
    std::vector<std::uint8_t> bytes;
    mz_zip_archive zip{};
    std::map<std::string, Entry> entries;

    ~Impl() {
        if (zip.m_pState)
            mz_zip_reader_end(&zip);
    }

    [[noreturn]] void fail(const std::string &reason) const {
        throw std::runtime_error(label + ": " + reason);
    }

    [[noreturn]] void zipError(const std::string &operation) {
        fail(operation + ": " + mz_zip_get_error_string(mz_zip_get_last_error(&zip)));
    }
};

ResourceArchive::ResourceArchive(const std::filesystem::path &path) : _impl(std::make_unique<Impl>()) {
    auto &state = *_impl;
    const auto utf8Path = path.u8string();
    state.label.assign(utf8Path.begin(), utf8Path.end());
    std::ifstream input(path, std::ios::binary | std::ios::ate);
    if (!input)
        state.fail("Could not open archive");
    const std::streamoff size = input.tellg();
    if (size < 0)
        state.fail("Could not determine archive size");
    if (size > maxArchiveBytes)
        state.fail("Archive exceeds the 256 MiB limit");
    state.bytes.resize(static_cast<std::size_t>(size));
    input.seekg(0);
    if (!input.read(reinterpret_cast<char *>(state.bytes.data()), size))
        state.fail("Could not read complete archive");

    std::size_t offset = 0;
    if (state.bytes.size() >= sizeof(redshirt)
        && std::memcmp(state.bytes.data(), redshirt, sizeof(redshirt)) == 0) {
        offset = sizeof(redshirt);
        for (std::size_t i = offset; i < state.bytes.size(); ++i)
            state.bytes[i] ^= 0x80;
    } else if (state.bytes.size() >= sizeof(redshirt2)
               && std::memcmp(state.bytes.data(), redshirt2, sizeof(redshirt2)) == 0) {
        state.fail("REDSHRT2 archives are not supported");
    }

    const auto length = state.bytes.size() - offset;
    if (length < 4)
        state.fail("Not a ZIP archive");
    const auto *data = state.bytes.data() + offset;
    if (std::memcmp(data, "PK\3\4", 4) && std::memcmp(data, "PK\5\6", 4))
        state.fail("Not a ZIP archive");
    if (!mz_zip_reader_init_mem(&state.zip, data, length, MZ_ZIP_FLAG_DO_NOT_SORT_CENTRAL_DIRECTORY))
        state.zipError("Invalid ZIP archive");

    for (mz_uint index = 0; index < mz_zip_reader_get_num_files(&state.zip); ++index) {
        mz_zip_archive_file_stat stat{};
        if (!mz_zip_reader_file_stat(&state.zip, index, &stat))
            state.zipError("Invalid member metadata");
        if (stat.m_is_directory)
            continue;
        const auto nameSize = mz_zip_reader_get_filename(&state.zip, index, nullptr, 0);
        if (!nameSize)
            state.zipError("Could not read member name");
        std::string name(nameSize, '\0');
        if (mz_zip_reader_get_filename(&state.zip, index, name.data(), nameSize) != nameSize)
            state.zipError("Could not read complete member name");
        name.pop_back();
        name = normalize(name, state.label);
        if (name.back() == '/')
            continue;
        auto [entry, inserted] = state.entries.try_emplace(name, Impl::Entry{index, stat.m_local_header_ofs});
        // Native lookup selects the earliest physical entry, independent of central-directory order.
        if (!inserted && stat.m_local_header_ofs < entry->second.offset)
            entry->second = {index, stat.m_local_header_ofs};
    }
}

ResourceArchive::~ResourceArchive() = default;

std::vector<std::uint8_t> ResourceArchive::read(std::string_view name) const {
    auto &state = *_impl;
    const auto entry = state.entries.find(normalize(name, state.label));
    if (entry == state.entries.end())
        state.fail("Member not found: " + std::string(name));
    mz_zip_archive_file_stat stat{};
    if (!mz_zip_reader_file_stat(&state.zip, entry->second.index, &stat))
        state.zipError("Invalid member metadata");
    if (stat.m_is_encrypted)
        state.fail("Encrypted ZIP member is not supported: " + std::string(name));
    if (!stat.m_is_supported)
        state.fail("Unsupported ZIP member: " + std::string(name));
    if (stat.m_uncomp_size > maxMemberBytes)
        state.fail("Member exceeds the 64 MiB limit: " + std::string(name));
    std::vector<std::uint8_t> bytes(static_cast<std::size_t>(stat.m_uncomp_size));
    if (!mz_zip_reader_extract_to_mem(&state.zip, entry->second.index, bytes.data(), bytes.size(), 0))
        state.zipError("Could not read member " + std::string(name));
    return bytes;
}

} // namespace HackerElite
