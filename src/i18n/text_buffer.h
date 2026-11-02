// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "i18n/icu_data.h"

#include <string>
#include <string_view>
#include <vector>

namespace HackerElite {

class TextBuffer {
public:
    // Strict UTF-8 without NUL, at most 1 MiB. Initial caret is at the end.
    TextBuffer(const IcuData &data, std::string text);

    // Borrowed until mutation/destruction. Offsets include zero and byte length.
    const std::string &text() const { return _text; }
    const std::vector<std::size_t> &byteOffsets() const { return _offsets; }
    std::size_t graphemes() const { return _offsets.size() - 1; }
    std::size_t caret() const { return _caret; }

    // All positions/counts are grapheme indices, not bytes or visual bidi positions.
    void setCaret(std::size_t position);
    void movePrevious();
    void moveNext();
    void insert(std::string_view text);
    void erasePrevious();
    void eraseNext();
    // Replace [first,last); failures preserve text/caret. Re-segments the whole result.
    void replace(std::size_t first, std::size_t last, std::string_view text);
    // Owned prefix; clamps count to the end. Does not move the caret.
    std::string reveal(std::size_t count) const;

private:
    IcuData _data;
    std::string _text;
    std::vector<std::size_t> _offsets;
    std::size_t _caret;
};

} // namespace HackerElite
