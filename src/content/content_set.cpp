// SPDX-License-Identifier: GPL-3.0-or-later

#include "content/content_set.h"
#include "content/sha256.h"
#include "debug/log.h"
#include "engine/view.h"

#include <algorithm>
#include <nlohmann/json.hpp>
#include <stdexcept>

namespace HackerElite {
namespace {
[[noreturn]] void fail(const std::string &message) {
    throw std::runtime_error("Gameplay selection: " + message);
}

bool compatible(const BehaviorDeclaration &target, const BehaviorDeclaration &provider) {
    if (provider.oneShot && !target.oneShot) return false;
    if (provider.requiresCapture && !target.requiresCapture) return false;
    if (!provider.eventEffect.empty() && provider.eventEffect != target.eventEffect) return false;
    for (const auto &[name, operation] : provider.exports) {
        (void)operation;
        if (!target.exports.contains(name)) return false;
    }
    for (const auto &[name, operation] : target.exports) {
        const auto found = provider.exports.find(name);
        if (found == provider.exports.end()) {
            if (operation.optional) continue;
            return false;
        }
        if (found->second.arguments != operation.arguments || found->second.result != operation.result)
            return false;
    }
    return true;
}
}

ContentSet ContentSet::load(const std::vector<std::filesystem::path> &directories, const PackLoadContract &contract,
                            const IcuData *data) {
    ContentSet result(CatalogSet::load(directories, contract, data));
    std::map<std::string, const BehaviorDeclaration *, std::less<>> declarations;
    for (const auto &id : result._catalogs.order()) {
        const auto &pack = result._catalogs._packs.at(id);
        for (const auto &[name, module] : pack._viewModules)
            result._viewChunks.emplace(id + ":" + module.script, ScriptProgram::newSelectedChunk());
        for (const auto &[name, view] : pack._views) {
            const auto provider = id + ":" + name;
            result._views.emplace(provider, provider);
            if (view.desktopForm) result._desktopForms.emplace(provider, view.desktopSnapshot);
            result._viewChunks.emplace(id + ":" + view.file.script, ScriptProgram::newSelectedChunk());
            if (view.replaces.empty()) continue;

            const auto target = result._views.find(view.replaces);
            if (target == result._views.end())
                throw std::runtime_error("Unknown view '" + view.replaces + "' for provider '" + provider + "'");
            if (target->second != view.replaces)
                throw std::runtime_error("Competing view providers '" + target->second + "' and '" + provider + "'");
            const auto colon = view.replaces.find(':');
            const auto &owner = result._catalogs._packs.at(view.replaces.substr(0, colon));
            if (!owner._views.at(view.replaces.substr(colon + 1)).replaces.empty())
                throw std::runtime_error("View replacement chain through '" + view.replaces + "'");
            target->second = provider;
        }
    }
    auto packs = nlohmann::json::object();
    for (const auto &[id, pack] : result._catalogs._packs) {
        if (!pack.gameplay()) continue;
        const auto &gameplay = *pack.gameplay();
        auto dependencies = nlohmann::json::array();
        for (const auto &[dependency, release] : pack._dependencies) {
            (void)release;
            if (result._catalogs._packs.at(dependency).gameplay()) dependencies.push_back(dependency);
        }
        packs[id] = {{"sha256", gameplay.sha256}, {"dependencies", std::move(dependencies)}};
        for (const auto &[name, behavior] : gameplay.registeredBehaviors)
            result._registeredBehaviors.emplace(id + ":" + name, id + ":" + behavior);
        for (const auto &[name, declaration] : gameplay.behaviors) {
            const auto qualified = id + ":" + name;
            declarations.emplace(qualified, &declaration);
            result._providers.emplace(qualified, qualified);
        }
    }
    std::map<std::string, std::string, std::less<>> replacements;
    for (const auto &[id, pack] : result._catalogs._packs) {
        if (!pack.gameplay()) continue;
        for (const auto &[target, local] : pack.gameplay()->replacements) {
            const auto provider = id + ":" + local;
            if (!declarations.contains(target)) fail("provider '" + provider + "' targets unknown behavior '" + target + "'");
            if (!compatible(*declarations.at(target), *declarations.at(provider)))
                fail("provider '" + provider + "' has an incompatible public contract for '" + target + "'");
            const auto [other, inserted] = replacements.emplace(target, provider);
            if (!inserted) fail("competing providers '" + other->second + "' and '" + provider + "' for '" + target + "'");
        }
    }
    for (const auto &[target, provider] : replacements) {
        if (replacements.contains(provider)) fail("replacement chain '" + target + "' -> '" + provider + "' -> '" + replacements.at(provider) + "'");
        result._providers.at(target) = provider;
        HE_DEBUG(2, Debug::Component::Content, "Replacement target=%s provider=%s", target.c_str(), provider.c_str());
    }
    std::map<std::pair<std::string, std::size_t>, Chunk> moduleChunks;
    for (const auto &[target, provider] : result._providers) {
        (void)target;
        if (result._chunks.contains(provider)) continue;
        const auto &declaration = *declarations.at(provider);
        BehaviorChunks chunks{ScriptProgram::newSelectedChunk(), {}};
        chunks.modules.reserve(declaration.moduleOrder.size());
        const auto pack = provider.substr(0, provider.find(':'));
        for (const auto &name : declaration.moduleOrder) {
            auto &chunk = moduleChunks[{pack + ":" + name, declaration.limits.heapBytes}];
            if (!chunk) chunk = ScriptProgram::newSelectedChunk();
            chunks.modules.push_back(chunk);
        }
        result._chunks.emplace(provider, std::move(chunks));
    }
    const nlohmann::json record{{"kind", contract.selectionRecordKind}, {"runtime_contract", contract.runtimeContract},
                               {"packs", std::move(packs)}, {"providers", result._providers}};
    result._canonical = record.dump();
    result._sha256 = ContentDetail::sha256(result._canonical);
    HE_DEBUG(1, Debug::Component::Content, "Gameplay selection ready targets=%zu replacements=%zu",
             result._providers.size(), replacements.size());
    HE_DEBUG(3, Debug::Component::Content, "Gameplay identity runtime=%.*s sha256=%s",
             static_cast<int>(contract.runtimeContract.size()), contract.runtimeContract.data(), result._sha256.c_str());
    return result;
}

const std::string &ContentSet::viewProvider(std::string_view target) const {
    const auto found = _views.find(target);
    if (found == _views.end()) throw std::runtime_error("Unknown view '" + std::string(target) + "'");
    return found->second;
}

bool ContentSet::canReferenceView(std::string_view from, std::string_view target) const {
    if (!_views.contains(target)) return false;
    const auto &provider = viewProvider(from);
    const auto &owner = _catalogs._packs.at(provider.substr(0, provider.find(':')));
    const std::string pack(target.substr(0, target.find(':')));
    return pack == owner.identity().id || owner._dependencies.contains(pack);
}

bool ContentSet::canReferenceDesktopForm(std::string_view from, std::string_view target) const {
    return desktopForm(target) && canReferenceView(from, target);
}

std::unique_ptr<ScriptProgram> ContentSet::activateView(std::string_view target, std::vector<ScriptHostFunction> host,
                                                        ScriptLimits limits) const {
    const auto &provider = viewProvider(target);
    const auto colon = provider.find(':');
    const auto &pack = _catalogs._packs.at(provider.substr(0, colon));
    const auto &view = pack._views.at(provider.substr(colon + 1));
    const auto chunk = [&](const auto &file) { return _viewChunks.at(pack.identity().id + ":" + file.script).get(); };
    std::vector<ScriptProgram::Module> modules;
    modules.reserve(view.moduleOrder.size());
    for (const auto &id : view.moduleOrder) {
        const auto &file = pack._viewModules.at(id);
        modules.push_back({id, file.script, file.source, file.imports, *chunk(file)});
    }
    return std::unique_ptr<ScriptProgram>(new ScriptProgram(view.file.source, view.file.script, std::move(host),
        limits, {}, {std::string(target), provider}, chunk(view.file), modules, view.file.imports));
}

std::string ContentSet::invokeView(std::string_view target, std::string_view entry,
                                   std::span<const ScriptValue> arguments, std::vector<ScriptHostFunction> host, ScriptLimits limits) const {
    try {
        if (entry == "compose") limits.hostCalls = std::max(limits.hostCalls, 768u);
        auto program = activateView(target, std::move(host), limits);
        auto result = Engine::invokeView(*program, entry, arguments);
        if (auto value = std::get_if<std::string>(&result)) return std::move(*value);
        throw std::runtime_error("Expected one string result");
    } catch (const std::exception &error) {
        const auto &provider = viewProvider(target);
        const auto colon = provider.find(':');
        const auto &pack = _catalogs._packs.at(provider.substr(0, colon));
        const auto &view = pack._views.at(provider.substr(colon + 1));
        throw std::runtime_error("View '" + std::string(target) + "', provider '" + provider + "', " +
                                 view.file.script + " " + std::string(entry) + ": " + error.what());
    }
}

CatalogSelection ContentSet::viewText(std::string_view target, std::string_view locale, std::string_view key,
                                      const MessageArguments &arguments) const {
    const auto &provider = viewProvider(target);
    const auto &pack = _catalogs._packs.at(provider.substr(0, provider.find(':')));
    const auto colon = key.find(':');
    const std::string owner(key.substr(0, colon));
    if (colon == key.npos || (owner != pack.identity().id && !pack._dependencies.contains(owner)))
        throw std::runtime_error("View '" + provider + "' cannot read undeclared catalog namespace '" + owner + "'");
    return arguments.empty() ? _catalogs.lookup(locale, key) : _catalogs.format(locale, key, arguments);
}

std::unique_ptr<BehaviorInstance> ContentSet::activateBehavior(std::string_view target, std::string_view provider,
    const BehaviorDeclaration &declaration, const ScriptSnapshot &source, const ScriptModules &modules,
    const BehaviorChunks &chunks, std::vector<ScriptHostFunction> host, ScriptCancellation cancellation) {
    std::vector<ScriptProgram::Module> dependencies;
    dependencies.reserve(declaration.moduleOrder.size());
    for (const auto &name : declaration.moduleOrder) {
        const auto &file = modules.at(name);
        dependencies.push_back({name, file.script, file.source, file.imports, *chunks.modules.at(dependencies.size())});
    }
    return std::unique_ptr<BehaviorInstance>(new BehaviorInstance(std::string(target), std::string(provider), declaration,
        source, *chunks.root, dependencies, std::move(host), std::move(cancellation)));
}

std::unique_ptr<BehaviorInstance> ContentSet::activate(std::string_view target, std::vector<ScriptHostFunction> host,
                                                    ScriptCancellation cancellation) const {
    const auto selected = behavior(target);
    const auto &pack = *providerPack(target).gameplay();
    return activateBehavior(target, selected.provider, selected.declaration, pack.scripts.at(selected.declaration.script),
                            pack.modules, _chunks.at(selected.provider), std::move(host), std::move(cancellation));
}

ContentSet::BehaviorActivator ContentSet::retainBehavior(std::string_view target) const {
    const auto selected = behavior(target);
    const auto &pack = *providerPack(target).gameplay();
    ScriptModules modules;
    for (const auto &name : selected.declaration.moduleOrder)
        modules.emplace(name, pack.modules.at(name));
    return [target = std::string(target), provider = selected.provider, declaration = selected.declaration,
            source = pack.scripts.at(selected.declaration.script), modules = std::move(modules),
            chunks = _chunks.at(selected.provider)]
           (std::vector<ScriptHostFunction> host, ScriptCancellation cancellation) {
        return activateBehavior(target, provider, declaration, source, modules, chunks,
                                std::move(host), std::move(cancellation));
    };
}

const ContentPack &ContentSet::providerPack(std::string_view target) const {
    const auto found = _providers.find(target);
    if (found == _providers.end()) fail("unknown behavior '" + std::string(target) + "'");
    const auto &provider = found->second;
    const auto colon = provider.find(':');
    return _catalogs._packs.at(provider.substr(0, colon));
}

ResolvedBehavior ContentSet::behavior(std::string_view target) const {
    const auto &pack = *providerPack(target).gameplay();
    const auto &provider = _providers.find(target)->second;
    return {provider, pack.behaviors.at(provider.substr(provider.find(':') + 1)), pack.requirements};
}

const BehaviorDeclaration &ContentSet::eventDeclaration(std::string_view target) const {
    const auto colon = target.find(':');
    const auto owner = _catalogs._packs.find(target.substr(0, colon));
    if (owner == _catalogs._packs.end() || !owner->second.gameplay())
        fail("unknown event owner for '" + std::string(target) + "'");
    const auto &behaviors = owner->second.gameplay()->behaviors;
    const auto event = behaviors.find(target.substr(colon + 1));
    if (event == behaviors.end()) fail("unknown event '" + std::string(target) + "'");
    return event->second;
}

bool ContentSet::oneShotEvent(std::string_view target) const {
    return eventDeclaration(target).oneShot;
}

bool ContentSet::eventRequiresCapture(std::string_view target) const {
    return eventDeclaration(target).requiresCapture;
}

std::string_view ContentSet::eventEffect(std::string_view target) const {
    return eventDeclaration(target).eventEffect;
}

void ContentSet::authorizeCatalog(std::string_view target, std::string_view qualifiedId) const {
    const auto &pack = providerPack(target);
    const auto colon = qualifiedId.find(':');
    const std::string owner(qualifiedId.substr(0, colon));
    if (colon == qualifiedId.npos || (owner != pack.identity().id && !pack._dependencies.contains(owner)))
        fail("provider '" + behavior(target).provider + "' cannot read undeclared catalog namespace '" + owner + "'");
}

CatalogSelection ContentSet::lookup(std::string_view target, std::string_view locale, std::string_view qualifiedId) const {
    authorizeCatalog(target, qualifiedId);
    return _catalogs.lookup(locale, qualifiedId);
}
CatalogSelection ContentSet::format(std::string_view target, std::string_view locale, std::string_view qualifiedId,
                                    const MessageArguments &arguments) const {
    authorizeCatalog(target, qualifiedId);
    return _catalogs.format(locale, qualifiedId, arguments);
}

std::string ContentSet::lookupOwnerDefaultText(std::string_view target, std::string_view qualifiedId) const {
    authorizeCatalog(target, qualifiedId);
    return _catalogs.lookupOwnerDefaultText(qualifiedId);
}

BehaviorInstance::BehaviorInstance(std::string target, std::string provider, const BehaviorDeclaration &declaration,
                                   const ScriptSnapshot &source, ScriptProgram::SelectedChunk &chunk,
                                   std::span<const ScriptProgram::Module> modules,
                                   std::vector<ScriptHostFunction> host, ScriptCancellation cancellation)
    : _provider(std::move(provider)), _label("Behavior '" + target + "', provider '" + _provider + "', script '" + declaration.script + "'"),
      _exports(declaration.exports) {
    try {
        _program.reset(new ScriptProgram(source.source, declaration.script, std::move(host), declaration.limits,
                                         std::move(cancellation), ScriptLogIdentity{target, _provider}, &chunk,
                                         modules, declaration.imports));
        std::vector<std::string> names;
        for (const auto &[name, operation] : _exports) { (void)name; names.push_back(operation.function); }
        _program->requireExports(names);
    } catch (const ScriptError &error) {
        throw ScriptError(error.reason, _label + " activation: " + error.what());
    } catch (const std::exception &error) { throw std::runtime_error(_label + " activation: " + error.what()); }
}

ScriptValue BehaviorInstance::invoke(std::string_view operation, std::span<const ScriptValue> arguments, ScriptCancellation cancellation) {
    const auto found = _exports.find(operation);
    const auto label = _label + ", operation '" + std::string(operation) + "'";
    if (found == _exports.end()) throw std::invalid_argument(label + ": undeclared operation");
    const auto &contract = found->second;
    if (arguments.size() != contract.arguments.size()) throw std::invalid_argument(label + ": wrong argument count");
    for (std::size_t i = 0; i < arguments.size(); ++i)
        if (arguments[i].index() != static_cast<std::size_t>(contract.arguments[i])) throw std::invalid_argument(label + ": wrong argument kind (no implicit coercion)");
    try {
        auto result = _program->invoke(contract.function, arguments, std::move(cancellation));
        if (result.index() != static_cast<std::size_t>(contract.result)) {
            _program->cancel();
            throw std::runtime_error("wrong result kind (no implicit coercion)");
        }
        return result;
    } catch (const ScriptError &error) {
        throw ScriptError(error.reason, label + ": " + error.what());
    } catch (const std::exception &error) { throw std::runtime_error(label + ": " + error.what()); }
}

void BehaviorInstance::cancel() { _program->cancel(); }

} // namespace HackerElite
