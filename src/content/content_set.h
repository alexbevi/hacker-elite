// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "content/catalog_set.h"
#include "scripts/program.h"
#include <utility>

namespace HackerElite {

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
                     const ScriptSnapshot &source, std::vector<ScriptHostFunction> host, ScriptCancellation cancellation);
    std::string _provider, _label;
    std::map<std::string, BehaviorExport, std::less<>> _exports;
    std::unique_ptr<ScriptProgram> _program;
};

class ContentSet {
public:
    // Discovery/resolution only. Activation is explicit and never falls back to another provider.
    static ContentSet load(const std::vector<std::filesystem::path> &directories, const IcuData *data = nullptr);
    const CatalogSet &catalogs() const { return _catalogs; }
    // Qualified target -> qualified selected provider; borrowed until selection destruction/replacement.
    const std::map<std::string, std::string, std::less<>> &providers() const { return _providers; }
    const std::string &canonical() const { return _canonical; }
    const std::string &sha256() const { return _sha256; }
    // A failed activation publishes no instance. Initialize a replacement before changing a live owner.
    std::unique_ptr<BehaviorInstance> activate(std::string_view target, std::vector<ScriptHostFunction> host = {},
                                             ScriptCancellation cancellation = {}) const;

private:
    explicit ContentSet(CatalogSet catalogs) : _catalogs(std::move(catalogs)) {}
    CatalogSet _catalogs;
    std::map<std::string, std::string, std::less<>> _providers;
    std::string _canonical, _sha256;
};

} // namespace HackerElite
