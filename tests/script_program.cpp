// SPDX-License-Identifier: GPL-3.0-or-later

#include "scripts/program.h"

#include <array>
#include <cmath>
#include <iostream>
#include <limits>
#include <stdexcept>

namespace {
using namespace HackerElite;
void require(bool value, const char *reason) { if (!value) throw std::runtime_error(reason); }
template<class F> void rejects(F operation, std::string_view message) {
    try { operation(); }
    catch (const std::exception &error) {
        if (std::string_view(error.what()).find(message) != std::string_view::npos) return;
        throw std::runtime_error("Expected '" + std::string(message) + "', got: " + error.what());
    }
    throw std::runtime_error("Expected failure: " + std::string(message));
}
template<class F> void rejectsWithReason(F operation, ScriptFailure reason, std::string_view message) {
    try {
        operation();
    } catch (const ScriptError &error) {
        require(error.reason == reason, "Unexpected Lua failure reason");
        if (std::string_view(error.what()).find(message) != std::string_view::npos) return;
        throw std::runtime_error("Expected '" + std::string(message) + "', got: " + error.what());
    }
    throw std::runtime_error("Expected failure: " + std::string(message));
}
ScriptHostFunction echo(std::string name, ScriptKind kind) {
    return {std::move(name), {kind}, kind, [](std::span<const ScriptValue> values) { return values[0]; }};
}
void failure(std::string source, std::string_view expected, ScriptLimits limits = {},
             ScriptFailure reason = ScriptFailure::Runtime) {
    ScriptProgram program(source, "failure.lua", {}, limits);
    rejectsWithReason([&] { program.invoke("run"); }, reason, expected);
    rejects([&] { program.invoke("run"); }, "context closed");
}

void primitives() {
    std::vector<ScriptHostFunction> host;
    constexpr ScriptKind kinds[] = {ScriptKind::Nil, ScriptKind::Boolean, ScriptKind::Integer, ScriptKind::Number, ScriptKind::String};
    const std::array<ScriptValue, 5> values{std::monostate{}, true, std::numeric_limits<std::int64_t>::max(), 1.25,
        std::string("A\0é{literal}", 13)};
    for (std::size_t i = 0; i < 5; ++i) host.push_back(echo("echo" + std::to_string(i), kinds[i]));
    ScriptProgram program("return {run=function(kind, value) return host['echo'..kind](value) end}", "primitives.lua", std::move(host));
    for (std::size_t i = 0; i < values.size(); ++i) {
        const std::array<ScriptValue, 2> args{std::int64_t(i), values[i]};
        require(program.invoke("run", args) == values[i], "Host boundary changed primitive type/bytes/precision");
    }
    const std::array<ScriptValue, 2> largest{std::int64_t{4}, std::string(65536, 'x')};
    require(program.invoke("run", largest) == largest[1], "Maximum host string was truncated");
    const std::array<ScriptValue, 1> nonfinite{std::numeric_limits<double>::infinity()};
    rejects([&] { program.invoke("run", nonfinite); }, "Non-finite");
    const std::array<ScriptValue, 1> oversized{std::string(65537, 'x')};
    rejects([&] { program.invoke("run", oversized); }, "65536");
    require(program.invoke("run", largest) == largest[1], "Preflight failure mutated/closed the VM");
    ScriptProgram integer("return {run=function() return math.maxinteger + 1 end}", "integer.lua");
    require(std::get<std::int64_t>(integer.invoke("run")) == std::numeric_limits<std::int64_t>::min(), "Lua integer model changed");
}

void numericFixes() {
    ScriptProgram loops(R"(return {run=function()
        local nan=0/0
        for _,start in ipairs({1,1.0,nan}) do
            for _,step in ipairs({1,-1}) do
                for i=start,nan,step do error('NaN limit entered loop') end
                for i=nan,1,step do error('NaN start entered loop') end
            end
        end
        return true
    end})", "nan.lua");
    require(std::get<bool>(loops.invoke("run")), "Numeric for accepted an unordered NaN bound");
    ScriptProgram zero("return {run=function() local z=-0.0; return z-0 end}", "zero.lua");
    const auto result = std::get<double>(zero.invoke("run"));
    require(result == 0.0 && std::signbit(result), "Constant subtraction lost negative zero");
}

