// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "app/game_entry.h"
#include "resources/resources.h"
#include "ui/message_box.h"
#include "ui/pane_presentation.h"

namespace HackerElite {
class FilteredList final : public PanePresentation {
public:
    struct Selection {
        std::size_t index;
        std::string key;
    };
    struct Item {
        std::optional<CatalogSelection> label;
        unsigned status;
        bool marked;
    };
    using Keys = std::vector<std::string>;
    using Read = std::function<Item(const std::string &)>;
    using Commit = std::function<void()>;

    struct Publication {
        virtual void select(Selection item) = 0;
        virtual void refresh(const Read &read, const Commit &commit) = 0;
        virtual void remove(Keys keys, const Commit &commit) = 0;
        virtual void mark(unsigned status, const Commit &commit) = 0;
    protected:
        ~Publication() = default;
    };

    struct Source {
        virtual ~Source() = default;
        virtual void start() noexcept = 0;
        virtual bool live() const = 0;
        virtual bool running() const = 0;
        virtual bool blocked() const = 0;
        virtual bool blocksClose() const { return blocked(); }
        virtual const Keys &keys() const = 0;
        virtual Item read(const std::string &key) const = 0;
        virtual std::optional<std::string> search(const std::string &key, bool canonical) const = 0;
        virtual bool current(const Selection &item, bool allowMissing = false) const = 0;
        virtual void execute(const ViewCommand &command, const Selection &item, Publication &out) = 0;
    };

    FilteredList(SDL_Renderer &renderer, const Theme &theme, const IcuData &data, const ContentSet &content,
                 std::string locale, const FontSet &fonts, ButtonManager &buttons, MessageBox &messages,
                 const Resources &resources, int height, bool localized, ScriptCancellation cancellation,
                 GameEntry::Form form, std::string source, std::unique_ptr<Source> model,
                 const MessageArguments &title, const FilteredList *previous,
                 std::shared_ptr<const ContentSet> retained = {});
    ~FilteredList() override;
    FilteredList(const FilteredList &) = delete;
    FilteredList &operator=(const FilteredList &) = delete;
    void start() noexcept;
    void setEventTime(std::uint32_t now) noexcept;
    void event(const SDL_Event &event, std::uint32_t now);
    void observeScrollInput(const SDL_Event &event);
    void update(std::uint32_t now);
    void draw() override;
    bool animating() const override;
    std::vector<std::shared_ptr<Button>> registrations() const override;
    std::optional<Selection> takeRequest();
    bool accepts(const Selection &request) const;
    bool takeCloseRequest();
    const GameEntry::Form &form() const;
    const Keys &keys() const;
    bool filterFocused() const;
    void focusFilter();
    std::optional<std::string> takeError();
    void cancel();

private:
    struct State;
    std::shared_ptr<State> _state;
};
}
