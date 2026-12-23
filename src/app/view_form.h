// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "app/view_list.h"
#include "content/view_action.h"
#include "ui/login_input.h"

namespace HackerElite {
class ViewForm {
public:
    struct Editor {
        std::string role;
        bool password = false;
        std::optional<std::string> initial{};
    };
    struct Model {
        std::string_view target;
        std::string address;
        std::vector<ScriptValue> extra;
        std::vector<Editor> editors;
        std::uint32_t start;
    };
    using Dispatch = std::function<void(const std::string &)>;

    ViewForm(SDL_Renderer &renderer, const CatalogLoginData &shared, const ContentSet &content, ButtonManager &buttons,
             MessageBox &messages, Model model, Dispatch dispatch,
             std::vector<ScriptHostFunction> bindings = {});
    ViewForm(const ViewForm &) = delete;
    ViewForm &operator=(const ViewForm &) = delete;

    void reload(const ContentSet &content, std::uint32_t now);
    std::optional<ViewCommand> handle(const std::string &action, std::vector<ScriptValue> extra) const;
    void show(const std::string &reason, std::uint32_t now);
    void draw();
    void update(std::uint32_t now);
    bool animating() const;
    const ContentSet &content() const;
    const std::string &placeholder() const;
    const std::shared_ptr<Button> &field(const std::string &role) const;
    const std::vector<std::shared_ptr<Button>> &registrations() const;
    LoginInput *input() const;

private:
    struct Display;
    std::vector<ScriptHostFunction> bindings(Display &display, InputConfiguration &config, bool &configured);
    std::shared_ptr<Display> prepare(const ContentSet &content, std::uint32_t now,
                                     std::vector<ScriptHostFunction> extra = {});
    SDL_Renderer &_renderer;
    const CatalogLoginData &_shared;
    ButtonManager &_buttons;
    MessageBox &_messages;
    Model _model;
    Dispatch _dispatch;
    std::shared_ptr<Display> _display;
};
} // namespace HackerElite