void isolation() {
    constexpr auto source = "counter=0; return {run=function() counter=counter+1; return counter end}";
    ScriptProgram a(source, "a.lua"), b(source, "b.lua");
    require(std::get<std::int64_t>(a.invoke("run")) == 1 && std::get<std::int64_t>(a.invoke("run")) == 2
            && std::get<std::int64_t>(b.invoke("run")) == 1, "Independent contexts shared state");
    ScriptProgram libraries(R"(
        local denied={'io','os','debug','package','require','coroutine','load','loadfile','dofile',
                      'collectgarbage','pcall','xpcall','getmetatable','setmetatable','print','warn'}
        for _,key in ipairs(denied) do assert(_G[key]==nil, key) end
        for _,key in ipairs({'dump','find','match','gmatch','gsub'}) do assert(string[key]==nil) end
        assert(math.random==nil and math.randomseed==nil)
        assert(utf8.len('é')==1 and string.sub('abcd',2,3)=='bc')
        local t={3,1,2}; table.sort(t); assert(table.concat(t,',')=='1,2,3')
        return {run=function() return _VERSION end})", "libraries.lua");
    require(std::get<std::string>(libraries.invoke("run")) == "Lua 5.5", "Unexpected runtime version/surface");
    ScriptProgram changed("string.sub=nil; return {run=function() return true end}", "changed.lua");
    ScriptProgram fresh("return {run=function() return string.sub('AV',1,1) end}", "fresh.lua");
    require(std::get<std::string>(fresh.invoke("run")) == "A", "Library tables leaked across contexts");
}

void failures() {
    rejects([] { ScriptProgram reserved("return {}", "reserved.lua", {echo("debug", ScriptKind::Integer)}); }, "reserved");
    std::vector<ScriptHostFunction> maximum;
    for (unsigned i = 0; i < 64; ++i) maximum.push_back(echo("binding" + std::to_string(i), ScriptKind::Integer));
    ScriptProgram full("return {run=function() return host.binding63(7) end}", "full.lua", std::move(maximum));
    require(std::get<std::int64_t>(full.invoke("run")) == 7, "Reserved debug host reduced the existing host capacity");
    rejects([] { ScriptProgram bad("this is not Lua", "syntax.lua"); }, "syntax.lua");
    rejects([] { ScriptProgram bad(std::string_view("\x1bLua", 4), "bytecode.lua"); }, "binary");
    rejects([] { ScriptProgram bad("return 1", "module.lua"); }, "exports table");
    rejectsWithReason([] { ScriptProgram bad("while true do end", "load-loop.lua", {}, {256*1024, 1000, 2}); },
                      ScriptFailure::Instructions, "instruction limit");
    rejects([] { ScriptProgram bad("return '" + std::string(500000,'x') + "'", "load-heap.lua", {}, {256*1024,1000,2}); }, "heap limit");
    rejects([] { ScriptProgram bad("return " + std::string(500, '(') + "1" + std::string(500, ')'), "deep.lua"); }, "stack overflow");
    rejects([] { ScriptProgram bad("return {}", "big.lua", {}, {0, 1000, 2}); }, "limits");
    failure("return {run=function() while true do end end}", "instruction limit",
            {256*1024,1000,2}, ScriptFailure::Instructions);
    for (const auto *text : {"instruction limit exceeded", "Lua heap limit exceeded",
                             "host call limit exceeded", "execution cancelled"}) {
        failure("return {run=function() error('" + std::string(text) + "') end}", text);
    }
    failure("return {run=function() return string.rep('x', 1024*1024) end}", "heap limit",
            {256*1024,100000,2}, ScriptFailure::Heap);
    failure("return {run=function() error({}) end}", "non-string error");
    failure("return {run=function() return {} end}", "primitive");
    failure("return {run=function() return 1/0 end}", "non-finite");
    failure("return {run=function() return string.rep('x',65537) end}", "65536");
    failure("return {run=function() return 1,2 end}", "exactly one");
    failure("return {run=function() end}", "exactly one");
    failure("return {}", "export is missing");
    ScriptProgram type("return {run=function() return host.echo('1') end}", "types.lua", {echo("echo", ScriptKind::Integer)});
    rejects([&] { type.invoke("run"); }, "host.echo: Wrong host argument type");
    ScriptProgram arity("return {run=function() return host.echo() end}", "arity.lua", {echo("echo", ScriptKind::Integer)});
    rejects([&] { arity.invoke("run"); }, "argument count");
    ScriptProgram table("return {run=function() return host.echo({}) end}", "table.lua", {echo("echo", ScriptKind::Integer)});
    rejects([&] { table.invoke("run"); }, "primitive");
    ScriptProgram calls("return {run=function() for i=1,3 do host.echo(i) end; return true end}", "calls.lua",
                        {echo("echo", ScriptKind::Integer)}, {256*1024,1000,2});
    rejectsWithReason([&] { calls.invoke("run"); }, ScriptFailure::HostCalls, "host call limit");
    rejects([] { ScriptProgram early("host.echo(1); return {}", "early.lua", {echo("echo",ScriptKind::Integer)}); }, "exported invocation");
}

