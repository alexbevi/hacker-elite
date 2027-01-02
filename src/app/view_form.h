// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "app/game_entry.h"
#include "app/view_list.h"
#include "ui/login_input.h"

namespace HackerElite {
class ViewForm {
public:
    struct Editor {
        std::string role;
        bool password = false;
        std::optional<std::string> initial{};
        bool retainOnReload = true;
    };
    enum class Surface { Form, Document, Canvas, Diagram };
    struct Model {
        std::string operation;
        std::string address;
        std::vector<ScriptValue> extra;
        std::vector<Editor> editors;
        std::uint32_t start;
        std::vector<std::string> items{};
        ViewCanvas::Images *retainedImages = nullptr;
        std::vector<SDL_Point> points{};
        bool requireControls = false;
        bool localNavigation = false;
        bool timed = false;
        std::string reservedPrefix{};
        std::map<std::string, std::int64_t> numbers{};
        std::function<CatalogSelection(const ContentSet &, std::string_view)> text{};
        std::function<std::string(const ContentSet &)> diagram{};
        bool desktopForm = false;
        std::string snapshot{};
        Surface surface = Surface::Form;
        std::function<std::vector<ScriptValue>(const ContentSet &)> values{};
        std::string collection{};
        std::string initialPage{};
        bool editorAliases = false;
    };
    struct Event {
        Engine::Input input;
        bool repeated = false;
        std::weak_ptr<Button> hover{};
        int row = 0;
        SDL_Rect bounds{};
    };
    struct Result {
        bool handled = false;
        std::optional<ViewCommand> command;
    };
    using Dispatch = std::function<void(Event)>;

    ViewForm(SDL_Renderer &renderer, const CatalogLoginData &shared, const ContentSet &content, ButtonManager &buttons,
             MessageBox &messages, Model model, Dispatch dispatch,
             std::vector<ScriptHostFunction> bindings = {},
             std::optional<ViewList::Model> initial = {},
             std::vector<ScriptHostFunction> open = {});
    ViewForm(SDL_Renderer &renderer, ViewSource source, const ContentSet &content, ButtonManager &buttons, MessageBox &messages,
             Model model, Dispatch dispatch, std::vector<ScriptHostFunction> bindings = {},
             std::optional<ViewList::Model> initial = {}, std::vector<ScriptHostFunction> open = {});
    ViewForm(const ViewForm &) = delete;
    ViewForm &operator=(const ViewForm &) = delete;

    void reload(const ContentSet &content, std::uint32_t now, std::optional<ViewList::Model> initial = {});
    void recompose(std::vector<ScriptValue> values, std::uint32_t now);
    void event(const SDL_Event &event);
    Result handle(const Event &event) const { return handle(event, _model.extra); }
    Result handle(const Event &event, std::vector<ScriptValue> extra,
                  std::vector<ScriptHostFunction> bindings = {}) const;
    std::optional<ViewCommand> navigate(const Event &event, std::uint32_t now);
    void show(const std::string &reason, std::uint32_t now, const MessageBox::Callback &publish = {});
    void showError(const std::string &title, const std::string &body, std::uint32_t now);
    void showError(const CatalogSelection &title, const CatalogSelection &body, std::uint32_t now);
    ViewCanvas::Caption prepareLabel(std::string_view id, const CatalogSelection &value);
    ViewCanvas::Caption alternateCaption(const std::string &key) const;
    void publishCaption(ViewCanvas::Caption caption);
    std::string composeText(std::span<const ScriptValue> args, std::vector<ScriptHostFunction> bindings,
                            std::string_view composer = {}) const;
    const std::string &target() const;
    void refresh(const ViewList::Model &values, std::uint32_t now);
    void composeDiagram(std::span<const ScriptValue> args, bool initial, std::vector<ScriptHostFunction> bindings);
    void drawDiagram(std::uint32_t now);
    ViewCanvas &canvas();
    const std::string &page() const;
    void listEvent(const SDL_Event &event);
    int listOffset() const;
    SDL_Rect rowBounds(int row) const;
    int highlightRow(int row);
    void draw(int selectedRow = 0);
    void startTimers(std::uint32_t now) noexcept;
    void update(std::uint32_t now, bool animateButtons = true);
    bool animating() const;
    TutorialRemotePage observation() const;
    std::string_view operation() const { return _model.operation; }
    const Model &model() const { return _model; }
    const ContentSet &content() const;
    const std::string &provider() const;
    SDL_Point point(std::size_t index) const { return _model.points.at(index); }
    const std::string &placeholder() const;
    const std::shared_ptr<Button> &field(const std::string &role) const;
    const std::vector<std::shared_ptr<Button>> &registrations() const;
    LoginInput *input() const;

private:
    struct Display;
    std::string resolve(const Event &event) const;
    std::shared_ptr<Display> prepare(const ContentSet &content, std::uint32_t now,
                                     std::vector<ScriptHostFunction> extra = {}, std::string page = {},
                                     std::optional<ViewList::Model> initial = {},
                                     std::vector<ScriptHostFunction> open = {});
    SDL_Renderer &_renderer;
    ViewSource _source;
    ButtonManager &_buttons;
    MessageBox &_messages;
    Model _model;
    Dispatch _dispatch;
    bool _animateButtons = true;
    std::shared_ptr<Display> _display;
};
} // namespace HackerElite
