/* SPDX-License-Identifier: GPL-3.0-or-later */

#include "scripts/detail/context.h"

#include <lua.h>
#include <lauxlib.h>
#include <lualib.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

_Static_assert(sizeof(lua_Integer) == sizeof(int64_t), "Lua integers must be 64 bits");
_Static_assert(sizeof(lua_Number) == sizeof(double), "Lua numbers must be double precision");

enum { MAX_ARGUMENTS = 16, MAX_STRING = 65536 };
struct HeLuaChunk {
    char *data;
    size_t size, capacity;
};

struct HeLuaContext {
    lua_State *lua;
    struct HeLuaHost host;
    struct HeLuaLimits limits;
    size_t used;
    uint64_t remaining;
    unsigned calls;
    enum HeLuaFailure failure;
    int exhausted, module, loading, interruptible_load;
    const char *input, *mode, *name, *entry;
    size_t input_size, argument_count;
    struct HeLuaChunk *output;
    const struct HeLuaModule *root, *modules;
    size_t module_count;
    const struct HeLuaValue *arguments;
    const char *const *exports;
    size_t export_count;
};

static void set_error(struct HeLuaError *error, enum HeLuaFailure reason, const char *text) {
    size_t length = strlen(text);
    if (length >= sizeof(error->message)) length = sizeof(error->message) - 1;
    error->reason = reason;
    memcpy(error->message, text, length);
    error->message[length] = '\0';
}

static void *allocate(void *owner, void *pointer, size_t old_size, size_t size) {
    struct HeLuaContext *context = owner;
    void *result;
    if (!pointer) old_size = 0; /* Lua passes a type tag for new objects. */
    if (!size) { free(pointer); context->used -= old_size; return NULL; }
    if (size > old_size && context->interruptible_load && context->host.cancelled(context->host.owner)) return NULL;
    if (size > old_size && size - old_size > context->limits.heap - context->used) {
        context->exhausted = 1;
        return NULL;
    }
    result = realloc(pointer, size);
    if (!result) {
        if (size <= old_size) result = pointer; /* Shrinking must succeed for Lua. */
        else return NULL;
    }
    context->used = context->used - old_size + size;
    return result;
}

static struct HeLuaContext *context_of(lua_State *lua) {
    return *(struct HeLuaContext **)lua_getextraspace(lua);
}

static void hook(lua_State *lua, lua_Debug *event) {
    struct HeLuaContext *context = context_of(lua);
    (void)event;
    if (context->exhausted) luaL_error(lua, "Lua heap limit exceeded");
    if (context->host.cancelled(context->host.owner)) {
        context->failure = HE_FAILURE_CANCELLED;
        luaL_error(lua, "execution cancelled");
    }
    if (!context->remaining) {
        context->failure = HE_FAILURE_INSTRUCTIONS;
        luaL_error(lua, "instruction limit exceeded");
    }
    --context->remaining;
}

static void push_value(lua_State *lua, const struct HeLuaValue *value) {
    switch (value->kind) {
        case HE_NIL: lua_pushnil(lua); break;
        case HE_BOOLEAN: lua_pushboolean(lua, value->boolean); break;
        case HE_INTEGER: lua_pushinteger(lua, (lua_Integer)value->integer); break;
        case HE_NUMBER: lua_pushnumber(lua, value->number); break;
        case HE_STRING: lua_pushlstring(lua, value->string, value->length); break;
    }
}

static void read_value(lua_State *lua, int index, struct HeLuaValue *value) {
    memset(value, 0, sizeof(*value));
    switch (lua_type(lua, index)) {
        case LUA_TNIL: value->kind = HE_NIL; break;
        case LUA_TBOOLEAN: value->kind = HE_BOOLEAN; value->boolean = lua_toboolean(lua, index); break;
        case LUA_TNUMBER:
            if (lua_isinteger(lua, index)) { value->kind = HE_INTEGER; value->integer = lua_tointeger(lua, index); }
            else {
                value->kind = HE_NUMBER; value->number = lua_tonumber(lua, index);
                if (!isfinite(value->number)) luaL_error(lua, "non-finite numbers cannot cross the host boundary");
            }
            break;
        case LUA_TSTRING:
            value->kind = HE_STRING; value->string = lua_tolstring(lua, index, &value->length);
            if (value->length > MAX_STRING) luaL_error(lua, "host string exceeds 65536 bytes");
            break;
        default: luaL_error(lua, "host boundary requires a primitive: nil, boolean, integer, number or string");
    }
}

