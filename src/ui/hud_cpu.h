// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "content/catalog_set.h"
#include "game/task_registry.h"
#include "ui/button_manager.h"
#include "ui/text_box.h"
#include "ui/text_renderer.h"

namespace HackerElite {
class HudCpu {
public:
    struct TaskRequest {
        enum class Action { Show, DecreasePriority, IncreasePriority };
        TaskHandle task;
        Action action;
    };
    // The shared manager, catalogs and fonts outlive this presentation.
    HudCpu(const IcuData &data, const CatalogSet &catalogs, std::string_view locale, const FontSet &fonts,
           ButtonManager &buttons, bool forceLocalized = false);
    ~HudCpu();
    HudCpu(const HudCpu &) = delete;
    HudCpu &operator=(const HudCpu &) = delete;
    void synchronize(std::span<const TaskRecord> tasks, std::uint32_t now);
    std::optional<TaskRequest> takeTaskRequest();
    bool animating() const;
    void cancel();

private:
    friend class HudCpuView;
    struct Label {
        SDL_Rect bounds;
        std::string text;
        std::optional<TextBox> shaped;
    };
    struct Row {
        TaskHandle task;
        Label title;
        std::array<std::shared_ptr<Button>, 4> controls;
        int startWidth = 0, targetWidth = 0;
        std::uint32_t resizeStarted = 0;
        void advance(std::uint32_t now);
    };
    const IcuData *_data;
    const CatalogSet *_catalogs;
    const FontSet *_fonts;
    ButtonManager *_buttons;
    std::string _locale;
    bool _localized;
    std::array<Label, 2> _labels;
    std::array<std::shared_ptr<Button>, 3> _controls;
    std::vector<Row> _rows;
    std::optional<TaskRequest> _taskRequest;
    bool _cancelled = false;
};
class HudCpuView {
public:
    HudCpuView(SDL_Renderer &renderer, const FontSet &fonts);
    // Restores caller clip. The native English glyphs are not control-clipped;
    // localized lines clip horizontally while retaining their full vertical ink.
    void draw(const HudCpu &cpu);

private:
    SDL_Renderer *_renderer;
    const FontSet *_fonts;
    TextRenderer _legacy, _shaped;
    ImageTexture _scale;
    std::array<ImageTexture, 3> _arrows;
};
} // namespace HackerElite
