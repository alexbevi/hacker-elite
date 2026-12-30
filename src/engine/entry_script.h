// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "engine/pack.h"
#include "scripts/program.h"

namespace HackerElite::Engine {

class EntryScript {
public:
    struct Import {
        std::string name;
        Source source;
    };

    EntryScript(Source source, std::vector<Import> imports) : _source(std::move(source)) {
        _modules.reserve(imports.size());
        for (auto &file : imports)
            _modules.push_back({std::move(file), ScriptProgram::newSelectedChunk()});
    }

    std::unique_ptr<ScriptProgram> activate(std::vector<ScriptHostFunction> host) const {
        std::vector<std::string> imports;
        std::vector<ScriptProgram::Module> modules;
        imports.reserve(_modules.size());
        modules.reserve(_modules.size());
        for (const auto &[file, chunk] : _modules) {
            imports.push_back(file.name);
            modules.push_back({file.name, file.source.path, file.source.code, {}, *chunk});
        }
        return std::unique_ptr<ScriptProgram>(new ScriptProgram(_source.code, _source.path, std::move(host),
            {}, {}, {}, _chunk.get(), modules, imports));
    }

private:
    struct Module {
        Import file;
        std::shared_ptr<ScriptProgram::SelectedChunk> chunk;
    };

    Source _source;
    std::shared_ptr<ScriptProgram::SelectedChunk> _chunk = ScriptProgram::newSelectedChunk();
    std::vector<Module> _modules;
};

} // namespace HackerElite::Engine
