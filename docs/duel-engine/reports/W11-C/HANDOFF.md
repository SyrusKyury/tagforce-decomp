# Handoff W11-C

- **Work ID and status:** W11-C, implemented, submitted for acceptance by the maintainer.
- **Author, coordinator and independent reviewer:** author an LLM agent (Claude Code) supervised by the maintainer
  SyrusKyury; coordinator the maintainer; independent reviewer not assigned. This is **not an independent review**.
- **UTC timestamp and authoritative claim reference:** 2026-12-22; claim SyrusKyury/tagforce-decomp#251.
- **Repository, branch, starting SHA and final SHA:** SyrusKyury/tagforce-decomp, branch `agent/W11-C`, starting SHA `28c66fb7`;
  the final SHA is the head of the pull request.
- **Claimed paths and actual changes:** duel/media/formats/{media_formats.h,media_formats.c,test_media_formats.c,test_vectors.inc,run_tests.py,inventory.csv,function-tests.csv}
- **Requirement IDs, test IDs and decision records:** see the part's row in `docs/duel-engine/SUBTASKS.csv`. No decision record.
- **Evidence with revision, symbol, fixture and confidence:** the synthetic fixtures and tests in the changed paths. No game data.
- **Behavioral change or preserved invariant:** media_probe walks PNG (signature, IHDR, color/depth pairs, chunk lengths, type letters, CRC-32 per chunk, PLTE rules, consecutive IDAT, IEND last, no trailing data) and JPEG (SOI, markers by length, one 8-bit SOF0/1/2 with dimensions before SOS, EOI last); GIF/WebP/ISO-BMFF are MEDIA_UNSUPPORTED, others MEDIA_UNKNOWN; MEDIA_BAD names fault and offset; no decoding, no allocation
- **Alternatives considered and failed hypotheses:** none beyond the choices named in the files.
- **Exact commands, tool versions, platform, seeds and exit codes:** Linux (Fedora), Python 3.13, gcc 15.2. python3 run_tests.py in duel/media/formats: 10 tests PASS, mapping (8,22), gcc strict only. Independent check: the PNG vectors (1x1, 2x3, palette, split IDAT) and a JPEG written by Pillow 11.1.0 all decode in Pillow and are accepted by media_probe with the same dimensions
- **Expected and observed results, first divergence and reproduction steps:** the commands above pass on the PR head.
  Negative cases covered: CRC check value, corrupted CRC, truncations, trailing data, missing/gapped IDAT, missing or forbidden palette, bad depth, zero size, every single bit flip of a 1x1 PNG (never valid with other dimensions), JPEG without SOF / arithmetic / 12-bit / zero size / no EOI, other signatures, bad args
- **Tests not run and reasons:** sanitizers; pixel data (the zlib stream, JPEG entropy data) is not decoded, so a file can pass here and still fail in a decoder (the worker handles that, W11-E); the JPEG marker walk does not check DQT/DHT contents; limits on dimensions are W11-D (a 2147483647 x 2147483647 PNG is structurally valid here); no fuzzing campaign was run
- **Dependencies, conflicts and blockers:** none.
- **Compatibility impact and rollback steps:** new files only under the claimed path; roll back by reverting the commit.
- **Next safe action:** W11-D: bounds on dimensions, pixels, frames, duration and memory applied to MediaInfo
- **Acceptance decision and evidence link:** the maintainer's blanket delegation (2026-12-22); not an independent review.

Use “not run” for missing execution evidence and “unknown” for unresolved semantics.

## C quality evidence

C code and function mapping: see the files above; where a part adds no C code this section does not apply.
