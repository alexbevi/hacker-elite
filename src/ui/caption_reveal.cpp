// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/caption_reveal.h"

#include <algorithm>
#include <limits>
#include <stdexcept>

namespace HackerElite {

CaptionReveal::CaptionReveal(const IcuData &data, std::string initial)
    : _data(data), _text(TextBuffer(data, std::move(initial)).text()) {}

void CaptionReveal::start(std::string target, std::uint32_t now, std::uint32_t duration) {
    if (duration > static_cast<std::uint32_t>(std::numeric_limits<std::int32_t>::max()))
        throw std::invalid_argument("Caption duration must be below 2^31 milliseconds");
    TextBuffer validated(_data, std::move(target));
    duration = std::max<std::uint32_t>(1, duration);
    const auto rate = static_cast<float>(static_cast<double>(validated.graphemes()) / duration);
    auto request = std::make_unique<Request>(Request{std::move(validated), now, duration, rate});
    _pending = std::move(request);
}

void CaptionReveal::startStepped(std::string target, std::uint32_t now, std::uint32_t interval) {
    TextBuffer validated(_data, std::move(target));
    if (!interval || validated.graphemes() > std::numeric_limits<std::int32_t>::max() / interval)
        throw std::invalid_argument("Invalid caption interval or duration");
    const auto duration = static_cast<std::uint32_t>(validated.graphemes()) * interval;
    _pending = std::make_unique<Request>(Request{std::move(validated), now, duration, 0, interval});
    _text.clear();
}

CaptionReveal CaptionReveal::clone() const {
    CaptionReveal copy(_data, _text);
    if (_pending) copy._pending = std::make_unique<Request>(*_pending);
    return copy;
}

bool CaptionReveal::update(std::uint32_t now, bool enabled) {
    if (!_pending) return false;
    const auto &request = *_pending;
    if (enabled && static_cast<std::int32_t>(now - request.start) < 0) return false;
    const bool finished = !enabled || now - request.start >= request.duration;
    if (request.interval) {
        const auto count = (now - request.start) / request.interval;
        if (finished) _text = request.target.text();
        else if (request.target.byteOffsets()[count] != _text.size()) _text = request.target.reveal(count);
    } else if (request.rate != 0.0f) {
        if (finished) _text = request.target.text();
        else {
            // Native stores the rate and current clock as float before extended arithmetic.
            double elapsed = static_cast<double>(static_cast<float>(now)) - request.start;
            if (now < request.start) elapsed += 4294967296.0;
            const auto count = static_cast<std::uint32_t>(static_cast<std::int64_t>(elapsed * request.rate));
            _text = request.target.reveal(count);
        }
    }
    if (finished) _pending.reset();
    return finished;
}

} // namespace HackerElite
