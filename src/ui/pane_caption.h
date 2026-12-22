// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "ui/button_manager.h"
#include "ui/caption_reveal.h"
#include "ui/remote_text.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <utility>

namespace HackerElite {
struct PaneCaption {
    CatalogSelection target;
    std::unique_ptr<CaptionReveal> reveal;
    RemoteText shown;
};

template <std::size_t Count, typename Prepare, typename IsCurrent>
[[nodiscard]] bool publishPaneCaptions(std::array<std::optional<PaneCaption>, Count> &captions,
                                       const std::array<unsigned, Count> &captionControls,
                                       std::span<const std::shared_ptr<Button>> controls, std::uint32_t now,
                                       Prepare prepare, IsCurrent isCurrent) {
    std::array<std::optional<RemoteText>, Count> prepared;
    std::array<std::string, Count> buttonCaptions;
    for (std::size_t i = 0; i < Count; ++i) {
        auto &caption = *captions[i];
        caption.reveal->update(now);
        if (caption.shown.text == caption.reveal->text())
            continue;

        auto prefix = caption.target;
        prefix.message.text = caption.reveal->text();
        prepared[i] = prepare(prefix, caption.shown.bounds);
        buttonCaptions[i] = std::move(prefix.message.text);
    }

    if (!isCurrent())
        return false;

    for (std::size_t i = 0; i < Count; ++i) {
        if (prepared[i]) {
            captions[i]->shown = std::move(*prepared[i]);
            controls[captionControls[i]]->caption.swap(buttonCaptions[i]);
        }
    }
    return true;
}
} // namespace HackerElite
