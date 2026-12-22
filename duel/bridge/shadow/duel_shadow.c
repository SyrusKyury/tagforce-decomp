#include "duel_shadow.h"

#include <stdio.h>
#include <string.h>

#define ABSENT "<absent>"

typedef struct Item {
    const char *key;        /* inside the text, without quotes; NULL for array elements */
    size_t klen;
    const char *val;
    size_t vlen;
} Item;


static int is_ws(char c)
{
    return c == ' ' || c == '\t' || c == '\r' || c == '\n';
}

/* Returns the end of the string literal starting at s (index after the closing quote), or 0. */
static size_t string_end(const char *s, size_t n, size_t i)
{
    if (i >= n || s[i] != '"') {
        return 0u;
    }
    i++;
    while (i < n) {
        if ((unsigned char)s[i] < 0x20u) {
            return 0u;
        }
        if (s[i] == '\\') {
            i++;
            if (i >= n) {
                return 0u;
            }
            if (s[i] == 'u') {
                for (unsigned k = 0u; k < 4u; k++) {
                    i++;
                    if (i >= n || !strchr("0123456789abcdefABCDEF", s[i]) || s[i] == '\0') {
                        return 0u;
                    }
                }
            } else if (s[i] == '\0' || !strchr("\"\\/bfnrt", s[i])) {
                return 0u;
            }
            i++;
            continue;
        }
        if (s[i] == '"') {
            return i + 1u;
        }
        i++;
    }
    return 0u;
}

/* JSON numbers have a strict decimal grammar. Stop at the first delimiter. */
static size_t number_end(const char *s, size_t n, size_t i)
{
    if (i < n && s[i] == '-') {
        i++;
    }
    if (i >= n || s[i] < '0' || s[i] > '9') {
        return 0u;
    }
    if (s[i] == '0') {
        i++;
    } else {
        while (i < n && s[i] >= '0' && s[i] <= '9') {
            i++;
        }
    }
    if (i < n && s[i] == '.') {
        size_t start = ++i;
        while (i < n && s[i] >= '0' && s[i] <= '9') {
            i++;
        }
        if (i == start) {
            return 0u;
        }
    }
    if (i < n && (s[i] == 'e' || s[i] == 'E')) {
        i++;
        if (i < n && (s[i] == '+' || s[i] == '-')) {
            i++;
        }
        size_t start = i;
        while (i < n && s[i] >= '0' && s[i] <= '9') {
            i++;
        }
        if (i == start) {
            return 0u;
        }
    }
    return i;
}

/* Return the end of one syntactically valid value. Enforce depth and item bounds
 * at every container, even when the comparison will not descend into it. */
static size_t value_end(const char *s, size_t n, size_t i, uint32_t depth)
{
    if (depth > SHADOW_DEPTH || i >= n) {
        return 0u;
    }
    if (s[i] == '"') {
        return string_end(s, n, i);
    }
    if (s[i] != '{' && s[i] != '[') {
        if (n - i >= 4u && (memcmp(s + i, "true", 4u) == 0 || memcmp(s + i, "null", 4u) == 0)) {
            return i + 4u;
        }
        if (n - i >= 5u && memcmp(s + i, "false", 5u) == 0) {
            return i + 5u;
        }
        return number_end(s, n, i);
    }

    const char close = s[i] == '{' ? '}' : ']';
    size_t j = i + 1u;
    unsigned count = 0u;
    while (j < n && is_ws(s[j])) {
        j++;
    }
    if (j < n && s[j] == close) {
        return j + 1u;
    }
    for (;;) {
        if (j >= n || count >= SHADOW_ITEMS) {
            return 0u;
        }
        if (close == '}') {
            j = string_end(s, n, j);
            if (j == 0u) {
                return 0u;
            }
            while (j < n && is_ws(s[j])) {
                j++;
            }
            if (j >= n || s[j++] != ':') {
                return 0u;
            }
            while (j < n && is_ws(s[j])) {
                j++;
            }
        }
        j = value_end(s, n, j, depth + 1u);
        if (j == 0u) {
            return 0u;
        }
        count++;
        while (j < n && is_ws(s[j])) {
            j++;
        }
        if (j >= n) {
            return 0u;
        }
        if (s[j] == close) {
            return j + 1u;
        }
        if (s[j++] != ',') {
            return 0u;
        }
        while (j < n && is_ws(s[j])) {
            j++;
        }
    }
}

