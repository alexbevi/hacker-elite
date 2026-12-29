// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "app/view_source.h"
#include "ui/button_background.h"
#include "ui/remote_text.h"
#include <array>

namespace HackerElite {
class ViewMenu {
public:
    struct Item {
        CatalogSelection caption, suffix;
        int inset, suffixWidth;
        std::string tag;
        double value;
        std::uint64_t itemIdentity;
    };
    struct Row {
        std::string id, hover, release, tooltip, tag;
        double value = 0;
        std::uint64_t itemIdentity = 0;
        bool pressable;
        std::uint8_t opacity;
        SDL_Rect origin;
        int target;
        float rate;
        std::uint32_t start, duration;
        RemoteText label;
        std::optional<RemoteText> suffix;
        std::shared_ptr<Button> control;
    };
    enum class Event { Hover, Release, Timer, Outside };
    using Dispatch = std::function<void(const std::string &, Button &, Event)>;
    ViewMenu(SDL_Renderer &renderer, ViewSource source, ButtonManager &buttons, std::string target,
             Dispatch dispatch);
    ~ViewMenu() { clear(); }
    ViewMenu(const ViewMenu &) = delete;
    ViewMenu &operator=(const ViewMenu &) = delete;

    CatalogSelection text(std::string_view key, const MessageArguments &arguments = {}) const;
    const Row *find(const Button &button) const;
    std::vector<std::shared_ptr<Button>> registrations() const;
    std::shared_ptr<Button> correspondingControl(const ViewMenu &previous, const Button &old) const;
    using Replay = std::function<void(const std::string &, const Row &, Event)>;
    void restorePath(const ViewMenu &previous, const Replay &replay);
    bool registered() const;
    bool visible() const { return !_layers.front().rows.empty(); }
    void clear();
    void raise();
    void update(std::uint32_t now, bool running);
    bool animating(std::uint32_t now) const;
    void draw();

private:
    static constexpr int depth = 4;
    struct Focus {
        std::string id, action;
        bool highlight = false;
        std::uint32_t start = 0, delay = 0;
    };
    struct Origin {
        std::string id;
        Event event;
    };
    struct Layer {
        std::vector<Row> rows;
        Focus focus;
        std::optional<Origin> origin;
    };
    static const Row *correspondingRow(const Layer &layer, const Row &old);
    void prepare(Row &row, const std::string &label, const std::optional<Item> &item) const;
    void replace(int level, std::vector<Row> rows, bool tentative);
    SDL_Renderer &_renderer;
    ViewSource _source;
    ButtonManager &_buttons;
    std::string _target;
    Dispatch _dispatch;
    ButtonBackgrounds _backgrounds;
    RemoteTextPainter _painter;
    std::array<Layer, depth> _layers;

public:
    class Batch {
    public:
        Batch(ViewMenu &menu, std::uint32_t now, bool immediate) : _menu(menu), _now(now), _immediate(immediate) {}
        std::vector<ScriptHostFunction> bindings();
        void item(Item value);
        void publish(bool initial, bool closing, const Row *source, Event event);

    private:
        void row(std::span<const ScriptValue> args);
        ViewMenu &_menu;
        std::uint32_t _now;
        bool _immediate;
        int _level = -1;
        std::vector<Row> _rows;
        std::optional<Item> _item;
        std::array<std::optional<Focus>, depth> _focus;
    };
};
} // namespace HackerElite
