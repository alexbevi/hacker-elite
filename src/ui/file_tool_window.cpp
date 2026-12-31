// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui/file_tool_window.h"
#include "app/task_input_preparation.h"
#include "app/view_arguments.h"
#include "app/view_canvas.h"
#include "app/view_order.h"
#include "content/content_set.h"
#include "content/view_action.h"
#include "math/extended_float.h"
#include "ui/button_background.h"
#include "ui/login_input.h"
#include "ui/panel_motion.h"
#include "ui/progress_fills.h"
#include "ui/text_box.h"
#include "ui/view_image.h"
#include <algorithm>
#include <array>
#include <functional>
#include <iterator>
#include <map>
#include <span>
#include <utility>
#include <variant>
#include <vector>

namespace HackerElite {
namespace {
void check(bool ok) {
    if (!ok) throw std::runtime_error(SDL_GetError());
}
struct Commit final : FileToolPresentationCommit {
    std::function<void()> operation;
    explicit Commit(std::function<void()> value) : operation(std::move(value)) {}
    void publish() noexcept override { operation(); }
};
constexpr auto captionRequirementsTarget = "hacker-elite:file-tool-caption-requirements";
constexpr auto fallbackCaptionTarget = "hacker-elite:file-tool-fallback-caption";
constexpr auto captionPlacementTarget = "hacker-elite:file-tool-caption-placement";
constexpr auto actionTarget = "hacker-elite:file-tool-action";
constexpr auto defragStartTarget = "hacker-elite:defrag-start";
constexpr auto followTarget = "hacker-elite:file-tool-follow";
constexpr auto releaseTarget = "hacker-elite:file-tool-release";
constexpr auto progressEligibilityTarget = "hacker-elite:file-tool-progress-eligibility";

constexpr std::string_view toolCapability(FileToolKind kind) {
    switch (kind) {
    case FileToolKind::Defrag: return "defrag";
    case FileToolKind::Copier: return "file-copier";
    case FileToolKind::Deleter: return "file-deleter";
    case FileToolKind::Decrypter: return "decrypter";
    case FileToolKind::LogDeleter: return "log-deleter";
    case FileToolKind::LogUndeleter: return "log-undeleter";
    case FileToolKind::LogModifier: return "log-modifier";
    }
    throw std::logic_error("Unknown file tool");
}

struct FileToolServices {
    TaskInputSlot input;
    std::string frame;
    std::string_view preparation = TaskInputPreparation::fileTools;
};

struct AuthorizedRelease {
    FileToolAction action;
    std::optional<TaskWindowCommand> windowCommand;
};

struct ReleaseBinding {
    std::string_view name;
    FileToolAction action;
    std::optional<TaskWindowAction> windowAction;
};

constexpr std::array<ReleaseBinding, 3> releaseActions{{
    {"select", FileToolAction::Select, TaskWindowAction::Select},
    {"close", FileToolAction::Close, TaskWindowAction::Close},
    {"start", FileToolAction::Start, std::nullopt},
}};

const ReleaseBinding &releaseBinding(FileToolAction action) {
    const auto found = std::ranges::find(releaseActions, action, &ReleaseBinding::action);
    if (found == releaseActions.end()) throw std::logic_error("Unknown file tool release");
    return *found;
}

std::unique_ptr<ScriptProgram> activateControlPolicy(const ContentSet &views, std::string_view target, std::string entry) {
    auto policy = views.activateView(target);
    const std::array exports{std::move(entry)};
    policy->requireExports(exports);
    return policy;
}

constexpr std::array<std::string_view, 4> controlRoles{"title", "border", "progress", "close"};
constexpr std::array<std::string_view, 4> spriteRoles{"icon", "close", "close-hover", "close-pressed"};

std::size_t roleIndex(const auto &roles, std::string_view role) {
    const auto found = std::ranges::find(roles, role);
    if (found == roles.end()) throw std::runtime_error("Unknown file window role");
    return static_cast<std::size_t>(found - roles.begin());
}

template<class Item, std::size_t Count, class Name = std::identity>
std::array<std::size_t, Count> prepareOrder(const ContentSet &views, std::string_view target,
    std::span<const ScriptValue> args, const std::array<Item, Count> &items, std::string_view description, Name nameOf = {}) {
    auto policy = activateControlPolicy(views, target, "order");
    const auto value = policy->invoke("order", args);
    const auto *sequence = std::get_if<std::string>(&value);
    if (!sequence) throw std::runtime_error("Expected a file tool " + std::string(description));

    return ViewArguments::orderedIndices(*sequence, items, "file tool " + std::string(description), nameOf);
}

constexpr std::array<std::string_view, 3> appearances{"normal", "hover", "pressed"};
constexpr std::array<std::string_view, 2> labelRoles{"title", "close"};
constexpr std::array<std::size_t, 2> labelControls{0, 3};
constexpr int labelTextInset = 5;

struct TextButton {
    std::optional<RemoteText> caption;
    std::array<Rgb, appearances.size()> fills;
    SDL_Point offset{};
};

struct TextButtonStyle {
    std::array<std::optional<Rgb>, appearances.size()> fills;
    std::optional<SDL_Point> offset;

    bool complete() const {
        return offset.has_value() && std::ranges::all_of(fills, [](const auto &fill) { return fill.has_value(); });
    }

    void fillMissing(const TextButtonStyle &defaults) {
        if (!offset) offset = defaults.offset;
        for (std::size_t i = 0; i < fills.size(); ++i) {
            if (!fills[i]) fills[i] = defaults.fills[i];
        }
    }
};
using TextButtonStyles = std::array<TextButtonStyle, labelRoles.size()>;

std::vector<ScriptHostFunction> labelStyleBindings(TextButtonStyles &styles) {
    using enum ScriptKind;
    using namespace ViewArguments;
    return {
        {"label_fill", {String, String, Integer}, Nil, [&styles](auto args) -> ScriptValue {
            auto &style = styles[roleIndex(labelRoles, string(args[0]))];
            auto &fill = style.fills[roleIndex(appearances, string(args[1]))];
            if (fill) throw std::runtime_error("Duplicate file tool label fill");
            fill = packedColor(args[2]);
            return {};
        }},
        {"label_offset", {String, Integer, Integer}, Nil, [&styles](auto args) -> ScriptValue {
            auto &offset = styles[roleIndex(labelRoles, string(args[0]))].offset;
            if (offset) throw std::runtime_error("Duplicate file tool label offset");
            offset = SDL_Point{number(args[1], 0, 1018), number(args[2], 0, 767)};
            return {};
        }},
    };
}

struct BorderColors {
    ThemeColor low, high;
};

float colorChannel(const ScriptValue &value) {
    const auto component = std::get<double>(value);
    if (!(component >= 0 && component <= 1)) throw std::runtime_error("File window color out of range");
    return static_cast<float>(component);
}

ThemeColor borderColor(std::span<const ScriptValue> values) {
    return {colorChannel(values[0]), colorChannel(values[1]), colorChannel(values[2])};
}

struct FileToolPalette {
    std::array<std::optional<BorderColors>, 3> borderColors;
    std::optional<ThemeColor> borderOutline;
    ProgressFills progressFills;

    bool complete() const {
        return std::ranges::all_of(borderColors, [](const auto &color) { return color.has_value(); }) &&
               borderOutline.has_value() && !progressFills.empty();
    }

    void fillMissing(FileToolPalette defaults) {
        for (std::size_t i = 0; i < borderColors.size(); ++i) {
            if (!borderColors[i]) borderColors[i] = defaults.borderColors[i];
        }
        if (!borderOutline) borderOutline = defaults.borderOutline;
        if (progressFills.empty()) progressFills = std::move(defaults.progressFills);
    }

    std::vector<ScriptHostFunction> bindings() {
        using enum ScriptKind;
        using namespace ViewArguments;
        return {
            {"border", {String, Number, Number, Number, Number, Number, Number}, Nil, [this](auto values) -> ScriptValue {
                auto &palette = borderColors[roleIndex(appearances, string(values[0]))];
                if (palette) throw std::runtime_error("Duplicate file window border palette");
                palette = BorderColors{borderColor(values.subspan(1, 3)), borderColor(values.subspan(4, 3))};
                return {};
            }},
            {"border_outline", {Number, Number, Number}, Nil, [this](auto values) -> ScriptValue {
                if (borderOutline) throw std::runtime_error("Duplicate file window border outline");
                borderOutline = borderColor(values);
                return {};
            }},
            progressFills.binding(),
        };
    }
};

struct TooltipRecipe {
    std::string key;
    bool versioned = false;
};
using FileToolTooltips = std::array<TooltipRecipe, controlRoles.size()>;
constexpr std::string_view tooltipTarget = "hacker-elite:file-tool-tooltips";

std::vector<ScriptHostFunction> tooltipBindings(FileToolTooltips &tooltips) {
    using enum ScriptKind;
    using ViewArguments::string;
    const auto declare = [&tooltips](auto args, bool versioned) -> ScriptValue {
        auto &recipe = tooltips[roleIndex(controlRoles, string(args[0]))];
        if (!recipe.key.empty() || string(args[1]).empty())
            throw std::runtime_error("Invalid file window tooltip");
        recipe = {string(args[1]), versioned};
        return {};
    };
    return {
        {"tooltip", {String, String}, Nil, [declare](auto args) { return declare(args, false); }},
        {"version_tooltip", {String, String}, Nil, [declare](auto args) { return declare(args, true); }},
    };
}

struct FileToolTravel {
    std::optional<std::uint32_t> duration;
    std::array<std::optional<SDL_Point>, controlRoles.size()> offsets{SDL_Point{}};

    bool complete(bool targetable) const {
        return (!targetable || duration.has_value()) &&
               std::ranges::all_of(offsets, [](const auto &offset) { return offset.has_value(); });
    }

    void fillMissing(const FileToolTravel &defaults) {
        if (!duration) duration = defaults.duration;
        for (std::size_t i = 1; i < offsets.size(); ++i) {
            if (!offsets[i]) offsets[i] = defaults.offsets[i];
        }
    }

    std::vector<ScriptHostFunction> bindings(bool targetable) {
        using enum ScriptKind;
        using namespace ViewArguments;
        return {
            {"move_duration", {Integer}, Nil, [this, targetable](auto args) -> ScriptValue {
                if (!targetable || duration) throw std::runtime_error("Invalid or duplicate file window movement duration");
                duration = number(args[0], 1, INT32_MAX);
                return {};
            }},
            {"move_offset", {String, Integer, Integer}, Nil, [this](auto args) -> ScriptValue {
                const auto role = roleIndex(controlRoles, string(args[0]));
                if (offsets[role]) throw std::runtime_error("Invalid or duplicate file window movement offset");
                offsets[role] = SDL_Point{number(args[1], -1023, 1023), number(args[2], -767, 767)};
                return {};
            }},
        };
    }
};

struct PhaseCaption {
    std::string key;
    int millisPerGrapheme;
};
using PhaseCaptions = std::map<std::string, PhaseCaption, std::less<>>;

bool validCaptionRecipe(std::string_view recipe) {
    return recipe.starts_with("status.") && recipe.size() <= 64;
}

using ModifierCaptions = std::array<std::string, logModifierPhaseNames.size()>;

std::unique_ptr<ScriptProgram> activateModifierCaptionPolicy(const ContentSet &content) {
    auto policy = content.activateView("hacker-elite:log-modifier-phase-caption");
    static const std::array<std::string, 1> exports{"caption"};
    policy->requireExports(exports);
    return policy;
}

std::string selectModifierCaption(ScriptProgram &policy, std::string_view previous,
                                  std::string_view phase, std::string_view layoutRecipe) {
    const std::array<ScriptValue, 3> args{std::string(previous), std::string(phase), std::string(layoutRecipe)};
    auto decision = policy.invoke("caption", args);
    const auto *recipe = std::get_if<std::string>(&decision);
    if (!recipe) throw std::runtime_error("Expected a Log Modifier phase caption recipe");
    return *recipe;
}

enum EditorControl : std::size_t { Panel, From, Data, Type, Submit, EditorControlCount };
constexpr std::array<std::string_view, EditorControlCount> editorRoles{"panel", "from", "data", "type", "submit"};
enum class EditorSurface { EditableText };
using EditorDraw = std::variant<EditorControl, RemoteText, EditorSurface>;

enum class EditorCommand { None, CycleType, Submit };
constexpr std::array<std::string_view, 3> editorCommandNames{"", "cycle-type", "submit"};
constexpr std::array editorCommandControls{Type, Submit};

struct EditorCommands {
    std::array<std::optional<EditorCommand>, EditorControlCount> byControl;

