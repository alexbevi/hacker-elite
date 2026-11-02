// SPDX-License-Identifier: GPL-3.0-or-later

#include "i18n/text_buffer.h"

#include <unicode/brkiter.h>
#include <unicode/locid.h>
#include <unicode/utext.h>
#include <unicode/utf8.h>

#include <algorithm>
#include <memory>
#include <stdexcept>

namespace HackerElite {
namespace {

constexpr std::size_t maxTextBytes = 1024 * 1024;

void checked(UErrorCode status) {
    if (U_FAILURE(status))
        throw std::runtime_error(std::string("Grapheme segmentation: ") + u_errorName(status));
}

std::vector<std::size_t> segment(std::string_view text) {
    if (text.size() > maxTextBytes)
        throw std::runtime_error("Text buffer: Text exceeds 1 MiB");
    const auto length = static_cast<int32_t>(text.size());
    for (int32_t i = 0; i < length;) {
        UChar32 scalar;
        U8_NEXT(text.data(), i, length, scalar);
        if (scalar < 0)
            throw std::runtime_error("Text buffer: Invalid UTF-8");
        if (scalar == 0)
            throw std::runtime_error("Text buffer: NUL is unsupported");
    }
    UErrorCode status = U_ZERO_ERROR;
    std::unique_ptr<UText, decltype(&utext_close)> view(
        utext_openUTF8(nullptr, text.data(), length, &status), utext_close);
    checked(status);
    std::unique_ptr<icu::BreakIterator> iterator(
        icu::BreakIterator::createCharacterInstance(icu::Locale::getRoot(), status));
    checked(status);
    iterator->setText(view.get(), status);
    checked(status);
    std::vector<std::size_t> offsets;
    for (auto next = iterator->first(); next != icu::BreakIterator::DONE; next = iterator->next())
        offsets.push_back(static_cast<std::size_t>(next));
    return offsets;
}

} // namespace

TextBuffer::TextBuffer(const IcuData &data, std::string text) : _data(data), _text(std::move(text)) {
    if (!data._impl)
        throw std::runtime_error("Text buffer: Missing ICU data owner");
    _offsets = segment(_text);
    _caret = graphemes();
}

void TextBuffer::setCaret(std::size_t position) {
    if (position > graphemes())
        throw std::out_of_range("Text buffer: Caret exceeds grapheme count");
    _caret = position;
}

void TextBuffer::movePrevious() {
    if (_caret) --_caret;
}

void TextBuffer::moveNext() {
    if (_caret < graphemes()) ++_caret;
}

void TextBuffer::insert(std::string_view text) {
    replace(_caret, _caret, text);
}

void TextBuffer::erasePrevious() {
    if (_caret) replace(_caret - 1, _caret, {});
}

void TextBuffer::eraseNext() {
    if (_caret < graphemes()) replace(_caret, _caret + 1, {});
}

void TextBuffer::replace(std::size_t first, std::size_t last, std::string_view text) {
    if (first > last || last > graphemes())
        throw std::out_of_range("Text buffer: Replacement range exceeds grapheme boundaries");
    const auto start = _offsets[first], end = _offsets[last];
    const auto retained = _text.size() - (end - start);
    if (text.size() > maxTextBytes - retained)
        throw std::runtime_error("Text buffer: Text exceeds 1 MiB");
    std::string candidate;
    candidate.reserve(retained + text.size());
    candidate.append(_text, 0, start);
    candidate.append(text);
    candidate.append(_text, end);
    auto offsets = segment(candidate);
    // Joining adjacent clusters can remove the old insertion/deletion boundary.
    const auto caret = std::lower_bound(offsets.begin(), offsets.end(), start + text.size()) - offsets.begin();
    _text.swap(candidate);
    _offsets.swap(offsets);
    _caret = static_cast<std::size_t>(caret);
}

std::string TextBuffer::reveal(std::size_t count) const {
    return _text.substr(0, _offsets[std::min(count, graphemes())]);
}

} // namespace HackerElite
