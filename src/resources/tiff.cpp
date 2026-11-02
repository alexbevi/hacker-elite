// SPDX-License-Identifier: GPL-3.0-or-later

#include "resources/image.h"
#include "resources/detail.h"

#include <tiffio.h>

#include <algorithm>
#include <array>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <memory>
#include <stdexcept>
#include <string>

namespace HackerElite {
namespace {

struct Input {
    std::span<const std::uint8_t> bytes;
    std::size_t position = 0;
    std::array<char, 512> error{};
};

tmsize_t readBytes(thandle_t handle, void *destination, tmsize_t count) {
    if (count < 0)
        return -1;
    auto &input = *static_cast<Input *>(handle);
    const auto length = std::min(static_cast<std::size_t>(count), input.bytes.size() - input.position);
    if (length)
        std::memcpy(destination, input.bytes.data() + input.position, length);
    input.position += length;
    return static_cast<tmsize_t>(length);
}

tmsize_t rejectWrite(thandle_t, void *, tmsize_t) { return -1; }
int closeInput(thandle_t) { return 0; }
int rejectMap(thandle_t, void **, toff_t *) { return 0; }
void unmapInput(thandle_t, void *, toff_t) {}
toff_t inputSize(thandle_t handle) { return static_cast<Input *>(handle)->bytes.size(); }

toff_t seekInput(thandle_t handle, toff_t offset, int origin) {
    auto &input = *static_cast<Input *>(handle);
    toff_t base = 0;
    if (origin == SEEK_CUR)
        base = input.position;
    else if (origin == SEEK_END)
        base = input.bytes.size();
    else if (origin != SEEK_SET)
        return static_cast<toff_t>(-1);
    // libtiff represents negative relative offsets in the unsigned toff_t type.
    if (offset > input.bytes.size()) {
        const auto backwards = toff_t{0} - offset;
        if (origin == SEEK_SET || backwards > base)
            return static_cast<toff_t>(-1);
        input.position = static_cast<std::size_t>(base - backwards);
    } else {
        if (offset > input.bytes.size() - base)
            return static_cast<toff_t>(-1);
        input.position = static_cast<std::size_t>(base + offset);
    }
    return input.position;
}

int captureError(TIFF *, void *user, const char *, const char *format, va_list arguments) {
    auto &input = *static_cast<Input *>(user);
    if (!input.error[0])
        std::vsnprintf(input.error.data(), input.error.size(), format, arguments);
    return 1;
}

[[noreturn]] void fail(std::string_view source, const std::string &reason) {
    throw std::runtime_error(std::string(source) + ": " + reason);
}

Image readFormat(TIFF *tiff, std::size_t size, std::string_view source) {
    Image image{};
    std::uint16_t bits = 0, samples = 0, photo = 0, compression = 0;
    std::uint16_t orientation = 0, planar = 0, fillOrder = 0, format = 0, predictor = 1;
    std::uint16_t extras = 0;
    std::uint16_t *alpha = nullptr;
    std::uint32_t rows = 0;
    if (!TIFFGetField(tiff, TIFFTAG_IMAGEWIDTH, &image.width)
        || !TIFFGetField(tiff, TIFFTAG_IMAGELENGTH, &image.height)
        || !TIFFGetField(tiff, TIFFTAG_PHOTOMETRIC, &photo))
        fail(source, "Missing TIFF image fields");
    TIFFGetFieldDefaulted(tiff, TIFFTAG_BITSPERSAMPLE, &bits);
    TIFFGetFieldDefaulted(tiff, TIFFTAG_SAMPLESPERPIXEL, &samples);
    TIFFGetFieldDefaulted(tiff, TIFFTAG_COMPRESSION, &compression);
    TIFFGetFieldDefaulted(tiff, TIFFTAG_ORIENTATION, &orientation);
    TIFFGetFieldDefaulted(tiff, TIFFTAG_PLANARCONFIG, &planar);
    TIFFGetFieldDefaulted(tiff, TIFFTAG_FILLORDER, &fillOrder);
    TIFFGetFieldDefaulted(tiff, TIFFTAG_SAMPLEFORMAT, &format);
    TIFFGetFieldDefaulted(tiff, TIFFTAG_ROWSPERSTRIP, &rows);
    TIFFGetField(tiff, TIFFTAG_EXTRASAMPLES, &extras, &alpha);
    if (compression == COMPRESSION_LZW)
        TIFFGetFieldDefaulted(tiff, TIFFTAG_PREDICTOR, &predictor);
    if (!image.width || !image.height || image.width > 32767 || image.height > 32767
        || std::uint64_t{image.width} * image.height * 4 > Detail::maxResourceBytes)
        fail(source, "TIFF dimensions exceed the 64 MiB pixel limit");
    const bool gray = photo == PHOTOMETRIC_MINISBLACK && samples == 1 && extras == 0 && (bits == 1 || bits == 8);
    const bool palette = photo == PHOTOMETRIC_PALETTE && samples == 1 && extras == 0 && bits == 8;
    const bool rgb = photo == PHOTOMETRIC_RGB && bits == 8
        && ((samples == 3 && extras == 0) || (samples == 4 && extras == 1 && alpha[0] == EXTRASAMPLE_ASSOCALPHA));
    if (TIFFIsTiled(tiff) || !rows || format != SAMPLEFORMAT_UINT
        || orientation != ORIENTATION_TOPLEFT || planar != PLANARCONFIG_CONTIG || fillOrder != FILLORDER_MSB2LSB
        || !(gray || palette || rgb)
        || (compression != COMPRESSION_NONE && compression != COMPRESSION_LZW && compression != COMPRESSION_PACKBITS)
        || (predictor != 1 && predictor != 2) || (predictor == 2 && bits != 8))
        fail(source, "Unsupported TIFF format");
    const auto strips = (image.height - 1) / rows + 1;
    if (TIFFNumberOfStrips(tiff) != strips)
        fail(source, "Invalid TIFF strip count");
    for (std::uint32_t index = 0; index < strips; ++index) {
        const auto offset = TIFFGetStrileOffset(tiff, index);
        const auto count = TIFFGetStrileByteCount(tiff, index);
        if (!count || offset > size || count > size - offset)
            fail(source, "TIFF strip outside input");
        const auto stripRows = std::min(rows, image.height - index * rows);
        const auto rowBytes = (std::uint64_t{image.width} * samples * bits + 7) / 8;
        if (compression == COMPRESSION_NONE && count < rowBytes * stripRows)
            fail(source, "Truncated TIFF strip");
    }
    return image;
}

} // namespace

Image decodeTiff(std::span<const std::uint8_t> bytes, std::string_view source) {
    if (bytes.size() < 8 || bytes.size() > Detail::maxResourceBytes
        || (std::memcmp(bytes.data(), "II\x2a\0", 4) && std::memcmp(bytes.data(), "MM\0\x2a", 4)))
        fail(source, "Not a supported TIFF 6.0 image");
    Input input{bytes};
    std::unique_ptr<TIFFOpenOptions, decltype(&TIFFOpenOptionsFree)> options(TIFFOpenOptionsAlloc(), TIFFOpenOptionsFree);
    if (!options)
        fail(source, "Could not allocate TIFF options");
    TIFFOpenOptionsSetMaxSingleMemAlloc(options.get(), Detail::maxResourceBytes);
    TIFFOpenOptionsSetMaxCumulatedMemAlloc(options.get(), Detail::maxResourceBytes);
    TIFFOpenOptionsSetErrorHandlerExtR(options.get(), captureError, &input);
    TIFFOpenOptionsSetWarningHandlerExtR(options.get(), captureError, &input);
    TIFFOpenOptionsSetWarnAboutUnknownTags(options.get(), 0);
    std::unique_ptr<TIFF, decltype(&TIFFClose)> tiff(
        TIFFClientOpenExt("resource", "rmc", &input, readBytes, rejectWrite, seekInput, closeInput,
                          inputSize, rejectMap, unmapInput, options.get()), TIFFClose);
    if (!tiff || input.error[0])
        fail(source, input.error[0] ? input.error.data() : "Could not open TIFF image");
    auto image = readFormat(tiff.get(), bytes.size(), source);
    if (input.error[0])
        fail(source, input.error.data());
    std::vector<std::uint32_t> raster(std::size_t{image.width} * image.height);
    if (!TIFFReadRGBAImageOriented(tiff.get(), image.width, image.height, raster.data(), ORIENTATION_TOPLEFT, 1)
        || input.error[0])
        fail(source, input.error[0] ? input.error.data() : "Could not decode TIFF image");
    image.rgba.resize(raster.size() * 4);
    for (std::size_t i = 0; i < raster.size(); ++i) {
        image.rgba[i * 4] = TIFFGetR(raster[i]);
        image.rgba[i * 4 + 1] = TIFFGetG(raster[i]);
        image.rgba[i * 4 + 2] = TIFFGetB(raster[i]);
        image.rgba[i * 4 + 3] = TIFFGetA(raster[i]);
    }
    return image;
}

} // namespace HackerElite
