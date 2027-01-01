// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/caption_cues.h"
#include "app/view_arguments.h"
#include "app/view_list.h"
#include "i18n/utf8.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <limits>

namespace HackerElite {
namespace {
bool soundPath(const std::string &path) {
    return path.size() <= 128 && path.starts_with("sounds/") && path.ends_with(".wav") &&
           path.find('.') == path.size() - 4 && path.find("//") == path.npos && !path.ends_with("/.wav") &&
           path.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789/_-.") == path.npos;
}

double cueDeadline(ScriptProgram &timing, double now, int delay) {
    const std::array<ScriptValue, 2> args{now, std::int64_t(delay)};
    const auto result = timing.invoke("cue_deadline", args);
    const auto *integer = std::get_if<std::int64_t>(&result);
    const double due = integer ? double(*integer) : std::get<double>(result);
    if (delay == 0 ? due != -1 : !std::isfinite(due) || due < 0)
        throw std::runtime_error("Invalid caption cue deadline");
    return due;
}
} // namespace

CaptionCues::CaptionCues(Clock clock) : _clock(std::move(clock)) {
    if (!_clock)
        _clock = [] { return double(SDL_GetTicksNS()) / 1000000.0; };
}

CaptionCues::Sequence CaptionCues::prepare(ViewList &view, std::size_t region, const ViewSource &source,
                                          std::string_view target, std::string_view state,
                                          std::span<const ScriptValue> args, const std::optional<PhasePolicy> &phasePolicy) {
    using namespace ViewArguments;
    using enum ScriptKind;
    Sequence sequence;
    sequence._view = &view;
    const std::string catalogNamespace(target.substr(0, target.find(':')));
    std::string textProvider = catalogNamespace;
    const auto captionText = [&](std::span<const ScriptValue> values) -> ScriptValue {
        auto entry = source.content.viewText(target, source.locale, string(values[0]));
        if (entry.provider != catalogNamespace) textProvider = std::move(entry.provider);
        return std::move(entry.message.text);
    };
    const auto cue = [&](std::span<const ScriptValue> values) -> ScriptValue {
        const auto &tag = string(values[0]);
        const auto &text = string(values[1]);
        const auto &sound = string(values[2]);
        const int delay = number(values[3], 0, 60000);
        const auto &steps = sequence._steps;
        if (tag.empty() || tag.size() > 128 || tag.find('\0') != tag.npos ||
            steps.size() >= maxSoundCommandsPerInvocation ||
            (steps.empty() ? delay == 0 || !sound.empty() : steps.back().delay == 0))
            throw std::runtime_error("Invalid caption cue sequence");
        if (text.size() > 65536 || text.find('\0') != text.npos || !validUtf8(text))
            throw std::runtime_error("Invalid cue caption");
        if (!sound.empty() && !soundPath(sound))
            throw std::runtime_error("Invalid caption cue sound");

        const CatalogSelection value{{text, source.locale, false}, catalogNamespace, textProvider};
        auto caption = view.prepareCaption(region, value, RemoteTextStyle::LocalText);
        std::optional<PlaySound> cueSound;
        if (!sound.empty()) cueSound.emplace(sound, 1);
        sequence._steps.push_back({std::move(caption), tag, {}, std::move(cueSound), delay});
        return {};
    };
    if (source.content.invokeView(target, "handle", args,
                                  {{"caption_text", {String}, String, captionText},
                                   {"caption_cue", {String, String, String, Integer}, Nil, cue}}) != state ||
        sequence._steps.empty() || sequence._steps.back().delay != 0)
        throw std::runtime_error("Incomplete caption cue sequence");
    if (phasePolicy) {
        auto policy = source.content.activateView(phasePolicy->target);
        std::string previous;
        for (auto &step : sequence._steps) {
            std::vector<ScriptValue> facts{previous, step.tag, step.sound.has_value(), std::int64_t(step.delay)};
            facts.insert(facts.end(), phasePolicy->facts.begin(), phasePolicy->facts.end());
            const auto result = policy->invoke("select", facts);
            const auto &observation = string(result);
            if (std::ranges::find(phasePolicy->observations, observation) == phasePolicy->observations.end())
                throw std::runtime_error("Invalid caption cue observation");
            step.observation = observation;
            previous = step.tag;
        }
    }
    sequence._timing = source.content.activateView(target);
    static const std::array<std::string, 2> exports{"next_cue", "cue_deadline"};
    sequence._timing->requireExports(exports);
    return sequence;
}

void CaptionCues::install(Sequence candidate) {
    if (!candidate._timing || candidate._steps.empty())
        throw std::logic_error("Caption cues require a prepared sequence");
    const bool replacing = !_sequence._steps.empty();
    if (replacing && !std::ranges::equal(candidate._steps, _sequence._steps, [](const Step &a, const Step &b) {
            return a.tag == b.tag && a.delay == b.delay;
        }))
        throw std::runtime_error("Changed caption timing requires a new sequence");

    candidate._view->publishCaption(std::move(candidate._steps[_position].caption));
    if (replacing)
        candidate._view->draw();
    else
        _deadline = cueDeadline(*candidate._timing, _clock(), candidate._steps.front().delay);
    _sequence = std::move(candidate);
}

void CaptionCues::update() {
    if (!_sequence._timing || _deadline < 0) return;
    const auto now = _clock();
    if (now < _deadline) return;

    try {
        const std::array<ScriptValue, 3> args{std::int64_t(_position + 1), _deadline, now};
        const auto choice = _sequence._timing->invoke("next_cue", args);
        if (std::holds_alternative<std::monostate>(choice)) return;
        const auto cursor = ViewArguments::number(choice, 1, int(_sequence._steps.size()));
        if (std::size_t(cursor) != _position + 2)
            throw std::runtime_error("Expected the next caption cue");

        auto &step = _sequence._steps[cursor - 1];
        auto sound = step.sound;
        if (sound) {
            if (_sounds.size() >= maxPendingSoundCommands)
                throw std::runtime_error("Caption cue sound queue is full");
            _sounds.reserve(_sounds.size() + 1);
        }
        const auto deadline = cueDeadline(*_sequence._timing, step.delay == 0 ? now : _clock(), step.delay);
        if (sound) _sounds.emplace_back(std::move(*sound));
        _sequence._view->publishCaption(std::move(step.caption));
        _deadline = deadline;
        _position = cursor - 1;
        _redraw = true;
    } catch (...) {
        _sequence._timing.reset();
        _redraw = true;
        throw;
    }
}

std::string_view CaptionCues::tag() const {
    return _sequence._steps.empty() ? std::string_view{} : _sequence._steps[_position].tag;
}

std::string_view CaptionCues::observation() const {
    return _sequence._steps.empty() ? std::string_view{} : _sequence._steps[_position].observation;
}

std::optional<int> CaptionCues::nextWakeDelay() const {
    if (!_sequence._timing || _deadline < 0) return {};
    const auto delay = std::ceil(_deadline - _clock());
    return static_cast<int>(std::clamp(delay, 1.0, double(std::numeric_limits<int>::max())));
}
} // namespace HackerElite