static int host_call(lua_State *lua) {
    struct HeLuaContext *context = context_of(lua);
    struct HeLuaValue arguments[MAX_ARGUMENTS], result;
    char error[1024];
    int count = lua_gettop(lua), i;
    size_t slot = (size_t)lua_tointeger(lua, lua_upvalueindex(1));
    if (context->exhausted) return luaL_error(lua, "Lua heap limit exceeded");
    if (context->loading) return luaL_error(lua, "host calls require an exported invocation");
    if (context->host.cancelled(context->host.owner)) {
        context->failure = HE_FAILURE_CANCELLED;
        return luaL_error(lua, "execution cancelled");
    }
    if (++context->calls > context->limits.host_calls) {
        context->failure = HE_FAILURE_HOST_CALLS;
        return luaL_error(lua, "host call limit exceeded");
    }
    if (count > MAX_ARGUMENTS) return luaL_error(lua, "host call exceeds 16 arguments");
    for (i = 0; i < count; ++i) read_value(lua, i + 1, &arguments[i]);
    /* No Lua API calls while C++ owns callback arguments/results on its stack. */
    if (!context->host.call(context->host.owner, slot, arguments, (size_t)count, &result, error, sizeof(error)))
        return luaL_error(lua, "host.%s: %s", context->host.names[slot], error);
    if (context->host.cancelled(context->host.owner)) {
        context->failure = HE_FAILURE_CANCELLED;
        return luaL_error(lua, "execution cancelled");
    }
    push_value(lua, &result);
    return 1;
}

static void remove_fields(lua_State *lua, const char *const *names) {
    for (; *names; ++names) { lua_pushnil(lua); lua_setfield(lua, -2, *names); }
}

static int push_imports(lua_State *lua, const struct HeLuaModule *file) {
    size_t i;
    if (!file || !file->import_count) return 0;
    lua_createtable(lua, 0, (int)file->import_count);
    for (i = 0; i < file->import_count; ++i) {
        const char *key = file->imports[i];
        lua_getfield(lua, 1, key);
        if (!lua_istable(lua, -1)) return luaL_error(lua, "missing module '%s'", key);
        lua_setfield(lua, -2, key);
    }
    return 1;
}

static int initialize(lua_State *lua) {
    struct HeLuaContext *context = context_of(lua);
    static const char *const base_removed[] = {"collectgarbage", "dofile", "load", "loadfile", "print", "warn",
        "pcall", "xpcall", "getmetatable", "setmetatable", NULL};
    static const char *const string_removed[] = {"dump", "find", "match", "gmatch", "gsub", NULL};
    static const char *const math_removed[] = {"random", "randomseed", NULL};
    size_t i;
    luaL_requiref(lua, "_G", luaopen_base, 1); remove_fields(lua, base_removed); lua_pop(lua, 1);
    luaL_requiref(lua, LUA_MATHLIBNAME, luaopen_math, 1); remove_fields(lua, math_removed); lua_pop(lua, 1);
    luaL_requiref(lua, LUA_STRLIBNAME, luaopen_string, 1); remove_fields(lua, string_removed); lua_pop(lua, 1);
    luaL_requiref(lua, LUA_TABLIBNAME, luaopen_table, 1); lua_pop(lua, 1);
    luaL_requiref(lua, LUA_UTF8LIBNAME, luaopen_utf8, 1); lua_pop(lua, 1);
    lua_createtable(lua, 0, (int)context->host.count);
    for (i = 0; i < context->host.count; ++i) {
        lua_pushinteger(lua, (lua_Integer)i); lua_pushcclosure(lua, host_call, 1);
        lua_setfield(lua, -2, context->host.names[i]);
    }
    lua_setglobal(lua, "host");
    if (context->module_count) lua_createtable(lua, 0, (int)context->module_count);
    for (i = 0; i < context->module_count; ++i) {
        const struct HeLuaModule *file = &context->modules[i];
        context->interruptible_load = 1;
        if (luaL_loadbufferx(lua, file->chunk->data, file->chunk->size, file->source, "b") != LUA_OK)
            return lua_error(lua);
        context->interruptible_load = 0;
        lua_call(lua, push_imports(lua, file), LUA_MULTRET);
        if (lua_gettop(lua) != 2 || !lua_istable(lua, -1))
            return luaL_error(lua, "module '%s' (%s) must return one exports table", file->name, file->source);
        lua_setfield(lua, 1, file->name);
    }
    context->interruptible_load = context->mode[0] == 'b';
    if (luaL_loadbufferx(lua, context->input, context->input_size, context->name, context->mode) != LUA_OK) return lua_error(lua);
    context->interruptible_load = 0;
    lua_call(lua, push_imports(lua, context->root), 1);
    if (!lua_istable(lua, -1)) return luaL_error(lua, "source must return an exports table");
    context->module = luaL_ref(lua, LUA_REGISTRYINDEX);
    return 0;
}

