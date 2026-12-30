// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "app/remote_page_input.h"
#include "app/view_form.h"

namespace HackerElite {
class DialogForm final : public RemotePageInput {
public:
    using Action = std::function<void(DialogForm &, std::uint32_t)>;
    struct Source {
        std::function<bool()> current;
        std::function<std::vector<ScriptValue>(const ViewForm &)> input;
        std::function<std::vector<ScriptHostFunction>(const ViewForm &, Action &)> actions;
        std::function<Action(const ViewForm &, const ViewCommand &)> legacy;
    };

    DialogForm(SDL_Renderer &renderer, const CatalogLoginData &shared, ButtonManager &buttons, MessageBox &messages,
               const ContentSet &content, ViewForm::Model model, Source source);
    void start() noexcept { _started = true; }
    bool event(const SDL_Event &event, std::uint32_t now) override;
    void update(std::uint32_t now);
    void reload(const ContentSet &content, std::uint32_t now);
    void draw() override;
    bool animating() const override;
    std::vector<std::shared_ptr<Button>> registrations() const override;
    TutorialRemotePage observation() const { return _form->observation(); }
    std::string_view operation() const { return _form->operation(); }
    ViewForm &form() { return *_form; }
    void replace(ViewForm::Model model, const std::function<void()> &publish);
    void showFeedback(const std::string &reason, std::uint32_t now, const std::function<void()> &publish);
    void close(std::string operation) { _return = std::move(operation); }
    std::optional<std::string> takeReturn();
    std::optional<std::string> takeError() { return std::exchange(_error, {}); }

private:
    std::unique_ptr<ViewForm> prepare(const ContentSet &content, ViewForm::Model model);
    bool current() const;
    bool interactive() const;
    bool activate(const ViewForm::Event &event);

    SDL_Renderer &_renderer;
    const CatalogLoginData &_shared;
    ButtonManager &_buttons;
    MessageBox &_messages;
    Source _source;
    std::unique_ptr<ViewForm> _form;
    Action _request;
    std::optional<std::string> _return, _error;
    bool _started = false;
};
} // namespace HackerElite