/* Splits the container text s[0..n) (starting with { or [) into items. Returns the count, or -1. */
static int split(const char *s, size_t n, Item *items)
{
    size_t i = 1u;
    int count = 0;
    int is_obj = s[0] == '{';
    char close = is_obj ? '}' : ']';
    for (;;) {
        size_t e;
        while (i < n && (is_ws(s[i]) || s[i] == ',')) {
            i++;
        }
        if (i >= n) {
            return -1;
        }
        if (s[i] == close) {
            return count;
        }
        if (count >= (int)SHADOW_ITEMS) {
            return -1;
        }
        items[count].key = NULL;
        items[count].klen = 0u;
        if (is_obj) {
            e = string_end(s, n, i);
            if (e == 0u) {
                return -1;
            }
            items[count].key = s + i + 1u;
            items[count].klen = e - i - 2u;
            i = e;
            while (i < n && is_ws(s[i])) {
                i++;
            }
            if (i >= n || s[i] != ':') {
                return -1;
            }
            i++;
            while (i < n && is_ws(s[i])) {
                i++;
            }
        }
        e = value_end(s, n, i, 1u);
        if (e == 0u) {
            return -1;
        }
        items[count].val = s + i;
        items[count].vlen = e - i;
        count++;
        i = e;
    }
}

/* Copies the value without whitespace outside strings. Returns the length written (truncated with "..."). */
static size_t normalise(const char *v, size_t n, char *out, size_t cap)
{
    size_t i = 0u;
    size_t o = 0u;
    int in_str = 0;
    while (i < n) {
        char c = v[i];
        if (in_str) {
            if (c == '\\' && i + 1u < n) {
                if (o + 2u < cap) {
                    out[o++] = c;
                    out[o++] = v[i + 1u];
                }
                i += 2u;
                continue;
            }
            if (c == '"') {
                in_str = 0;
            }
        } else if (c == '"') {
            in_str = 1;
        } else if (is_ws(c)) {
            i++;
            continue;
        }
        if (o + 1u < cap) {
            out[o++] = c;
        }
        i++;
    }
    if (o + 4u > cap && cap > 4u) {
        o = cap - 4u;
    }
    out[o] = '\0';
    return o;
}

/* The next character that counts in a comparison: whitespace outside strings is skipped. Returns 0 at the end. */
static int next_significant(const char *v, size_t n, size_t *i, int *in_str, int *escaped, char *out)
{
    while (*i < n) {
        char c = v[(*i)++];
        if (*in_str) {
            if (*escaped) {
                *escaped = 0;
            } else if (c == '\\') {
                *escaped = 1;
            } else if (c == '"') {
                *in_str = 0;
            }
        } else if (c == '"') {
            *in_str = 1;
        } else if (is_ws(c)) {
            continue;
        }
        *out = c;
        return 1;
    }
    return 0;
}

/* Compares every significant character. No bounded copy: a long value must not be judged by its beginning. */
static int raw_equal(const char *a, size_t an, const char *b, size_t bn)
{
    size_t ai = 0u;
    size_t bi = 0u;
    int a_str = 0;
    int b_str = 0;
    int a_esc = 0;
    int b_esc = 0;
    for (;;) {
        char x = '\0';
        char y = '\0';
        int more_a = next_significant(a, an, &ai, &a_str, &a_esc, &x);
        int more_b = next_significant(b, bn, &bi, &b_str, &b_esc, &y);
        if (more_a != more_b || x != y) {
            return 0;
        }
        if (!more_a) {
            return 1;
        }
    }
}

static void set_text(char *dst, size_t cap, const char *v, size_t n)
{
    char tmp[SHADOW_TEXT_MAX * 4u];
    if (n >= sizeof tmp) {
        n = sizeof tmp - 1u;
    }
    normalise(v, n, tmp, sizeof tmp);
    snprintf(dst, cap, "%s", tmp);
}

static int key_cmp(const Item *a, const Item *b)
{
    size_t n = a->klen < b->klen ? a->klen : b->klen;
    int c = memcmp(a->key, b->key, n);
    if (c != 0) {
        return c;
    }
    return a->klen == b->klen ? 0 : (a->klen < b->klen ? -1 : 1);
}

static void sort_items(Item *it, int n)
{
    int i;
    int j;
    for (i = 1; i < n; i++) {
        Item t = it[i];
        j = i - 1;
        while (j >= 0 && key_cmp(&it[j], &t) > 0) {
            it[j + 1] = it[j];
            j--;
        }
        it[j + 1] = t;
    }
}

