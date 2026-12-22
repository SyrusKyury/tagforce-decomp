#include "duel_negotiate.h"

#include <stddef.h>

int version_compare(ApiVersion a, ApiVersion b)
{
    if (a.major != b.major) {
        return a.major < b.major ? -1 : 1;
    }
    if (a.minor != b.minor) {
        return a.minor < b.minor ? -1 : 1;
    }
    return 0;
}

NegotiateStatus negotiate(const EngineOffer *engine, const ClientNeed *client, Agreement *out)
{
    if (out == NULL) {
        return NEGOTIATE_INVALID_ARGUMENT;
    }
    out->version.major = 0u;
    out->version.minor = 0u;
    out->capabilities = 0u;
    out->missing = 0u;
    if (engine == NULL || client == NULL) {
        return NEGOTIATE_INVALID_ARGUMENT;
    }
    if (client->minimum.major != client->built_against.major || client->minimum.minor > client->built_against.minor) {
        return NEGOTIATE_INVALID_ARGUMENT;
    }
    if (engine->version.major != client->built_against.major) {
        return NEGOTIATE_MAJOR_MISMATCH;
    }
    if (engine->version.minor < client->minimum.minor) {
        return NEGOTIATE_ENGINE_TOO_OLD;
    }
    uint32_t missing = client->required & ~engine->capabilities;
    if (missing != 0u) {
        out->missing = missing;
        return NEGOTIATE_MISSING_CAPABILITY;
    }
    out->version.major = engine->version.major;
    out->version.minor = engine->version.minor < client->built_against.minor ? engine->version.minor
                                                                              : client->built_against.minor;
    out->capabilities = engine->capabilities & (client->required | client->optional);
    return NEGOTIATE_OK;
}
