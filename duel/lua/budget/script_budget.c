#include "script_budget.h"

#include <string.h>

enum { MAX_ERROR_BYTES = 4096 };

BudgetLimits budget_defaults(void)
{
    BudgetLimits l = {1000000u, 4u * 1024u * 1024u, 256u};
    return l;
}

int budget_limits_valid(const BudgetLimits *limits)
{
    return limits != NULL && limits->instructions >= 1000u && limits->instructions <= 100000000u &&
           limits->memory_bytes >= 64u * 1024u && limits->memory_bytes <= 256u * 1024u * 1024u &&
           limits->output_bytes >= 16u && limits->output_bytes <= MAX_ERROR_BYTES;
}

BudgetOutcome budget_classify(LuaSbStatus status, const char *error)
{
    switch (status) {
    case LUASB_OK:
        return BUDGET_WITHIN;
    case LUASB_BUDGET_EXCEEDED:
        return BUDGET_INSTRUCTIONS;
    case LUASB_OUT_OF_MEMORY:
        return BUDGET_MEMORY;
    case LUASB_INVALID_ARGUMENT:
        return BUDGET_INVALID;
    case LUASB_SCRIPT_ERROR:
        if (error != NULL && strstr(error, "stack overflow") != NULL) {
            return BUDGET_RECURSION;
        }
        if (error != NULL && strstr(error, "not enough memory") != NULL) {
            return BUDGET_MEMORY;
        }
        return BUDGET_SCRIPT_FAULT;
    default:
        return BUDGET_SCRIPT_FAULT;
    }
}

const char *budget_code(BudgetOutcome outcome)
{
    if (outcome == BUDGET_INSTRUCTIONS || outcome == BUDGET_MEMORY || outcome == BUDGET_RECURSION) {
        return "SCRIPT_BUDGET";
    }
    return NULL;
}

BudgetOutcome budget_run(const BudgetLimits *limits, const char *chunk, size_t length, const char *chunk_name,
                         int64_t *result, char *error, size_t error_size)
{
    if (!budget_limits_valid(limits) || chunk == NULL || chunk_name == NULL || result == NULL || error == NULL ||
        error_size < limits->output_bytes) {
        return BUDGET_INVALID;
    }
    LuaSandbox *sb = luasb_open(limits->memory_bytes);
    if (sb == NULL) {
        error[0] = '\0';
        return BUDGET_MEMORY;
    }
    /* Lua reports recursion in the message. Classify it before applying the host's display limit. */
    char diagnostic[MAX_ERROR_BYTES];
    LuaSbStatus status = luasb_run(sb, chunk, length, chunk_name, limits->instructions, result, diagnostic,
                                 sizeof diagnostic);
    luasb_close(sb);
    BudgetOutcome outcome = budget_classify(status, diagnostic);
    size_t copied = strlen(diagnostic);
    if (copied >= limits->output_bytes) {
        copied = limits->output_bytes - 1u;
    }
    memcpy(error, diagnostic, copied);
    error[copied] = '\0';
    return outcome;
}
