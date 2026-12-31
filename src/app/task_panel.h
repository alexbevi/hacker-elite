// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "app/view_canvas.h"
#include "audio/sound_command.h"
#include "game/task_panel_presentation.h"
#include "ui/task_window.h"
#include <bitset>

namespace HackerElite {

class GameSession;

struct PointerFollow {
    std::optional<SDL_Point> running, paused;
};

PointerFollow composePointerFollow(const ContentSet &content, std::string_view target);

class TaskControlInput : public std::enable_shared_from_this<TaskControlInput> {
public:
    using Releases = std::bitset<256>;
    using ActiveTime = std::function<std::optional<std::uint32_t>()>;

    TaskControlInput(ButtonManager &buttons, ActiveTime activeTime);
    ViewCanvas::Bind binding();
    bool pending() const { return _pending.any(); }
    Releases take(bool blocked);
    std::size_t size() const { return _actions.size(); }
    std::size_t indexOf(const std::shared_ptr<Button> &control) const;
    const std::string *action(const Releases &releases, std::size_t index) const;

private:
    struct Entry {
        std::weak_ptr<Button> control;
        std::string name;
    };

    ButtonManager &_buttons;
    ActiveTime _activeTime;
    Releases _pending;
    std::vector<Entry> _actions;
};

class TaskPanel final : public ReloadableTaskWindow {
public:
    enum class Service { Caption, Progress, Decypher };

    class Surface {
    public:
        virtual ~Surface() = default;

    protected:
        Surface(SDL_Renderer &renderer, ButtonManager &buttons, GameSession &session, TaskHandle handle,
                const ContentSet &base, std::shared_ptr<const ContentSet> accepted, std::uint32_t now,
                std::string target, Service service);
        const ContentSet &content() const;
        bool current() const noexcept;
        void retire() noexcept;
        void retireFailedTask() noexcept;
        void raiseControls();

        SDL_Renderer &renderer;
        ButtonManager &buttons;
        GameSession &session;
        const TaskHandle handle;
        std::uint32_t now;
        const std::string target;

    private:
        friend class TaskPanel;
        virtual std::span<const std::shared_ptr<Button>> controls() const = 0;
        virtual bool animating() const = 0;
        virtual bool pending() const = 0;
        virtual void compose(const ContentSet &source, std::uint32_t tick, bool opening) = 0;
        virtual void update(bool blocked) = 0;
        virtual void draw() = 0;

        const ContentSet &_base;
        std::shared_ptr<const ContentSet> _accepted;
        const std::uint64_t _revision;
        const Service _service;
        bool _retired = false;
    };

    struct Driver {
        std::span<const std::string_view> phases;
        std::function<TaskPanelStatus(bool opening)> status;
        std::function<void(std::shared_ptr<TaskPanelPresentation>)> attach;
        std::function<bool()> animating;
        std::function<std::pair<float, bool>(const std::optional<TaskPanelSignalStyle> &)> signals;
        std::function<bool()> audioEnabled;
        std::function<void(std::string_view, std::string_view)> command;
    };

    TaskPanel(SDL_Renderer &renderer, const CatalogLoginData &shared, ButtonManager &buttons, MessageBox &messages,
              GameSession &session, TaskHandle task, std::vector<SoundCommand> &sounds, std::uint32_t now,
              std::string target, std::shared_ptr<const ContentSet> accepted, Driver driver,
              TaskWindowActionHandler routeAction);
    explicit TaskPanel(std::shared_ptr<Surface> surface);
    ~TaskPanel() override;
    TaskHandle task() const override;
    bool active() const override;
    bool animating() const override;
    std::string_view layoutView() const override;
    bool ownsLayoutControl(const std::shared_ptr<Button> &button) const override;
    void reload(std::shared_ptr<const ContentSet> content, std::uint32_t now) override;
    std::string_view inputPreparationPhase() const override;
    void prepareInput(std::uint32_t now) noexcept override;
    TaskWindowService updateService() const override;
    void serviceUpdate(std::uint32_t now, bool blocked) override { update(now, blocked); }
    void update(std::uint32_t now, bool blocked);
    void draw() override;
    void raise() override;

private:
    struct State;
    std::shared_ptr<Surface> _surface;
};

} // namespace HackerElite
