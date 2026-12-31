// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "ui/message_box.h"
#include <algorithm>
#include <memory>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace HackerElite {
struct PublicServerPageHost {
    ButtonManager *buttons = nullptr;
    MessageBox *messages = nullptr;
};
// Public pages own their standalone services or borrow Desktop's shared services.
// Only controls/dialogs created by this page retire with it.
class PublicServerControls {
public:
    PublicServerControls(const IcuData &data, const ContentSet &content, const FontSet &fonts,
                         const std::string &locale, bool localized, PublicServerPageHost host)
        : _ownedButtons(host.buttons ? nullptr : std::make_unique<ButtonManager>()),
          _ownedMessages(host.messages
                             ? nullptr
                             : std::make_unique<MessageBox>(data, host.buttons ? *host.buttons : *_ownedButtons, fonts,
                                                            content, locale, 1024, 768, localized)),
          _buttons(host.buttons ? *host.buttons : *_ownedButtons),
          _messages(host.messages ? *host.messages : *_ownedMessages), _embedded(bool(host.buttons)) {
        if (bool(host.buttons) != bool(host.messages))
            throw std::invalid_argument("Public page host requires both controls and dialogs");
    }
    ~PublicServerControls() { cancel(); }
    PublicServerControls(const PublicServerControls &) = delete;
    PublicServerControls &operator=(const PublicServerControls &) = delete;
    ButtonManager &buttons() { return _buttons; }
    const ButtonManager &buttons() const { return _buttons; }
    MessageBox &messages() { return _messages; }
    bool embedded() const { return _embedded; }
    std::shared_ptr<Button> add(std::string id, SDL_Rect bounds) {
        if (auto old = _buttons.get(id)) {
            if (std::ranges::find(_controls, old) == _controls.end())
                throw std::runtime_error("Public page control is already owned");
            old->bounds = bounds;
            return old;
        }
        return track(_controls, std::move(id), bounds);
    }
    std::shared_ptr<Button> addNew(std::string id, SDL_Rect bounds) {
        return registerNew(_controls, std::move(id), bounds);
    }

    class Replacement {
    public:
        Replacement(PublicServerControls &owner, std::span<const std::shared_ptr<Button>> removed)
            : _owner(&owner), _next(owner._controls), _replacement(owner._buttons, removed) {
            for (const auto &control : removed)
                if (!std::erase(_next, control))
                    throw std::runtime_error("View replacement requires owned controls");
        }

        std::shared_ptr<Button> add(std::string id, SDL_Rect bounds) {
            if (!_owner)
                throw std::logic_error("View control replacement has already committed");
            return _owner->registerNew(_next, std::move(id), bounds);
        }

        void commit() noexcept {
            if (auto *owner = std::exchange(_owner, nullptr)) {
                _replacement.commit(ButtonManager::Replacement::Interaction::Retain);
                owner->_controls.swap(_next);
            }
        }

    private:
        PublicServerControls *_owner;
        std::vector<std::shared_ptr<Button>> _next;
        ButtonManager::Replacement _replacement;
    };

    void remove(const std::shared_ptr<Button> &button) {
        if (std::erase(_controls, button)) _buttons.remove(button);
    }
    void show(const CatalogSelection &title, const CatalogSelection &body, std::uint32_t now) {
        if (_messages.show(title, body, now)) _dialog = _buttons.get("msgbox_title");
    }
    void showError(const CatalogSelection &title, const CatalogSelection &body, std::uint32_t now) {
        if (_messages.showError(title, body, now)) _dialog = _buttons.get("msgbox_title");
    }
    bool showErrorWith(const CatalogSelection &title, const CatalogSelection &body, std::uint32_t now,
                       const MessageBox::Callback &publish) {
        if (!_messages.showErrorWith(title, body, now, publish)) return false;
        _dialog = _buttons.get("msgbox_title");
        return true;
    }
    void cancel() {
        if (auto title = _dialog.lock(); title && _buttons.contains(title))
            _messages.close();
        _dialog.reset();
        for (const auto &control : _controls)
            _buttons.remove(control);
        _controls.clear();
    }
    const std::vector<std::shared_ptr<Button>> &registrations() const { return _controls; }

private:
    std::shared_ptr<Button> registerNew(std::vector<std::shared_ptr<Button>> &controls, std::string id,
                                        SDL_Rect bounds) {
        if (id.empty() || id.size() > 256 || id.find('\0') != id.npos || _buttons.get(id))
            throw std::runtime_error("Invalid or duplicate view control '" + id + "'");
        return track(controls, std::move(id), bounds);
    }

    std::shared_ptr<Button> track(std::vector<std::shared_ptr<Button>> &controls, std::string id, SDL_Rect bounds) {
        auto button = _buttons.add(std::move(id), bounds);
        try {
            controls.push_back(button);
        } catch (...) {
            _buttons.remove(button);
            throw;
        }
        return button;
    }

    std::unique_ptr<ButtonManager> _ownedButtons;
    std::unique_ptr<MessageBox> _ownedMessages;
    ButtonManager &_buttons;
    MessageBox &_messages;
    bool _embedded;
    std::vector<std::shared_ptr<Button>> _controls;
    std::weak_ptr<Button> _dialog;
};
} // namespace HackerElite
