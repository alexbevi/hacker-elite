// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/ip_lookup_input.h"
#include "game/game_session.h"

namespace HackerElite {
namespace {
struct Commit final : IpLookupPresentationCommit {
    std::unique_ptr<InputFieldPublication> field;
    explicit Commit(std::unique_ptr<InputFieldPublication> value = {}) : field(std::move(value)) {}
    bool current() const noexcept override { return !field || field->current(); }
    void publish() noexcept override { if (field) field->publish(); }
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
        using Caption = CanvasTaskWindow::InputCaption;
        switch (change.caption) {
        case IpLookupCaption::Preserve:
            return std::make_unique<Commit>();
        case IpLookupCaption::Enter:
            return std::make_unique<Commit>(_window->prepareInputCaption(Caption::Prompt));
        case IpLookupCaption::NotFound:
            return std::make_unique<Commit>(_window->prepareInputCaption(Caption::Missing));
        case IpLookupCaption::Host:
            if (!change.name) throw std::logic_error("IP Lookup result lacks a name");
            return std::make_unique<Commit>(_window->prepareInputCaption(Caption::Result,
                formatSessionText(_window->content(), _source.locale, *change.name)));
        }
        throw std::logic_error("Unknown IP Lookup result caption");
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
