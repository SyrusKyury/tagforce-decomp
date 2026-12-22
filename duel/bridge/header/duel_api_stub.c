/* Reference stub of the boundary: validates every argument exactly as the real engine must, then reports
 * DUEL_NOT_IMPLEMENTED. It lets hosts and tests link against the header before the engine exists, and it fixes the order
 * of checks (arguments first, version second) that the real implementation keeps. */
#include <stddef.h>

#include "duel_api.h"
#include "../negotiation/duel_negotiate.h"

static int size_ok(uint32_t declared, size_t known)
{
    return declared >= known;
}

static DuelStatus check_version(uint32_t major, uint32_t minor)
{
    EngineOffer engine = {{(uint16_t)DUEL_API_VERSION_MAJOR, (uint16_t)DUEL_API_VERSION_MINOR},
                          DUEL_CAP_CHECKPOINT | DUEL_CAP_LUA_EXTENSIONS | DUEL_CAP_CPU_ASSIST};
    if (major > 0xFFFFu || minor > 0xFFFFu) {
        return DUEL_UNSUPPORTED_VERSION;
    }
    ClientNeed client = {{(uint16_t)major, (uint16_t)minor}, {(uint16_t)major, 0u}, 0u, 0u};
    Agreement agreed;
    return negotiate(&engine, &client, &agreed) == NEGOTIATE_OK ? DUEL_OK : DUEL_UNSUPPORTED_VERSION;
}

DuelStatus duel_session_create(const DuelCreateParams *params, DuelSession **out_session)
{
    if (params == NULL || out_session == NULL) {
        return DUEL_INVALID_ARGUMENT;
    }
    *out_session = NULL;
    if (!size_ok(params->struct_size, sizeof *params) || params->reserved != 0u ||
        (params->player_count != 2u && params->player_count != 4u) || params->catalog == NULL || params->decks == NULL ||
        params->life_points < 0 || params->first_side > 1u || params->reserved3 != 0u) {
        return DUEL_INVALID_ARGUMENT;
    }
    DuelStatus v = check_version(params->api_major, params->api_minor);
    return v != DUEL_OK ? v : DUEL_NOT_IMPLEMENTED;
}

DuelStatus duel_session_step(DuelSession *session, uint64_t expected_revision, DuelStepResult *out)
{
    (void)expected_revision;
    if (session == NULL || out == NULL || !size_ok(out->struct_size, sizeof *out)) {
        return DUEL_INVALID_ARGUMENT;
    }
    return DUEL_NOT_IMPLEMENTED;
}

DuelStatus duel_session_view(const DuelSession *session, uint32_t viewer, void *destination, size_t capacity,
                             size_t *required)
{
    (void)viewer;
    if (session == NULL || required == NULL || (destination == NULL && capacity != 0u)) {
        return DUEL_INVALID_ARGUMENT;
    }
    *required = 0u;
    return DUEL_NOT_IMPLEMENTED;
}

DuelStatus duel_session_answer(DuelSession *session, const DuelAnswer *answer, DuelReceipt *out)
{
    if (session == NULL || answer == NULL || out == NULL || !size_ok(answer->struct_size, sizeof *answer) ||
        !size_ok(out->struct_size, sizeof *out) || (answer->choices == NULL && answer->choice_count != 0u)) {
        return DUEL_INVALID_ARGUMENT;
    }
    return DUEL_NOT_IMPLEMENTED;
}

DuelStatus duel_session_checkpoint(DuelSession *session, const DuelWriter *writer)
{
    if (session == NULL || writer == NULL || writer->write == NULL || !size_ok(writer->struct_size, sizeof *writer) ||
        writer->reserved != 0u) {
        return DUEL_INVALID_ARGUMENT;
    }
    return DUEL_NOT_IMPLEMENTED;
}

DuelStatus duel_session_restore(const DuelRestoreParams *params, DuelSession **out_session)
{
    if (params == NULL || out_session == NULL) {
        return DUEL_INVALID_ARGUMENT;
    }
    *out_session = NULL;
    if (!size_ok(params->struct_size, sizeof *params) || params->manifest == NULL ||
        (params->input == NULL && params->input_length != 0u) || params->reserved != 0u || params->reserved2 != 0u) {
        return DUEL_INVALID_ARGUMENT;
    }
    DuelStatus v = check_version(params->api_major, params->api_minor);
    return v != DUEL_OK ? v : DUEL_NOT_IMPLEMENTED;
}

DuelStatus duel_session_destroy(DuelSession **session)
{
    if (session == NULL) {
        return DUEL_INVALID_ARGUMENT;
    }
    *session = NULL;        /* the stub never creates a session, so there is nothing to free */
    return DUEL_OK;
}
