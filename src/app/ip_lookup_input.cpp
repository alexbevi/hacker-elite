// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/ip_lookup_input.h"
#include "game/game_session.h"

namespace HackerElite {
namespace {
constexpr auto feedbackTarget = "hacker-elite:ip-lookup-feedback";
constexpr std::array<std::string_view, 4> outcomes{"reset", "missing", "located", "reported"};

struct Commit final : IpLookupPresentationCommit {
    std::unique_ptr<InputFieldPublication> field;
    explicit Commit(std::unique_ptr<InputFieldPublication> value) : field(std::move(value)) {}
    bool current() const noexcept override { return field->current(); }
    void publish() noexcept override { field->publish(); }
};

class IpLookupInput final : public CanvasTaskWindow::Editor, public IpLookupPresentation,
                            public std::enable_shared_from_this<IpLookupInput> {
public:
    IpLookupInput(const CatalogLoginData &source, GameSession &session, TaskHandle task, IpLookupWorldPublication publish)
        : _source(source), _session(session), _task(task), _revision(session.revision()),
          _probe(session.ipProbe(task)), _publish(std::move(publish)) {}

    bool taskActive() const noexcept override {
        return _session.revision() == _revision && _session.ipLookup(_task);
    }
    bool running() const override { return _session.state()->speed != 0; }
    bool alternate() const override { return _probe; }
    CanvasTaskWindow::InputFeedbacks feedback(const ContentSet &content, std::string_view prompt,
                                              std::string_view missing) const override {
        using Feedback = CanvasTaskWindow::InputFeedback;
        using enum Feedback::Source;
        auto view = content.activateView(feedbackTarget);
        CanvasTaskWindow::InputFeedbacks responses;
        for (const auto outcome : outcomes) {
            const std::array<ScriptValue, 2> args{std::string(outcome), _probe};
            const auto result = view->invoke("caption", args);
            const auto *caption = std::get_if<std::string>(&result);
            if (!caption) throw std::runtime_error("Invalid Lookup feedback caption");
            Feedback response{Text, {}};
            if (caption->empty()) {
                response.source = Keep;
            } else if (*caption == "name") {
                if (outcome != "located") throw std::runtime_error("Lookup feedback cannot use an unavailable host name");
                response.source = Value;
            } else if (*caption == "prompt") {
                response.text = prompt;
            } else if (*caption == "missing") {
                response.text = missing;
            } else {
                response.text = content.viewText(feedbackTarget, _source.locale, *caption).message.text;
            }
            responses.emplace(outcome, std::move(response));
        }
        return responses;
    }
    void attach(CanvasTaskWindow &window) override {
        _session.attachIpLookup(_task, shared_from_this());
        _window = &window;
    }
    void detach() noexcept override { _window = nullptr; }
    void submit(std::uint32_t now) override { _session.goIpLookup(_task, now); }

    bool active() const noexcept override { return _window && _window->active(); }
    std::string text() const override {
        if (!active()) throw std::runtime_error("IP Lookup view is inactive");
        return _window->inputText();
    }

    std::unique_ptr<IpLookupPresentationCommit> prepare(const IpLookupChange &change) override {
        if (!active()) throw std::runtime_error("IP Lookup view is inactive");
        const auto outcome = outcomes.at(static_cast<std::size_t>(change.outcome));
        return std::make_unique<Commit>(_window->prepareInputFeedback(outcome, [&] {
            if (!change.name) throw std::logic_error("IP Lookup result lacks a name");
            return formatSessionText(_window->content(), _source.locale, *change.name);
        }));
    }

    void publishWorld(const SessionState &preview, const std::function<void()> &operation) override {
        if (!active() || !_publish) throw std::runtime_error("IP Lookup publication is unavailable");
        _publish(preview, operation);
    }

private:
    const CatalogLoginData &_source;
    GameSession &_session;
    TaskHandle _task;
    std::uint64_t _revision;
    bool _probe;
    IpLookupWorldPublication _publish;
    CanvasTaskWindow *_window = nullptr;
};
} // namespace

std::shared_ptr<CanvasTaskWindow::Editor> ipLookupInput(const CatalogLoginData &source, GameSession &session,
                                                       TaskHandle task, IpLookupWorldPublication publish) {
    return std::make_shared<IpLookupInput>(source, session, task, std::move(publish));
}
} // namespace HackerElite
