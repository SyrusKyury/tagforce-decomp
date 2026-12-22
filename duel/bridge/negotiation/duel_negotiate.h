/* Version negotiation of the in-process C API.
 *
 * Versions are MAJOR.MINOR. The rules:
 *   - MAJOR differs: incompatible. Removing or changing a call, a struct field or a meaning needs a new MAJOR.
 *   - MAJOR equal: compatible when the engine's MINOR is at least the MINOR the client needs. A MINOR only ADDS calls,
 *     fields at the end and capability bits, so an older client keeps working on a newer engine.
 *   - A client built against a newer MINOR than the engine offers still works when its declared minimum is covered: it
 *     must then check the agreed minor before calling anything newer. The agreed minor is the lower of the two.
 * Capabilities are a bit set. The agreed set is the intersection of what the engine offers and what the client can use,
 * and the client's REQUIRED bits must all be present or negotiation fails and names the missing bits.
 *
 * The result is a value, not a handle: negotiation has no side effects and can be repeated. No allocation, no globals.
 */
#ifndef DUEL_NEGOTIATE_H
#define DUEL_NEGOTIATE_H

#include <stdbool.h>
#include <stdint.h>

typedef struct ApiVersion {
    uint16_t major;
    uint16_t minor;
} ApiVersion;

/* What the engine offers. */
typedef struct EngineOffer {
    ApiVersion version;
    uint32_t capabilities;
} EngineOffer;

/* What the client needs and can use. `needs` is the oldest version it can work with: its major and the minimum minor. */
typedef struct ClientNeed {
    ApiVersion built_against;   /* the version of the header the client was compiled with */
    ApiVersion minimum;         /* the oldest engine minor it still works with (same major) */
    uint32_t required;          /* capabilities it cannot work without */
    uint32_t optional;          /* capabilities it uses when present */
} ClientNeed;

typedef enum NegotiateStatus {
    NEGOTIATE_OK = 0,
    NEGOTIATE_INVALID_ARGUMENT,     /* null pointer, or minimum above built_against, or different majors inside the client */
    NEGOTIATE_MAJOR_MISMATCH,
    NEGOTIATE_ENGINE_TOO_OLD,       /* engine minor below the client minimum */
    NEGOTIATE_MISSING_CAPABILITY    /* a required capability is not offered; `missing` names it */
} NegotiateStatus;

typedef struct Agreement {
    ApiVersion version;     /* the version both sides use: the lower minor of the two */
    uint32_t capabilities;  /* offered and (required or optional) */
    uint32_t missing;       /* required bits that are not offered; nonzero only with NEGOTIATE_MISSING_CAPABILITY */
} Agreement;

/* Three-way comparison of versions: negative, zero or positive. */
int version_compare(ApiVersion a, ApiVersion b);

/* Negotiates. On any non-OK status `out` holds a zeroed Agreement, except `missing` for NEGOTIATE_MISSING_CAPABILITY. */
NegotiateStatus negotiate(const EngineOffer *engine, const ClientNeed *client, Agreement *out);

#endif