void hostLifetime() {
    int destroyed = 0;
    struct Guard { int &count; ~Guard() { ++count; } };
    const ScriptHostFunction throwing{"fail", {}, ScriptKind::Nil, [&](auto) -> ScriptValue {
        Guard guard{destroyed}; throw std::runtime_error("callback failure: host call limit exceeded");
    }};
    ScriptProgram failure("return {run=function() return host.fail() end}", "host.lua", {throwing});
    rejectsWithReason([&] { failure.invoke("run"); }, ScriptFailure::Runtime, "host.fail: callback failure");
    require(destroyed == 1, "Lua skipped a C++ callback destructor");
    int attempts = 0, released = 0;
    ScriptProgram allocation("return {run=function() local t={} for i=1,8 do t[i]=host.block() end return nil end}",
        "host-allocation.lua", {{"block", {}, ScriptKind::String, [&](auto) -> ScriptValue {
            ++attempts; Guard guard{released}; return std::string(65536, 'x');
        }}}, {256*1024,10000,16});
    rejects([&] { allocation.invoke("run"); }, "heap limit");
    require(attempts && released == attempts, "Lua allocation failure skipped C++ callback cleanup");
    ScriptProgram wrong("return {run=function() return host.bad() end}", "result.lua",
                        {{"bad", {}, ScriptKind::Integer, [](auto) -> ScriptValue { return false; }}});
    rejects([&] { wrong.invoke("run"); }, "Wrong host result type");
    ScriptProgram *owner = nullptr;
    ScriptProgram reentry("return {run=function() return host.again() end}", "reentry.lua",
                          {{"again", {}, ScriptKind::Nil, [&](auto) { return owner->invoke("run"); }}});
    owner = &reentry;
    rejects([&] { reentry.invoke("run"); }, "cannot be reentered");
}

void cancellation() {
    auto stop = std::make_shared<std::atomic_bool>(false);
    stop->store(true);
    rejectsWithReason([&] { ScriptProgram early("return {}", "cancel-load.lua", {}, {}, stop); },
                      ScriptFailure::Cancelled, "cancelled");
    ScriptProgram program("return {run=function() while true do end end}", "cancel-call.lua");
    rejectsWithReason([&] { program.invoke("run", {}, stop); }, ScriptFailure::Cancelled, "cancelled");
    auto requested = std::make_shared<std::atomic_bool>(false);
    const std::weak_ptr<std::atomic_bool> retained = requested;
    ScriptProgram signal("return {run=function() host.request(); return true end}", "cancel-flag.lua",
        {{"request", {}, ScriptKind::Nil, [&](auto) -> ScriptValue {
            auto flag = retained.lock();
            require(flag != nullptr, "Active invocation lost its cancellation flag");
            requested.reset();
            flag->store(true);
            return std::monostate{};
        }}});
    rejectsWithReason([&] { signal.invoke("run", {}, requested); }, ScriptFailure::Cancelled, "cancelled");
    require(retained.expired(), "Invocation retained its cancellation flag after failure");
    ScriptProgram *owner = nullptr;
    ScriptProgram callback("return {run=function() host.close(); return true end}", "cancel-owner.lua",
        {{"close", {}, ScriptKind::Nil, [&](auto) -> ScriptValue { owner->cancel(); return std::monostate{}; }}});
    owner = &callback;
    rejects([&] { callback.invoke("run"); }, "cancelled");
    rejects([&] { callback.invoke("run"); }, "context closed");
    ScriptProgram idle("return {run=function() return true end}", "idle.lua");
    idle.cancel();
    rejects([&] { idle.invoke("run"); }, "context closed");
}
}

int main() {
    try {
        primitives(); numericFixes(); isolation(); failures(); hostLifetime(); cancellation();
        std::cout << "Lua isolation, typed calls, failure teardown, quotas and cancellation passed\n";
        return 0;
    } catch (const std::exception &error) { std::cerr << "Script contract: " << error.what() << '\n'; return 1; }
}