    ScriptHostFunction binding() {
        using enum ScriptKind;
        return {"editor_command", {String, String}, Nil, [this](auto args) -> ScriptValue {
            const auto role = static_cast<EditorControl>(roleIndex(editorRoles, ViewArguments::string(args[0])));
            if (std::ranges::find(editorCommandControls, role) == editorCommandControls.end())
                throw std::runtime_error("Invalid file editor command control");
            const auto &name = ViewArguments::string(args[1]);
            const auto command = std::ranges::find(editorCommandNames, name);
            if (byControl[role] || command == editorCommandNames.end())
                throw std::runtime_error("Invalid or repeated file editor command: " + name);
            byControl[role] = static_cast<EditorCommand>(command - editorCommandNames.begin());
            return {};
        }};
    }

    bool complete() const {
        return std::ranges::all_of(editorCommandControls, [&](auto role) { return byControl[role].has_value(); });
    }

    void fillMissing(const ContentSet &content) {
        if (complete()) return;
        EditorCommands defaults;
        if (content.invokeView("hacker-elite:log-modifier-editor-commands", "compose", {}, {defaults.binding()})
                != "editor-commands" || !defaults.complete())
            throw std::runtime_error("Incomplete default file editor commands");
        for (const auto role : editorCommandControls)
            if (!byControl[role]) byControl[role] = defaults.byControl[role];
    }
};

template<std::size_t Count>
struct LayoutControlIds {
    std::array<std::string, Count> names;

    ScriptHostFunction binding(std::string name, const std::array<std::string_view, Count> &roles,
                               std::string label) {
        using enum ScriptKind;
        return {std::move(name), {String, String}, Nil, [this, &roles, label = std::move(label)](auto args) -> ScriptValue {
            const auto &id = ViewArguments::string(args[1]);
            constexpr std::string_view characters = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789._-";
            if (id.empty() || id.size() > 128 || id.find_first_not_of(characters) != id.npos ||
                std::ranges::find(names, id) != names.end())
                throw std::runtime_error("Invalid or duplicate " + label + " control ID");
            auto &entry = names[roleIndex(roles, ViewArguments::string(args[0]))];
            if (!entry.empty()) throw std::runtime_error("Repeated " + label + " control role ID");
            entry = id;
            return {};
        }};
    }

    bool empty() const { return std::ranges::all_of(names, &std::string::empty); }
    bool complete() const { return std::ranges::none_of(names, &std::string::empty); }
};

struct EditorLayout {
    std::array<SDL_Rect, EditorControlCount> controls{};
    LayoutControlIds<EditorControlCount> ids;
    std::string submitKey;
    std::array<std::string, 9> typeKeys;
    std::array<bool, 9> destinationLabel{};
    std::array<int, 9> nextType{};
    Rgb background{}, field{}, active{}, ink{};
    EditorCommands commands;

