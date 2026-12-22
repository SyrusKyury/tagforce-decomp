/* The contract of what a Lua script must NOT reach (decision record, section 3), as data.
 *
 * The sandbox removes these names; this table is written separately, from the specification, so a test can check the two
 * against each other: adding a library to the sandbox without updating the contract, or the opposite, fails the build.
 * Each entry is a global name ("os") or a field of a global ("string.dump").
 */
#ifndef LUA_DENY_H
#define LUA_DENY_H

#include <stddef.h>

typedef enum DenyReason {
    DENY_FILESYSTEM = 0,    /* reads or writes files */
    DENY_NETWORK,           /* sockets (no library offers them; escape routes through package are denied as DENY_LOADING) */
    DENY_OS,                /* clocks, environment, process control */
    DENY_DEBUG,             /* introspection and upvalue access */
    DENY_NATIVE,            /* native module loading */
    DENY_LOADING,           /* code from strings, files or bytecode */
    DENY_NONDETERMINISM,    /* randomness or platform-dependent floating point */
    DENY_HOST_OUTPUT        /* writing to the host's console */
} DenyReason;

/* Number of denied names. */
size_t deny_count(void);

/* The i-th denied name and its reason; NULL when i is out of range. */
const char *deny_name(size_t index, DenyReason *reason);

/* True when `name` is in the table. */
int deny_is_denied(const char *name);

#endif
