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

bool CaptionReveal::update(std::uint32_t now, bool enabled) {
    if (!_pending) return false;
    const auto &request = *_pending;
    if (enabled && static_cast<std::int32_t>(now - request.start) < 0) return false;
    const bool finished = !enabled || now - request.start >= request.duration;
    if (request.rate != 0.0f) {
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
