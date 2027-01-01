// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "app/view_canvas.h"
#include "audio/sound_command.h"
#include "game/task_panel_presentation.h"
#include "ui/task_window.h"
#include "ui/task_progress_view.h"
#include <bitset>
#include <map>

namespace HackerElite {

class GameSession;

struct PointerFollow {
    struct Placement {
        SDL_Point offset;
        bool raise;
    };
    struct Mode {
        std::optional<Placement> selected, unselected;
    };
    Mode running, paused;

    const std::optional<Placement> &placement(bool advancing, bool selected) const {
        const auto &mode = advancing ? running : paused;
        return selected ? mode.selected : mode.unselected;
    }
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
    using FrameServiceCheck = std::function<bool(std::string_view)>;

    class Surface : public std::enable_shared_from_this<Surface> {
    public:
        virtual ~Surface() = default;

    protected:
        Surface(SDL_Renderer &renderer, ButtonManager &buttons, GameSession &session, TaskHandle handle,
                const CatalogLoginData &shared, std::shared_ptr<const ContentSet> accepted, std::uint32_t now,
                std::string target, TaskWindowActionHandler routeAction, FrameServiceCheck supportsFrameService);
        struct Layout {
            TaskProgressPolicy::Capabilities capabilities;
            bool keepPosition = false;
            std::string_view diagnostic{};
        };
        struct Services {
            std::string frame, preparation;
        };
        struct Presentation {
            std::string program;
            std::unique_ptr<TaskProgressView> view;
            std::unique_ptr<TaskProgressPolicy> policy;
            Services services;
            std::string_view diagnostic;
        };
        struct PreparedProgress {
            TaskProgressPolicy::Update effects;
            std::shared_ptr<std::unique_ptr<TaskProgressView::Caption>> caption;
        };
        Presentation preparePanel(const ContentSet &source, std::uint32_t tick, std::string_view kind, Layout layout);
        PreparedProgress prepareProgress(std::span<const ScriptValue> arguments);
        void publishProgress(PreparedProgress &update) noexcept;
        enum class CommandResult { Continue, Selected, Retired };
        using Command = std::function<CommandResult()>;
        void bindCommand(std::string name, Command command);
        CommandResult dispatchInput(bool blocked);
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
        Services prepareServices(const ContentSet &source, std::string_view kind) const;
        std::span<const std::shared_ptr<Button>> controls() const;
        virtual bool moving() const = 0;
        virtual bool reloadReady() const { return true; }
        virtual void compose(const ContentSet &source, std::uint32_t tick, bool opening) = 0;
        virtual void update(bool blocked) = 0;

        const CatalogLoginData &_shared;
        std::shared_ptr<const ContentSet> _accepted;
        const std::uint64_t _revision;
        const TaskWindowActionHandler _routeAction;
        const FrameServiceCheck _supportsFrameService;
        std::map<std::string, Command, std::less<>> _commands;
        bool _retired = false;

    protected:
        Presentation presentation;
    };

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
    std::shared_ptr<Surface> _surface;
};

} // namespace HackerElite
