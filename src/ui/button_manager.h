// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <SDL3/SDL.h>
#include <array>
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace HackerElite {

class IcuData;
class FontSet;
class Tooltip;
struct TooltipLayout;
class TooltipView;

enum class PointerRouting { Dispatch, TrackOnly };

enum class PointerAction { Move, Down, Up };
enum class ButtonState { Normal, Highlighted, Pressed };

class Button {
public:
    using Callback = std::function<void(Button &)>;
    Button(const Button &) = delete;
    Button &operator=(const Button &) = delete;
    const std::string &id() const { return _id; }
    class PreparedCallback {
        friend class Button;
        PreparedCallback(std::size_t index, std::shared_ptr<Callback> value)
            : _index(index), _value(std::move(value)) {}
        std::size_t _index;
        std::shared_ptr<Callback> _value;
    };
    // Allocate and validate before a caller publishes its model change.
    static PreparedCallback prepareCallback(PointerAction action, Callback callback);
    void publishCallback(PreparedCallback callback) noexcept;
    void on(PointerAction action, Callback callback);
    SDL_Rect bounds;
    bool visible = true;
    std::string caption, tooltip;

private:
    friend class ButtonManager;
    Button(std::string id, SDL_Rect rect) : bounds(rect), _id(std::move(id)) {}
    std::string _id;
    std::array<std::shared_ptr<Callback>, 3> _callbacks;
};

struct ButtonPresentation {
    std::shared_ptr<const Button> button;
    ButtonState state;
};

class ButtonManager {
public:
    // Owner-thread replacement of controls. Rollback retains registration/Tab order and interaction;
    // commit normally clears interaction; Retain keeps the pointer, tooltip and surviving controls' state.
    class Replacement {
    public:
        // Defer leaves interaction to an enclosing replacement.
        enum class Interaction { Reset, Retain, Defer };
        enum class Placement { Front, PreviousLayer };
        Replacement(ButtonManager &manager, std::span<const std::shared_ptr<Button>> removed);
        ~Replacement();
        Replacement(const Replacement &) = delete;
        Replacement &operator=(const Replacement &) = delete;
        // Attach control identities; register their editable roles with makeEditable().
        void attach(std::span<const std::shared_ptr<Button>> controls);
        struct Layer {
            std::shared_ptr<Button> previous;
            std::span<const std::shared_ptr<Button>> controls;
        };
        void placeLayers(std::span<const Layer> layers);
        // PreviousLayer inserts the new controls where the first detached control was.
        // Keep the page layer in place and use the candidate's order within it.
        void commitPreservingLayer(std::span<const std::shared_ptr<Button>> previousOwner) noexcept;
        void commit(Interaction interaction = Interaction::Reset, Placement placement = Placement::Front) noexcept;
    private:
        ButtonManager *_manager;
        std::vector<std::shared_ptr<Button>> _previous;
        std::vector<std::string> _previousEditable;
        std::size_t _remaining = 0;
        bool _committed = false;
    };
    // Owner thread. Default callbacks borrow this stable manager.
    ButtonManager();
    ~ButtonManager();
    ButtonManager(const ButtonManager &) = delete;
    ButtonManager &operator=(const ButtonManager &) = delete;
    std::shared_ptr<Button> add(std::string id, SDL_Rect bounds);
    std::shared_ptr<Button> addNew(std::string id, SDL_Rect bounds);
    struct ControlId {
        std::shared_ptr<Button> control;
        std::string id;
    };
    void renameControls(std::span<ControlId> changes);
    std::shared_ptr<Button> get(std::string_view id) const;
    // Frontmost inclusive hit, including passive and zero-size controls.
    std::shared_ptr<Button> findAt(SDL_Point position) const;
    bool contains(const std::shared_ptr<Button> &button) const;
    void remove(std::string_view id);
    // Identity check prevents stale screen owners from removing a replacement registration.
    void remove(const std::shared_ptr<Button> &button);
    void clear();
    void resetInteraction() noexcept;
    // Preserve control identity/state while raising its draw and hit-test order.
    void bringToFront(std::string_view id);
    void raiseGroup(std::span<const std::shared_ptr<Button>> controls);
    void sendToBack(std::string_view id);
    void sendGroupToBack(std::span<const std::shared_ptr<Button>> controls);
    // Scripted UI feedback changes highlight without requesting a tooltip.
    void highlight(const std::shared_ptr<Button> &button);
    void retargetPointer(std::string id) noexcept { _currentButtonName = std::move(id); }
    // Native hover also retains the control name and requests its tooltip.
    void hover(const std::shared_ptr<Button> &button, std::uint32_t now);
    // Resolve the last hover name now, even after blank/passive motion or removal.
    std::shared_ptr<Button> getCurrentButton() const;
    void press(const std::shared_ptr<Button> &button);
    // Borrowed feedback owner outlives this manager. Runs after a valid press,
    // including repeats; clear() preserves configuration. Highlight/activate do not call it.
    void setPressFeedback(std::function<void()> callback);
    bool pointer(PointerAction action, int x, int y);
    // Last logical pointer, including blank space. event() clears it outside
    // the logical viewport or on window leave.
    std::optional<SDL_Point> pointerPosition() const { return _pointer; }
    void activate(std::string_view id);
    void makeEditable(std::string_view id);
    bool editable(std::string_view id) const;
    void highlightNextEditable();
    std::shared_ptr<Button> highlighted() const { return _highlighted.lock(); }
    void setCaretPhase(std::optional<bool> visible) { _caretPhase = visible; }
    std::optional<bool> caretPhase() const { return _caretPhase; }
    bool cursorVisible(std::int64_t now);
    // Fonts outlive the manager. Configuration survives clear(); the bar is lazy.
    void enableTooltips(const IcuData &data, const FontSet &fonts, std::string locale,
                        const TooltipLayout &layout, bool referenceEnglish);
    void requestTooltip(std::string text, std::uint32_t now);
    // Check a staged caption without registering a bar or starting its animation.
    void validateTooltip(std::string_view text) const;
    void updateTooltip(std::uint32_t now, bool animations = true);
    bool tooltipAnimating() const;
    // Copies the event before SDL conversion. Only this renderer's window and left-button
    // input participate. TrackOnly updates position/release state for an owner
    // capturing a gesture; it dispatches no hit callback.
    bool event(SDL_Renderer &renderer, const SDL_Event &event, PointerRouting routing = PointerRouting::Dispatch);
    ButtonState state(const std::shared_ptr<Button> &button) const;
    // Registration order includes offscreen controls. The borrow ends on mutation.
    std::span<const std::shared_ptr<Button>> registrations() const noexcept { return _buttons; }
    std::vector<ButtonPresentation> drawing() const;
    // Last request, with one-space clearing exposed as empty; not the visible prefix.
    const std::string &tooltip() const { return _tooltip; }

private:
    friend class Tooltip;
    friend class TooltipView;
    bool pointerOutside(PointerAction action);
    std::vector<std::shared_ptr<Button>> _buttons;
    std::vector<std::string> _editable;
    std::optional<bool> _caretPhase;
    std::int64_t _cursorDeadline = 0;
    std::weak_ptr<Button> _highlighted, _pressed;
    std::optional<SDL_Point> _pointer;
    std::string _tooltip;
    std::string _currentButtonName;
    std::unique_ptr<Tooltip> _tooltipBar;
    std::function<void()> _pressFeedback;
};

} // namespace HackerElite