    void prepareTypeTraversal(const ContentSet &content, std::span<const ScriptValue> order) {
        using enum ScriptKind;
        constexpr int missing = -2;
        nextType.fill(missing);
        const auto result = content.invokeView("hacker-elite:log-modifier-editor-types", "compose", order, {
            {"next_type", {Integer, Integer}, Nil, [&](auto args) -> ScriptValue {
                auto &next = nextType[ViewArguments::number(args[0], -1, 7) + 1];
                if (next != missing) throw std::runtime_error("Duplicate file editor type successor");
                next = ViewArguments::number(args[1], -1, 7);
                return {};
            }},
        });
        if (result != "type-cycle" || std::ranges::find(nextType, missing) != nextType.end())
            throw std::runtime_error("Incomplete file editor type traversal");
    }
};

struct FileToolLayout {
    struct Sprite {
        std::string name;
        int opacity = 100;
        bool fit = true;
    };
    struct Control {
        SDL_Rect bounds{};
        std::optional<FileToolAction> action;
        std::string label;
    };
    std::array<Control, 4> controls{};
    LayoutControlIds<controlRoles.size()> ids;
    std::string pointerOrder;
    std::array<Sprite, 4> sprites;
    FileToolTooltips tooltips;
    TextButtonStyles labelStyles;
    std::optional<SDL_Point> captionOffset;
    PhaseCaptions captions;
    bool workCaptions = false, workProgressPolicy = false;
    ModifierCaptions modifierCaptions;
    FileToolTravel travel;
    FileToolPalette palette;
    EditorLayout editor;
};

ScriptHostFunction captionOffsetBinding(std::optional<SDL_Point> &offset) {
    using enum ScriptKind;
    return {"caption_offset", {Integer, Integer}, Nil, [&offset](auto args) -> ScriptValue {
        if (offset) throw std::runtime_error("Duplicate file tool caption placement");
        offset = SDL_Point{ViewArguments::number(args[0], 0, 1023), ViewArguments::number(args[1], 0, 767)};
        return {};
    }};
}

void validateCaptionRequirements(const ContentSet &content, FileToolKind kind, const FileToolLayout &layout) {
    using enum ScriptKind;
    const std::array<ScriptValue, 2> facts{std::string(toolCapability(kind)), layout.workCaptions};
    const auto result = content.invokeView(captionRequirementsTarget, "compose", facts, {
        {"require_caption", {String}, Nil, [&](auto args) -> ScriptValue {
            const auto &recipe = ViewArguments::string(args[0]);
            if (!validCaptionRecipe(recipe)) throw std::runtime_error("Invalid required file window caption recipe");
            if (!layout.captions.contains(recipe)) throw std::runtime_error("Missing file window caption '" + recipe + "'");
            return {};
        }},
    });
    if (result != "caption-requirements") throw std::runtime_error("Invalid file tool caption requirements composition");
}

FileToolLayout prepareLayout(const ContentSet &content, std::string_view target, FileToolKind kind) {
    const bool defrag = kind == FileToolKind::Defrag;
    const bool canDeclareWork = kind != FileToolKind::LogModifier;
    using enum ScriptKind;
    using namespace ViewArguments;
    FileToolLayout layout;
    std::vector<ScriptValue> typeOrder;
    const ScriptValue capability = std::string(toolCapability(kind));
    const std::array<ScriptValue, 2> args{content.invokeView(target, "open", {}, {}), capability};
    std::vector<ScriptHostFunction> bindings{
        layout.ids.binding("control_id", controlRoles, "file tool"),
        {"control", {String, Integer, Integer, Integer, Integer, String}, Nil, [&](auto values) -> ScriptValue {
            const auto role = roleIndex(controlRoles, string(values[0]));
            auto &control = layout.controls[role];
            if (control.bounds.w) throw std::runtime_error("Duplicate file window control");
            control.bounds = region(values.subspan(1, 4));
            if (!layout.pointerOrder.empty()) layout.pointerOrder += ' ';
            layout.pointerOrder += controlRoles[role];
            const auto &action = string(values[5]);
            if (action.empty()) return {};
            const auto binding = std::ranges::find(releaseActions, action, &ReleaseBinding::name);
            if (binding == releaseActions.end() ||
                (binding->action == FileToolAction::Select && defrag) ||
                (binding->action == FileToolAction::Start && !defrag))
                throw std::runtime_error("Unknown file window action");
            control.action = binding->action;
            return {};
        }},
        {"label", {String, String}, Nil, [&](auto values) -> ScriptValue {
            const auto role = roleIndex(controlRoles, string(values[0]));
            auto &label = layout.controls[role].label;
            if (!defrag || (role != 0 && role != 3) || !label.empty() || string(values[1]).empty())
                throw std::runtime_error("Invalid or duplicate file window label");
            label = string(values[1]);
            return {};
        }},
        {"sprite", {String, String}, Nil, [&](auto values) -> ScriptValue {
            auto &sprite = layout.sprites[roleIndex(spriteRoles, string(values[0]))].name;
            const auto &name = string(values[1]);
            if (defrag || !sprite.empty() || !viewAssetName(name))
                throw std::runtime_error("Invalid or duplicate file window sprite");
            sprite = name;
            return {};
        }},
        {"sprite_style", {String, Integer, Boolean}, Nil, [&](auto values) -> ScriptValue {
            auto &sprite = layout.sprites[roleIndex(spriteRoles, string(values[0]))];
            if (sprite.name.empty()) throw std::runtime_error("File sprite style requires declared artwork");
            sprite.opacity = number(values[1], -1, 100);
            sprite.fit = std::get<bool>(values[2]);
            return {};
        }},
        {"caption", {String, String, Integer}, Nil, [&](auto values) -> ScriptValue {
            const auto &phase = string(values[0]);
            const auto &key = string(values[1]);
            const auto delay = number(values[2], 0, 1000);
            if (!validCaptionRecipe(phase) || key.empty() ||
                !layout.captions.emplace(phase, PhaseCaption{key, delay}).second)
                throw std::runtime_error("Invalid file window caption");
            return {};
        }},
        {"work_captions", {}, Nil, [&](auto) -> ScriptValue {
            if (layout.workCaptions || !canDeclareWork)
                throw std::runtime_error("Invalid file tool work caption declaration");
            layout.workCaptions = true;
            return {};
        }},
        {"work_progress_policy", {}, Nil, [&](auto) -> ScriptValue {
            if (layout.workProgressPolicy || !canDeclareWork)
                throw std::runtime_error("Invalid file tool work progress declaration");
            layout.workProgressPolicy = true;
            return {};
        }},
        {"caption_route", {String, String}, Nil, [&](auto values) -> ScriptValue {
            auto &recipe = layout.modifierCaptions[roleIndex(logModifierPhaseNames, string(values[0]))];
            if (kind != FileToolKind::LogModifier || !recipe.empty() || string(values[1]).empty())
                throw std::runtime_error("Invalid file editor caption route");
            recipe = string(values[1]);
            return {};
        }},
        {"editor_panel", {Integer, Integer, Integer, Integer, Integer, Integer, Integer, Integer}, Nil,
         [&](auto values) -> ScriptValue {
            auto &editor = layout.editor;
            auto &panel = editor.controls[Panel];
            if (kind != FileToolKind::LogModifier || panel.w) throw std::runtime_error("Invalid file editor panel");
            panel = {number(values[0], -1023, 1023), number(values[1], -767, 767),
                number(values[2], 1, 1024), number(values[3], 1, 768)};
            editor.background = packedColor(values[4]);
            editor.field = packedColor(values[5]);
            editor.active = packedColor(values[6]);
            editor.ink = packedColor(values[7]);
            return {};
        }},
        {"editor_control", {String, Integer, Integer, Integer, Integer}, Nil, [&](auto values) -> ScriptValue {
            const auto role = roleIndex(editorRoles, string(values[0]));
            auto &bounds = layout.editor.controls[role];
            if (kind != FileToolKind::LogModifier || role == Panel || bounds.w)
                throw std::runtime_error("Invalid file editor control");
            bounds = region(values.subspan(1));
            return {};
        }},
        {"editor_submit_label", {String}, Nil, [&](auto values) -> ScriptValue {
            auto &key = layout.editor.submitKey;
            if (kind != FileToolKind::LogModifier || !key.empty() || string(values[0]).empty())
                throw std::runtime_error("Invalid file editor submit label");
            key = string(values[0]);
            return {};
        }},
        {"editor_type", {Integer, String, Boolean}, Nil, [&](auto values) -> ScriptValue {
            const auto type = number(values[0], -1, 7);
            const auto index = type + 1;
            auto &key = layout.editor.typeKeys[index];
            if (kind != FileToolKind::LogModifier || !key.empty() || string(values[1]).empty())
                throw std::runtime_error("Invalid file editor type label");
            key = string(values[1]);
            layout.editor.destinationLabel[index] = std::get<bool>(values[2]);
            typeOrder.emplace_back(std::int64_t(type));
            return {};
        }},
    };
    std::ranges::move(layout.palette.bindings(), std::back_inserter(bindings));
    std::ranges::move(tooltipBindings(layout.tooltips), std::back_inserter(bindings));
    std::ranges::move(layout.travel.bindings(!defrag), std::back_inserter(bindings));
    bindings.push_back(captionOffsetBinding(layout.captionOffset));
    if (kind == FileToolKind::LogModifier) {
        bindings.push_back(layout.editor.commands.binding());
        bindings.push_back(layout.editor.ids.binding("editor_id", editorRoles, "file editor"));
    }
    if (defrag) std::ranges::move(labelStyleBindings(layout.labelStyles), std::back_inserter(bindings));
    const auto result = content.invokeView(target, "compose", args, std::move(bindings));
    const auto usableLabel = [&](std::size_t role) {
        const auto &control = layout.controls[role];
        return !control.label.empty() && control.bounds.w >= 6;
    };
    const bool decorated = defrag ? usableLabel(0) && usableLabel(3)
                                 : std::ranges::none_of(layout.sprites, [](const auto &sprite) { return sprite.name.empty(); });
    if (result != "window" || !decorated || layout.controls[2].bounds.w < 6 ||
        std::ranges::any_of(layout.controls, [](const auto &control) { return !control.bounds.w; }))
        throw std::runtime_error("Incomplete file tool window");
    if (layout.ids.empty()) {
        const std::array facts{capability};
        if (content.invokeView("hacker-elite:file-tool-control-ids", "compose", facts, {layout.ids.binding("control_id", controlRoles, "file tool")}) != "control-ids")
            throw std::runtime_error("Invalid file tool control ID composition");
        layout.pointerOrder.clear();
    }
    if (!layout.ids.complete())
        throw std::runtime_error("Incomplete file tool control IDs");
    const auto &progress = layout.controls[2].bounds;
    if (!layout.captionOffset) {
        const std::array<ScriptValue, 3> facts{
            std::string(toolCapability(kind)), std::int64_t(progress.w), std::int64_t(progress.h),
        };
        if (content.invokeView(captionPlacementTarget, "compose", facts,
                               {captionOffsetBinding(layout.captionOffset)}) != "caption-placement")
            throw std::runtime_error("Invalid file tool caption placement composition");
    }
    if (!layout.captionOffset || layout.captionOffset->x >= progress.w)
        throw std::runtime_error("Invalid file tool caption placement");
    if (defrag) {
        if (!std::ranges::all_of(layout.labelStyles, &TextButtonStyle::complete)) {
            TextButtonStyles defaults;
            if (content.invokeView("hacker-elite:file-tool-label-style", "compose", {}, labelStyleBindings(defaults)) != "label-style")
                throw std::runtime_error("Invalid file tool label style composition");
            for (std::size_t i = 0; i < layout.labelStyles.size(); ++i)
                layout.labelStyles[i].fillMissing(defaults[i]);
        }
        for (std::size_t i = 0; i < layout.labelStyles.size(); ++i) {
            const auto &style = layout.labelStyles[i];
            if (!style.complete() || style.offset->x > layout.controls[labelControls[i]].bounds.w - 6)
                throw std::runtime_error("Invalid file tool label placement or fill");
        }
    }
    if (layout.workProgressPolicy && !layout.workCaptions)
        throw std::runtime_error("File tool work progress requires work captions");
    validateCaptionRequirements(content, kind, layout);
    if (kind == FileToolKind::LogModifier) {
        auto &routes = layout.modifierCaptions;
        auto captions = activateModifierCaptionPolicy(content);
        if (std::ranges::all_of(routes, [](const auto &key) { return key.empty(); })) {
            for (std::size_t i = 0; i < routes.size(); ++i)
                routes[i] = selectModifierCaption(*captions, {}, logModifierPhaseNames[i], {});
        }
        if (std::ranges::any_of(routes, [&](const auto &key) { return !layout.captions.contains(key); }))
            throw std::runtime_error("Missing file editor caption route or recipe");
        const auto &editor = layout.editor;
        const auto panel = editor.controls[Panel];
        const auto fits = [&](SDL_Rect bounds) {
            return bounds.w > 0 && bounds.x + bounds.w <= panel.w && bounds.y + bounds.h <= panel.h;
        };
        if (!panel.w || !std::ranges::all_of(std::span(editor.controls).subspan(1), fits) ||
            editor.submitKey.empty() ||
            std::ranges::any_of(editor.typeKeys, [](const auto &key) { return key.empty(); }))
            throw std::runtime_error("Incomplete file editor layout");
        if (layout.editor.ids.empty()) {
            if (content.invokeView("hacker-elite:log-modifier-editor-ids", "compose", {},
                                   {layout.editor.ids.binding("editor_id", editorRoles, "file editor")}) != "editor-ids")
                throw std::runtime_error("Invalid file editor ID composition");
        }
        if (!layout.editor.ids.complete()) throw std::runtime_error("Incomplete file editor control IDs");
        for (const auto &id : layout.editor.ids.names)
            if (std::ranges::find(layout.ids.names, id) != layout.ids.names.end())
                throw std::runtime_error("File editor ID conflicts with a window control");
        layout.editor.prepareTypeTraversal(content, typeOrder);
        layout.editor.commands.fillMissing(content);
    }
    if (!layout.travel.complete(!defrag)) {
        FileToolTravel defaults;
        std::array<ScriptValue, 1 + 2 * controlRoles.size()> travelArgs;
        travelArgs.front() = std::string(toolCapability(kind));
        for (std::size_t i = 0; i < layout.controls.size(); ++i) {
            travelArgs[1 + 2 * i] = std::int64_t(layout.controls[i].bounds.x);
            travelArgs[2 + 2 * i] = std::int64_t(layout.controls[i].bounds.y);
        }
        if (content.invokeView("hacker-elite:file-tool-travel", "compose", travelArgs, defaults.bindings(!defrag)) != "travel")
            throw std::runtime_error("Invalid file tool travel composition");
        layout.travel.fillMissing(defaults);
        if (!layout.travel.complete(!defrag)) throw std::runtime_error("Incomplete file tool travel");
    }
    if (!layout.palette.complete()) {
        FileToolPalette defaults;
        const auto result = content.invokeView("hacker-elite:file-tool-palette", "compose", {}, defaults.bindings());
        if (result != "palette" || !defaults.complete())
            throw std::runtime_error("Incomplete default file tool palette");
        layout.palette.fillMissing(std::move(defaults));
    }
    return layout;
}

constexpr std::size_t workPhaseArgument = 2;
constexpr std::size_t workSlotArgument = 4;

std::array<ScriptValue, 11> workPresentationArgs(float version, const LogDeletionWork &before, const LogDeletionSample &sample) {
    constexpr std::array phases{"target", "removing", "shifting", "finished"};
    return {double(version), std::string(phases.at(static_cast<std::size_t>(before.phase))),
            std::string(phases.at(static_cast<std::size_t>(sample.work.phase))),
            std::string(logDeletionOutcomeName(sample.outcome)), std::int64_t(sample.work.slot),
            std::int64_t(before.cursor), std::int64_t(sample.work.cursor), std::int64_t(sample.extent),
            std::int64_t(before.completed), std::int64_t(sample.work.required), std::int64_t(sample.work.completed)};
}

std::array<ScriptValue, 11> workPresentationArgs(float version, const LogRecoveryWork &before, const LogRecoverySample &sample) {
    constexpr std::array phases{"target", "recovering", "finished"};
    return {double(version), std::string(phases.at(static_cast<std::size_t>(before.phase))),
            std::string(phases.at(static_cast<std::size_t>(sample.work.phase))),
            std::string(logRecoveryOutcomeName(sample.outcome)), std::int64_t(sample.work.slot),
            std::int64_t{0}, std::int64_t{0}, std::int64_t{0},
            std::int64_t(before.completed), std::int64_t(sample.work.required), std::int64_t(sample.work.completed)};
}

struct FileCopierObservation {
    FileCopierState work;
    FileCopierChangeKind kind;
    FileCopierAction action;
};

std::array<ScriptValue, 12> workPresentationArgs(float version, const FileCopierState &before,
                                                 const FileCopierObservation &sample) {
    constexpr std::array phases{"source", "downloading", "destination", "stored"};
    return {double(version), std::string(phases.at(static_cast<std::size_t>(before.phase))),
            std::string(phases.at(static_cast<std::size_t>(sample.work.phase))),
            std::string(fileCopierActionName(sample.action)),
            std::int64_t{-1}, std::int64_t{0}, std::int64_t{0}, std::int64_t{0},
            std::int64_t(before.completed), std::int64_t(sample.work.required), std::int64_t(sample.work.completed),
            std::string(sample.kind == FileCopierChangeKind::Work ? "work" : "target")};
}

struct FileDeleterObservation {
    FileDeleterState work;
};

std::array<ScriptValue, 11> workPresentationArgs(float version, const FileDeleterState &before,
                                                  const FileDeleterObservation &sample) {
    constexpr std::array phases{"target", "deleting", "finished"};
    return {double(version), std::string(phases.at(static_cast<std::size_t>(before.phase))),
            std::string(phases.at(static_cast<std::size_t>(sample.work.phase))), std::string{},
            std::int64_t{-1}, std::int64_t{0}, std::int64_t{0}, std::int64_t{0},
            std::int64_t(before.completed), std::int64_t(sample.work.required), std::int64_t(sample.work.completed)};
}

enum class DefragPhase { Target, Working, Finished };

struct DefragWork {
    DefragPhase phase;
    std::int32_t required;
    std::int32_t completed;
};

struct DefragObservation {
    DefragWork work;
};

std::array<ScriptValue, 11> workPresentationArgs(float version, const DefragWork &before,
                                                 const DefragObservation &sample) {
    constexpr std::array phases{"target", "working", "finished"};
    return {double(version), std::string(phases.at(static_cast<std::size_t>(before.phase))),
            std::string(phases.at(static_cast<std::size_t>(sample.work.phase))), std::string{},
            std::int64_t{-1}, std::int64_t{0}, std::int64_t{0}, std::int64_t{0},
            std::int64_t(before.completed), std::int64_t(sample.work.required), std::int64_t(sample.work.completed)};
}

struct DecrypterObservation {
    DecrypterState work;
    bool sourceMissing;
    bool worked;
};

std::array<ScriptValue, 13> workPresentationArgs(float version, const DecrypterState &before,
                                                 const DecrypterObservation &sample) {
    constexpr std::array phases{"target", "decrypting", "finished"};
    constexpr std::array outcomes{"progress", "decrypted", "failed"};
    return {double(version), std::string(phases.at(static_cast<std::size_t>(before.phase))),
            std::string(phases.at(static_cast<std::size_t>(sample.work.phase))),
            std::string(outcomes.at(static_cast<std::size_t>(sample.work.outcome))),
            std::int64_t{-1}, std::int64_t{0}, std::int64_t{0}, std::int64_t{0},
            std::int64_t(before.completed), std::int64_t(sample.work.required), std::int64_t(sample.work.completed),
            sample.sourceMissing, sample.worked};
}

struct WorkProgress {
    std::int32_t required, completed;
};

enum class WidthConversion { Integer, X87 };

struct ProgressBarMetrics {
    int extent = 120;
    int restingFill = 0;
    WidthConversion conversion = WidthConversion::X87;
    bool operator==(const ProgressBarMetrics &) const = default;