static int invoke(lua_State *lua) {
    struct HeLuaContext *context = context_of(lua);
    struct HeLuaValue result;
    size_t i;
    lua_rawgeti(lua, LUA_REGISTRYINDEX, context->module);
    lua_pushstring(lua, context->entry); lua_rawget(lua, -2);
    if (!lua_isfunction(lua, -1)) return luaL_error(lua, "export is missing or is not a function");
    lua_remove(lua, -2);
    luaL_checkstack(lua, (int)context->argument_count + 1, "export arguments");
    for (i = 0; i < context->argument_count; ++i) push_value(lua, &context->arguments[i]);
    lua_call(lua, (int)context->argument_count, LUA_MULTRET);
    if (lua_gettop(lua) != 1) return luaL_error(lua, "export must return exactly one primitive value");
    read_value(lua, -1, &result);
    return 1;
}

static int protected_call(struct HeLuaContext *context, lua_CFunction function, struct HeLuaError *error) {
    int status;
    lua_State *lua = context->lua;
    context->remaining = context->limits.instructions;
    context->calls = 0;
    context->failure = HE_FAILURE_RUNTIME;
    lua_sethook(lua, hook, LUA_MASKCOUNT, 1);
    lua_pushcfunction(lua, function); /* Zero-upvalue C functions do not allocate. */
    status = lua_pcall(lua, 0, LUA_MULTRET, 0);
    lua_sethook(lua, NULL, 0, 0);
    if (context->exhausted) set_error(error, HE_FAILURE_HEAP, "Lua heap limit exceeded");
    else if (context->host.cancelled(context->host.owner)) set_error(error, HE_FAILURE_CANCELLED, "execution cancelled");
    else if (status != LUA_OK) set_error(error, context->failure, lua_type(lua, -1) == LUA_TSTRING
        ? lua_tostring(lua, -1) : "Lua raised a non-string error");
    else return 1;
    return 0;
}

static int write_chunk(lua_State *lua, const void *bytes, size_t size, void *owner) {
    struct HeLuaContext *context = owner;
    struct HeLuaChunk *chunk = context->output;
    size_t needed;
    (void)lua;
    if (context->host.cancelled(context->host.owner)) return 1;
    if (!size) return 0;
    if (size > context->limits.heap - chunk->size) {
        context->exhausted = 1;
        return 1;
    }
    needed = chunk->size + size;
    if (needed > chunk->capacity) {
        size_t capacity = chunk->capacity ? chunk->capacity * 2 : 4096;
        char *data;
        if (capacity < needed) capacity = needed;
        if (capacity > context->limits.heap) capacity = context->limits.heap;
        data = realloc(chunk->data, capacity);
        if (!data) return 1;
        chunk->data = data;
        chunk->capacity = capacity;
    }
    memcpy(chunk->data + chunk->size, bytes, size);
    chunk->size = needed;
    return 0;
}

static int compile(lua_State *lua) {
    struct HeLuaContext *context = context_of(lua);
    if (luaL_loadbufferx(lua, context->input, context->input_size, context->name, "t") != LUA_OK) return lua_error(lua);
    if (lua_dump(lua, write_chunk, context, 0) != 0) return luaL_error(lua, "Cannot store compiled Lua chunk");
    lua_pop(lua, 1);
    return 0;
}

static int new_state(struct HeLuaContext *context, struct HeLuaError *error) {
    context->lua = lua_newstate(allocate, context, 0);
    if (!context->lua) {
        if (context->host.cancelled(context->host.owner)) set_error(error, HE_FAILURE_CANCELLED, "execution cancelled");
        else if (context->exhausted) set_error(error, HE_FAILURE_HEAP, "Lua heap limit exceeded");
        else set_error(error, HE_FAILURE_RUNTIME, "Cannot create Lua state within heap limit");
        return 0;
    }
    *(struct HeLuaContext **)lua_getextraspace(context->lua) = context;
    return 1;
}

