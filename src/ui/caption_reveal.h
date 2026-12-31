// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "i18n/text_buffer.h"

#include <cstdint>
#include <memory>

namespace HackerElite {

class CaptionReveal {
public:
    // Owner thread only. The target and ICU runtime are retained.
    explicit CaptionReveal(const IcuData &data, std::string initial = {});
    // Replaces pending work without changing visible text until update. Zero duration becomes 1 ms.
    // Caller supplies one uint32 millisecond clock; durations/observation gaps must be below 2^31 ms.
    void start(std::string target, std::uint32_t now, std::uint32_t duration);
    void startStepped(std::string target, std::uint32_t now, std::uint32_t interval);
    // True only on completion, after removing pending work. Empty targets preserve visible text.
    // No callbacks run here; cancellation/replacement/destruction never produce completion.
    bool update(std::uint32_t now, bool enabled = true);
    void cancel() { _pending.reset(); }
    std::uint32_t duration() const { return _pending ? _pending->duration : 0; }
    CaptionReveal clone() const;
    bool active() const { return bool(_pending); }
    const std::string &text() const { return _text; }
    std::string_view target() const { return _pending ? std::string_view(_pending->target.text()) : std::string_view{}; }

private:
    struct Request {
        TextBuffer target;
        std::uint32_t start, duration;
        float rate;
        std::uint32_t interval = 0;
    };
    IcuData _data;
    std::string _text;
    std::unique_ptr<Request> _pending;
};

} // namespace HackerElite
