// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "content/catalog_set.h"
#include "scripts/program.h"
#include <functional>
#include <utility>

namespace HackerElite {

struct ResolvedBehavior {
    std::string provider;
    // Borrowed until ContentSet replacement/destruction.
    const BehaviorDeclaration &declaration;
    const std::set<std::string> &requirements;
};

class BehaviorInstance {
public:
    BehaviorInstance(const BehaviorInstance &) = delete;
    BehaviorInstance &operator=(const BehaviorInstance &) = delete;
    // Thread confined; owns one VM and survives the selection/files it came from.
    ScriptValue invoke(std::string_view operation, std::span<const ScriptValue> arguments = {},
                       ScriptCancellation cancellation = {});
    void cancel();
    const std::string &provider() const { return _provider; }

private:
    friend class ContentSet;
    BehaviorInstance(std::string target, std::string provider, const BehaviorDeclaration &declaration,
                     const ScriptSnapshot &source, ScriptProgram::SelectedChunk &chunk,
                     std::span<const ScriptProgram::Module> modules, std::vector<ScriptHostFunction> host,
                     ScriptCancellation cancellation);
    std::string _provider, _label;
    std::map<std::string, BehaviorExport, std::less<>> _exports;
    std::unique_ptr<ScriptProgram> _program;
};

class ContentSet {
public:
    // Discovery/resolution only. Activation is explicit and never falls back to another provider.
    static ContentSet load(const std::vector<std::filesystem::path> &directories, const IcuData *data = nullptr);
    static ContentSet load(const std::vector<std::filesystem::path> &directories, const PackLoadContract &contract,
                           const IcuData *data = nullptr);
    const CatalogSet &catalogs() const { return _catalogs; }
    // Copies share the complete immutable selection, including catalogs. The
    // retained token lets storage reuse validation without borrowing this object.
    std::shared_ptr<const void> selectionIdentity() const { return _selectionIdentity; }
    // Qualified target -> qualified selected provider; borrowed until selection destruction/replacement.
    const std::map<std::string, std::string, std::less<>> &providers() const { return _providers; }
    const std::map<std::string, std::string, std::less<>> &views() const { return _views; }
    // Empty string for a registered form with no snapshot, nullopt for an unregistered target.
    std::optional<std::string_view> desktopForm(std::string_view target) const {
        const auto found = _desktopForms.find(target);
        if (found == _desktopForms.end()) return {};
        return found->second;
    }
    bool canReferenceView(std::string_view from, std::string_view target) const;
    bool canReferenceDesktopForm(std::string_view from, std::string_view target) const;
    std::string invokeView(std::string_view target, std::string_view entry, std::span<const ScriptValue> arguments,
                           std::vector<ScriptHostFunction> host, ScriptLimits limits = {}) const;
    std::unique_ptr<ScriptProgram> activateView(std::string_view target, std::vector<ScriptHostFunction> host = {},
                                                ScriptLimits limits = {}) const;
    CatalogSelection viewText(std::string_view target, std::string_view locale, std::string_view key,
                              const MessageArguments &arguments = {}) const;
    // Qualified registration ID -> qualified behavior target.
    const std::map<std::string, std::string, std::less<>> &registeredBehaviors() const { return _registeredBehaviors; }
    const std::string &canonical() const { return _canonical; }
    const std::string &sha256() const { return _sha256; }
    ResolvedBehavior behavior(std::string_view target) const;
    bool oneShotEvent(std::string_view target) const;
    bool eventRequiresCapture(std::string_view target) const;
    std::string_view eventEffect(std::string_view target) const;
    // Plain text in the selected provider's namespace or a direct dependency.
    CatalogSelection lookup(std::string_view target, std::string_view locale, std::string_view qualifiedId) const;
    // Plain owner text for raw compatibility fields, before translation contributions.
    std::string lookupOwnerDefaultText(std::string_view target, std::string_view qualifiedId) const;
    CatalogSelection format(std::string_view target, std::string_view locale, std::string_view qualifiedId,
                            const MessageArguments &arguments) const;
    // A failed activation publishes no instance. Initialize a replacement before changing a live owner.
    std::unique_ptr<BehaviorInstance> activate(std::string_view target, std::vector<ScriptHostFunction> host = {},
                                             ScriptCancellation cancellation = {}) const;
    using BehaviorActivator = std::function<std::unique_ptr<BehaviorInstance>(
        std::vector<ScriptHostFunction>, ScriptCancellation)>;
    // Retain the selected behavior's source closure and compile caches, independently of this selection.
    BehaviorActivator retainBehavior(std::string_view target) const;

private:
    using Chunk = std::shared_ptr<ScriptProgram::SelectedChunk>;
    struct BehaviorChunks {
        Chunk root;
        std::vector<Chunk> modules;
    };
    static std::unique_ptr<BehaviorInstance> activateBehavior(std::string_view target, std::string_view provider,
        const BehaviorDeclaration &declaration, const ScriptSnapshot &source, const ScriptModules &modules,
        const BehaviorChunks &chunks, std::vector<ScriptHostFunction> host, ScriptCancellation cancellation);
    const std::string &viewProvider(std::string_view target) const;
    const ContentPack &providerPack(std::string_view target) const;
    const BehaviorDeclaration &eventDeclaration(std::string_view target) const;
    void authorizeCatalog(std::string_view target, std::string_view qualifiedId) const;
    explicit ContentSet(CatalogSet catalogs) : _catalogs(std::move(catalogs)) {}
    std::shared_ptr<const void> _selectionIdentity = std::make_shared<const char>(0);
    CatalogSet _catalogs;
    std::map<std::string, std::string, std::less<>> _providers, _registeredBehaviors, _views;
    std::map<std::string, std::string, std::less<>> _desktopForms;
    std::map<std::string, BehaviorChunks, std::less<>> _chunks;
    std::map<std::string, Chunk, std::less<>> _viewChunks;
    std::string _canonical, _sha256;
};

} // namespace HackerElite
