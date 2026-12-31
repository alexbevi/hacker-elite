// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "ui/button_manager.h"
#include "ui/remote_text.h"
#include <optional>
#include <utility>
#include <vector>

namespace HackerElite {
class CaptionBatch {
public:
    // The canvas owns both destinations through publication, even if a later prefix fails.
    void stage(std::optional<RemoteText> &shown, Button &control, RemoteText next) {
        _changes.push_back({shown, control, next.text, std::move(next)});
    }

    bool publish() noexcept {
        const bool changed = !_changes.empty();
        for (auto &change : _changes) {
            change.shown = std::move(change.next);
            change.control.caption.swap(change.text);
        }
        _changes.clear();
        return changed;
    }

private:
    struct Change {
        std::optional<RemoteText> &shown;
        Button &control;
        std::string text;
        RemoteText next;
    };
    std::vector<Change> _changes;
};
} // namespace HackerElite
