// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/button_manager.h"
#include "ui/tooltip.h"
#include "debug/log.h"
#include "engine/pointer_coordinates.h"

#include <algorithm>
#include <cstdint>
#include <set>
#include <stdexcept>

namespace HackerElite {

ButtonManager::ButtonManager() = default;
ButtonManager::~ButtonManager() = default;

Button::PreparedCallback Button::prepareCallback(PointerAction action, Callback callback) {
    const auto index = static_cast<std::size_t>(action);
    if (index >= 3) throw std::out_of_range("Invalid pointer action");
    return {index, callback ? std::make_shared<Callback>(std::move(callback)) : nullptr};
}
void Button::publishCallback(PreparedCallback callback) noexcept {
    _callbacks[callback._index] = std::move(callback._value);
}
void Button::on(PointerAction action, Callback callback) {
    publishCallback(prepareCallback(action, std::move(callback)));
}

std::shared_ptr<Button> ButtonManager::add(std::string id, SDL_Rect bounds) {
    if (auto existing = get(id)) return existing;
    if (bounds.w < 0 || bounds.h < 0) throw std::invalid_argument("Button extents must be nonnegative");
    auto button = std::shared_ptr<Button>(new Button(std::move(id), bounds));
    button->on(PointerAction::Down, [this](Button &b) { press(get(b.id())); });
    button->on(PointerAction::Move, [this](Button &b) {
        hover(get(b.id()), static_cast<std::uint32_t>(SDL_GetTicks()));
    });
    _buttons.push_back(button);
    return button;
}
std::shared_ptr<Button> ButtonManager::addNew(std::string id, SDL_Rect bounds) {
    if (id.empty() || id.size() > 256 || id.find('\0') != id.npos || get(id))
        throw std::runtime_error("Invalid or duplicate view control '" + id + "'");
    return add(std::move(id), bounds);
}

void ButtonManager::renameControls(std::span<ControlId> changes) {
    std::set<const Button *> renamed;
    for (const auto &change : changes) {
        if (!contains(change.control) || change.id.empty() || change.id.size() > 256 ||
            change.id.find('\0') != change.id.npos || !renamed.insert(change.control.get()).second)
            throw std::runtime_error("Invalid view control rename");
    }
    const auto finalId = [&](const std::shared_ptr<Button> &control) -> const std::string & {
        const auto change = std::ranges::find(changes, control, &ControlId::control);
        return change == changes.end() ? control->id() : change->id;
    };
    std::set<std::string_view> finalIds;
    for (const auto &control : _buttons) {
        if (!finalIds.insert(finalId(control)).second)
            throw std::runtime_error("Replacement control identity conflicts");
    }

    auto editable = _editable;
    for (auto &id : editable) {
        if (const auto control = get(id)) id = finalId(control);
    }
    auto hovered = _currentButtonName;
    if (const auto control = get(hovered)) hovered = finalId(control);

    for (auto &change : changes) change.control->_id.swap(change.id);
    _editable.swap(editable);
    _currentButtonName.swap(hovered);
}

std::shared_ptr<Button> ButtonManager::get(std::string_view id) const {
    for (const auto &button : _buttons) if (button->id() == id) return button;
    return {};
}
bool ButtonManager::contains(const std::shared_ptr<Button> &button) const { return button && get(button->id()) == button; }
void ButtonManager::remove(std::string_view id) { remove(get(id)); }
void ButtonManager::remove(const std::shared_ptr<Button> &button) {
    if (!button) return;
    if (contains(button)) {
        const auto found = std::find(_editable.begin(), _editable.end(), button->id());
        if (found != _editable.end()) _editable.erase(found);
    }
    if (_highlighted.lock() == button) _highlighted.reset();
    if (_pressed.lock() == button) _pressed.reset();
    std::erase(_buttons, button);
    if (_tooltipBar && _tooltipBar->_button == button) _tooltipBar->reset();
}
ButtonManager::Replacement::Replacement(ButtonManager &manager, std::span<const std::shared_ptr<Button>> removed)
    : _manager(&manager), _previous(manager._buttons), _previousEditable(manager._editable) {
    for (const auto &control : removed)
        if (!manager.contains(control))
            throw std::runtime_error("Replacement requires registered controls");
    for (const auto &control : removed) {
        std::erase(manager._buttons, control);
        std::erase(manager._editable, control->id());
    }
    _remaining = manager._buttons.size();
}
ButtonManager::Replacement::~Replacement() {
    if (!_committed) {
        _manager->_buttons.swap(_previous);
        _manager->_editable.swap(_previousEditable);
    }
}
void ButtonManager::Replacement::attach(std::span<const std::shared_ptr<Button>> controls) {
    if (_committed) throw std::logic_error("Control replacement has already committed");
    for (const auto &control : controls) {
        if (!control || _manager->get(control->id())) throw std::runtime_error("Replacement control identity conflicts");
        _manager->_buttons.push_back(control);
    }
}
void ButtonManager::Replacement::placeLayers(std::span<const Layer> layers) {
    auto &controls = _manager->_buttons;
    std::vector<std::shared_ptr<Button>> ordered;
    ordered.reserve(controls.size());
    for (const auto &old : _previous) {
        const auto layer = std::ranges::find(layers, old, &Layer::previous);
        if (layer != layers.end())
            ordered.insert(ordered.end(), layer->controls.begin(), layer->controls.end());
        if (std::ranges::find(controls, old) != controls.end()) ordered.push_back(old);
    }
    for (const auto &control : controls)
        if (std::ranges::find(ordered, control) == ordered.end()) ordered.push_back(control);
    controls.swap(ordered);
}
void ButtonManager::Replacement::commitPreservingLayer(
        std::span<const std::shared_ptr<Button>> previousOwner) noexcept {
    auto &controls = _manager->_buttons;
    const auto owned = [&](const auto &button) {
        return std::ranges::find(previousOwner, button) != previousOwner.end();
    };
    const auto candidateOwned = [&](const auto &button) {
        return owned(button) || std::ranges::find(_previous, button) == _previous.end();
    };
    const auto lastOwned = std::find_if(_previous.rbegin(), _previous.rend(), owned);
    const auto afterLayer = lastOwned.base();

    auto next = controls.begin();
    const auto place = [&](auto candidate) {
        if (candidate == controls.end()) return;
        std::rotate(next, candidate, candidate + 1);
        ++next;
    };
    for (auto previous = _previous.begin(); previous != _previous.end(); ++previous) {
        if (previous == afterLayer && lastOwned != _previous.rend()) {
            auto candidate = std::find_if(next, controls.end(), candidateOwned);
            while (candidate != controls.end()) {
                place(candidate);
                candidate = std::find_if(next, controls.end(), candidateOwned);
            }
        }
        if (owned(*previous))
            place(std::find_if(next, controls.end(), candidateOwned));
        else
            place(std::find(next, controls.end(), *previous));
    }
    _committed = true;
}

void ButtonManager::Replacement::commit(Interaction interaction, Placement placement) noexcept {
    if (placement == Placement::PreviousLayer) {
        auto &controls = _manager->_buttons;
        const auto added = controls.begin() + _remaining;
        const auto layer = std::mismatch(_previous.begin(), _previous.end(), controls.begin(), added).second;
        std::rotate(layer, added, controls.end());
    }
    if (interaction == Interaction::Reset) _manager->resetInteraction();
    else if (interaction == Interaction::Retain) {
        if (!_manager->contains(_manager->_highlighted.lock())) _manager->_highlighted.reset();
        if (!_manager->contains(_manager->_pressed.lock())) _manager->_pressed.reset();
    }
    _committed = true;
    HE_DEBUG(3, Debug::Component::Ui, "Controls replaced previous=%zu current=%zu interaction=%u",
             _previous.size(), _manager->_buttons.size(), static_cast<unsigned>(interaction));
}
void ButtonManager::resetInteraction() noexcept {
    _pointer.reset();
    _currentButtonName.clear();
    _highlighted.reset();
    _pressed.reset();
    _tooltip.clear();
    if (_tooltipBar) {
        _tooltipBar->_caption.cancel();
        std::erase(_buttons, _tooltipBar->_button);
        _tooltipBar->_button.reset();
        _tooltipBar->_newTarget = false;
    }
}
void ButtonManager::clear() {
    _pointer.reset();
    _currentButtonName.clear();
    _highlighted.reset(); _pressed.reset(); _tooltip.clear(); _editable.clear(); _buttons.clear();
    if (_tooltipBar) _tooltipBar->reset();
}
void ButtonManager::bringToFront(std::string_view id) {
    const auto found = std::find_if(_buttons.begin(), _buttons.end(), [&](const auto &button) { return button->id() == id; });
    if (found != _buttons.end()) std::rotate(found, found + 1, _buttons.end());
}
void ButtonManager::raiseGroup(std::span<const std::shared_ptr<Button>> controls) {
    std::stable_partition(_buttons.begin(), _buttons.end(), [controls](const auto &button) {
        return std::ranges::find(controls, button) == controls.end();
    });
}
void ButtonManager::sendToBack(std::string_view id) {
    const auto found = std::find_if(_buttons.begin(), _buttons.end(), [&](const auto &button) { return button->id() == id; });
    if (found != _buttons.end()) std::rotate(_buttons.begin(), found, found + 1);
}
void ButtonManager::sendGroupToBack(std::span<const std::shared_ptr<Button>> controls) {
    for (auto control = controls.rbegin(); control != controls.rend(); ++control)
        if (contains(*control)) sendToBack((*control)->id());
}
void ButtonManager::highlight(const std::shared_ptr<Button> &button) { if (contains(button)) _highlighted = button; }
void ButtonManager::hover(const std::shared_ptr<Button> &button, std::uint32_t now) {
    if (!contains(button)) return;
    _currentButtonName = button->id();
    highlight(button);
    requestTooltip(button->tooltip, now);
}
std::shared_ptr<Button> ButtonManager::getCurrentButton() const {
    return _currentButtonName.empty() ? nullptr : get(_currentButtonName);
}
void ButtonManager::setPressFeedback(std::function<void()> callback) { _pressFeedback = std::move(callback); }
void ButtonManager::press(const std::shared_ptr<Button> &button) {
    if (!contains(button)) return;
    _pressed = button;
    const auto feedback = _pressFeedback;
    if (feedback) feedback();
}

void ButtonManager::makeEditable(std::string_view id) { if (get(id)) _editable.emplace_back(id); }
bool ButtonManager::editable(std::string_view id) const {
    return get(id) && std::find(_editable.begin(), _editable.end(), id) != _editable.end();
}
void ButtonManager::highlightNextEditable() {
    if (_editable.empty()) return;
    std::size_t next = 0;
    if (const auto current = _highlighted.lock()) {
        const auto found = std::find(_editable.begin(), _editable.end(), current->id());
        if (found != _editable.end()) next = (static_cast<std::size_t>(found - _editable.begin()) + 1) % _editable.size();
    }
    _highlighted = get(_editable[next]);
}

bool ButtonManager::cursorVisible(std::int64_t now) {
    if (_caretPhase) return *_caretPhase;
    if (now < _cursorDeadline - 1) return false;
    if (now >= _cursorDeadline) _cursorDeadline = now + 2;
    return true;
}

void ButtonManager::enableTooltips(const IcuData &data, const FontSet &fonts, std::string locale,
                                  const TooltipLayout &layout, bool referenceEnglish) {
    if (_tooltipBar) throw std::logic_error("Tooltips are already configured");
    _tooltipBar = std::make_unique<Tooltip>(*this, data, fonts, std::move(locale), layout, referenceEnglish);
}
void ButtonManager::requestTooltip(std::string text, std::uint32_t now) {
    auto requested = text == " " ? std::string{} : text;
    if (_tooltipBar) _tooltipBar->request(std::move(text), now);
    _tooltip.swap(requested);
}
void ButtonManager::validateTooltip(std::string_view text) const {
    if (_tooltipBar) _tooltipBar->prepare(std::string(text));
}
void ButtonManager::updateTooltip(std::uint32_t now, bool animations) {
    if (_tooltipBar) _tooltipBar->update(now, animations);
}
bool ButtonManager::tooltipAnimating() const { return _tooltipBar && _tooltipBar->active(); }

void ButtonManager::activate(std::string_view id) {
    const auto button = get(id);
    if (!button || !button->visible) return;
    HE_DEBUG(3, Debug::Component::Input, "Control activated id=%s", button->id().c_str());
    const auto callback = button->_callbacks[static_cast<std::size_t>(PointerAction::Up)];
    if (callback) (*callback)(*button);
}
bool ButtonManager::pointer(PointerAction action, int x, int y) {
    _pointer = SDL_Point{x, y};
    if (action == PointerAction::Up) _pressed.reset();
    const auto selected = findAt({x, y});
    if (action != PointerAction::Move)
        HE_DEBUG(3, Debug::Component::Input, "Pointer action=%u logical=%d,%d control=%s",
                 static_cast<unsigned>(action), x, y, selected ? selected->id().c_str() : "none");
    if (!selected) {
        const auto result = pointerOutside(action);
        _pointer = SDL_Point{x, y};
        return result;
    }
    const auto callback = selected->_callbacks.at(static_cast<std::size_t>(action));
    if (callback) (*callback)(*selected);
    return true;
}
std::shared_ptr<Button> ButtonManager::findAt(SDL_Point position) const {
    for (auto i = _buttons.rbegin(); i != _buttons.rend(); ++i) {
        if (!(*i)->visible) continue;
        const auto &b = (*i)->bounds;
        if (position.x >= b.x && std::int64_t{position.x} <= std::int64_t{b.x} + b.w
            && position.y >= b.y && std::int64_t{position.y} <= std::int64_t{b.y} + b.h) return *i;
    }
    return {};
}

bool ButtonManager::pointerOutside(PointerAction action) {
    _pointer.reset();
    if (action == PointerAction::Up) _pressed.reset();
    if (action == PointerAction::Move) {
        _highlighted.reset();
        requestTooltip(" ", static_cast<std::uint32_t>(SDL_GetTicks()));
    }
    return false;
}

bool ButtonManager::event(SDL_Renderer &renderer, const SDL_Event &event, PointerRouting routing) {
    if (event.type == SDL_EVENT_WINDOW_MOUSE_LEAVE &&
        event.window.windowID == SDL_GetWindowID(SDL_GetRenderWindow(&renderer)))
        return pointerOutside(PointerAction::Move);
    PointerAction action;
    SDL_WindowID window;
    if (event.type == SDL_EVENT_MOUSE_MOTION) {
        action = PointerAction::Move; window = event.motion.windowID;
    } else if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN || event.type == SDL_EVENT_MOUSE_BUTTON_UP) {
        if (event.button.button != SDL_BUTTON_LEFT) return false;
        action = event.type == SDL_EVENT_MOUSE_BUTTON_DOWN ? PointerAction::Down : PointerAction::Up;
        window = event.button.windowID;
    } else return false;
    if (window != SDL_GetWindowID(SDL_GetRenderWindow(&renderer))) return false;
    const SDL_FPoint position = action == PointerAction::Move
        ? SDL_FPoint{event.motion.x, event.motion.y}
        : SDL_FPoint{event.button.x, event.button.y};
    const auto point = Engine::windowToCanvasPixel(renderer, position);
    if (action != PointerAction::Move)
        HE_DEBUG(3, Debug::Component::Input, "Pointer mapping window=%.2f,%.2f logical=%d,%d routing=%u",
                 position.x, position.y, point.x, point.y, static_cast<unsigned>(routing));
    if (!Engine::insideLogicalCanvas(renderer, point)) return pointerOutside(action);
    if (routing == PointerRouting::TrackOnly) {
        _pointer = point;
        if (action == PointerAction::Up) _pressed.reset();
        return true;
    }
    return pointer(action, point.x, point.y);
}
ButtonState ButtonManager::state(const std::shared_ptr<Button> &button) const {
    if (button && _pressed.lock() == button) return ButtonState::Pressed;
    if (button && _highlighted.lock() == button) return ButtonState::Highlighted;
    return ButtonState::Normal;
}
std::vector<ButtonPresentation> ButtonManager::drawing() const {
    std::vector<ButtonPresentation> result;
    for (const auto &button : _buttons)
        if (button->bounds.x >= 0 && button->bounds.y >= 0) result.push_back({button, state(button)});
    return result;
}

} // namespace HackerElite
