// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/view_observation.h"
#include "content/view_action.h"
#include "content/view_route.h"
#include "log_deleter_fixture.h"
#include "computer_activity_fixture.h"
#include "i18n/icu_data.h"
#include "resources/detail.h"
#include "scripts/extended_math.h"
#include <algorithm>
#include <deque>
#include <filesystem>
#include <iostream>
#include <iterator>
#include <map>
#include <optional>
#include <set>
#include <sstream>
#include <string>
#include <vector>

using namespace HackerElite;
namespace {
namespace fs = std::filesystem;

struct Case {
    std::string name, target, fixture;
};

void invoke(ScriptProgram &suite, const std::string &entry) {
    if (!std::holds_alternative<std::monostate>(suite.invoke(entry)))
        throw std::runtime_error("Lua test export " + entry + " must assert expectations and return nil");
}

std::vector<Case> discover(const std::string &source, const std::string &file) {
    std::vector<Case> cases;
    std::set<std::string> names;
    const auto add = [&](std::span<const ScriptValue> arguments) -> ScriptValue {
        Case test{std::get<std::string>(arguments[0]), std::get<std::string>(arguments[1]),
                  std::get<std::string>(arguments[2])};
        if (!scriptIdentifier(test.name) || !names.insert(test.name).second)
            throw std::runtime_error("Invalid or duplicate Lua case " + test.name);
        if (!test.fixture.empty() && !validContentPackId(test.fixture))
            throw std::runtime_error("Invalid fixture pack ID");
        cases.push_back(std::move(test));
        return {};
    };
    using enum ScriptKind;
    ScriptProgram suite(source, file, {{"test", {String, String, String}, Nil, add}});
    invoke(suite, "cases");
    if (cases.empty()) throw std::runtime_error("No Lua cases declared in " + file);
    return cases;
}

struct RuleCalls {
    using Args = std::span<const ScriptValue>;
    struct Effect {
        std::string name;
        std::vector<ScriptValue> inputs;
        ScriptValue result{};
    };
    std::deque<Effect> expected;
    std::map<std::string, std::map<std::vector<ScriptValue>, ScriptValue>> answers;

    auto expect() {
        return [this](Args args) -> ScriptValue {
            expected.push_back({std::get<std::string>(args[0]), {args.begin() + 1, args.end()}});
            return {};
        };
    }

    auto stub() {
        return [this](Args args) -> ScriptValue {
            std::vector<ScriptValue> inputs(args.begin() + 1, args.end() - 1);
            answers[std::get<std::string>(args.front())][std::move(inputs)] = args.back();
            return {};
        };
    }

    void verify() const {
        if (!expected.empty()) throw std::runtime_error("Missing rule call to " + expected.front().name);
    }

