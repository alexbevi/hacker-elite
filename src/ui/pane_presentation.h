// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <memory>
#include <vector>

namespace HackerElite {
class Button;

class PanePresentation {
public:
    virtual ~PanePresentation() = default;
    virtual void draw() = 0;
    virtual std::vector<std::shared_ptr<Button>> registrations() const = 0;
    virtual bool animating() const { return false; }
};
} // namespace HackerElite
