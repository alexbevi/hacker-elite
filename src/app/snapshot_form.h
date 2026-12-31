// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "app/view_form.h"
#include "app/view_poll_policy.h"
#include "ui/pane_presentation.h"

namespace HackerElite {
class SnapshotForm final : public PanePresentation {
public:
    using Snapshot = std::function<std::vector<ScriptValue>(const ContentSet &)>;
    struct Source {
        std::function<bool()> current;
        std::function<Snapshot()> capture;
        std::function<std::vector<ScriptValue>()> input;
        std::function<void(const ViewCommand &)> validate;
        std::function<int()> speed;
        std::string_view pollTarget;
    };
    SnapshotForm(SDL_Renderer &renderer, ViewSource view, ButtonManager &buttons, MessageBox &messages,
                 ViewForm::Model model, Source source, const ContentSet *views = nullptr);
    void reload(const ContentSet &content, std::uint32_t now);
    void advance(std::uint32_t now);
    bool event(const SDL_Event &event);
    std::optional<ViewCommand> takeRequest();
    std::optional<std::string> takeError(std::uint32_t now);
    void showMessage(const CatalogSelection &title, const CatalogSelection &body, std::uint32_t now);
    void draw() override;
    bool animating() const override;
    std::vector<std::shared_ptr<Button>> registrations() const override;
    TutorialRemotePage observation() const { return _form->observation(); }
    std::string_view operation() const { return _form->operation(); }

private:
    ViewList::Model compose(const Snapshot &snapshot, const ContentSet &content, std::uint32_t &interval) const;
    bool registered() const;
    bool activate(const ViewForm::Event &event);
    void fail(const std::exception &failure);

    SDL_Renderer &_renderer;
    ViewSource _view;
    ButtonManager &_buttons;
    MessageBox &_messages;
    Source _source;
    Snapshot _snapshot;
    std::unique_ptr<ViewForm> _form;
    std::optional<ViewPollPolicy> _poll;
    std::uint32_t _lastPoll, _interval = 0;
    bool _failed = false;
    std::optional<ViewCommand> _request;
    std::optional<std::string> _error;
};
} // namespace HackerElite
