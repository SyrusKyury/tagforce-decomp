#include "lua_deny.h"

#include <string.h>

typedef struct DenyEntry {
    const char *name;
    DenyReason reason;
} DenyEntry;

static const DenyEntry TABLE[] = {
    {"io", DENY_FILESYSTEM},          {"os", DENY_OS},
    {"debug", DENY_DEBUG},            {"package", DENY_NATIVE},
    {"coroutine", DENY_LOADING},      {"dofile", DENY_LOADING},
    {"loadfile", DENY_FILESYSTEM},    {"load", DENY_LOADING},
    {"require", DENY_NATIVE},         {"print", DENY_HOST_OUTPUT},
    {"collectgarbage", DENY_OS},      {"string.dump", DENY_LOADING},
    {"math.random", DENY_NONDETERMINISM},    {"math.randomseed", DENY_NONDETERMINISM},
    {"math.sin", DENY_NONDETERMINISM},       {"math.cos", DENY_NONDETERMINISM},
    {"math.sqrt", DENY_NONDETERMINISM},      {"math.pi", DENY_NONDETERMINISM},
    {"math.exp", DENY_NONDETERMINISM},       {"math.log", DENY_NONDETERMINISM},
};

size_t deny_count(void)
{
    return sizeof TABLE / sizeof TABLE[0];
}

const char *deny_name(size_t index, DenyReason *reason)
{
    if (index >= deny_count()) {
        return NULL;
    }
    if (reason != NULL) {
        *reason = TABLE[index].reason;
    }
    return TABLE[index].name;
}

int deny_is_denied(const char *name)
{
    if (name == NULL) {
        return 0;
    }
    for (size_t i = 0; i < deny_count(); i++) {
        if (strcmp(TABLE[i].name, name) == 0) {
            return 1;
        }
    }
    return 0;
}
