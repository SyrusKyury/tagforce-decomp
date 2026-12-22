# Canonical values for duel traces

Version 1. These rules make two runs of the same duel produce byte-identical trace lines, so a diff finds the first
real difference and not a formatting one. They apply to every line of a trace (see `../envelope/`).

| Topic | Rule |
|---|---|
| Encoding | UTF-8, no byte order mark, one JSON object per line, `\n` as the line end, no blank lines |
| Keys | Sorted by Unicode code point, no duplicates, no whitespace between tokens |
| Integers | Decimal, no `+`, no leading zero, no `-0`, no exponent. Unsigned fields stay within their width (u32 unless the schema says otherwise) |
| Large integers | 64-bit values (a seed, a hash word) are written as decimal **text**, because JSON numbers are not exact above 2^53 |
| Floating point | Not allowed anywhere. Fixed-point values are integers with the scale named in the field |
| Booleans | Not used in the envelope; use an integer 0 or 1 where a flag is needed |
| Null | Not allowed. A value that is absent is omitted (see below) |
| Strings | Unicode NFC, no control characters (U+0000 to U+001F, U+007F). The grammars of ids are in the schema |
| Ids | Ids are strings that match their grammar. A number is never an id, so `1` and `"1"` cannot be confused |
| Arrays | Order is meaningful and is kept. A set is written sorted ascending and without duplicates |
| Absent fields | Omit the key. Never write an empty string, 0 or null as "not set". Unknown fields are an error, not ignored |
| Digests | 64 lowercase hexadecimal characters (SHA-256) |

Counter-rule: the canonical form must never depend on map iteration order, locale, platform or pointer value.