    int width(const std::optional<WorkProgress> &progress) const {
        if (!progress) return extent * restingFill / 100;
        if (conversion == WidthConversion::X87)
            return fileTaskProgressWidth(progress->required, progress->completed, extent);
        if (progress->required < 0 || progress->completed < 0 || extent <= 0)
            throw std::invalid_argument("Invalid file task progress counters");
        if (!progress->required) return extent;
        const auto scaled = std::int64_t(progress->completed) * extent / progress->required;
        return scaled > INT32_MAX ? INT32_MIN : static_cast<int>(scaled);
    }
};

enum class ProgressAction { Retain, Update, Reset };

ProgressAction progressAction(const ScriptValue &decision) {
    const auto *name = std::get_if<std::string>(&decision);
    if (!name) throw std::runtime_error("Expected a file tool work progress action");
    if (*name == "retain") return ProgressAction::Retain;
    if (*name == "update") return ProgressAction::Update;
    if (*name == "reset") return ProgressAction::Reset;
    throw std::runtime_error("Unknown file tool work progress action");
}

void applyProgress(ProgressAction action, std::optional<WorkProgress> &current,
                   const std::optional<WorkProgress> &candidate) {
    if (action == ProgressAction::Update) {
        if (!candidate) throw std::runtime_error("File tool work progress requires a target");
        current = candidate;
    } else if (action == ProgressAction::Reset) {
        current.reset();
    }
}

std::unique_ptr<ScriptProgram> activateModifierProgress(const ContentSet &content) {
    auto program = content.activateView("hacker-elite:log-modifier-progress");
    static const std::array<std::string, 1> exports{"progress"};
    program->requireExports(exports);
    return program;
}
} // namespace
std::int32_t fileTaskProgressWidth(std::int32_t required, std::int32_t completed, std::int32_t extent) {
    if (required < 0 || completed < 0 || extent <= 0)
        throw std::invalid_argument("Invalid file task progress counters");
    if (!required) return INT32_MIN;
    try {
        return ((ExtendedFloat::fromInteger(completed) / ExtendedFloat::fromInteger(required)) *
                ExtendedFloat::fromInteger(extent)).truncate();
    } catch (const std::range_error &) {
        // Masked x87 FISTP returns integer-indefinite on conversion overflow.
        return INT32_MIN;
    }
}
struct FileToolWindow::State final : FileToolPresentation,
                                   std::enable_shared_from_this<State> {
    SDL_Renderer &renderer;
    const IcuData &data;
    const ContentSet &content;
    std::string locale;
    const FontSet &fonts;
    const Resources &resources;
    ButtonManager &buttons;
    MessageBox &messages;
    const Theme &theme;
    bool localized;
    FileToolState values;
    std::string layoutTarget;
    std::shared_ptr<const ContentSet> accepted;
    FileToolWindowOptions options;
    FileToolServices services{};
    std::uint32_t now;
    bool reference, alive = true;
    std::optional<FileToolAction> requestedAction;
    std::unique_ptr<ScriptProgram> releasePolicy;
    std::unique_ptr<ScriptProgram> progressEligibility;
    std::array<std::shared_ptr<Button>, 4> controls;
    std::unique_ptr<ViewCanvas> canvas;
    ProgressBarMetrics progressBar;
    std::size_t progressCaption = 0;
    std::optional<WorkProgress> workProgress;
    std::array<SDL_Point, 4> movementOffsets{};
    std::array<bool, 4> fitSprites{};
    using DrawOrder = std::array<void (State::*)(), 6>;
    DrawOrder drawOrder{};
    PhaseCaptions phaseCaptions;
    bool workCaptions = false, workProgressPolicy = false;
    ModifierCaptions modifierCaptions;
    ProgressFills progressFills;
    bool moved = false;
    std::unique_ptr<ImageTexture> icon;
    std::array<std::unique_ptr<ImageTexture>, 3> close, borders;
    ThemeColor borderOutline{};
    std::array<TextButton, labelRoles.size()> textButtons;
    std::unique_ptr<ScriptProgram> startPolicy;
    std::optional<std::int32_t> defragCompleted;
    std::optional<PanelMotion> movement;
    struct FollowFacts {
        bool selected, running, editing, moving;
        bool operator==(const FollowFacts &) const = default;
    };
    struct FollowPolicy {
        std::unique_ptr<ScriptProgram> program;
        FollowFacts facts{};
        bool follows = false;
    } followPolicy;
    std::optional<std::uint32_t> moveDuration;
    struct EditorView {
        EditorLayout layout;
        std::string submitCaption;
        struct Type {
            std::string caption;
            std::vector<EditorDraw> drawing;
        };
        std::array<Type, 9> types;
        std::unique_ptr<ScriptProgram> inputPolicy;
    };
    std::optional<EditorView> editorView;
    std::array<std::shared_ptr<Button>, EditorControlCount> editor;
    std::unique_ptr<ViewCanvas> editorCanvas;
    std::unique_ptr<LoginInput> input;
    std::optional<LogModificationDraft> suspendedDraft;
    int editedType = 0;
    bool openEditor = false, submitEdit = false;
    State(SDL_Renderer &r, ViewSource source, ButtonManager &b, MessageBox &m, FileToolState initial, std::uint32_t time)
        : renderer(r), data(source.data), content(source.content), locale(std::move(source.locale)),
          fonts(source.assets.fonts), resources(source.resources), buttons(b), messages(m), theme(source.assets.theme),
          localized(source.localized), values(std::move(initial)), now(time), reference(!localized && locale == "en") {}
    ~State() { retire(); }
    const ContentSet &viewContent() const { return accepted ? *accepted : content; }
    FileToolServices prepareServices(const ContentSet &views) const {
        using enum ScriptKind;
        std::optional<FileToolServices> selected;
        std::string_view preparation;
        const std::array<ScriptValue, 1> facts{std::string(toolCapability(values.kind))};
        const auto result = views.invokeView("hacker-elite:file-tool-services", "compose", facts, {
            {"services", {String, String}, Nil, [&](auto args) -> ScriptValue {
                const auto &input = ViewArguments::string(args[0]);
                const auto &frame = ViewArguments::string(args[1]);
                if (selected || (input != "file-tool" && input != "ip-lookup") || !options.supportsFrameService(frame))
                    throw std::runtime_error("Invalid file tool service assignment");
                selected.emplace(input == "file-tool" ? TaskInputSlot::FileTool : TaskInputSlot::AddressEditor, frame);
                return {};
            }},
            {"prepare_input", {String}, Nil, [&](auto args) -> ScriptValue {
                const auto &phases = TaskInputPreparation::phases;
                const auto phase = std::ranges::find(phases, ViewArguments::string(args[0]));
                if (!preparation.empty() || phase == phases.end())
                    throw std::runtime_error("Invalid file tool input preparation phase");
                preparation = *phase;
                return {};
            }},
        });
        if (result != "services" || !selected)
            throw std::runtime_error("Incomplete file tool service assignment");
        if (!preparation.empty()) selected->preparation = preparation;
        return std::move(*selected);
    }
    bool isDefrag() const { return values.kind == FileToolKind::Defrag; }
    bool isCopier() const { return values.kind == FileToolKind::Copier; }
    bool publishesFileBank() const { return values.kind == FileToolKind::Decrypter || isDefrag(); }
    bool active() const noexcept override {
        return alive && std::ranges::all_of(controls, [&](const auto &b) { return b && buttons.contains(b); });
    }
    void retire() noexcept {
        alive = false;
        openEditor = false;
        suspendedDraft.reset();
        removeEditor();
        canvas.reset();
    }
    void removeEditor() noexcept {
        submitEdit = false;
        input.reset();
        editorCanvas.reset();
        editor = {};
    }
    void layoutEditor(const decltype(editor) &fields) noexcept {
        if (!fields[Panel]) return;
        const auto &anchor = controls[0]->bounds;
        const auto &layout = editorView->layout;
        const auto panel = layout.controls[Panel];
        const auto x = int(std::clamp<std::int64_t>(std::int64_t(anchor.x) + panel.x, 0, 1024 - panel.w));
        const auto y = int(std::clamp<std::int64_t>(std::int64_t(anchor.y) + panel.y, 0, 768 - panel.h));
        fields[Panel]->bounds = {x, y, panel.w, panel.h};
        for (std::size_t i = From; i < fields.size(); ++i) {
            const auto bounds = layout.controls[i];
            fields[i]->bounds = {x + bounds.x, y + bounds.y, bounds.w, bounds.h};
        }
    }
    std::optional<EditorView> prepareEditor(const ContentSet &views, const EditorLayout &layout) const {
        if (values.kind != FileToolKind::LogModifier) return {};
        auto policy = views.activateView("hacker-elite:log-modifier-editor-input");
        static const std::array<std::string, 1> exports{"accept"};
        policy->requireExports(exports);
        const auto label = [&](const std::string &key) {
            auto text = views.viewText(layoutTarget, locale, key).message.text;
            if (text.find_first_of("\r\n\v\f") != std::string::npos)
                throw std::runtime_error("File editor labels must be single lines");
            return text;
        };
        EditorView result{layout, label(layout.submitKey), {}, std::move(policy)};
        const auto panel = layout.controls[Panel];
        using enum ScriptKind;
        using namespace ViewArguments;
        for (std::size_t i = 0; i < result.types.size(); ++i) {
            auto &type = result.types[i];
            type.caption = label(layout.typeKeys[i]);
            std::array<bool, EditorControlCount> fills{};
            bool editable = false;
            const std::array<ScriptValue, 4> facts{
                layout.destinationLabel[i], layout.typeKeys[i], layout.submitKey, std::int64_t(i) - 1,
            };
            const auto composed = views.invokeView("hacker-elite:log-modifier-editor-drawing", "compose", facts, {
                {"fill", {String}, Nil, [&](auto args) -> ScriptValue {
                    const auto role = static_cast<EditorControl>(roleIndex(editorRoles, string(args[0])));
                    if (std::exchange(fills[role], true))
                        throw std::runtime_error("Repeated file editor drawing operation");
                    type.drawing.emplace_back(role);
                    return {};
                }},
                {"text", {String, Integer, Integer, Integer, Integer, Integer}, Nil, [&](auto args) -> ScriptValue {
                    const auto bounds = region(args.subspan(1, 4));
                    if (bounds.x + bounds.w > panel.w || bounds.y + bounds.h > panel.h)
                        throw std::runtime_error("File editor text exceeds the panel");
                    if (type.drawing.size() >= 64)
                        throw std::runtime_error("Too many file editor drawing operations");
                    const int baseline = bounds.y + number(args[5], 0, bounds.h);
                    auto text = label(string(args[0]));
                    auto box = prepareTextLine(data, text, locale, "file-tool.editor", fonts, bounds, FontRole::Small);
                    box.alignment = TextAlignment::PenOrigin;
                    RemoteText line{std::move(text), RemoteTextStyle::Text, FontRole::Small, bounds, false, {}, std::move(box)};
                    positionMeasuredLine(line, bounds, baseline, layout.ink);
                    type.drawing.emplace_back(std::move(line));
                    return {};
                }},
                {"editable_text", {}, Nil, [&](auto) -> ScriptValue {
                    if (std::exchange(editable, true))
                        throw std::runtime_error("Repeated file editor drawing operation");
                    type.drawing.emplace_back(EditorSurface::EditableText);
                    return {};
                }},
            });
            if (composed != "editor" || !editable)
                throw std::runtime_error("Incomplete file editor drawing");
        }
        return result;
    }
    std::string routeEditorAction(std::string_view action) {
        if (!active() || !input || messages.visible() || !editorView->inputPolicy) return {};
        const auto focus = buttons.highlighted();
        const char *field = focus == editor[From] ? "from" : focus == editor[Data] ? "data" : "none";
        const std::array<ScriptValue, 4> facts{
            std::string(action), std::string(field), std::int64_t(editedType), values.interaction.running,
        };
        try {
            const bool commandRequest = action == "enter" || action == "cycle-type" || action == "submit";
            auto decision = editorView->inputPolicy->invoke("accept", facts);
            if (const auto *accepted = std::get_if<bool>(&decision)) {
                if (!*accepted) return {};
                if (action == "enter") return "legacy-enter";
                return commandRequest ? std::string(action) : "input";
            }
            auto *command = std::get_if<std::string>(&decision);
            if (!command || (!command->empty() &&
                (commandRequest ? (*command != "cycle-type" && *command != "submit") : *command != "input")))
                throw std::runtime_error("Invalid Log Modifier editor action");
            return std::move(*command);
        } catch (const std::exception &error) {
            editorView->inputPolicy.reset();
            options.reportViewFailure("log-modifier-editor-input", error.what());
            return {};
        }
    }
    bool deliverEditorCommand(std::string_view action) {
        const auto command = routeEditorAction(action);
        if (command == "legacy-enter") {
            deliverEditorCommand("submit");
            return true;
        }
        if (command == "cycle-type") {
            const int next = editorView->layout.nextType[editedType + 1];
            editor[Type]->caption = editorView->types[next + 1].caption;
            editedType = next;
            return true;
        }
        if (command == "submit") {
            submitEdit = true;
            return true;
        }
        return false;
    }
    bool showEditor(const ContentSet &views, const LogModifierState &state) const {
        auto policy = views.activateView("hacker-elite:log-modifier-editor-visibility");
        static const std::array<std::string, 1> exports{"visible"};
        policy->requireExports(exports);
        const auto phase = logModifierPhaseNames.at(static_cast<std::size_t>(state.phase));
        const std::array<ScriptValue, 2> args{std::string(phase), state.draft.has_value()};
        const auto decision = policy->invoke("visible", args);
        const auto *visible = std::get_if<bool>(&decision);
        if (!visible) throw std::runtime_error("Expected a Log Modifier editor visibility decision");
        if (*visible && (state.phase != LogModifierPhase::Editing || !state.draft))
            throw std::runtime_error("Log Modifier editor requires an editable draft");
        return *visible;
    }
    LogModificationDraft editorDraft() const {
        return {editedType, editor[From]->caption, editor[Data]->caption};
    }
    void createEditor(const LogModificationDraft &draft) {
        removeEditor();
        if (!editorView)
            throw std::logic_error("Log Modifier editor services are unavailable");
        ButtonManager::Replacement replacement(buttons, {});
        const auto instance = " " + std::to_string(values.interaction.identity.task.instance);
        auto form = std::make_unique<ViewCanvas>(renderer,
            ViewSource(data, content, {fonts, theme}, resources, locale, localized),
            buttons, messages, layoutTarget, now, ViewCanvas::Bind{});
        decltype(editor) fields;
        for (std::size_t i = 0; i < fields.size(); ++i) {
            const auto id = editorView->layout.ids.names[i] + instance;
            const auto bounds = editorView->layout.controls[i];
            fields[i] = i == From || i == Data ? form->registerRegion(id, bounds) : form->registerControl(id, bounds);
        }
        fields[Submit]->caption = editorView->submitCaption;
        const int type = std::clamp(draft.type, -1, 7);
        fields[Type]->caption = editorView->types[type + 1].caption;
        const auto weak = weak_from_this();
        for (const auto control : editorCommandControls) {
            fields[control]->on(PointerAction::Up, [weak, control](Button &button) {
                const auto self = weak.lock();
                if (!self || self->editor[control].get() != &button) return;
                const auto command = self->editorView->layout.commands.byControl[control].value();
                if (command != EditorCommand::None)
                    self->deliverEditorCommand(editorCommandNames[static_cast<std::size_t>(command)]);
            });
        }
        const std::array initial{InputFieldReplacement{fields[From]->id(), draft.source},
                                 InputFieldReplacement{fields[Data]->id(), draft.data1}};
        InputConfiguration config{{{fields[From]->id(), InputFieldStyle::OverlayText, "from"},
                                   {fields[Data]->id(), InputFieldStyle::OverlayText, "data"}}, fields[Submit]->id()};
        layoutEditor(fields);
        auto preparedInput = form->prepareInput(std::move(config), initial, form->registrations(), reference);
        editor = std::move(fields);
        editorCanvas = std::move(form);
        input = std::move(preparedInput);
        editedType = type;
        replacement.commit(ButtonManager::Replacement::Interaction::Retain);
    }
    static void drawSprite(const ImageTexture &sprite, const SDL_Rect &bounds, bool fit) {
        if (fit) sprite.draw(bounds.x, bounds.y, bounds.w, bounds.h, ImageDrawMode::Blend);
        else sprite.draw(bounds.x, bounds.y, ImageDrawMode::Blend);
    }
    void drawIcon() {
        if (icon) drawSprite(*icon, controls[0]->bounds, fitSprites[0]);
    }
    void drawBorder() {
        const auto &border = controls[1]->bounds;
        const auto appearance = buttons.state(controls[1]);
        borders[static_cast<unsigned>(appearance)]->draw(border.x, border.y, ImageDrawMode::Blend,
                                                          {255, 255, 255}, 217);
        if (appearance == ButtonState::Normal) return;
        check(SDL_SetRenderDrawBlendMode(&renderer, SDL_BLENDMODE_BLEND));
        check(SDL_SetRenderDrawColorFloat(&renderer, borderOutline.red, borderOutline.green, borderOutline.blue, 1));
        const SDL_FRect outline{float(border.x), float(border.y), float(border.w), float(border.h)};
        check(SDL_RenderRect(&renderer, &outline));
    }
    void drawProgress() {
        progressFills.draw(renderer, controls[2]->bounds, buttons.state(controls[2]) == ButtonState::Highlighted);
    }
    void drawProgressCaption() {
        canvas->drawBaselineCaption(progressCaption);
    }
    void drawButtons() {
        if (close[0]) {
            const auto state = static_cast<unsigned>(buttons.state(controls[3]));
            drawSprite(*close[state], controls[3]->bounds, fitSprites[1 + state]);
            return;
        }
        for (std::size_t i = 0; i < textButtons.size(); ++i) {
            const auto &control = controls[labelControls[i]];
            const auto &bounds = control->bounds;
            const auto fill = textButtons[i].fills[static_cast<unsigned>(buttons.state(control))];
            check(SDL_SetRenderDrawColor(&renderer, fill.r, fill.g, fill.b, 255));
            const SDL_FRect area{float(bounds.x), float(bounds.y), float(bounds.w), float(bounds.h)};
            check(SDL_RenderFillRect(&renderer, &area));
        }
        for (std::size_t i = 0; i < textButtons.size(); ++i) {
            const auto &bounds = controls[labelControls[i]]->bounds;
            const auto &button = textButtons[i];
            const int inset = button.offset.x + labelTextInset;
            canvas->drawText(*button.caption, {bounds.x + inset, bounds.y + button.offset.y});
        }
    }
    void drawEditor() {
        if (!input) return;
        const auto &view = *editorView;
        const auto &panel = editor[Panel]->bounds;
        for (const auto &operation : view.types[editedType + 1].drawing) {
            if (const auto *role = std::get_if<EditorControl>(&operation)) {
                const auto &control = editor[*role];
                const auto &layout = view.layout;
                auto color = layout.background;
                if (*role != Panel)
                    color = buttons.state(control) == ButtonState::Normal ? layout.field : layout.active;
                editorCanvas->drawFill(control->bounds, color);
            } else if (const auto *text = std::get_if<RemoteText>(&operation)) {
                editorCanvas->drawText(*text, {panel.x, panel.y});
            } else {
                input->draw(now / 1000);
            }
        }
    }
    WidthConversion prepareWidthConversion(const ContentSet &views) const {
        auto policy = views.activateView("hacker-elite:file-tool-work-width");
        static const std::array<std::string, 1> exports{"conversion"};
        policy->requireExports(exports);
        const std::array<ScriptValue, 1> args{std::string(toolCapability(values.kind))};
        const auto decision = policy->invoke("conversion", args);
        const auto *conversion = std::get_if<std::string>(&decision);
        if (conversion && *conversion == "integer") return WidthConversion::Integer;
        if (conversion && *conversion == "x87") return WidthConversion::X87;
        throw std::runtime_error("Invalid file tool work width conversion");
    }
    int prepareRestingFill(const ContentSet &views) const {
        auto policy = views.activateView("hacker-elite:file-tool-resting-fill");
        static const std::array<std::string, 1> exports{"fill"};
        policy->requireExports(exports);
        const std::array<ScriptValue, 1> args{std::string(toolCapability(values.kind))};
        const auto decision = policy->invoke("fill", args);
        const auto *fill = std::get_if<std::int64_t>(&decision);
        if (!fill || *fill < 0 || *fill > 100)
            throw std::runtime_error("Invalid file tool resting progress fill");
        return static_cast<int>(*fill);
    }
    std::optional<WorkProgress> prepareModifierProgress(const LogModifierState &next,
                                                         const LogModifierState *previous = nullptr) const {
        const auto completed = std::int64_t(next.required) - next.remaining;
        const std::array<ScriptValue, 5> args{
            previous ? std::string(logModifierPhaseNames.at(static_cast<std::size_t>(previous->phase))) : std::string{},
            std::string(logModifierPhaseNames.at(static_cast<std::size_t>(next.phase))),
            previous ? std::int64_t(previous->required) - previous->remaining : std::int64_t{},
            std::int64_t(next.required), completed,
        };
        auto policy = activateModifierProgress(viewContent());
        auto progress = workProgress;
        const auto candidate = next.required > 0 && completed >= 0 && completed <= next.required
            ? std::optional(WorkProgress{next.required, static_cast<std::int32_t>(completed)}) : std::nullopt;
        applyProgress(progressAction(policy->invoke("progress", args)), progress, candidate);
        return progress;
    }
    PhaseCaption fallbackCaption(std::string_view recipe, bool immediate) const {
        using enum ScriptKind;
        const std::array<ScriptValue, 3> facts{std::string(toolCapability(values.kind)), std::string(recipe), immediate};
        std::optional<int> delay;
        auto key = viewContent().invokeView(fallbackCaptionTarget, "handle", facts, {
            {"caption_delay", {Integer}, Nil, [&](auto args) -> ScriptValue {
                if (delay) throw std::runtime_error("Duplicate file tool fallback caption delay");
                delay = ViewArguments::number(args[0], 0, 1000);
                return {};
            }},
        });
        if (key.empty() || !delay) throw std::runtime_error("Incomplete file tool fallback caption recipe");
        return {std::move(key), *delay};
    }
    std::pair<CatalogSelection, int> resolveCaption(std::string_view key, bool immediate,
                                                    const MessageArguments &arguments) const {
        const auto authored = phaseCaptions.find(key);
        const bool useFallback = authored == phaseCaptions.end();
        const auto recipe = useFallback ? fallbackCaption(key, immediate) : authored->second;
        const auto owner = useFallback ? fallbackCaptionTarget : std::string_view(layoutTarget);
        return {viewContent().viewText(owner, locale, recipe.key, arguments), recipe.millisPerGrapheme};
    }

    using CaptionUpdate = std::shared_ptr<ViewCanvas::PreparedReveal>;

    CaptionUpdate prepareCaption(std::string_view key, bool immediate = false, const MessageArguments &arguments = {}) {
        auto [value, delay] = resolveCaption(key, immediate, arguments);
        auto next = canvas->prepareCaptionReveal(progressCaption, std::move(value), RemoteTextStyle::Text, delay, now);
        canvas->preflightCaption(next.target);
        return std::make_shared<ViewCanvas::PreparedReveal>(std::move(next));
    }

    std::string initialCaption(LogModifierPhase phase = LogModifierPhase::Target) {
        const auto index = static_cast<std::size_t>(phase);
        const std::array<ScriptValue, 3> facts{
            std::string(toolCapability(values.kind)), std::string(logModifierPhaseNames.at(index)),
            modifierCaptions.at(index),
        };
        auto policy = viewContent().activateView("hacker-elite:file-tool-initial-caption");
        static const std::array<std::string, 1> exports{"initial"};
        policy->requireExports(exports);
        const auto recipe = std::get<std::string>(policy->invoke("initial", facts));
        if (!phaseCaptions.contains(recipe) && recipe != "status.target" && recipe != "status.source")
            throw std::runtime_error("Unknown file tool initial caption recipe");
        return recipe;
    }
    CaptionUpdate prepareModifierCaption(LogModifierPhase previous, LogModifierPhase phase) {
        const auto index = static_cast<std::size_t>(phase);
        auto policy = activateModifierCaptionPolicy(viewContent());
        const auto recipe = selectModifierCaption(*policy, logModifierPhaseNames.at(static_cast<std::size_t>(previous)),
                                                  logModifierPhaseNames.at(index), modifierCaptions.at(index));
        if (!phaseCaptions.contains(recipe)) throw std::runtime_error("Unknown Log Modifier phase caption recipe");
        return prepareCaption(recipe);
    }
    FollowFacts followFacts() const {
        const bool editing = values.modifier && values.modifier->phase == LogModifierPhase::Editing;
        return {values.interaction.selected, values.interaction.running, editing, movement.has_value()};
    }
    bool followDecision(ScriptProgram &policy, const FollowFacts &facts) const {
        const std::array<ScriptValue, 5> args{
            std::string(toolCapability(values.kind)), facts.selected, facts.running, facts.editing, facts.moving,
        };
        return std::get<bool>(policy.invoke("follow", args));
    }
    std::unique_ptr<ScriptProgram> prepareStartPolicy(const ContentSet &views) const {
        if (!isDefrag()) return {};
        return activateControlPolicy(views, defragStartTarget, "start");
    }
    std::optional<AuthorizedRelease> routeRelease(FileToolAction pending) {
        const auto &binding = releaseBinding(pending);
        const auto &views = viewContent();
        const auto capability = toolCapability(values.kind);
        const bool running = values.interaction.running;
        const bool started = defragCompleted.has_value();
        const std::array<ScriptValue, 4> args{std::string(capability), std::string(binding.name), running, started};
        std::optional<bool> permitted;
        std::optional<TaskWindowCommand> windowCommand;
        using enum ScriptKind;
        try {
            const auto result = handleView(views, actionTarget, args, {
                {"window_allowed", {}, Boolean, [&](auto) {
                    if (!binding.windowAction || permitted.has_value())
                        throw std::runtime_error("Unexpected file tool window permission query");
                    windowCommand = options.resolveAction(views, *binding.windowAction);
                    permitted = windowCommand.has_value();
                    return *permitted;
                }},
                {"start_allowed", {}, Boolean, [&](auto) {
                    if (binding.windowAction || !startPolicy || permitted.has_value())
                        throw std::runtime_error("Unexpected file tool start permission query");
                    const std::array<ScriptValue, 2> facts{running, started};
                    permitted = std::get<bool>(startPolicy->invoke("start", facts));
                    return *permitted;
                }},
            });
            const auto &command = result.command;
            if (!command && (result.state.empty() || result.state == capability)) return {};
            const auto &name = command ? command->name : result.state;
            if (name != binding.name || (command && !command->argument.empty()) || !permitted.value_or(false))
                throw std::runtime_error("File tool command was not authorized for the pending release");
            return AuthorizedRelease{pending, windowCommand};
        } catch (const std::exception &error) {
            options.reportViewFailure(actionTarget, error.what());
            return {};
        }
    }
    void requestRelease(FileToolAction incoming) {
        if (!requestedAction) {
            requestedAction = incoming;
            return;
        }
        try {
            const std::array<ScriptValue, 3> args{
                std::string(toolCapability(values.kind)), std::string(releaseBinding(*requestedAction).name),
                std::string(releaseBinding(incoming).name),
            };
            if (std::get<bool>(releasePolicy->invoke("replace", args))) requestedAction = incoming;
        } catch (const std::exception &error) {
            requestedAction.reset();
            options.reportViewFailure(releaseTarget, error.what());
        }
    }
    FollowPolicy prepareFollowPolicy(const ContentSet &views) const {
        auto policy = activateControlPolicy(views, followTarget, "follow");
        const auto facts = followFacts();
        const auto follows = followDecision(*policy, facts);
        return {std::move(policy), facts, follows};
    }
    bool shouldFollow() {
        if (!followPolicy.program) return false;
        const auto facts = followFacts();
        if (facts != followPolicy.facts) {
            try {
                followPolicy.follows = followDecision(*followPolicy.program, facts);
                followPolicy.facts = facts;
            } catch (const std::exception &error) {
                followPolicy.program.reset();
                options.reportViewFailure(followTarget, error.what());
                return false;
            }
        }
        return followPolicy.follows;
    }
    void moveTo(SDL_Point position) noexcept {
        for (std::size_t i = 0; i < controls.size(); ++i) {
            controls[i]->bounds.x = position.x + movementOffsets[i].x;
            controls[i]->bounds.y = position.y + movementOffsets[i].y;
        }
        moved = true;
        layoutEditor(editor);
    }
    std::unique_ptr<FileToolPresentationCommit> prepare(const FileCopierChange &change) override {
        if (!active()) throw std::runtime_error("File Copier view is inactive");
        CaptionUpdate next;
        auto progress = workProgress;
        if (!change.retired) {
            const FileCopierObservation sample{change.after, change.kind, change.action};
            next = prepareWorkPresentation(std::span(&sample, 1), change.before, values.version, progress);
        }
        return prepareWindow(std::move(next),
                             change.sourcePosition, change.pickup, change.retired, progress);
    }
    std::unique_ptr<FileToolPresentationCommit> prepare(const FileDeleterChange &change) override {
        if (!active()) throw std::runtime_error("File Deleter view is inactive");
        CaptionUpdate next;
        auto progress = workProgress;
        if (!change.retired) {
            const FileDeleterObservation sample{change.after};
            next = prepareWorkPresentation(std::span(&sample, 1), change.before, values.version, progress);
        }
        return prepareWindow(std::move(next),
                             change.target, change.pickup, change.retired, progress);
    }
    std::unique_ptr<FileToolPresentationCommit> prepare(const DecrypterChange &change) override {
        if (!active()) throw std::runtime_error("Decrypter view is inactive");
        CaptionUpdate next;
        auto progress = workProgress;
        if (!change.retired) {
            const DecrypterObservation sample{change.after, change.sourceMissing, change.work};
            next = prepareWorkPresentation(std::span(&sample, 1), change.before, values.version, progress);
        }
        return prepareWindow(std::move(next),
                             change.target, change.pickup, change.retired, progress);
    }
    std::unique_ptr<ScriptProgram> prepareProgressEligibility(const ContentSet &views) const {
        if (values.kind == FileToolKind::LogModifier) return {};
        return activateControlPolicy(views, progressEligibilityTarget, "eligible");
    }

    bool allowsProgress(const ScriptValue &capability, std::span<const ScriptValue> observation) {
        const std::array<ScriptValue, 3> facts{capability, observation[workPhaseArgument], observation[workSlotArgument]};
        const auto decision = progressEligibility->invoke("eligible", facts);
        const auto *eligible = std::get_if<bool>(&decision);
        if (!eligible) throw std::runtime_error("Expected a file tool progress eligibility decision");
        return *eligible;
    }

    template<class Sample, class Work>
    CaptionUpdate prepareWorkPresentation(std::span<const Sample> samples, Work previous, float version,
                                          std::optional<WorkProgress> &progress) {
        std::optional<int> percent;
        bool immediate = false;
        auto action = ProgressAction::Retain;
        const auto requestProgress = [&](ProgressAction request) {
            if (!workProgressPolicy || action != ProgressAction::Retain)
                throw std::runtime_error("Invalid file tool work progress request");
            action = request;
        };
        using enum ScriptKind;
        const auto target = workCaptions ? std::string_view(layoutTarget) : "hacker-elite:file-tool-legacy-work-caption";
        auto view = viewContent().activateView(target, {
            {"caption_immediately", {}, Nil, [&](auto) -> ScriptValue {
                if (workCaptions || immediate) throw std::runtime_error("Invalid file tool immediate caption request");
                immediate = true;
                return {};
            }},
            {"update_progress", {}, Nil, [&](auto) -> ScriptValue {
                requestProgress(ProgressAction::Update);
                return {};
            }},
            {"reset_progress", {}, Nil, [&](auto) -> ScriptValue {
                requestProgress(ProgressAction::Reset);
                return {};
            }},
            {"caption_percent", {Integer}, Nil, [&](auto args) -> ScriptValue {
                if (percent) throw std::runtime_error("Duplicate file tool work caption percent");
                percent = ViewArguments::number(args[0], INT32_MIN, INT32_MAX);
                return {};
            }},
        });
        std::unique_ptr<ScriptProgram> legacyProgress;
        if (!workProgressPolicy)
            legacyProgress = viewContent().activateView("hacker-elite:file-tool-legacy-work-progress");
        const ScriptValue capability = std::string(toolCapability(values.kind));
        CaptionUpdate next;
        for (const auto &sample : samples) {
            percent.reset();
            immediate = false;
            action = ProgressAction::Retain;
            const auto facts = workPresentationArgs(version, previous, sample);
            std::array<ScriptValue, facts.size() + 1> legacyFacts;
            if (legacyProgress) {
                legacyFacts.front() = capability;
                std::ranges::copy(facts, legacyFacts.begin() + 1);
                action = progressAction(legacyProgress->invoke("handle", legacyFacts));
            }
            const auto result = workCaptions ? view->invoke("handle", facts) : view->invoke("handle", legacyFacts);
            const auto candidate = action == ProgressAction::Update && allowsProgress(capability, facts)
                ? std::optional(WorkProgress{sample.work.required, sample.work.completed}) : std::nullopt;
            applyProgress(action, progress, candidate);
            const auto *recipe = std::get_if<std::string>(&result);
            if (!recipe) throw std::runtime_error("Expected a file tool work caption recipe name");
            if (recipe->empty()) {
                if (percent || immediate) throw std::runtime_error("File tool work caption request requires a recipe");
            } else {
                if (!validCaptionRecipe(*recipe) || (workCaptions && !phaseCaptions.contains(*recipe)))
                    throw std::runtime_error("Unknown file tool work caption recipe");
                MessageArguments arguments;
                if (percent) arguments.emplace("percent", std::to_string(*percent));
                next = prepareCaption(*recipe, immediate, arguments);
            }
            previous = sample.work;
        }
        return next;
    }

    std::unique_ptr<FileToolPresentationCommit> prepare(const LogDeleterChange &change) override {
        if (!active()) throw std::runtime_error("Log Deleter view is inactive");
        CaptionUpdate next;
        auto progress = workProgress;
        if (!change.retired) {
            const LogDeletionSample final{change.after,change.extent,change.outcome};
            const auto samples=change.samples.empty() ? std::span<const LogDeletionSample>(&final,1) : change.samples;
            next = prepareWorkPresentation(samples, change.before, change.version, progress);
        }
        std::optional<FileTargetPosition> position;
        if (change.target) position=FileTargetPosition{change.target->x,change.target->y};
        return prepareWindow(std::move(next),
                             position, change.pickup, change.retired, progress);
    }
    std::unique_ptr<FileToolPresentationCommit> prepare(const LogUndeleterChange &change) override {
        if (!active()) throw std::runtime_error("Log Undeleter view is inactive");
        CaptionUpdate next;
        auto progress = workProgress;
        if (!change.retired) {
            const LogRecoverySample final{change.after,change.outcome};
            const auto samples=change.samples.empty() ? std::span<const LogRecoverySample>(&final,1) : change.samples;
            next = prepareWorkPresentation(samples, change.before, change.version, progress);
        }
        std::optional<FileTargetPosition> position;
        if (change.target) position=FileTargetPosition{change.target->x,change.target->y};
        return prepareWindow(std::move(next),
                             position, change.pickup, change.retired, progress);
    }
    std::unique_ptr<FileToolPresentationCommit> prepare(const LogModifierState &next,
                                                        std::optional<LogTargetPosition> position) override {
        if (!active()) throw std::runtime_error("Log Modifier view is inactive");
        const auto phase = next.phase;
        const auto current = values.modifier->phase;
        const bool sameVisibilityFacts = phase == current && next.draft.has_value() == values.modifier->draft.has_value();
        const bool show = sameVisibilityFacts ? (input || openEditor) : showEditor(viewContent(), next);
        const auto progress = prepareModifierProgress(next, &*values.modifier);
        CaptionUpdate preview;
        if (phase != current)
            preview = prepareModifierCaption(current, phase);
        const auto destination = position ? std::optional(FileTargetPosition{position->x, position->y}) : std::nullopt;
        auto base = std::shared_ptr<Commit>(prepareWindow(std::move(preview), destination, false, false, progress));
        return std::make_unique<Commit>([self = shared_from_this(), base, accepted = LogModifierState(next), show]() mutable {
            base->publish();
            self->values.modifier = std::move(accepted);
            self->suspendedDraft.reset();
            self->openEditor = show;
            if (!show) self->removeEditor();
        });
    }
    void publishWorld(const SessionState &preview, const std::function<void()> &publish) override {
        if (!active() || isCopier() || publishesFileBank()) throw std::runtime_error("File mutation view is inactive");
        options.publishWorld(preview, publish);
    }
    std::unique_ptr<FileToolPresentationCommit> prepareDefrag(std::int32_t done, std::int32_t total,
                                                              bool finished) override {
        if (!isDefrag() || !active()) throw std::logic_error("Gateway compaction presentation is inactive");
        CaptionUpdate next;
        auto progress = workProgress;
        const DefragWork previous{defragCompleted ? DefragPhase::Working : DefragPhase::Target, total,
                                  defragCompleted.value_or(0)};
        const DefragObservation sample{{finished ? DefragPhase::Finished : DefragPhase::Working, total, done}};
        next = prepareWorkPresentation(std::span(&sample, 1), previous, values.version, progress);
        return std::make_unique<Commit>([self = shared_from_this(), next, progress, done] {
            self->publishWork(progress, self->progressBar.width(progress), next);
            self->defragCompleted = done;
        });
    }
    void publishFileBank(std::optional<std::string_view> address, const FileBank &preview,
                         const std::function<void()> &publish) override {
        if (!active() || !publishesFileBank()) throw std::runtime_error("File bank view is inactive");
        options.publishFileBank(address, preview, publish);
    }
    bool owns(const Button &button) const {
        return active() && std::ranges::any_of(controls, [&](const auto &control) { return control.get() == &button; });
    }

    static DrawOrder prepareDrawOrder(const ContentSet &views, std::string_view capability) {
        struct Layer {
            std::string_view name;
            void (State::*draw)();
        };
        static constexpr std::array layers{
            Layer{"icon", &State::drawIcon},
            Layer{"border", &State::drawBorder},
            Layer{"progress", &State::drawProgress},
            Layer{"caption", &State::drawProgressCaption},
            Layer{"buttons", &State::drawButtons},
            Layer{"editor", &State::drawEditor},
        };
        const std::array<ScriptValue, 1> facts{std::string(capability)};
        const auto orderIndices = prepareOrder(views, "hacker-elite:file-tool-layers",
                                               facts, layers, "draw order", &Layer::name);
        DrawOrder order{};
        static_assert(layers.size() == order.size());
        std::ranges::transform(orderIndices, order.begin(), [&](std::size_t index) { return layers[index].draw; });
        return order;
    }

    struct Chrome {
        DrawOrder drawOrder;
        std::array<std::shared_ptr<Button>, 4> controls;
        std::unique_ptr<ViewCanvas> canvas;
        std::unique_ptr<ImageTexture> icon;
        std::array<std::unique_ptr<ImageTexture>, 3> close, borders;
        ThemeColor borderOutline;
        std::array<TextButton, labelRoles.size()> textButtons;
        std::array<SDL_Point, 4> offsets{};
        std::array<bool, 4> fitSprites{};
        ProgressBarMetrics progressBar;
        std::size_t progressCaption = 0;
        std::optional<std::uint32_t> moveDuration;
    };
    Chrome prepareChrome(const ContentSet &views, const FileToolLayout &layout, std::optional<SDL_Point> origin = {}) {
        Chrome next;
        next.canvas = std::make_unique<ViewCanvas>(renderer, ViewSource(data, views, {fonts, theme}, resources, locale, localized),
            buttons, messages, layoutTarget, now, ViewCanvas::Bind{});
        const auto capability = toolCapability(values.kind);
        next.drawOrder = prepareDrawOrder(views, capability);
        const std::array<ScriptValue, 2> pointerFacts{std::string(capability), layout.pointerOrder};
        const auto pointerOrder = prepareOrder(views, "hacker-elite:file-tool-pointer-order",
                                               pointerFacts, controlRoles, "pointer order");
        next.progressBar.restingFill = prepareRestingFill(views);
        next.progressBar.conversion = prepareWidthConversion(views);
        next.moveDuration = layout.travel.duration;
        const auto instance = " " + std::to_string(values.interaction.identity.task.instance);
        const auto weak = weak_from_this();
        for (const auto i : pointerOrder) {
            const auto &control = layout.controls[i];
            auto id = layout.ids.names[i] + instance;
            auto bounds = control.bounds;
            const SDL_Point initial{bounds.x - layout.controls[0].bounds.x, bounds.y - layout.controls[0].bounds.y};
            next.offsets[i] = layout.travel.offsets[i].value();
            if (origin) {
                const auto offset = moved ? next.offsets[i] : initial;
                bounds.x = origin->x + offset.x;
                bounds.y = origin->y + offset.y;
            }
            if (i == 2) {
                next.controls[i] = next.canvas->registerRegion(id, bounds);
                next.progressCaption = next.canvas->bindBaselineCaption(next.controls[i], layout.captionOffset.value());
                next.progressBar.extent = bounds.w;
            } else {
                next.controls[i] = next.canvas->registerControl(std::move(id), bounds);
            }
            if (!control.action) {
                next.controls[i]->on(PointerAction::Move, {});
                next.controls[i]->on(PointerAction::Down, {});
                continue;
            }
            ViewCanvas::bindPointerEvents(next.controls[i], [weak, action = *control.action](auto pointer, const auto &button) {
                const auto owner = weak.lock();
                if (!owner || !owner->owns(*button)) return;
                if (pointer == PointerAction::Move) owner->buttons.hover(button, owner->now);
                else if (pointer == PointerAction::Down) owner->buttons.press(button);
                else owner->requestRelease(action);
            });
        }
        if (!layout.sprites.front().name.empty()) {
            std::size_t bytes = 0;
            const auto sprite = [&](std::size_t index) {
                const auto &art = layout.sprites[index];
                next.fitSprites[index] = art.fit;
                return std::make_unique<ImageTexture>(renderer, loadViewImage(resources, art.name, art.opacity, index, bytes));
            };
            next.icon = sprite(0);
            next.close = {sprite(1), sprite(2), sprite(3)};
        } else {
            for (std::size_t i = 0; i < next.textButtons.size(); ++i) {
                const auto role = labelControls[i];
                const auto &style = layout.labelStyles[i];
                auto &button = next.textButtons[i];
                button.offset = style.offset.value();
                for (std::size_t j = 0; j < button.fills.size(); ++j)
                    button.fills[j] = style.fills[j].value();
                const auto &control = next.controls[role];
                button.caption = next.canvas->prepareBaselineLine(
                    views.viewText(layoutTarget, locale, layout.controls[role].label),
                    control->bounds.w - button.offset.x - labelTextInset);
                next.canvas->drawText(*button.caption, {0, 9}, nullptr, 0);
                control->caption = button.caption->text;
            }
        }
        const auto &border = next.controls[1]->bounds;
        for (std::size_t i = 0; i < next.borders.size(); ++i) {
            const auto colors = layout.palette.borderColors[i].value();
            next.borders[i] = std::make_unique<ImageTexture>(
                renderer, makeButtonBackground(border.w, border.h, colors.high, colors.low));
        }
        next.borderOutline = layout.palette.borderOutline.value();
        FileToolTooltips defaults;
        if (std::ranges::any_of(layout.tooltips, [](const auto &recipe) { return recipe.key.empty(); })) {
            const std::array<ScriptValue, 1> args{std::string(toolCapability(values.kind))};
            if (views.invokeView(tooltipTarget, "compose", args, tooltipBindings(defaults)) != "tooltips")
                throw std::runtime_error("Invalid file tool tooltip composition");
        }
        for (std::size_t i = 0; i < layout.tooltips.size(); ++i) {
            const auto &authored = layout.tooltips[i];
            const bool useDefault = authored.key.empty();
            const auto &recipe = useDefault ? defaults[i] : authored;
            if (recipe.key.empty()) continue;
            MessageArguments arguments;
            if (recipe.versioned) arguments.emplace("version", double(values.version));
            const auto owner = useDefault ? tooltipTarget : std::string_view(layoutTarget);
            next.controls[i]->tooltip = views.viewText(owner, locale, recipe.key, arguments).message.text;
            TextBuffer validated(data, next.controls[i]->tooltip);
        }
        return next;
    }
    void installChrome(Chrome next) noexcept {
        drawOrder = next.drawOrder;
        controls = std::move(next.controls);
        canvas = std::move(next.canvas);
        icon = std::move(next.icon);
        close = std::move(next.close);
        borders = std::move(next.borders);
        borderOutline = next.borderOutline;
        textButtons = std::move(next.textButtons);
        progressBar = next.progressBar;
        progressCaption = next.progressCaption;
        movementOffsets = next.offsets;
        moveDuration = next.moveDuration;
        fitSprites = next.fitSprites;
    }
    void publishWork(std::optional<WorkProgress> progress, int width, const CaptionUpdate &next) noexcept {
        canvas->publishProgressWidth(progressCaption, width);
        workProgress = progress;
        if (next) canvas->publishCaptionReveal(std::move(*next));
    }

    std::unique_ptr<Commit> prepareWindow(CaptionUpdate next,
        std::optional<FileTargetPosition> position, bool pickup, bool retired, std::optional<WorkProgress> progress) {
        const int width = progressBar.width(progress);
        auto motion = movement;
        if (position) {
            const auto to = *position;
            constexpr int xMargin = 1024, yMargin = 768;
            if (to.x < INT32_MIN + xMargin || to.x > INT32_MAX - xMargin ||
                to.y < INT32_MIN + yMargin || to.y > INT32_MAX - yMargin)
                throw std::runtime_error("File tool movement exceeds control coordinates");
            const auto &from = controls[0]->bounds;
            motion = PanelMotion({from.x, from.y}, {to.x, to.y}, now, moveDuration.value(),
                                 PanelMotion::Sampling::FloatRate);
        }
        if (pickup) motion.reset();
        return std::make_unique<Commit>(
            [self = shared_from_this(), next, width, bar = progressBar, progress, motion, retired]() mutable {
                self->publishWork(progress, self->progressBar == bar ? width : self->progressBar.width(progress), next);
                self->movement = motion;
                if (retired) self->retire();
            });
    }
};
FileToolWindow::FileToolWindow(SDL_Renderer &renderer, ViewSource source, ButtonManager &buttons, MessageBox &messages,
                               FileToolState state, std::uint32_t now, FileToolWindowOptions options,
                               std::string layoutTarget, std::shared_ptr<const ContentSet> accepted)
    : _state(std::make_shared<State>(renderer, std::move(source), buttons, messages, std::move(state), now)) {
    auto &s = *_state;
    s.options = std::move(options);
    s.layoutTarget = std::move(layoutTarget);
    s.accepted = std::move(accepted);
    if (!s.options.execute || !s.options.resolveAction || !s.options.raise || !s.options.reportViewFailure ||
        !s.options.publishFileBank || !s.options.publishWorld || !s.options.supportsFrameService)
        throw std::invalid_argument("File tool publication services are unavailable");
    ButtonManager::Replacement replacement(buttons, {});
    const auto target = layoutView();
    const auto &viewContent = s.viewContent();
    if (target.empty()) throw std::invalid_argument("File tool requires a selected layout");
    auto prepared = prepareLayout(viewContent, target, s.values.kind);
    s.services = s.prepareServices(viewContent);
    s.editorView = s.prepareEditor(viewContent, prepared.editor);
    s.releasePolicy = activateControlPolicy(viewContent, releaseTarget, "replace");
    s.progressEligibility = s.prepareProgressEligibility(viewContent);
    s.startPolicy = s.prepareStartPolicy(viewContent);
    s.followPolicy = s.prepareFollowPolicy(viewContent);
    s.installChrome(s.prepareChrome(viewContent, prepared));
    s.phaseCaptions = std::move(prepared.captions);
    s.workCaptions = prepared.workCaptions;
    s.workProgressPolicy = prepared.workProgressPolicy;
    s.modifierCaptions = std::move(prepared.modifierCaptions);
    s.progressFills = std::move(prepared.palette.progressFills);
    const auto initial = s.resolveCaption(s.initialCaption(), false, {}).first;
    auto label = s.canvas->prepareCaption(s.progressCaption, initial, RemoteTextStyle::Text);
    s.canvas->preflightCaption(label);
    s.canvas->publishCaption(std::move(label));
    if (s.values.modifier) {
        const auto &progress = *s.values.modifier;
        if (progress.phase != LogModifierPhase::Target)
            s.canvas->publishCaptionReveal(std::move(*s.prepareCaption(s.initialCaption(progress.phase))));
        s.workProgress = s.prepareModifierProgress(progress);
        if (s.showEditor(viewContent, progress)) s.createEditor(progress.draft.value());
    }
    s.canvas->publishProgressWidth(s.progressCaption, s.progressBar.width(s.workProgress));
    replacement.commit(ButtonManager::Replacement::Interaction::Retain);
}
FileToolWindow::~FileToolWindow() { _state->retire(); }
TaskHandle FileToolWindow::task() const { return _state->values.interaction.identity.task; }
std::shared_ptr<FileToolPresentation> FileToolWindow::presentation() const { return _state; }
bool FileToolWindow::active() const { return _state->active(); }
TaskInputSlot FileToolWindow::inputSlot() const { return _state->services.input; }
TaskWindowService FileToolWindow::updateService() const { return {_state->services.frame, "file-tool"}; }
std::string_view FileToolWindow::layoutView() const { return _state->layoutTarget; }
bool FileToolWindow::ownsLayoutControl(const std::shared_ptr<Button> &button) const {
    return button && _state->active() &&
        (_state->owns(*button) || std::ranges::find(_state->editor, button) != _state->editor.end());
}
void FileToolWindow::reload(std::shared_ptr<const ContentSet> content, std::uint32_t now) {
    auto &s = *_state;
    const auto target = layoutView();
    if (target.empty() || !s.active() || s.requestedAction)
        throw std::runtime_error("File tool reload is inactive");

    auto layout = prepareLayout(*content, target, s.values.kind);
    auto services = s.prepareServices(*content);
    const auto bounds = s.controls[0]->bounds;
    using Replacement = ButtonManager::Replacement;
    Replacement replacement(s.buttons, s.controls);
    auto next = s.prepareChrome(*content, layout, SDL_Point{bounds.x, bounds.y});
    auto editor = s.prepareEditor(*content, layout.editor);
    auto release = activateControlPolicy(*content, releaseTarget, "replace");
    auto progressEligibility = s.prepareProgressEligibility(*content);
    auto start = s.prepareStartPolicy(*content);
    auto follow = s.prepareFollowPolicy(*content);
    const bool show = s.values.modifier && s.showEditor(*content, *s.values.modifier);
    if (s.values.modifier) (void)activateModifierProgress(*content);
    std::string editedType, submit;
    std::optional<LogModificationDraft> suspended;
    if (s.input) {
        if (show) {
            editedType = editor->types[s.editedType + 1].caption;
            submit = editor->submitCaption;
        } else {
            suspended = s.editorDraft();
        }
    }
    next.canvas->publishProgressWidth(next.progressCaption, next.progressBar.width(s.workProgress));
    next.canvas->restoreBaselineCaption(next.progressCaption, *s.canvas, s.progressCaption);

    if (show && s.input && editor->layout.ids.names != s.editorView->layout.ids.names) {
        const auto instance = " " + std::to_string(s.values.interaction.identity.task.instance);
        std::array<ButtonManager::ControlId, EditorControlCount> changes;
        for (std::size_t i = 0; i < changes.size(); ++i)
            changes[i] = {s.editor[i], editor->layout.ids.names[i] + instance};
        s.buttons.renameControls(changes);
    }

    s.installChrome(std::move(next));
    s.services = std::move(services);
    s.phaseCaptions = std::move(layout.captions);
    s.workCaptions = layout.workCaptions;
    s.workProgressPolicy = layout.workProgressPolicy;
    s.modifierCaptions = std::move(layout.modifierCaptions);
    s.progressFills = std::move(layout.palette.progressFills);
    s.editorView = std::move(editor);
    s.releasePolicy = std::move(release);
    s.progressEligibility = std::move(progressEligibility);
    s.startPolicy = std::move(start);
    s.followPolicy = std::move(follow);
    if (s.input && !suspended) {
        s.editor[Type]->caption.swap(editedType);
        s.editor[Submit]->caption.swap(submit);
        s.layoutEditor(s.editor);
    }
    s.now = now;
    replacement.commit(Replacement::Interaction::Retain, Replacement::Placement::PreviousLayer);
    if (suspended) {
        s.suspendedDraft = std::move(suspended);
        s.removeEditor();
    }
    s.openEditor = show && !s.input;
    s.accepted = std::move(content);
}
bool FileToolWindow::animating() const {
    return active() && (_state->openEditor || _state->movement || _state->canvas->animating(_state->now) ||
                        (_state->input && _state->input->animating()));
}
std::string_view FileToolWindow::inputPreparationPhase() const { return _state->services.preparation; }
void FileToolWindow::prepareInput(std::uint32_t now) {
    auto &s = *_state;
    s.now = now;
    if (!s.options.observeInteraction) return;
    const auto state = s.options.observeInteraction();
    if (state && state->identity == s.values.interaction.identity)
        s.values.interaction = *state;
    else
        s.retire();
}
bool FileToolWindow::inputEvent(const SDL_Event &event, std::uint32_t) {
    auto &s = *_state;
    if (!active() || !s.input || !s.values.interaction.running || s.messages.visible())
        return false;
    std::string_view action;
    if (event.type == SDL_EVENT_KEY_DOWN) {
        if (event.key.key == SDLK_RETURN || event.key.key == SDLK_KP_ENTER)
            return s.input->event(event, [&s] { return s.deliverEditorCommand("enter"); });
        action = "key";
    } else if (event.type == SDL_EVENT_TEXT_INPUT) action = "text";
    else if (event.type == SDL_EVENT_TEXT_EDITING) action = "composition";

    if (!action.empty() && !s.input->composing() && s.routeEditorAction(action) != "input") return false;
    return s.input->event(event);
}
void FileToolWindow::serviceUpdate(std::uint32_t now, bool blocked) {
    auto &s = *_state;
    prepareInput(now);
    if (!active()) {
        s.retire();
        return;
    }
    const auto pending = std::exchange(s.requestedAction, std::nullopt);
    const auto release = pending && !blocked ? s.routeRelease(*pending) : std::nullopt;
    try {
        if (release && release->action == FileToolAction::Close) {
            s.options.execute({s.values.interaction.identity, FileToolAction::Close});
            s.retire();
            return;
        }
        if (std::exchange(s.openEditor, false)) {
            const auto &draft = s.suspendedDraft ? *s.suspendedDraft : s.values.modifier->draft.value();
            s.createEditor(draft);
            s.suspendedDraft.reset();
        }
        if (std::exchange(s.submitEdit, false) && !blocked && s.input)
            s.options.execute({s.values.interaction.identity, SubmitLogModification{s.editorDraft()}});
        if (s.input)
            s.input->updateCaptions(now, !blocked && s.values.interaction.running);
        if (release) {
            using enum TaskWindowCommand;
            const auto windowCommand = release->windowCommand;
            if (windowCommand != Raise) {
                s.options.execute({s.values.interaction.identity, release->action});
                if (windowCommand) s.values.interaction.selected = true;
            }
            if (windowCommand == Raise || windowCommand == SelectAndRaise)
                s.options.raise();
        }
        if (s.movement) {
            s.moveTo(s.movement->position(now));
            if (s.movement->finished(now)) s.movement.reset();
        }
        if (!blocked && s.shouldFollow()) {
            if (const auto pointer = s.buttons.pointerPosition()) {
                const auto origin = taskPickupOrigin(*pointer);
                s.movement.reset();
                s.moveTo(origin);
                raise();
            }
        }
        if (s.canvas) s.canvas->updateCaptions(now);
    } catch (...) {
        s.retire();
        try { s.options.execute({s.values.interaction.identity, FileToolAction::Fail}); }
        catch (...) { /* Keep the presentation failure in flight. */ }
        throw;
    }
}
void FileToolWindow::raise() {
    if (!active()) return;
    _state->buttons.raiseGroup(_state->controls);
    if (_state->input) _state->buttons.raiseGroup(_state->editor);
}
void FileToolWindow::draw() {
    if (!active()) return;
    auto &s = *_state;
    s.canvas->draw(false, [&] {
        for (auto draw : s.drawOrder) (s.*draw)();
    });
}
} // namespace HackerElite
