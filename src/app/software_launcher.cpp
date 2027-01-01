// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/software_launcher.h"
#include "app/view_audio.h"
#include "engine/pointer_coordinates.h"
#include <algorithm>

namespace HackerElite {
namespace {
using Args = std::span<const ScriptValue>;
using namespace ViewArguments;

float displayedVersion(const Message &format, float value) {
    // Native selection reparses the one-decimal caption into a float. Keep that
    // protocol independent of translated labels and locale-specific numerals.
    const auto bytes = format.format({{"version", double(value)}});
    unsigned tenths = 0;
    for (const auto c : bytes) {
        if (c >= '0' && c <= '9')
            tenths = tenths * 10 + static_cast<unsigned>(c - '0');
        else if (c != '.')
            throw std::runtime_error("Cannot normalize software version");
    }
    return static_cast<float>(double(tenths) / 10.0);
}

InstalledSoftwareSelection boundProgram(const ViewMenu::Row &row) {
    return {row.itemIdentity, row.tag, float(row.value)};
}
} // namespace

SoftwareLauncher::SoftwareLauncher(SDL_Renderer &renderer, ViewSource source, ButtonManager &buttons,
                                   MessageBox &messages, GameSession &session, std::uint32_t now,
                                   std::string_view route, ScriptCancellation cancellation, Launch launch,
                                   std::shared_ptr<const ContentSet> retainedContent)
    : SoftwareLauncher(renderer, std::move(source), buttons, messages, session, now, std::move(cancellation),
                       std::move(launch), route, std::move(retainedContent)) {
    invoke("", nullptr, ViewMenu::Event::Outside);
}

SoftwareLauncher::SoftwareLauncher(SDL_Renderer &renderer, ViewSource source, ButtonManager &buttons,
                                   MessageBox &messages, GameSession &session, std::uint32_t now,
                                   ScriptCancellation cancellation, Launch launch, std::string_view route,
                                   std::shared_ptr<const ContentSet> retainedContent)
    : _renderer(renderer), _buttons(buttons), _messages(messages), _session(session), _revision(session.revision()),
      _locale(source.locale), _now(now), _cancellation(std::move(cancellation)), _launch(std::move(launch)),
      _canonicalVersion(source.data, "en", "{version,number,::.0 rounding-mode-half-even group-off}",
                        {{"version", ArgumentType::Number}}),
      _retainedContent(std::move(retainedContent)),
      _form(std::make_shared<GameEntry::Form>(source.content, route, GameEntry::Form::Direct::Desktop, snapshot)),
      _menu(renderer, std::move(source), buttons, _form->target,
            [this, form = std::weak_ptr(_form)](const auto &action, Button &button, ViewMenu::Event event) {
                if (form.lock()) dispatch(action, button, event);
            }) {
    if (!SDL_GetRenderWindow(&renderer)) throw std::invalid_argument("Software requires a window renderer");
    if (!session.state()) throw std::runtime_error("Software requires a live session");
    _agent = session.state()->profile.registration.name;
    if (!live()) throw std::runtime_error("Software requires a booted session");
}

std::unique_ptr<SoftwareLauncher> SoftwareLauncher::prepareForGateway(const CatalogLoginData &shared,
                                                                     const FileBank &bank, std::uint32_t now) const {
    auto next = std::unique_ptr<SoftwareLauncher>(new SoftwareLauncher(_renderer, ViewSource(shared, _form->content),
        _buttons, _messages, _session, now, _cancellation, _launch, _form->operation, _retainedContent));
    next->invoke("", nullptr, ViewMenu::Event::Outside, Composition::Restore, &bank);
    next->draw();
    return next;
}

void SoftwareLauncher::reload(std::unique_ptr<SoftwareLauncher> &active, ViewSource source, std::uint32_t now) {
    auto &previous = *active;
    auto &buttons = previous._buttons;
    const auto current = buttons.getCurrentButton();
    const auto highlighted = buttons.highlighted();
    using Replacement = ButtonManager::Replacement;
    Replacement replacement(buttons, previous.registrations());
    auto next = std::unique_ptr<SoftwareLauncher>(new SoftwareLauncher(previous._renderer, std::move(source), buttons,
        previous._messages, previous._session, now, previous._cancellation, previous._launch,
        previous._form->operation, {}));
    std::optional<bool> restorePath;
    next->invoke("", nullptr, ViewMenu::Event::Outside, Composition::Restore, nullptr, &restorePath);
    const bool keepPath = restorePath.value_or(true);
    if (keepPath)
        next->_menu.restorePath(previous._menu, [&](const auto &action, const auto &row, auto event) {
            next->invoke(action, &row, event, Composition::Restore);
        });

    const bool retarget = current && previous._menu.find(*current);
    const auto replacementCurrent = retarget ? next->_menu.correspondingControl(previous._menu, *current) : nullptr;
    auto currentId = replacementCurrent ? replacementCurrent->id() : std::string{};
    const auto replacementHighlight = highlighted ? next->_menu.correspondingControl(previous._menu, *highlighted)
                                                  : nullptr;
    if (keepPath && highlighted && previous._menu.find(*highlighted) && !replacementHighlight)
        throw std::runtime_error("Cannot restore the highlighted software menu row");
    next->draw();

    next->_sounds = std::move(previous._sounds);
    active = std::move(next);
    replacement.commit(Replacement::Interaction::Retain, Replacement::Placement::PreviousLayer);
    if (retarget) buttons.retargetPointer(std::move(currentId));
    if (replacementHighlight) buttons.highlight(replacementHighlight);
}

bool SoftwareLauncher::live() const {
    const auto *state = _session.state();
    return _form && !(_cancellation && _cancellation->load()) && state && state->bootComplete &&
           _session.revision() == _revision && state->profile.registration.name == _agent;
}

void SoftwareLauncher::cancel() {
    _form.reset();
    _menu.clear();
    _sounds.clear();
    if (auto owned = _dialog.lock(); owned && _buttons.contains(owned)) _messages.close();
    _dialog.reset();
}

void SoftwareLauncher::fail(const std::exception &why) {
    _failed = true;
    _error = why.what();
    _sounds.discardStaged();
    const auto &catalogs = _form->content.catalogs();
    if (_messages.showError(catalogs.lookup(_locale, "hacker-elite:ui.action.failed.title"),
                            catalogs.lookup(_locale, "hacker-elite:ui.action.failed.body"), _now))
        _dialog = _buttons.get("msgbox_title");
}

CatalogSelection SoftwareLauncher::caption(ScriptProgram &policy, const std::string &title,
                                             const std::string &fallback) const {
    const auto &products = _session.softwareCatalogue();
    const auto product = std::ranges::find(products, title, &SoftwareProduct::title);
    const std::array<ScriptValue, 3> facts{title, product != products.end(), !fallback.empty()};
    const auto result = policy.invoke("select", facts);
    const auto *choice = std::get_if<std::string>(&result);
    if (choice) {
        if (*choice == "market" && product != products.end())
            return _form->content.lookup(softwareMarketTarget, _locale, product->name);
        if (*choice == "view" && !fallback.empty()) return _menu.text(fallback);
        if (*choice == "file") return CatalogSelection{{title, _locale, false}, {}, "hacker-elite"};
    }
    throw std::runtime_error("Unavailable software label source");
}

void SoftwareLauncher::bindInventory(std::vector<ScriptHostFunction> &host, ViewMenu::Batch &batch,
                                     const FileBank &bank, InventoryViews &views) const {
    using enum ScriptKind;
    const auto entry = [&bank](Args a) {
        return bank.at(number(a[0], 1, int(bank.entries().size())) - 1);
    };
    const auto file = [entry](Args a) -> const FileData & {
        const auto *stored = entry(a);
        if (!stored) throw std::runtime_error("Missing file");
        return stored->data;
    };
    std::vector<ScriptHostFunction> observations{
        {"file_type", {Integer}, Integer, [entry](Args a) {
            const auto *stored = entry(a);
            return std::int64_t(stored ? stored->data.type : -1);
        }},
        {"title", {Integer}, String, [file](Args a) { return file(a).title; }},
        {"version", {Integer}, Number, [file](Args a) { return double(file(a).version); }},
        {"rounded_version", {Integer}, Number, [this, file](Args a) {
            return double(displayedVersion(_canonicalVersion, file(a).version));
        }},
    };
    host.insert(host.end(), observations.begin(), observations.end());
    host.push_back({"category", {Integer}, Integer, [file](Args a) { return std::int64_t(file(a).softwareType); }});

    const auto program = [entry](Args a) -> const FileInstance & {
        const auto *stored = entry(a);
        if (!stored || stored->data.type != 2) throw std::runtime_error("Expected an installed program");
        return *stored;
    };
    const auto bind = [this, &batch, &views](const FileData &data, float version, FileId identity, Args labels) {
        if (!views.labels) views.labels = _form->content.activateView("hacker-elite:software-label-source");
        batch.item({caption(*views.labels, data.title, string(labels[0])),
                    _menu.text(string(labels[1]), {{"version", double(data.version)}}),
                    number(labels[2], 0, 1023), number(labels[3], 1, 1024), data.title, version, identity});
    };
    const auto launchIdentity = [&bank](const FileInstance &displayed, float version, const ScriptValue &candidate) -> FileId {
        const auto index = number(candidate, 0, int(bank.entries().size()));
        if (!index) return 0;
        const auto *launch = bank.at(index - 1);
        if (!launch || launch->data.type != 2 || launch->data.title != displayed.data.title || launch->data.version != version)
            throw std::runtime_error("Invalid software launch candidate");
        return launch->id;
    };
    host.push_back({"item_with_launch", {Integer, Integer, String, String, Integer, Integer}, Nil,
                    [this, program, launchIdentity, bind](Args a) -> ScriptValue {
        const auto &displayed = program(a);
        const auto version = displayedVersion(_canonicalVersion, displayed.data.version);
        bind(displayed.data, version, launchIdentity(displayed, version, a[1]), a.subspan(2));
        return {};
    }});
    host.push_back({"item", {Integer, String, String, Integer, Integer}, Nil,
                    [this, program, &bank, &views, launchIdentity, bind, observations = std::move(observations)](Args a) -> ScriptValue {
        const auto &stored = program(a);
        const auto version = displayedVersion(_canonicalVersion, stored.data.version);
        if (!views.legacyLaunch)
            views.legacyLaunch = _form->content.activateView("hacker-elite:legacy-software-launch", observations,
                                                           ScriptLimits{.hostCalls = 4096});
        const std::array<ScriptValue, 3> args{std::int64_t(bank.entries().size()), a[0], double(version)};
        const auto candidate = views.legacyLaunch->invoke("select", args);
        const auto identity = launchIdentity(stored, version, candidate);
        bind(stored.data, version, identity ? identity : stored.id, a.subspan(1));
        return {};
    }});
}

std::optional<SoftwareLauncher::NoticeKeys> SoftwareLauncher::unavailableNotice(const ViewMenu::Row &row) const {
    using enum ScriptKind;
    std::optional<NoticeKeys> notice;
    auto feedback = _form->content.activateView(_form->target, {
        {"notice", {String, String}, Nil, [&](Args args) -> ScriptValue {
            if (notice) throw std::runtime_error("Repeated software launch notice");
            notice = NoticeKeys{string(args[0]), string(args[1])};
            return {};
        }},
    });
    const std::array<ScriptValue, 3> args{std::string("unavailable"), row.tag, row.value};
    (void)std::get<std::monostate>(feedback->invoke("launch_feedback", args));
    return notice;
}

void SoftwareLauncher::launch(const ViewMenu::Row &row, std::optional<NoticeKeys> notice, std::vector<PlaySound> cues) {
    const Selection selection{boundProgram(row), std::move(cues)};
    if (_launch && _launch(selection)) return;
    if (!notice) notice = unavailableNotice(row);
    if (!notice) return;

    const auto title = _menu.text(notice->title);
    const auto body = _menu.text(notice->body, {{"program", row.label.text}, {"version", row.value}});
    if (!_messages.showError(title, body, _now)) throw std::runtime_error("Software notice could not publish");
    _dialog = _buttons.get("msgbox_title");
}

void SoftwareLauncher::invoke(const std::string &action, const ViewMenu::Row *row, ViewMenu::Event event,
                              Composition composition, const FileBank *initialBank, std::optional<bool> *restorePath) {
    using enum ScriptKind;
    if (!_menu.registered()) throw std::runtime_error("Software registrations changed");
    _session.state()->validate(_form->content);
    const bool initial = action.empty();
    const auto &bank = initialBank ? *initialBank : _session.state()->gateway.files;
    const bool restoring = composition == Composition::Restore;
    ViewMenu::Batch batch(_menu, _now, restoring);
    InventoryViews views;
    auto host = batch.bindings();
    bindInventory(host, batch, bank, views);
    if (restorePath)
        host.push_back({"restore_path", {Boolean}, Nil, [restorePath](Args args) -> ScriptValue {
            if (restorePath->has_value()) throw std::runtime_error("Duplicate software menu restore choice");
            *restorePath = std::get<bool>(args[0]);
            return {};
        }});
    bool launchRequested = false;
    std::optional<NoticeKeys> legacyNotice;
    std::vector<PlaySound> cues;
    host.push_back({"play", {String, Integer}, Nil, [&](Args a) -> ScriptValue {
        if (cues.size() >= maxSoundCommandsPerInvocation) throw std::runtime_error("Too many menu sounds");
        cues.push_back({ViewAudio::sample(a[0]), number(a[1], 0, 100) / 100.f});
        return {};
    }});
    host.push_back({"row_installed", {}, Boolean, [this, row](Args) -> ScriptValue {
        return row && row->suffix && _session.hasInstalledSoftware(boundProgram(*row));
    }});
    const auto requestLaunch = [&] {
        if (launchRequested || restoring || event != ViewMenu::Event::Release || !row || !row->suffix)
            throw std::runtime_error("Launch requires a released program row");
        launchRequested = true;
    };
    host.push_back({"request_launch", {}, Nil, [&](Args) -> ScriptValue {
        requestLaunch();
        return {};
    }});
    host.push_back({"launch", {String, String}, Nil, [&](Args a) -> ScriptValue {
        requestLaunch();
        legacyNotice = NoticeKeys{string(a[0]), string(a[1])};
        return {};
    }});

    std::vector<ScriptValue> args{_form->page, std::int64_t(bank.entries().size())};
    if (!initial) {
        const auto bounds = row ? row->control->bounds : SDL_Rect{};
        args.insert(args.end(), {action, row ? row->id : "", std::int64_t(bounds.x), std::int64_t(bounds.y),
                                 std::int64_t(bounds.w), row ? row->tag : "", row ? row->value : 0.0,
                                 row && (restoring || _buttons.getCurrentButton() == row->control)});
    }
    ScriptLimits limits;
    limits.hostCalls = 4096;
    limits.instructions = 250000;
    const auto result = _form->content.invokeView(_form->target, initial ? "compose" : "handle", args,
                                                  std::move(host), limits);
    const bool closing = result == "close";
    if ((result != "menu" && !closing) || (closing && (initial || restoring)) || (launchRequested && !closing))
        throw std::runtime_error("Invalid software menu result");
    if (!live()) throw std::runtime_error("Software menu cancelled");
    if (!launchRequested && !restoring) {
        for (auto &cue : cues) _sounds.stage(std::move(cue));
        _sounds.preparePublication();
    }
    batch.publish(initial, closing, row, event);
    if (launchRequested) launch(*row, std::move(legacyNotice), std::move(cues));
    if (closing) _menu.clear();
    _sounds.publish();
}

void SoftwareLauncher::dispatch(const std::string &action, Button &button, ViewMenu::Event event) {
    if (!live() || _failed || (event != ViewMenu::Event::Timer && _messages.visible())) return;
    const auto *row = _menu.find(button);
    if (!row || !_buttons.contains(row->control)) return;
    const auto control = row->control;
    try {
        invoke(action, row, event);
        if (event == ViewMenu::Event::Hover && live() && _buttons.contains(control)) _buttons.hover(control, _now);
    } catch (const std::exception &why) {
        fail(why);
    }
}

void SoftwareLauncher::event(const SDL_Event &source, std::uint32_t now) {
    _now = now;
    if (!visible() || _failed || _messages.visible() || source.type != SDL_EVENT_MOUSE_BUTTON_UP ||
        source.button.button != SDL_BUTTON_LEFT ||
        source.button.windowID != SDL_GetWindowID(SDL_GetRenderWindow(&_renderer))) return;
    const auto point = Engine::windowToCanvas(_renderer, {source.button.x, source.button.y});
    if (point.x >= 0 && point.y >= 0 && point.x < 1024 && point.y < 768 &&
        _buttons.findAt({int(point.x), int(point.y)})) return;
    try {
        invoke("outside", nullptr, ViewMenu::Event::Outside);
    } catch (const std::exception &why) {
        fail(why);
    }
}

void SoftwareLauncher::update(std::uint32_t now) {
    _now = now;
    if (!live()) return cancel();
    if (_failed) return;
    try {
        if (!_menu.registered()) throw std::runtime_error("Software registrations changed");
        _menu.update(now, _session.state()->speed != 0);
    } catch (const std::exception &why) {
        fail(why);
    }
}

void SoftwareLauncher::draw() {
    if (live() && _menu.registered()) _menu.draw();
}

std::vector<SoundCommand> SoftwareLauncher::takeSoundCommands() {
    auto result = _sounds.take();
    return live() ? std::move(result) : std::vector<SoundCommand>{};
}
} // namespace HackerElite