struct HeLuaChunk *he_lua_compile(const char *source, size_t size, const char *name, size_t heap,
        void *owner, int (*cancelled)(void *), struct HeLuaError *error) {
    struct HeLuaContext context = {0};
    struct HeLuaChunk *chunk;
    int ok;
    context.host.owner = owner;
    context.host.cancelled = cancelled;
    context.limits.heap = heap;
    context.input = source;
    context.input_size = size;
    context.name = name;
    context.interruptible_load = 1;
    if (!new_state(&context, error)) return NULL;
    chunk = calloc(1, sizeof(*chunk));
    if (!chunk) {
        set_error(error, HE_FAILURE_RUNTIME, "Cannot allocate compiled Lua chunk");
        lua_close(context.lua);
        return NULL;
    }
    context.output = chunk;
    ok = protected_call(&context, compile, error);
    lua_close(context.lua);
    if (ok) return chunk;
    he_lua_free_chunk(chunk);
    return NULL;
}

void he_lua_free_chunk(struct HeLuaChunk *chunk) {
    if (chunk) { free(chunk->data); free(chunk); }
}

static int require_exports(lua_State *lua) {
    struct HeLuaContext *context = context_of(lua);
    size_t i;
    lua_rawgeti(lua, LUA_REGISTRYINDEX, context->module);
    for (i = 0; i < context->export_count; ++i) {
        lua_pushstring(lua, context->exports[i]); lua_rawget(lua, -2);
        if (!lua_isfunction(lua, -1)) return luaL_error(lua, "declared export '%s' is missing or is not a function", context->exports[i]);
        lua_pop(lua, 1);
    }
    lua_pop(lua, 1);
    return 0;
}

static struct HeLuaContext *create(const char *input, size_t size, const char *mode, const char *name,
        const struct HeLuaModule *root, const struct HeLuaModule *modules, size_t module_count,
        struct HeLuaLimits limits, struct HeLuaHost host, struct HeLuaError *error) {
    struct HeLuaContext *context = calloc(1, sizeof(*context));
    if (!context) { set_error(error, HE_FAILURE_RUNTIME, "Cannot allocate Lua context"); return NULL; }
    context->limits = limits; context->host = host;
    context->input = input; context->input_size = size; context->mode = mode; context->name = name; context->loading = 1;
    context->root = root;
    context->modules = modules;
    context->module_count = module_count;
    context->interruptible_load = mode[0] == 'b';
    if (!new_state(context, error)) { free(context); return NULL; }
    if (!protected_call(context, initialize, error)) { he_lua_destroy(context); return NULL; }
    context->root = context->modules = NULL;
    context->module_count = 0;
    context->input = NULL; context->name = NULL; context->loading = 0;
    return context;
}

struct HeLuaContext *he_lua_create(const char *source, size_t size, const char *name,
        struct HeLuaLimits limits, struct HeLuaHost host, struct HeLuaError *error) {
    return create(source, size, "t", name, NULL, NULL, 0, limits, host, error);
}

struct HeLuaContext *he_lua_create_compiled(const struct HeLuaModule *root,
        const struct HeLuaModule *modules, size_t module_count,
        struct HeLuaLimits limits, struct HeLuaHost host, struct HeLuaError *error) {
    return create(root->chunk->data, root->chunk->size, "b", root->name, root, modules, module_count, limits, host, error);
}

void he_lua_destroy(struct HeLuaContext *context) {
    if (context) { lua_close(context->lua); free(context); }
}

int he_lua_invoke(struct HeLuaContext *context, const char *entry, const struct HeLuaValue *arguments,
                 size_t count, struct HeLuaValue *result, struct HeLuaError *error) {
    context->entry = entry; context->arguments = arguments; context->argument_count = count;
    if (!protected_call(context, invoke, error)) return 0;
    read_value(context->lua, -1, result); /* Already validated under protection, no allocation. */
    return 1;
}

void he_lua_clear(struct HeLuaContext *context) { lua_settop(context->lua, 0); }

int he_lua_require_exports(struct HeLuaContext *context, const char *const *names, size_t count, struct HeLuaError *error) {
    int result;
    context->exports = names; context->export_count = count;
    result = protected_call(context, require_exports, error);
    context->exports = NULL; context->export_count = 0;
    return result;
}
