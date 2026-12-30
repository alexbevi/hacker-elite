/* SPDX-License-Identifier: GPL-3.0-or-later */

#ifndef HACKER_ELITE_SCRIPT_CONTEXT_H
#define HACKER_ELITE_SCRIPT_CONTEXT_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

enum HeLuaKind { HE_NIL, HE_BOOLEAN, HE_INTEGER, HE_NUMBER, HE_STRING };
struct HeLuaValue {
    enum HeLuaKind kind;
    int boolean;
    int64_t integer;
    double number;
    const char *string;
    size_t length;
};
struct HeLuaLimits { size_t heap; uint64_t instructions; unsigned host_calls; };
struct HeLuaHost {
    void *owner;
    size_t count;
    const char *const *names;
    int (*call)(void *, size_t, const struct HeLuaValue *, size_t, struct HeLuaValue *, char *, size_t);
    int (*cancelled)(void *);
};
enum HeLuaFailure {
    HE_FAILURE_RUNTIME,
    HE_FAILURE_INSTRUCTIONS,
    HE_FAILURE_HEAP,
    HE_FAILURE_HOST_CALLS,
    HE_FAILURE_CANCELLED
};
struct HeLuaError {
    enum HeLuaFailure reason;
    char message[1024];
};
struct HeLuaContext;
struct HeLuaChunk;
struct HeLuaModule {
    const char *name, *source;
    const struct HeLuaChunk *chunk;
    const char *const *imports;
    size_t import_count;
};
struct HeLuaChunk *he_lua_compile(const char *, size_t, const char *, size_t, void *, int (*)(void *), struct HeLuaError *);
void he_lua_free_chunk(struct HeLuaChunk *);
struct HeLuaContext *he_lua_create(const char *, size_t, const char *, struct HeLuaLimits, struct HeLuaHost, struct HeLuaError *);
struct HeLuaContext *he_lua_create_compiled(const struct HeLuaModule *root, const struct HeLuaModule *modules,
        size_t module_count, struct HeLuaLimits, struct HeLuaHost, struct HeLuaError *);
void he_lua_destroy(struct HeLuaContext *);
int he_lua_invoke(struct HeLuaContext *, const char *, const struct HeLuaValue *, size_t, struct HeLuaValue *, struct HeLuaError *);
int he_lua_require_exports(struct HeLuaContext *, const char *const *, size_t, struct HeLuaError *);
void he_lua_clear(struct HeLuaContext *);

#ifdef __cplusplus
}
#endif
#endif