static void fill(ShadowReport *r, const char *path, const char *e, size_t en, const char *a, size_t an)
{
    r->reason = SHADOW_FIELD;
    snprintf(r->path, sizeof r->path, "%s", path);
    if (e == NULL) {
        snprintf(r->expected, sizeof r->expected, "%s", ABSENT);
    } else {
        set_text(r->expected, sizeof r->expected, e, en);
    }
    if (a == NULL) {
        snprintf(r->actual, sizeof r->actual, "%s", ABSENT);
    } else {
        set_text(r->actual, sizeof r->actual, a, an);
    }
}

/* Returns 1 when a difference was found and written, 0 when equal, -1 on a malformed value. */
static int walk(const char *a, size_t an, const char *b, size_t bn, const char *path, ShadowReport *r, uint32_t depth)
{
    int a_cont = an > 0u && (a[0] == '{' || a[0] == '[');
    int b_cont = bn > 0u && (b[0] == '{' || b[0] == '[');
    if (a_cont && b_cont && a[0] == b[0] && depth < SHADOW_DEPTH) {
        Item ia[SHADOW_ITEMS];
        Item ib[SHADOW_ITEMS];
        int na = split(a, an, ia);
        int nb = split(b, bn, ib);
        char sub[SHADOW_PATH_MAX];
        int i;
        if (na < 0 || nb < 0) {
            return -1;
        }
        if (a[0] == '{') {
            int x = 0;
            int y = 0;
            sort_items(ia, na);
            sort_items(ib, nb);
            while (x < na || y < nb) {
                int c;
                if (x >= na) {
                    c = 1;
                } else if (y >= nb) {
                    c = -1;
                } else {
                    c = key_cmp(&ia[x], &ib[y]);
                }
                if (c < 0) {
                    snprintf(sub, sizeof sub, "%s%s%.*s", path, path[0] != '\0' ? "." : "", (int)ia[x].klen, ia[x].key);
                    fill(r, sub, ia[x].val, ia[x].vlen, NULL, 0u);
                    return 1;
                }
                if (c > 0) {
                    snprintf(sub, sizeof sub, "%s%s%.*s", path, path[0] != '\0' ? "." : "", (int)ib[y].klen, ib[y].key);
                    fill(r, sub, NULL, 0u, ib[y].val, ib[y].vlen);
                    return 1;
                }
                snprintf(sub, sizeof sub, "%s%s%.*s", path, path[0] != '\0' ? "." : "", (int)ia[x].klen, ia[x].key);
                {
                    int f = walk(ia[x].val, ia[x].vlen, ib[y].val, ib[y].vlen, sub, r, depth + 1u);
                    if (f != 0) {
                        return f;
                    }
                }
                x++;
                y++;
            }
            return 0;
        }
        for (i = 0; i < (na > nb ? na : nb); i++) {
            snprintf(sub, sizeof sub, "%s[%d]", path, i);
            if (i >= na) {
                fill(r, sub, NULL, 0u, ib[i].val, ib[i].vlen);
                return 1;
            }
            if (i >= nb) {
                fill(r, sub, ia[i].val, ia[i].vlen, NULL, 0u);
                return 1;
            }
            {
                int f = walk(ia[i].val, ia[i].vlen, ib[i].val, ib[i].vlen, sub, r, depth + 1u);
                if (f != 0) {
                    return f;
                }
            }
        }
        return 0;
    }
    if (!raw_equal(a, an, b, bn)) {
        fill(r, path, a, an, b, bn);
        return 1;
    }
    return 0;
}

static uint32_t seq_of(const char *line, size_t n)
{
    Item it[SHADOW_ITEMS];
    int cnt = split(line, n, it);
    int i;
    if (cnt < 0) {
        return 0u;
    }
    for (i = 0; i < cnt; i++) {
        if (it[i].klen == 3u && memcmp(it[i].key, "seq", 3u) == 0) {
            uint32_t v = 0u;
            size_t k;
            for (k = 0u; k < it[i].vlen && it[i].val[k] >= '0' && it[i].val[k] <= '9'; k++) {
                v = v * 10u + (uint32_t)(it[i].val[k] - '0');
            }
            return v;
        }
    }
    return 0u;
}

/* Next non-blank line of *cursor: sets start/len; returns 1, or 0 at the end. `line_no` counts every physical line. */
static int next_line(const char **cursor, uint32_t *line_no, const char **start, size_t *len)
{
    for (;;) {
        const char *p = *cursor;
        const char *e;
        size_t n;
        size_t k;
        int blank = 1;
        if (*p == '\0') {
            return 0;
        }
        e = strchr(p, '\n');
        n = e != NULL ? (size_t)(e - p) : strlen(p);
        *cursor = e != NULL ? e + 1 : p + n;
        (*line_no)++;
        for (k = 0u; k < n; k++) {
            if (!is_ws(p[k])) {
                blank = 0;
            }
        }
        if (!blank) {
            *start = p;
            *len = n;
            return 1;
        }
    }
}