    std::vector<ScriptHostFunction> bindings() {
        using enum ScriptKind;
        std::vector<ScriptHostFunction> hosts;
        for (const auto &[name, values] : answers) {
            const auto result = static_cast<ScriptKind>(values.begin()->second.index());
            std::vector<ScriptKind> signature;
            for (const auto &input : values.begin()->first)
                signature.push_back(static_cast<ScriptKind>(input.index()));
            hosts.push_back({name, std::move(signature), result, [&values](Args args) {
                return values.at(std::vector<ScriptValue>(args.begin(), args.end()));
            }});
        }
        std::set<std::string> names;
        for (const auto &effect : expected) {
            if (!names.insert(effect.name).second) continue;
            std::vector<ScriptKind> signature;
            for (const auto &input : effect.inputs) signature.push_back(static_cast<ScriptKind>(input.index()));
            const auto result = static_cast<ScriptKind>(effect.result.index());
            hosts.push_back({effect.name, std::move(signature), result, [this, name = effect.name](Args args) -> ScriptValue {
                if (expected.empty() || expected.front().name != name || !std::ranges::equal(expected.front().inputs, args))
                    throw std::runtime_error("Unexpected rule call to " + name);
                auto value = std::move(expected.front().result);
                expected.pop_front();
                return value;
            }});
        }
        return hosts;
    }
};

void runViewCase(const ContentSet &content, const Case &test, const std::string &source, const std::string &file) {
    const auto &provider = content.views().at(test.target);
    if (!test.fixture.empty() && !provider.starts_with(test.fixture + ":"))
        throw std::runtime_error("Fixture did not replace " + test.target);

    using enum ScriptKind;
    using Args = std::span<const ScriptValue>;
    RuleCalls cues;
    std::array<std::unique_ptr<ScriptProgram>, 2> instances;
    ViewRoute route;
    ViewAction action;
    const auto callView = [&](Args args) {
        auto result = content.invokeView(test.target, std::get<std::string>(args[0]), args.subspan(1), cues.bindings());
        cues.verify();
        return result;
    };
    const auto callRetainedView = [&](std::string_view entry, Args args, std::vector<ScriptHostFunction> hosts = {}) {
        for (auto &cue : cues.bindings()) hosts.push_back(std::move(cue));
        auto program = content.activateView(test.target, std::move(hosts));
        auto result = std::get<std::string>(program->invoke(entry, args));
        cues.verify();
        return result;
    };
    const auto callExtendedView = [&](Args args) {
        ScriptExtendedMath math;
        auto bindings = cues.bindings();
        auto arithmetic = math.bindings();
        bindings.insert(bindings.end(), std::make_move_iterator(arithmetic.begin()),
                        std::make_move_iterator(arithmetic.end()));
        auto program = content.activateView(test.target, std::move(bindings));
        math.begin();
        auto result = program->invoke("handle", args);
        cues.verify();
        return result;
    };
    const auto callUpdate = [&](Args args) { return callRetainedView("update", args); };
    const auto handle = [&](Args args) {
        action = handleView(content, test.target, args);
        return action.state;
    };
    const auto handleWithBindings = [&](Args args) {
        action = handleView(content, test.target, args, cues.bindings());
        cues.verify();
        return action.state;
    };
    std::vector<ScriptHostFunction> hosts{
        {"open", {}, String, [&](Args) { return content.invokeView(test.target, "open", {}, {}); }},
        {"open_with_hosts", {}, String, [&](Args) {
            auto state = content.invokeView(test.target, "open", {}, cues.bindings());
            cues.verify();
            return state;
        }},
        {"open_with", {String}, String, [&](Args args) { return content.invokeView(test.target, "open", args, {}); }},
        {"lookup", {String}, String, [&](Args args) {
            route = lookupView(content, test.target, std::get<std::string>(args.front()));
            return route.target;
        }},
        {"collection", {}, String, [&](Args) { return route.collection; }},
        {"snapshot", {}, String, [&](Args) { return route.snapshot; }},
        {"adapter", {}, String, [&](Args) { return route.adapter; }},
        {"parent", {}, String, [&](Args) { return route.parent; }},
        {"event", {String, String, String, Integer, Integer, Boolean}, String, [&](Args args) {
            return content.invokeView(test.target, "handle", args, {});
        }},
        {"observe", {String, String}, String, [&](Args args) { return content.invokeView(test.target, "compose", args, {}); }},
        {"transition", {String, String}, String, handle},
        {"handle", {String, String, Boolean}, String, handle},
        {"handle_with_bindings", {String, String, Boolean}, String, handleWithBindings},
        {"handle_with_flags", {String, String, Boolean, Boolean, Boolean}, String, handle},
        {"handle_site_flags", {String, Boolean, Boolean, Boolean}, String, handle},
        {"handle_with_kind", {String, String, Boolean, Boolean, Boolean, String}, String, handleWithBindings},
        {"flags", {String, String, Boolean, Boolean}, String, handle},
        {"settings", {String, String, Integer, Integer, Boolean, Boolean, Boolean, Integer}, String, handle},
        {"item_action", {String, String, Boolean, String, Integer, Boolean}, String, handleWithBindings},
        {"resolve", {String, String, Boolean, String}, String, handle},
        {"select_page", {String, String, String, String}, String, handle},
        {"route", {String, String, Boolean, String, Boolean}, String, handle},
        {"context", {String, String, Boolean, String, String}, String, handle},
        {"actions", {String, String, Boolean, Boolean, Boolean}, String, handle},
        {"payment_form", {String, String, Boolean, String, String, String, String, String, String, String},
         String, handleWithBindings},
        {"expect_transfer", {String, String, String, String, Integer}, Nil, cues.expect()},
        {"payment_feedback", {String, String, String, Integer, Integer, Boolean}, String, handle},
        {"permissions", {String, String, Boolean, Boolean, Boolean, Boolean}, String, handle},
        {"input", {String, String, Boolean, Integer, Integer}, String, handle},
        {"paged_input", {String, String, Boolean, Boolean, Integer, Integer, Integer}, String, handle},
        {"list_input", {String, String, Boolean, Integer, Integer, Boolean}, String, handle},
        {"log_input", {String, String, Boolean, Integer, Integer, Boolean, String}, String, handle},
        {"browse", {String, String, Boolean, Integer, Integer, Integer, String}, String, handle},
        {"review", {String, String, Boolean, Integer, Integer, Integer, Integer, Integer, Integer, String, Boolean},
         String, handle},
        {"choice", {String, String, Boolean, Integer, Integer, Integer, Integer, Integer}, String, handleWithBindings},
        {"expect_text", {String, String}, Nil, cues.expect()},
        {"expect_call", {String}, Nil, cues.expect()},
        {"expect_integer", {String, Integer}, Nil, cues.expect()},
        {"expect_integers", {String, Integer, Integer}, Nil, cues.expect()},
        {"expect_string_two_integers", {String, String, Integer, Integer}, Nil, cues.expect()},
        {"expect_pointer_follow", {String, String, String, Integer, Integer, Boolean}, Nil, cues.expect()},
        {"expect_integer_flag", {String, Integer, Boolean}, Nil, cues.expect()},
        {"expect_string_integer", {String, String, Integer}, Nil, cues.expect()},
        {"expect_strings", {String, String, String}, Nil, cues.expect()},
        {"expect_region", {String, String, Integer, Integer, Integer, Integer, String, String}, Nil, cues.expect()},
        {"stub_text", {String, String}, Nil, cues.stub()},
        {"stub_flag", {String, String, Boolean}, Nil, cues.stub()},
        {"stub_string", {String, String, String}, Nil, cues.stub()},
        {"expect_route_style", {String, Integer, Integer, Integer, Integer, Integer}, Nil, cues.expect()},
        {"presentation_tick", {Boolean, Boolean, Boolean, Boolean}, String, callUpdate},
        {"service_tick", {}, String, callUpdate},
        {"frontend_plan", {String, String}, String, callUpdate},
        {"expect_music", {String, String, Number, Boolean}, Nil, cues.expect()},
        {"music_step", {String}, String, [&](Args args) { return callRetainedView("handle", args); }},
        {"music_request", {String, String, String, String}, Boolean, [&](Args args) {
            return content.activateView(test.target, {})->invoke("request", args);
        }},
        {"frontend_wake", {Integer, Boolean, Boolean, Boolean, Boolean, Boolean, Boolean, Integer, String, String, Integer, Integer},
         Integer, [&](Args args) {
            auto program = content.activateView(test.target, {});
            const auto request = program->invoke("wake", args);
            return std::holds_alternative<std::monostate>(request) ? ScriptValue(std::int64_t{-1}) : request;
        }},
        {"frontend_poll_wake", {}, Integer, [&](Args args) {
            return content.activateView(test.target, {})->invoke("wake", args);
        }},
        {"frontend_redraw", {String, Boolean, Boolean, Boolean, Boolean, Boolean, Boolean, String, Boolean, Boolean},
         Boolean, [&](Args args) {
            return content.activateView(test.target, {})->invoke("redraw", args);
        }},
        {"world_worker_eligible", {Integer, Boolean, Boolean, Boolean}, Boolean, [&](Args args) {
            return content.activateView(test.target)->invoke("eligible", args);
        }},
        {"map_route_animation", {Integer, Integer, Integer, Boolean, Integer}, Integer, [&](Args args) {
            return content.activateView(test.target)->invoke("advance", args);
        }},
        {"desktop_remote_first", {String}, Boolean, [&](Args args) {
            return content.activateView(test.target, {})->invoke("remote_first", args);
        }},
        {"task_window_registration", {String}, String, [&](Args args) {
            return callRetainedView("resolve", args);
        }},
        {"task_window_presenter", {String, String, Boolean, String}, String, [&](Args args) {
            return callRetainedView("select", args);
        }},
        {"task_window_presenter_binding", {String, String, String, Boolean}, Nil, [&](Args args) -> ScriptValue {
            auto result = content.activateView(test.target, cues.bindings())->invoke("resolve", args);
            cues.verify();
            return result;
        }},
        {"desktop_tutorial_pane", {String, String, String}, String, [&](Args args) {
            return callRetainedView("classify", args);
        }},
        {"desktop_cpu_request", {String, String, Boolean}, String, [&](Args args) {
            return callRetainedView("handle", args);
        }},
        {"desktop_cpu_service", {String, Boolean}, String, [&](Args args) {
            return callRetainedView("order", args);
        }},
        {"desktop_task_attachment_admit", {String, Integer}, Boolean, [&](Args args) {
            return content.activateView(test.target)->invoke("admit", args);
        }},
        {"desktop_task_attachment", {String, String, String}, String, [&](Args args) {
            return callRetainedView("attach", args);
        }},
        {"desktop_early_form_route", {String, Boolean, Boolean}, String, [&](Args args) {
            return callRetainedView("route", args);
        }},
        {"desktop_form_route", {String, Boolean, Boolean, Boolean}, String, [&](Args args) {
            return callRetainedView("route", args);
        }},
        {"desktop_local_form_route", {String, Boolean, Boolean, Boolean, String, String}, String, [&](Args args) {
            return callRetainedView("route", args);
        }},
        {"world_refresh", {Boolean, Boolean, Boolean, Boolean, Boolean, Boolean, Boolean,
                           String, Boolean, Boolean, Boolean, Boolean}, String, [&](Args args) {
            return callRetainedView("handle", args);
        }},
        {"world_update_presentation", {Boolean, Boolean, Boolean, Boolean, Boolean, Boolean}, String, [&](Args args) {
            return callRetainedView("handle", args);
        }},
        {"remote_world_refresh", {Boolean, Boolean}, String, [&](Args args) {
            return callRetainedView("handle", args);
        }},
        {"world_update_audio", {Integer, Boolean}, String, [&](Args args) {
            return callRetainedView("handle", args);
        }},
        {"voice_analyser_audio", {Integer}, String, [&](Args args) {
            return callRetainedView("handle", {}, {ViewObservation::field("voice_index", args[0])});
        }},
        {"voice_analyser_caption", {Number, String, String, Integer, Integer}, String, [&](Args args) {
            using ViewObservation::field;
            return callRetainedView("handle", {}, {
                field("task_version", args[0]), field("previous_phase", args[1]), field("phase", args[2]),
                field("work_units", args[3]), field("percentage", args[4]),
            });
        }},
        {"view_decision", {String}, String, [&](Args args) {
            auto result = content.invokeView(test.target, "handle", args, cues.bindings());
            cues.verify();
            return result;
        }},
        {"disconnect_notice", {String, Boolean}, String, [&](Args args) {
            return content.invokeView(test.target, "handle", args, {});
        }},
        {"console_update", {Integer, Boolean, Integer, Integer}, String, [&](Args args) {
            return callRetainedView("handle", args);
        }},
        {"reload_target", {Boolean, Boolean, Boolean, String}, String, [&](Args args) {
            std::vector<ScriptValue> offered(args.begin(), args.begin() + 3);
            std::istringstream candidates(std::get<std::string>(args[3]));
            for (std::string candidate; candidates >> candidate;)
                offered.emplace_back(std::move(candidate));
            return content.invokeView(test.target, "handle", offered, {});
        }},
        {"frontend_route", {String, String, String, String, Boolean, Boolean}, String, [&](Args args) { return callRetainedView("handle", args); }},
        {"decision_two_strings", {String, String}, String, [&](Args args) { return callRetainedView("handle", args); }},
        {"expect_service", {String, Boolean}, Nil, [&](Args args) -> ScriptValue {
            cues.expected.push_back({std::get<std::string>(args[0]), {}, args[1]});
            return {};
        }},
        {"dialler_launch", {String, Boolean}, String, [&](Args args) {
            return callRetainedView("handle", args);
        }},
        {"dialler_arrival", {String, Boolean}, String, [&](Args args) {
            return callRetainedView("handle", args);
        }},
        {"dialler_completion", {String, Boolean, Boolean}, String, [&](Args args) {
            return callRetainedView("handle", args);
        }},
        {"session_exit", {Boolean}, String, [&](Args args) { return callRetainedView("handle", args); }},
        {"decision_three_flags", {Boolean, Boolean, Boolean}, String, [&](Args args) {
            return callRetainedView("handle", args);
        }},
        {"opening_feedback", {String, String, String, String, String, Boolean}, String, [&](Args args) {
            return callRetainedView("handle", args);
        }},
        {"terminal_session_destination", {Boolean, Boolean}, String, [&](Args args) {
            return callRetainedView("handle", args);
        }},
        {"live_ending_destination", {String, String}, String, [&](Args args) {
            return callRetainedView("handle", args);
        }},
        {"onboarding_connection_route", {String, String, String}, String, [&](Args args) {
            return callRetainedView("handle", args);
        }},
        {"onboarding_transition", {String, Boolean, Boolean, Boolean}, String, [&](Args args) {
            return callRetainedView("handle", args);
        }},
        {"boot_decision", {String}, String, [&](Args args) { return callRetainedView("handle", args); }},
        {"boot_retry_prompt", {}, String, [&](Args args) { return callRetainedView("retry_prompt", args); }},
        {"connection_decision", {String, String}, String, [&](Args args) { return callRetainedView("handle", args); }},
        {"connection_failure", {Boolean, Boolean}, String, [&](Args args) { return callRetainedView("failure", args); }},
        {"step_route", {String, String, String, Boolean, Integer, Integer}, String, callView},
        {"expect_hover", {String, String, String, String, String, Integer, Integer, Integer, Integer, Integer, Integer}, Nil, cues.expect()},
        {"expect_marker", {String, Integer, Boolean, Integer, String, String, String, String, String, String}, Nil, cues.expect()},
        {"stub_index_integer", {String, Integer, Integer}, Nil, cues.stub()},
        {"stub_index_field_integer", {String, Integer, String, Integer}, Nil, cues.stub()},
        {"stub_index_flag", {String, Integer, Boolean}, Nil, cues.stub()},
        {"stub_index_text", {String, Integer, String}, Nil, cues.stub()},
        {"stub_index_number", {String, Integer, Number}, Nil, cues.stub()},
        {"stub_key_count", {String, String, Integer}, Nil, cues.stub()},
        {"stub_key_index_flag", {String, String, Integer, Boolean}, Nil, cues.stub()},
        {"software_launch_feedback", {String, String, Number}, Nil, [&](Args args) {
            auto result = content.activateView(test.target, cues.bindings())->invoke("launch_feedback", args);
            cues.verify();
            return result;
        }},
        {"menu_event", {String, String, Integer, String, String, Integer, Integer, Integer, String, Number, Boolean},
         String, callView},
        {"step_range", {String, String, Integer, Boolean, Integer, Integer, Integer}, String, callView},
        {"expect_surface", {String, String, String, Integer, Integer, Integer, Integer, String, Integer, String}, Nil, cues.expect()},
        {"expect_status_field", {String, String, String, Integer, Integer, Integer, Integer, Integer}, Nil, cues.expect()},
        {"expect_toolbar_text", {String, String, String, String, Integer, Integer, Integer, Integer, String, String}, Nil, cues.expect()},
        {"expect_slider", {String, String, Integer, Integer, Integer, Integer, String, String, String, Integer}, Nil, cues.expect()},
        {"expect_rect", {String, String, Integer, Integer, Integer, Integer}, Nil, cues.expect()},
        {"expect_image", {String, String, String, String, String, Integer, Integer, Integer, Integer, Integer, String, String}, Nil, cues.expect()},
        {"expect_flow_from", {String, Integer, Integer, Integer, Integer, String, String}, Nil, cues.expect()},
        {"expect_image_button", {String, String, String, String, String, Integer, Integer, Integer, Integer}, Nil, cues.expect()},
        {"expect_label", {String, String, String, Integer, Integer, Integer, Integer}, Nil, cues.expect()},
        {"expect_arrow", {String, String, String, Integer, Integer, Integer, Integer, String}, Nil, cues.expect()},
        {"expect_meter", {String, String, String, Integer, Integer, Integer, Integer, Integer, String}, Nil, cues.expect()},
        {"expect_caption", {String, String, String, Integer, Integer, Integer, Integer, Integer}, Nil, cues.expect()},
        {"expect_measured", {String, Boolean}, Nil, [&](Args args) -> ScriptValue {
            cues.expected.push_back({"measured", {args[0]}, args[1]});
            return {};
        }},
        {"expect_format", {String, String, String, String, Integer, Boolean}, Nil, cues.expect()},
        {"expect_width", {String, Integer}, Nil, [&](Args args) -> ScriptValue {
            cues.expected.push_back({"width", {args[0]}, args[1]});
            return {};
        }},
        {"expect_position", {String, String, Integer, Integer, Integer}, Nil, cues.expect()},
        {"expect_bound", {String, String, Integer}, Nil, [&](Args args) -> ScriptValue {
            cues.expected.push_back({"bound", {args[0], args[1]}, args[2]});
            return {};
        }},
        {"layout", {String, String}, String, callView},
        {"step", {String, String, Integer, Boolean}, String, callView},
        {"viewport", {String, String, Integer, Integer}, String, callView},
        {"viewport_with_kind", {String, String, Integer, Integer, String}, String, callView},
        {"step_row", {String, String, Integer, String}, String, callView},
        {"step_selection", {String, String, String, Integer, Integer, String}, String, callView},
        {"step_flags", {String, String, String, Boolean, Boolean, Boolean}, String, callView},
        {"step_conditions", {String, Boolean, Boolean, Boolean, Boolean, Boolean}, String, [&](Args args) {
            return callRetainedView(std::get<std::string>(args[0]), args.subspan(1));
        }},
        {"open_instance", {Integer}, Boolean, [&](Args args) {
            auto &instance = instances.at(static_cast<std::size_t>(std::get<std::int64_t>(args.front())));
            if (instance) throw std::logic_error("View test instance already open");
            instance = content.activateView(test.target, cues.bindings());
            return std::get<bool>(instance->invoke("open"));
        }},
        {"step_instance", {Integer, String, String}, Boolean, [&](Args args) {
            auto &instance = instances.at(static_cast<std::size_t>(std::get<std::int64_t>(args.front())));
            if (!instance) throw std::logic_error("View test instance is unavailable");
            const auto &entry = std::get<std::string>(args[1]);
            return std::get<bool>(instance->invoke(entry, entry == "compose" ? args.subspan(2) : Args{}));
        }},
        {"step_lan_progress", {String, String, String, String, Integer, Integer, Boolean, Boolean}, String, [&](Args args) {
            return callRetainedView("handle", args);
        }},
        {"step_extended_progress", {String, String, String, Integer, Integer}, String, callExtendedView},
        {"step_decypher_progress", {Boolean, Boolean, Integer, Integer}, String, callExtendedView},
        {"step_text", {String, String, String}, String, callView},
        {"public_service_form", {String, String}, String, [&](Args args) {
            return callRetainedView("handle", args);
        }},
        {"public_menu_command", {String, String, String}, String, [&](Args args) {
            return callRetainedView("handle", args);
        }},
        {"step_text_with_options", {String, String, String, String, String, String}, String, callView},
        {"step_text_choices", {String, String, String, String, String, String, String, String, String}, String, callView},
        {"step_menu_child_routes", {String, Boolean, String, String, String, String, String}, String, [&](Args args) {
            return callRetainedView("handle", args);
        }},
        {"expect_message", {String, String}, Nil, [&](Args args) -> ScriptValue {
            cues.expected.push_back({"format", {args[0]}, args[1]});
            return {};
        }},
        {"expect_bool_state", {Boolean}, Nil, [&](Args args) -> ScriptValue {
            cues.expected.push_back({"stage_state", {args[0]}, {}});
            return {};
        }},
        {"expect_command_result", {String, String, String}, Nil, [&](Args args) -> ScriptValue {
            cues.expected.push_back({"command", {args[0], args[1]}, args[2]});
            return {};
        }},
        {"expect_queue", {String, String, Integer}, Nil, [&](Args args) -> ScriptValue {
            cues.expected.push_back({"enqueue", {args.begin(), args.end()}});
            return {};
        }},
        {"dispatch", {String, String, String, Boolean}, String, [&](Args args) {
            auto host = cues.bindings();
            host.push_back(literalSearch());
            auto result = content.invokeView(test.target, "handle", args, std::move(host));
            cues.verify();
            return result;
        }},
        {"expect_cue", {String, String, String, Integer}, Nil, [&](Args args) -> ScriptValue {
            cues.expected.push_back({"caption_cue", {args.begin(), args.end()}});
            return {};
        }},
        {"schedule", {String, String, Boolean, Integer, Integer, Integer}, String, [&](Args args) {
            auto host = cues.bindings();
            host.push_back({"caption_text", {String}, String, [&](Args keys) {
                return content.viewText(test.target, "en", std::get<std::string>(keys[0])).message.text;
            }});
            auto result = content.invokeView(test.target, "handle", args, std::move(host));
            cues.verify();
            return result;
        }},
        {"command", {}, String, [&](Args) { return action.command ? action.command->name : ""; }},
        {"argument", {}, String, [&](Args) { return action.command ? action.command->argument : ""; }},
    };
    if (test.target == "hacker-elite:hardware-market") {
        hosts.push_back({"browse_transition", {String, String, String, Boolean, Integer, Integer, Integer, String}, String,
            [&](Args args) {
                action = handleView(content, test.target, args.subspan(1), {}, std::get<std::string>(args.front()));
                return action.state;
            }});
    }
    if (test.target == "hacker-elite:frontend-caret") {
        hosts.push_back({"caret_interval", {Boolean}, Integer, [&](Args args) {
            return content.activateView(test.target)->invoke("interval", args);
        }});
    }
    if (test.target == "hacker-elite:frontend-caret-phase") {
        hosts.push_back({"caret_sample", {Integer, Integer, Integer}, Integer, [&](Args args) {
            return content.activateView(test.target)->invoke("sample", args);
        }});
    }
    if (test.target == "hacker-elite:progress-panel-dispatch") {
        hosts.push_back({"progress_input_order", {String, Boolean, Boolean, String}, String, [&](Args args) {
            return callRetainedView("handle", args);
        }});
    }
    if (test.target == "hacker-elite:desktop-remote-exit") {
        hosts.push_back({"remote_exit", {String}, String, [&](Args args) {
            return callRetainedView("handle", args);
        }});
    }
    if (test.target == "hacker-elite:desktop-remote-page-input") {
        hosts.push_back({"desktop_remote_page_route", {String, String}, String, [&](Args args) {
            return callRetainedView("route", args);
        }});
    }
    if (test.target == "hacker-elite:task-window-presenter-compatibility") {
        hosts.push_back({"task_window_presenter_compatibility", {String, String}, String, [&](Args args) {
            return callRetainedView("normalize", args);
        }});
    }
    if (test.target == "hacker-elite:desktop-local-form-refresh") {
        hosts.push_back({"local_form_phase", {String, String, String}, String, [&](Args args) {
            return callRetainedView("phase", args);
        }});
    }
    if (test.target == "hacker-elite:lan-preview") {
        hosts.insert(hosts.end(), {
            {"expect_viewport", {String, Boolean, Integer, Integer, Integer}, Nil, cues.expect()},
            {"expect_node_edit", {String, Boolean, Boolean, Boolean, Integer, Integer}, Nil, cues.expect()},
            {"stub_path_index", {String, Integer, Boolean, Integer}, Nil, cues.stub()},
        });
    }
    if (test.target == "hacker-elite:quicksaves") {
        hosts.insert(hosts.end(), {
            {"stub_count", {String, Integer}, Nil, cues.stub()},
            {"expect_three_strings", {String, String, String, String}, Nil, cues.expect()},
            {"expect_string_string_integer", {String, String, String, Integer}, Nil, cues.expect()},
        });
    }
    if (test.target == "hacker-elite:password-panel-legacy-rows") {
        hosts.insert(hosts.end(), {
            {"expect_text_cell", {String, Integer, Integer, Integer}, Nil, cues.expect()},
            {"layout_text_cells", {Integer, Integer, Integer, Integer, Integer, Integer, Integer, Integer}, String,
             [&](Args args) { return callRetainedView("handle", args); }},
        });
    }
    ScriptProgram suite(source, file, std::move(hosts));
    invoke(suite, test.name);
    cues.verify();
}

void runCase(const ContentSet &content, const Case &test, const std::string &source, const std::string &file) {
    const auto selected = content.behavior(test.target);
    if (!test.fixture.empty() && !selected.provider.starts_with(test.fixture + ":"))
        throw std::runtime_error("Fixture did not replace " + test.target);

    using enum ScriptKind;
    using Args = RuleCalls::Args;
    RuleCalls calls;
    const auto expect = calls.expect();
    const auto stub = calls.stub();
    std::vector<ScriptHostFunction> operations{
        {"stub_count", {String, Integer}, Nil, stub},
        {"stub_number", {String, Number}, Nil, stub},
        {"stub_boolean", {String, Boolean}, Nil, stub},
        {"stub_text", {String, String}, Nil, stub},
        {"expect_recording_file", {String, String, Integer, Integer, Integer, Integer, Number, Integer}, Nil, expect},
        {"expect_call", {String}, Nil, expect},
        {"expect_string_text", {String, String, String}, Nil, [&](Args args) -> ScriptValue {
            calls.expected.push_back({std::get<std::string>(args[0]), {args[1]}, args[2]});
            return {};
        }},
        {"expect_string_count", {String, String, Integer}, Nil, [&](Args args) -> ScriptValue {
            calls.expected.push_back({std::get<std::string>(args[0]), {args[1]}, args[2]});
            return {};
        }},
        {"expect_strings_count", {String, String, String, Integer}, Nil, [&](Args args) -> ScriptValue {
            calls.expected.push_back({std::get<std::string>(args[0]), {args[1], args[2]}, args[3]});
            return {};
        }},
        {"expect_text_result", {String, String}, Nil, [&](Args args) -> ScriptValue {
            calls.expected.push_back({std::get<std::string>(args[0]), {}, args[1]});
            return {};
        }},
        {"expect_strings_flag_result", {String, String, String, Boolean}, Nil, [&](Args args) -> ScriptValue {
            calls.expected.push_back({std::get<std::string>(args[0]), {args[1], args[2]}, args[3]});
            return {};
        }},
        {"expect_string_flag_result", {String, String, Boolean}, Nil, [&](Args args) -> ScriptValue {
            calls.expected.push_back({std::get<std::string>(args[0]), {args[1]}, args[2]});
            return {};
        }},
        {"expect_boolean_result", {String, Boolean}, Nil, [&](Args args) -> ScriptValue {
            calls.expected.push_back({std::get<std::string>(args[0]), {}, args[1]});
            return {};
        }},
        {"expect_count", {String, Integer}, Nil, [&](Args args) -> ScriptValue {
            calls.expected.push_back({std::get<std::string>(args[0]), {}, args[1]});
            return {};
        }},
        {"expect_log", {String, Integer, String, String, Integer, Integer}, Nil, expect},
        {"expect_two_integers_string", {String, Integer, Integer, String}, Nil, expect},
        {"expect_person_debit", {String, String, Integer, Integer, String}, Nil, expect},
        {"expect_notice_recipe", {String, Integer, String, String, String, String, String, Integer}, Nil, expect},
        {"stub_index_integer", {String, Integer, Integer}, Nil, stub},
        {"stub_index_number", {String, Integer, Number}, Nil, stub},
        {"stub_binary_integer", {String, Integer, Integer, Integer}, Nil, stub},
        {"stub_index_string", {String, Integer, String}, Nil, stub},
        {"expect_index_key_text", {String, Integer, String, String}, Nil, [&](Args args) -> ScriptValue {
            calls.expected.push_back({std::get<std::string>(args[0]), {args[1], args[2]}, args[3]});
            return {};
        }},
        {"stub_index_flag", {String, Integer, Boolean}, Nil, stub},
        {"expect_integers", {String, Integer, Integer}, Nil, expect},
        {"expect_three_integers", {String, Integer, Integer, Integer}, Nil, expect},
        {"expect_four_integers", {String, Integer, Integer, Integer, Integer}, Nil, expect},
        {"expect_four_integers_string", {String, Integer, Integer, Integer, Integer, String}, Nil, expect},
        {"expect_index_integer", {String, Integer, Integer}, Nil, [&](Args args) -> ScriptValue {
            calls.expected.push_back({std::get<std::string>(args[0]), {args[1]}, args[2]});
            return {};
        }},
        {"expect_binary_integer", {String, Integer, Integer, Integer}, Nil, [&](Args args) -> ScriptValue {
            calls.expected.push_back({std::get<std::string>(args[0]), {args[1], args[2]}, args[3]});
            return {};
        }},
        {"expect_draw", {String, Integer, Integer}, Nil, [&](Args args) -> ScriptValue {
            calls.expected.push_back({std::get<std::string>(args[0]), {args[1]}, args[2]});
            return {};
        }},
        {"expect_integer", {String, Integer}, Nil, expect},
        {"expect_integer_string", {String, Integer, String}, Nil, expect},
        {"expect_integer_string_integer", {String, Integer, String, Integer}, Nil, expect},
        {"expect_flag", {String, Boolean}, Nil, expect},
        {"expect_flag_integer", {String, Boolean, Integer}, Nil, expect},
        {"expect_flags", {String, Boolean, Boolean}, Nil, expect},
        {"expect_three_flags", {String, Boolean, Boolean, Boolean}, Nil, expect},
        {"expect_integer_flag", {String, Integer, Boolean}, Nil, expect},
        {"expect_string_flag_integer", {String, String, Boolean, Integer}, Nil, [&](Args args) -> ScriptValue {
            calls.expected.push_back({std::get<std::string>(args[0]), {args[1], args[2]}, args[3]});
            return {};
        }},
        {"expect_string", {String, String}, Nil, expect},
        {"expect_string_flag", {String, String, Boolean}, Nil, expect},
        {"expect_strings", {String, String, String}, Nil, expect},
        {"expect_strings_flag", {String, String, String, Boolean}, Nil, expect},
        {"expect_three_strings", {String, String, String, String}, Nil, expect},
        {"expect_four_strings", {String, String, String, String, String}, Nil, expect},
        {"expect_five_strings", {String, String, String, String, String, String}, Nil, expect},
        {"expect_string_integer", {String, String, Integer}, Nil, expect},
        {"expect_string_integer_text", {String, String, Integer, String}, Nil, [&](Args args) -> ScriptValue {
            calls.expected.push_back({std::get<std::string>(args[0]), {args[1], args[2]}, args[3]});
            return {};
        }},
        {"expect_string_string_integer", {String, String, String, Integer}, Nil, expect},
        {"expect_string_two_integers", {String, String, Integer, Integer}, Nil, expect},
        {"expect_string_two_integers_flag", {String, String, Integer, Integer, Boolean}, Nil, [&](Args args) -> ScriptValue {
            calls.expected.push_back({std::get<std::string>(args[0]), {args[1], args[2], args[3]}, args[4]});
            return {};
        }},
        {"expect_string_three_integers", {String, String, Integer, Integer, Integer}, Nil, expect},
        {"expect_terms", {String, Integer, Integer, Boolean, Boolean}, Nil, expect},
        {"stub_flag", {String, String, Boolean}, Nil, stub},
        {"stub_key_index_flag", {String, String, Integer, Boolean}, Nil, stub},
        {"stub_integer", {String, String, Integer}, Nil, stub},
        {"stub_string", {String, String, String}, Nil, stub},
    };
    if (test.target == "hacker-elite:world.computer-activity") {
        operations.push_back({"computer_sweep", {String}, String, [&](Args args) -> ScriptValue {
            return ComputerActivityFixture::sweep(content, std::get<std::string>(args[0]));
        }});
    }
    if (test.target == "hacker-elite:tasks.log-deleter") {
        operations.push_back({"log_deletion", {String, String}, String, [&](Args args) {
            using namespace LogDeleterFixture;
            const auto before = bank(Json::parse(std::get<std::string>(args[0])));
            return gameplayResult(evaluate(content, before, Json::parse(std::get<std::string>(args[1]))));
        }});
    }
    std::optional<ScriptExtendedMath> math;
    std::unique_ptr<BehaviorInstance> rule;
    bool fresh = false;
    operations.push_back({"fresh_invocations", {}, Nil, [&](Args) -> ScriptValue {
        if (rule) throw std::runtime_error("Fresh invocations must be enabled before activation");
        fresh = true;
        return {};
    }});
    operations.push_back({"extended_arithmetic", {}, Nil, [&](Args) -> ScriptValue {
        if (rule || math) throw std::runtime_error("Extended arithmetic must be enabled once before activation");
        math.emplace();
        return {};
    }});
    for (const auto &[name, signature] : selected.declaration.exports) {
        operations.push_back({name, signature.arguments, signature.result, [&, name](Args args) {
            if (!rule) {
                auto hosts = calls.bindings();
                if (math) {
                    auto numeric = math->bindings();
                    hosts.insert(hosts.end(), std::make_move_iterator(numeric.begin()),
                                 std::make_move_iterator(numeric.end()));
                    hosts.push_back(math->binary32StoreBinding());
                }
                rule = content.activate(test.target, std::move(hosts));
            }
            if (math) math->begin();
            auto result = rule->invoke(name, args);
            if (math) math->end();
            calls.verify();
            if (fresh) {
                rule.reset();
                calls.answers.clear();
            }
            return result;
        }});
    }
    ScriptLimits fixtureBudget;
    fixtureBudget.hostCalls = 2048;
    ScriptProgram suite(source, file, std::move(operations), fixtureBudget);
    invoke(suite, test.name);
    calls.verify();
}

void run(const fs::path &dataFile, const fs::path &pack, const fs::path &tests, const std::string &filter) {
    const IcuData data(dataFile);
    std::map<std::string, ContentSet> selections;
    const auto root = tests / "lua";
    std::vector<fs::path> files;
    for (const auto &entry : fs::recursive_directory_iterator(root)) {
        if (entry.is_regular_file() && entry.path().filename().string().ends_with("_test.lua"))
            files.push_back(entry.path().lexically_relative(root));
    }
    std::ranges::sort(files);

    unsigned count = 0;
    for (const auto &path : files) {
        const auto file = path.generic_string();
        const auto suite = file.substr(0, file.size() - std::string_view("_test.lua").size());
        if (!filter.empty() && !filter.starts_with(suite + ".")) continue;
        const auto bytes = Detail::readFile(root / path, maxScriptSourceBytes);
        const std::string source(bytes.begin(), bytes.end());
        for (const auto &test : discover(source, file)) {
            const auto id = suite + "." + test.name;
            if (!filter.empty() && filter != id) continue;
            std::cout << "Running " << id << std::endl;

            const bool view = file.starts_with("ui/");
            const auto key = test.fixture.empty() ? "" : (view ? "view-packs/" : "rule-packs/") + test.fixture;
            if (!selections.contains(key)) {
                std::vector<fs::path> packs{pack};
                if (!key.empty()) packs.push_back(tests / "fixtures" / key);
                selections.emplace(key, ContentSet::load(packs, &data));
            }
            if (view) runViewCase(selections.at(key), test, source, file);
            else runCase(selections.at(key), test, source, file);
            ++count;
        }
    }
    if (!count) throw std::runtime_error("No Lua cases matched " + filter);
    std::cout << "Lua cases passed: " << count << '\n';
}
}

#ifdef _WIN32
int wmain(int argc, wchar_t *argv[]) {
#else
int main(int argc, char *argv[]) {
#endif
    try {
        if (argc != 4 && !(argc == 6 && fs::path(argv[4]) == "--case" && *argv[5]))
            throw std::runtime_error("Expected ICU_DATA PACK TESTS [--case NAME]");
        run(argv[1], argv[2], argv[3], argc == 6 ? fs::path(argv[5]).generic_string() : "");
        return 0;
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
