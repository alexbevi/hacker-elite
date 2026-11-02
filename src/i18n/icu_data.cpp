// SPDX-License-Identifier: GPL-3.0-or-later

#include "i18n/icu_data.h"
#include "resources/detail.h"

#include <miniz.h>
#include <unicode/uclean.h>
#include <unicode/udata.h>

#include <cstring>
#include <mutex>
#include <stdexcept>
#include <vector>

namespace HackerElite {
namespace {

std::mutex runtimeMutex;
bool runtimeActive = false;

void checked(UErrorCode status, std::string_view operation) {
    if (U_FAILURE(status))
        throw std::runtime_error(std::string(operation) + ": " + u_errorName(status));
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

} // namespace HackerElite