static int object_line(const char *s, size_t n)
{
    Item it[SHADOW_ITEMS];
    size_t i = 0u;
    size_t e;
    while (i < n && is_ws(s[i])) {
        i++;
    }
    if (i >= n || s[i] != '{') {
        return 0;
    }
    e = value_end(s, n, i, 0u);
    if (e == 0u) {
        return 0;
    }
    while (e < n && is_ws(s[e])) {
        e++;
    }
    return e == n && split(s + i, n - i, it) >= 0;
}

static void trim(const char **s, size_t *n)
{
    while (*n > 0u && is_ws((*s)[0])) {
        (*s)++;
        (*n)--;
    }
    while (*n > 0u && is_ws((*s)[*n - 1u])) {
        (*n)--;
    }
}

ShadowStatus shadow_compare(const char *expected, const char *actual, ShadowReport *report)
{
    const char *ec = expected;
    const char *ac = actual;
    uint32_t eline = 0u;
    uint32_t aline = 0u;
    uint32_t line = 0u;
    if (report != NULL) {
        memset(report, 0, sizeof *report);
    }
    if (expected == NULL || actual == NULL || report == NULL) {
        return SHADOW_INVALID_ARGUMENT;
    }
    for (;;) {
        const char *es = NULL;
        const char *as = NULL;
        size_t en = 0u;
        size_t an = 0u;
        int has_e = next_line(&ec, &eline, &es, &en);
        int has_a = next_line(&ac, &aline, &as, &an);
        int f;
        line++;
        if (!has_e && !has_a) {
            report->reason = SHADOW_SAME;
            return SHADOW_OK;
        }
        if (has_e) {
            trim(&es, &en);
            if (!object_line(es, en)) {
                report->bad_line = eline;
                report->bad_side = 1u;
                return SHADOW_BAD_JSON;
            }
        }
        if (has_a) {
            trim(&as, &an);
            if (!object_line(as, an)) {
                report->bad_line = aline;
                report->bad_side = 2u;
                return SHADOW_BAD_JSON;
            }
        }
        if (!has_e) {
            report->reason = SHADOW_EXTRA;
            report->line = line;
            report->seq = seq_of(as, an);
            snprintf(report->expected, sizeof report->expected, "%s", ABSENT);
            set_text(report->actual, sizeof report->actual, as, an);
            return SHADOW_OK;
        }
        if (!has_a) {
            report->reason = SHADOW_MISSING;
            report->line = line;
            report->seq = seq_of(es, en);
            set_text(report->expected, sizeof report->expected, es, en);
            snprintf(report->actual, sizeof report->actual, "%s", ABSENT);
            return SHADOW_OK;
        }
        f = walk(es, en, as, an, "", report, 0u);
        if (f < 0) {
            report->bad_line = eline;
            report->bad_side = 1u;
            return SHADOW_BAD_JSON;
        }
        if (f > 0) {
            report->line = line;
            report->seq = seq_of(es, en);
            return SHADOW_OK;
        }
    }
}

size_t shadow_describe(const ShadowReport *r, char *buf, size_t buf_size)
{
    int n;
    if (r == NULL || buf == NULL || buf_size == 0u) {
        return 0u;
    }
    switch (r->reason) {
    case SHADOW_SAME:
        n = snprintf(buf, buf_size, "no difference");
        break;
    case SHADOW_FIELD:
        n = snprintf(buf, buf_size, "line %u (seq %u), field %s: expected %s, got %s", (unsigned)r->line, (unsigned)r->seq, r->path,
                     r->expected, r->actual);
        break;
    case SHADOW_MISSING:
        n = snprintf(buf, buf_size, "line %u (seq %u): missing record, expected %s, got %s", (unsigned)r->line, (unsigned)r->seq,
                     r->expected, r->actual);
        break;
    default:
        n = snprintf(buf, buf_size, "line %u (seq %u): extra record, expected %s, got %s", (unsigned)r->line, (unsigned)r->seq,
                     r->expected, r->actual);
        break;
    }
    if (n < 0) {
        buf[0] = '\0';
        return 0u;
    }
    if ((size_t)n >= buf_size) {
        return buf_size - 1u;
    }
    return (size_t)n;
}
