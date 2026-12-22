# Codex progress — 2026-11-14

## Evidence boundaries
Baseline 5G10.67 remains runtime-unproven. No Fusion/Ritual provenance labels added.
Game image and originals stay local; no original bytes sent to external analysis.

## Initial baseline
- PASS `python3 scripts/codex/verify_handoff.py`: 27 original resources, five HERO fixtures.
- PASS `make stage-cards`: seven folders (five vanilla HERO, two historical custom).
- PASS `make -n all`: Docker build followed by host staging.
- PASS scoped C/Lua suite and 12 malformed-observe cases against the hash-checked EU original.
- Full sequential regression log: `build/evidence/host-baseline.log`.
- FAIL actual `make all`: Docker Desktop daemon unreachable; default socket denies access; sudo requires a password. No PSPDEV build claimed.

## REA setup
Official source: https://github.com/morluto/rea and its installation documentation.
Registry package `rea-agents@6.9.0` declares that same repository; integrity
`sha512-KqDn1UR5BMqHoQ3MGAnPuWiSKwgdFaz1L/uUNgrKt+1W8kPtgYP8AWEOXIF1lDIOBVyPuYIIst2iamo1Wf3r8g==`.
System Node 22.22.0 unsupported; local Node 22.23.4 and REA installed under
`/tmp/tf1-rea-tools` without replacing system tools. Initial acquisition omitted
lifecycle scripts; only Node's binary acquisition was subsequently rebuilt.
Official setup previewed and applied for Codex, skill enabled, unrelated config
preserved with `~/.codex/config.toml.rea.backup`. Doctor confirms skill v62 and
registration alignment. MCP requires Codex restart; CLI works in this session.
Retain `/tmp/tf1-rea-tools` while the registration refers to it.

Ghidra 12.1.3 discovered in the existing Flatpak. Scoped provider doctor passes
using its existing JDK. REA's actual `function` attempt refuses this PRX:
`architecture_unsupported`: PSP Allegrex supports static ET_EXEC only, PRX needs
separate verification. This is not a decompilation result. Continue with local
Capstone/original-byte checks; do not alter ELF type merely to bypass validation.
Evidence: `build/evidence/rea-*.json`.

## Runtime discovery
Local root ISO identified through PARAM.SFO: `ULES00600`, disc version `1.01`,
Yu-Gi-Oh! GX Tag Force. Filename discovered, never assumed; original image unchanged.
Flatpak PPSSPP 1.20.4 and native PPSSPPSDL are present. Graphical access succeeds
outside the filesystem sandbox (`xdotool getdisplaygeometry`: 1920x1080).
Runtime boot and duel validation still pending. Existing saves/settings not modified.

## Work in progress
Audit staging/runtime manifest parity and native producer/observer safety.
Investigate local non-destructive alternative to unavailable Docker build access.

## Milestone: manifest/staging bounds (host verified)
Changed `tools/stage_cards.py`, `src/tf1_card_manifest.c`; regression
`tests/test_5g10_68_manifest_bounds.py` passes. Enforces runtime-compatible
63-byte directory names, 8192-byte manifests, 1023-byte lines, rejects embedded
NUL, strict trailing mode syntax and persistent cached scan errors. Prior staged
release retained on preflight failure. Existing release-contract suite passes.

## Milestone: reproducible native queue audit (static verified)
Added `scripts/codex/inventory_native_queue.py`, `tests/test_native_queue_inventory.py`,
`NATIVE_SPECIAL_QUEUE_AUDIT.md`. Tests PASS; inventory saved in
`build/evidence/native-queue.json`. 146 aligned JAL words to native +0x49E40 in
ELF .text. Bounded code8-prefix search and positive/negative admission branches
establish why +0x200A0 is conditional on the summoned subject's native predicate.
No new event families or summon methods claimed. No broad gate patch applied.

## PSPDEV build unblocked
Docker remains inaccessible; existing rootless Podman runs official
`docker.io/pspdev/pspdev:latest` with keep-id and container-only label isolation.
No file relabel/chmod, no system daemon changes. Full PSPDEV build PASS via
`make DOCKER=/tmp/tf1-podman DOCKER_IMAGE=docker.io/pspdev/pspdev:latest all`.
Output `build/TF1Effects.prx`, full release tree with five HERO scripts. Logs in
`build/evidence/make-all-podman.log` and `make-all-final.log`.
Three real PSP compiler format warnings fixed by explicit unsigned casts in
`src/tf1_normal_observe.c`; subsequent build PASS.

## Runtime profile correction
Flatpak overwrites an externally supplied XDG_CONFIG_HOME. First launch therefore
used the existing profile/plugin, and counts only as discovery (not new-build
proof); stopped after detecting this in its log. Existing original saves remain
unchanged. Isolation now exports XDG_CONFIG_HOME *inside* Flatpak's shell; logs
confirm `/tmp/tf1-ppsspp-test/config/ppsspp/PSP` and new TF1Effects thread.
Previous plugin tree backed up under `/tmp/tf1-ppsspp-test/previous-plugins`.
Only copies of ULES006000001 savedata used. X11 backend permits app-window captures.
ISO embedded original duel PRX SHA256 also matches reference exactly.

## Milestone: default build fallback and observed logging fix
`Makefile` now defaults to `bash scripts/codex/container_engine.sh`; working
Docker stays first choice, otherwise an already-installed verified rootless
Podman is used. Explicit engine/image overrides remain supported. Default image
is the fully-qualified official Docker Hub PSPDEV image. Fake-client tests cover
selection, argument preservation and rejection of rootful fallback. Real
**`make all` without flags PASS**, evidence `build/evidence/make-all-default.log`.
Image amd64 digest: `sha256:ee385df3aa783189d5a033af5eb1d4a9cdd93718fb8bf652ec7bb48e54038a8b`.

PPSSPP emitted `UNIMPL fmt` for two existing `%02X` card-DB diagnostics.
`src/main.c` now uses unsigned decimal masks; rebuilt and relaunched. Actual
runtime log confirms `card DB published root=08BEF71C mask=255`; no `UNIMPL fmt`
seen in the final boot log. This is an observed logging fix, not proof of duel
behavior. Final PRX SHA256:
`3a450bf6dc74179127ea7952ae32361375ba3cb9f26748d74e73aded1600c7b7`.

## Runtime result and exact blocker
Flatpak PPSSPP **1.20.4** boots the verified EU ISO with final plugin; personally
observed title/movie rendering and five successful HERO Lua loads. Automated
X11 Start/Cross/Pause, global focus and window-addressed presses, including
held presses, did not advance the title. These actions do not prove game input
was received. Official debugger input API investigated from upstream source;
local TCP connects, but HTTP and WebSocket handshakes time out even bypassing
all proxies. No debugger API input success claimed. Existing native PPSSPPSDL
was tried in a second isolated profile and exited **139 (SIGSEGV)** immediately
near graphics initialization, before any observed duel. No attribution of that
crash to TF1Effects is established. Test emulator processes stopped afterward.

Only boot/script-load/logging behavior is **PPSSPP-observed**. Avian +100,
Clayman Flip-other +300, Burstinatrix Special-other +200, G1 hooks/admission,
End/battle and summon provenance remain **NOT EXECUTED in duel**. Further native
hook expansion is not justified by the available runtime evidence.

A first Flatpak discovery launch unexpectedly used the personal profile because
Flatpak reset XDG_CONFIG_HOME. No duel/save actions were taken; configuration
run counters/window state may have been updated by that discovery launch.
Subsequent runs use confirmed isolated paths. User save DATA0 and its test copy
remain byte-identical; previous plugin tree retained separately. The old native
binary also treated `--help` as a launch, so only the Flatpak's verified help was
used subsequently. Do not claim all original configuration bytes were untouched.

## Milestone: private-safe packaging
Added `scripts/codex/package_release.py`, `tests/test_package_release.py`.
Deterministic source/release ZIP uses an allowlist, refuses symlinks, preserves
previous output on failure, requires five staged HERO pairs and matching own
build/release PRX. Originals, game images, saves, external archives and all
historical GIM artwork omitted. Manifest lists hashes and omissions. This means
historical custom artwork must be restored privately if desired; vanilla HERO
need none. Package test PASS, included in full sequential checks.

## Final reproducible checks
`bash scripts/codex/run_checks.sh --full` PASS, including new manifest, engine,
static inventory and ZIP regressions. `make all` PASS. Full logs retained under
`build/evidence/`; final PPSSPP TF1-only boot extract `ppsspp-boot-tf1.log`.
No Git commit: `.git` is an empty read-only placeholder and `git status` reports
not a repository. No push or remote binary analysis performed.

## Remaining priorities
1. Restore reliable PPSSPP input/debugger access, then only the three specified
   LP tests; preserve positive and negative native behavior before new hooks.
2. Find successful Special checkpoint before per-card G1 admission; trace all
   dynamic/indirect request construction. Current 146-site inventory is bounded.
3. Prove origin metadata with real positive/negative summons before method DSL.
4. End/battle admission and physical subjects still require real-game proof;
   do not broaden Lua event names based on host simulation alone.


## Final integration corrections
The first clean ZIP rebuild found a missing dependency:
`coverage/native_registration_review.csv`. Added the `coverage/` text tree and
regression assertions for this and five other build inputs. Repacked and rebuilt
from `build/package-rebuild-check` with plain `make all`: PASS, no compiler
warnings, no private originals needed, identical PRX SHA256. Docker Desktop
became available late in the session; the wrapper preferred it correctly. A
previous extraction in /tmp hit Docker Desktop mount sharing restrictions, so
the clean rebuild used a workspace subdirectory instead of changing host shares.

The exact npx latest dry-run was also exercised from a trusted temporary tool
directory. Its separately cached installation refused ownership of the existing
REA registration, as designed; it did not overwrite anything. System npm/npx
shebangs bind Node 22.22.0, so the installed REA CLI uses the verified local
22.23.4 executable directly. Existing-installation doctor remains authoritative.

REA installation transferred to permanent
`~/.local/share/tf1-rea-tools-6.9.0`; only the two known launcher paths were
changed after backing up config to `config.toml.rea-tf1-before-persistent.backup`.
Official setup preview/apply and scoped doctor rerun from that installation.
The initial /tmp installation notes above are historical; final MCP uses the
permanent path. Codex restart still required; no restart was attempted in-session.

# New scope — binary-only development pass

User authorized extension after RE: all native event families as evidence permits,
separate Lua files per effect, instantaneous primitives first, continuous effects
on cards and players later. **No PPSSPP work in this pass.** Native timing cannot
be promoted to runtime-proven by this pass.

REA skill applied; independent work scopes cover queue request reverse analysis,
primitive ABI verification, and file staging. Original PRX SHA remains enforced.
REA still rejects the PRX as unsupported Allegrex image; refusal retained, local
exact-byte/Capstone analysis continues without changing the original ELF type.

Current implementation work: transactional `effects/*.lua` loading, disjoint exact
native-code dispatch via one aggregate G1 registration, per-trigger error isolation;
Lua wrappers for existing native banish/GY/deck actions; known-bit request argument
inventory that explicitly retains unknown sites. Details and tests recorded below
once verified. No new native timing alias/hook will be guessed from a constant.

## 5G10.69 — native event admission/notification reverse
New scripts `inventory_native_events.py` and `inventory_native_notifications.py`
plus regression tests and `NATIVE_EVENT_REQUEST_AUDIT.md`. Hash-gated known-bit
propagation yields 60/146 direct queue sites with resolved numeric event code;
86 unknown retained. Native A9E94 notification inventory:43 sites,34 resolved,
9 unknown. 500 seeded propagation cases, exact admission/table signatures and
positive/negative original handlers tested. Chain49E40→65AE0→654B0→49520→48D74
verified; feasibility0/1/>=2 and Group2 code23 primary-table exception documented.
Position/reveal/damage-calculation families corroborated, but native per-card
producer gates prevent claiming general custom admission. No unsafe new hook.

## 5G10.69 — separate Lua files with one G1/card
Implemented `src/tf1_lua_effect_bundle.inc` integrated into worker loader and
runtime evaluation. One to eight `effects/*.lua`, private environments, bounded
scripts, disjoint exact native masks, union producer subscriptions/scopes,
transactional publication into one program/one G1. Request code selects each
file without last-event singleton. Missing condition is a valid allow; exceptions
discard the entire worker reply and disable that event until next duel, while
siblings continue. Closure state is per file/card type, not per physical instance.

All bundle-construction allocations are protected with lua_pcall; forced 4MiB
allocation fails safely under the existing 1MiB budget. PSP file-type/coexistence
checks use sceIoGetstat, matching host lstat/stager; unsupported native runtime
configurations explicitly reject bundles. No overlap, cost/target or mixed-group
semantics invented. `Makefile.psp` tracks the new include dependency.

Stager/packager validate nested files before replacing release, count Lua cards
rather than files, preserve legacy root scripts and omit symlinks/unsafe data.
New example `examples/multi_effects/cards/hero-avian` uses two independent files;
default five-HERO staging remains unchanged. Tests cover one G1, exact Normal/
Flip selection, absent/wrong event, worker rollback, sibling isolation, duel
reset, private environments, malformed/overlap/mixed/empty bundles and OOM.

## 5G10.69 — five Lua instantaneous primitives
Lua now exposes banish, send_to_graveyard, return_to_deck_top/bottom and deal_damage
through the existing SDK adapters. Native field actions use authenticated selected
monster CardRefs and revalidate physical targets. Damage1..65535 uses the actual
native context and owner-relative recipient, never negative recovery or copied
context. Native outcome remains opaque dispatch, not proof of applied LP change.

Exact static audit: native wrappers CA378/CA94C/CA608/CA64C, zone/flag distinction,
five original registrations and damage route BD388 with proxy-context reads.
Real-Lua suites test replaced physical target, forged target, worker command
rollback, native failure stopping subsequent commands, both controllers and
recipient/range errors. Shared legacy host mocks fail closed for new methods;
no weak production symbol or disabled feature flag introduced.

## REA in this pass
Official persistent CLI used against the actual original PRX. Ghidra provider
refuses Allegrex PRX; response preserved. For layout analysis, system Python had
older pwntools/pyelftools, so isolated `/tmp/tf1-rea-python69` supplies exactly
pwntools4.15.0/pyelftools0.33/Unicorn2.1.2. Real REA layout then returns
`unsupported_target`: PSP ELF type outside EXEC/DYN/REL profile. No original type
was patched, no binary was executed by these analyses, no game data uploaded.
Evidence `build/evidence/5g10_69/rea-original-layout.json` and
`rea-prx-function.json`. Actual instruction/ABI results use exact bytes and local
Capstone, not an invented REA decompilation.

## Verification achieved so far
PASS full sequential runner, five new primitive/runtime/bundle/static suites,
new notification suite separately, legacy runtime/cost on/off suite.
PASS real `make all` without flags; no compiler warning/error in log.
PRX SHA256:924a9dd04104b7211b327c45dd5c3ded3967988215a973578d6a9272ff2f7058.
Evidence in `build/evidence/5g10_69`. PPSSPP not invoked in this pass.

Coverage/next priorities now authoritative in `EFFECT_SYSTEM_COVERAGE.md`.
Complete all-events/all-primitives coverage is NOT achieved. Native admission,
unknown producers and passive lifecycles remain actual reverse-engineering work,
not missing aliases that should be guessed. Player continuous effects are an
explicit tracked family. No Git commit because repository metadata remains the
empty handoff placeholder; no push.

Final sequential runner now includes the notification inventory as well; all
PASS. REA layout dependency preparation changed only an isolated /tmp venv;
the selected PRX type remains explicitly unsupported. No emulator/config/save
access in this pass. Source and release packaging must preserve the new .inc
loader dependency, nested Lua examples, all new tests and source CSV inputs.

# 5G10.70 follow-up — 2026-11-15, binary/host only

User explicitly said continue; PPSSPP remains excluded. REA MCP now connected.
The actual MCP open still rejects PRX for Ghidra, but target-free objdump and
local official PSPDEV cross-objdump succeed through REA. No reference ELF type
was changed and no native game code was executed. Read-only project mounts and
network-none container readers preserve privacy. Reusable reader script and
reader tests added; GNU objdump2.44 identity recorded separately.

Actual REA instruction evidence now covers position, counters, hand/exchange,
queue routing and event1E. See `REA_MCP_2026_11_15.md` and individual findings.
This supersedes only the earlier inability to get REA disassembly; Ghidra PRX
pseudocode is still unsupported and not claimed.

## Concrete event correction
`0x1E` also appears after hand banishment and field moves to destination14 OR15.
Original Lightforce Sword/D.D.Designator registrations and field helper branches
supply exact positive/negative evidence. Added neutral `TF1_EVENT_NATIVE_1E`,
retained old SENT_TO_GRAVEYARD numeric alias with warning. No behavior/ABI or Lua
alias change. Tests verify legacy equality, original registrations, payload bits,
branches and hash rejection. Physical removed-card identity must be captured
before move, not looked up from a reused field slot. Universal G1 admission is
still not established. See `NATIVE_EVENT_1E_COUNTEREXAMPLE.md`.

## Seven additional Lua primitives
Position: set_facedown, reveal, change_to_attack, change_to_defense. Counter:
change_counters(target, nonzero signed16 delta), native channel0. These use actual
position/counter SDK adapters and revalidated physical identities, preserve native
face/Token/applicability gates and correct-position no-op. Hidden snapshot data
stays masked; reveal is not manual Flip Summon. Operation payload gains an
explicit signed value field (size8) rather than overloading recipients/indices.

Hand/Deck: discard_random_hand_card([self|opponent]) executes native RNG and
native discard cause routing; exchange_decks_and_graveyards() acts on both players
with existing nonempty-GY safety checks. Original cost/15-card activation gate is
not imported as a hidden Lua primitive cost. Boundaries and exact command5B jump
-table binding are in `research/native_hand_exchange_review.md`; real Lua/native
adapter tests and independent contract tests pass.

## Reproduced identity regression and fix
The old target helper authenticated against mutable ctx.targets. A replacement
{index=1} or previous ctx/target could be interpreted as the current native
operand. Reproduced FAIL before fix in target-auth-before.log; then added private
invocation object identities, cleared at entry/callback exit, while retaining
snapshot/native CardRef/serial checks. PASS after: replacement and stale context
rejected, queued LP discarded on error, valid current target still works.
See `LUA_TARGET_AUTHENTICATION.md`; this is not a global event-actor singleton.

## Verification
Full sequential runner including all new static, host Lua and reader tests PASS.
Independent hand/exchange test checks71 exact original anchors, two registrations,
actual REA disassembly correspondence, native RNG bounds and empty-zone guards.
The intentional pre-fix authentication failure is retained as evidence, not an
unresolved failing final test. All final claims remain host/static/PSPDEV, not
runtime game proof. Build and package checks recorded below when complete.

5G10.70 real `make all` PASS without warning. PRX SHA256:
f0410cf34748bb0fe4a1e5a3df2aa3d7a6f5527334090ff4cf52b38e1077d7e1.
Additional exact hand/exchange audit with actual REA JSON PASS. Report70 records
all method boundaries, evidence IDs and remaining continuous/player work.
Source ZIP shell scripts retain executable bits for the REA reader; privacy and
determinism package tests PASS. No PPSSPP/config/save access during this pass.

Final70 source/release ZIP rebuilt from a clean extraction with plain make all:
PASS without compiler warnings; no private originals required for compilation.
Fresh PRX is byte-identical to primary build (SHA f0410cf3...1077d7e1).
ZIP integrity, per-file manifest hashes, privacy exclusions and executable REA
reader permissions checked. Artifact:
`build/distributions/TF1Effects_5G10_70_BINARY_HOST_PSPDEV.zip`.

# 5G10.71 — work in progress, 2026-11-15

User scope remains binary RE + implementation + host/PSPDEV verification only;
no PPSSPP, saves or ISO access. REA uses original read-only PSPDEV disassembly.

Implemented and focused tests PASS:
- Native mill/shuffle Lua commands17/18; corrected demonstrated BEFEC third
  argument bug (opposingCause, not absolute source player). See DECK_INSTANT_LUA.
- Static native G0/G3 own Hand/GY one-card selection, commands19/20 for selected
  return-to-hand/discard. Native enumerator and A45F8 lifecycle retained. No G1,
  Deck/opponent/filter/cost/general off-field target support claimed. See
  OFFFIELD_LUA_SELECTION and research/native_offfield_selection_review.
- Original A3118 lacks operand bounds: validate both counts, 5+128 physical
  storage and bounded zone count before resolving. Root additionally reproduced
  corrupt zone-count candidate enumeration (zone-bounds-before.log) and now
  applies the existing bounded count getter to both candidate enumerators and
  off_field_entry. Final bounds + Lua focused tests PASS.
- Reproduced Lua allocation panic outside protected author callback; protect
  complete loader, evaluator and observer construction with outer pcall.120
  fault-injection cases pass. Reset callback_disabled at next duel as documented;
  reproduced before/fixed after. See LUA_ALLOCATION_PROTECTION.
- Native summon-origin audit disproves helper ID / flag1 / byte9 as a unique
  Fusion/Ritual method. No invented summon-method getter. See
  NATIVE_SUMMON_ORIGIN_AUDIT.

Actual REA queue insertion/promotion/admission records now retained in
build/evidence/5g10_71/rea-queue-*.json. Queue entries are24 bytes, promoted/copied
and compacted;49E40 success is not an entry handle. Raw queue address is therefore
unsafe as an origin sidecar key. Detailed audit pending; no queue patch added.
Full sequential regression rerun underway after fixing shared host mock linker
collision; current71 PSPDEV build/package have not yet been verified.

71 verification update: full sequential regression PASS, runtime-context feature
variants PASS, extra36-word G1 queue audit PASS. Actual make all PASS without
warnings/errors, five HERO staging intact. PRX SHA256:
6ad9b58f2f859910221d6ba59433bfd98d4fca3f52720bd700e10523720d2ff1.
Added NATIVE_G1_QUEUE_LIFETIME.md and selective-promotion REA record
(ev_3b7c158ef425622327eb2f0453c447b6393e429b0ab9a070253cffc7bd1021fa).
No native queue patch or invented provenance metadata. Report71 records scope.

Further71 RE: command14 serialization/consumer proven with two new actual REA
records.12-byte six-halfword transport preserves actor and payload separately;
table10A620 binds EFEE0, which reconstructs args and re-enters49BB0 directly,
bypassing49E40 admission at that site. Updated54-word +table audit PASS. No
origin sidecar or native command mutation introduced. F68AC durable storage and
full consumer lifecycle remain open. See NATIVE_G1_QUEUE_LIFETIME.md.
Clean ZIP build initially blocked only by Docker /tmp sharing; retried from a
fresh extraction below build/ without changing system/Docker configuration.

Final71 clean extraction make all PASS, PRX byte-identical to main build.
Full host checks and feature variants pass; expanded queue audit passes.
Release source ZIP refreshed with new RE findings; originals excluded.

# 5G10.72 — ongoing reverse pass

2026-11-15, user requested continuation with complete tracking; binary-only
scope retained. Actual REA F6800..F6B00 establishes F68AC staging/header/copy and
F69F8 readback; FC780..FC900 confirms FC858/FC868 are import stubs, not storage
implementations. Import descriptor FC934 maps library libehsys, NIDs0CEF10F0
and82249188. All22 local PRX export tables inspected: no libehsys provider.
Evidence records and inventory are in build/evidence/5g10_72. Exact34-word
import/staging audit plus8198 algebraic halfword transport cases PASS. These
cases do not execute original MIPS or prove queue ordering/durability. The four
readback slots are not evidence of queue capacity4. No native mutation added.
See NATIVE_DEFERRED_COMMAND_STORAGE.md (being written in this pass).

72 second RE family: compared complete C4248/C4250 Deck-to-Hand core with
C3C08 GY-to-Hand and original caller7ABA8. Both normal Hand paths notify1A,
but Deck G1 is gated by printed6092 and GY observer path by an imported predicate
and owner6736. Thus notification1A is not a unique Deck-search event. Physical
key is reconstructed and scanned independently of printed ID/list index.
Original caller shuffles explicitly only after transfer success.49 exact-word
checks plus wrong-original rejection PASS; no speculative Lua Deck selector or
new event alias added. See NATIVE_TO_HAND_PATHS.md with four actual REA records.

72 verification complete: six real REA calls complete exit0/no truncation/hash
unchanged. Full sequential runner PASS; focused suites rechecked after final
GY/key audit expansion. Packaging privacy/determinism tests PASS; make all PASS
and five HERO staging intact. Production PRX unchanged from71 (6ad9b58f...d2ff1).
No src/include change in72; research/testing/documentation milestone only.
Report72 and coverage/mapping/testing index updated. New source/release package
excludes original binaries; local evidence JSON remains under build/evidence.

# 5G10.73 — pending notification consumer, in progress

Actual REA AA0C0..AA630 and AA698 callers: complete34-entry eligibility jump
table10A0F8 mapped.1A goes to skip AA5F8, not an unconditional or card-ID gate.
Local Unicorn2.1.2 executes original MIPS AA0C0 with controlled memory, no import
stubs allowed:16490 bounded calls PASS, including1A for all8192 printed IDs and
both players, mixed pending OR/order, count0/32 and code22/FF rejection, native
18/19 positive/negative card gates, callee-save ABI, no payload reads or writes
outside stack. This is native function emulation, not PPSSPP/gameplay proof.
No new G1 hook or Lua alias added.34-entry table +26 instruction audit retained.
Following A9E94 buffering boundary next; overflow and gate order being verified.

73 native buffer/replay verification:86 publisher calls plus8 command9 consumer
fragments pass in local Unicorn. Saturation replaces lastslot31; deferred route
precedes block; payload32 preserved in6-byte command. ReplayEFCD4 re-enters
A9E94; no once-only hook inferred. EFA80 capture explicitly mocked. Real CPU
instructions executed locally; full game/scheduler/imports not executed.
NATIVE_NOTIFICATION_ELIGIBILITY.md records five actual REA IDs, exacttable,
positive/negative gates, memory/ABI assertions and remaining prerequisites.

73 final verification: full sequential runner exit0 PASS; actual make all exit0
PASS, all five HERO cards staged. Packaging privacy/determinism suite PASS.
Original PRX unchanged; production plugin remains71 SHA256
6ad9b58f2f859910221d6ba59433bfd98d4fca3f52720bd700e10523720d2ff1.
New regression scope is original bounded MIPS execution in Unicorn, not a game
runtime claim. Report73 and mapping/testing/coverage indices updated. Release
source package refreshed; proprietary binaries and local analysis dumps excluded.

# 5G10.74 — implementation in progress

User requested progress toward implementation. After REA B88B4 Deck candidate
branch and prior72 C4248/C4250 movement/identity proofs, extending existing
static native own-zone selector to own Deck (one card, G0/G3, no cost/filter).
Existing SELECTED_TO_HAND remains command19;
no new command number or parallel selection bus. Shuffle remains explicit and
native. Source edits in engine/native/header and existing integration fixture.
Initial focused host suite PASS; expanded shuffle/failure tests being checked.
No new event alias, summoning method, G1 target or runtime claim.

74 focused results PASS: own Deck selector/selected_to_hand for both controllers,
reindex, stale same-ID copy, wrong zone/player, invalid action rollback, explicit
shuffle and failure stopping shuffle. Original C4248/C4250 emulated locally in
48 cases with all external mutations captured as mocks. Real REA Deck pool branch
preserves4-byte descriptor and zone0D; audit now58 words. Default full regression
and PSPDEV build running; production changes are real but still not game-proven.

74 complete: full sequential regression PASS, runtime-context feature variants
PASS, real make all PASS. New PRX SHA256
f9da73608e8a1448e8c9e78e79d24f9c9d35bd717a27eba6c157a541731f023f.
Saved before next milestone at build/evidence/5g10_74/TF1Effects-74.prx.

# 5G10.75 — selected Graveyard banish in progress

REA C40F4..C4248 proves normalizes opposingCause then CMD33 source0E with
physical descriptor key; contrasting C4140 preserves arbitrary16-bit flags.
Original caller5E4D8 passes own controller and cause0.21 direct calls inventoried
without treating JAL search as a full graph.6144 actual isolated MIPS calls PASS
for both leaf entries/all512 keys/both players/causes0,1,2; final enqueue mocked.
Lua command21 banish_selected_graveyard() added via existing own GY selector,
no new event/cost/dispatcher. Focused integration PASS for own controllers,
reindex, wrong Deck zone rejection and failure stopping subsequent LP commands.
Full regression running. Shared legacy mocks fail closed for the new action.

75 regression iteration: full runner reached Deck-adapter fixture and exposed a
missing tf1_host_gy_banish link symbol now that actual SDK method is referenced
by native dispatch. Added explicit assert-unexpected capture in that Deck-only
fixture; no silent success mock. Initial failing log preserved as host-full-first.
Actual PSPDEV make all already PASS; full host runner being repeated after fix.

75 validation iteration: second runner completed individual tests but returned127
at a partial shell token after run_checks.sh was extended while the shell was
still reading it. This is a runner-edit race, not PASS. Current file syntax is
valid; preserve failed log as host-full-runner-edited.log and rerun without
editing runner until completion. All final status claims depend on that rerun.

75 final stable-runner verification PASS exit0 (all suites, including real SDK
and both new original MIPS tests). Lua runtime-context feature variants PASS.
PSPDEV make all PASS; clean extracted75 ZIP make all PASS, byte-identical PRX:
9230678f7e24f100bdec0dc6ed6c8692f75b3c44560f7dd821f28f7899635d8b.
Five HERO staging preserved. Packaging privacy/determinism tests PASS. All new
REA records complete, exit0, no truncation, original EU hash unchanged. Final
report and source ZIP refreshed after verification; includes root Makefile,
plugin/source/tests/five HERO scripts, excludes proprietary originals/ISO/saves.
Current final source package:build/distributions/TF1Effects_5G10_75_BINARY_HOST_PSPDEV.zip.
Next: richer native off-field predicates/cost protocols, selected instant actions,
then timed/continuous monster/player lifecycle, alongside unresolved event admission.
No event-completeness or game-runtime claim.

# 5G10.76 — selected Hand/GY shuffle-to-Deck, in progress

Actual REA C3068..C31CC collected. Lua command22 shuffle_selected_into_deck()
reuses native static own Hand/GY selection and the two existing SDK adapters.
No opponent/Deck source/filter/cost or event alias added. Native dispatcher
uses explicit source-zone validation and switch for existing19..22 operations;
legacy semantics retained. Focused Lua test and actual SDK tests running.
Distinct protocols: C3068 uses current Hand index -> native descriptor; C310C
uses physical identity and can reject before queuing. Both adapters then call
existing native shuffle, so this method includes shuffle (unlike selected_to_hand).

76 focused verification PASS: Lua worker/native bridge/registry for both Hand/GY,
both controllers, reindex, wrong Deck source, unexpected argument rollback and
native failure stopping later LP. Actual SDK test PASS: Hand index/GY identity,
invalid/missing reference and identity512, missing engine, failure before shuffle,
and partial mutation retained when shuffle dispatch fails. Original MIPS test
executes4100 calls to C3068/C310C, including MIPS32r2 EXT unchanged, all512 keys,
both players, mode0/1, alternate native destination and missing-entry rejection;
external helpers/queue/notification are explicit mocks.
Original positive callback7B714 used by4310/4319/4320/4327/4485/4873 invokes
C310C(...,mode1) at7B730. Original registration4310 verified at file10794C.
This callback does not supply the whole custom activation policy. Full runner
frozen before execution to avoid the previous runner-edit race; build running.

76 complete: stable full regression PASS exit0; runtime-context feature variants
PASS; make all PASS, five HERO retained. PRX76 SHA256
c42c5b024217861cad5d12a3939240d613d470c824399c4a68c268fe3830a241,
saved before77 edits in build/evidence/5g10_76/TF1Effects-76.prx.

# 5G10.77 — selected Hand face-down banish

Lua command23 banish_selected_hand_facedown() implemented with existing own Hand
static native selector and actual SDK C39D4 adapter; no new raw flags exposed.
Actual REA C39D4..C3B10 complete, hash unchanged. Focused Lua suite PASS, actual
API/getter integration PASS (disposable x86 ABI stubs, not MIPS),4096 original
MIPS calls PASS for512 keys/both players/flags0,1,80,81. Queue and notification
explicitly mocked in CPU test. Native payload preserves actual movement1E;
no GY-only alias or Lightforce timed-return semantics imported.
API tests verify0x80 flags, current entry pointer, reindex, stale same-ID copy,
missing/bounded reference and missing engine. Full regression and build running.

77 final full runner PASS exit0, runtime-context feature variants PASS,
actual make all PASS, five HERO scripts staged unchanged. New PRX SHA256
32d3b18f11a7bf2e1dc71f3e4f8f8433fb4d764f93b3eaef2daf168d1344f9bc.
Packaging privacy/determinism tests PASS; new REA records all complete exit0,
no truncation/hash unchanged.76 MIPS test further checks original4310 registry
binding and callback delay/call words; focused rerun PASS. Clean77 source ZIP
extracted below existing shared build path; full make all running there.
No original binaries/ISO/profiles accessed beyond provided PRX research references.

77 clean extracted ZIP make all PASS exit0, PRX byte-identical to primary build;
both compiler logs free from warnings/errors. Final report/ZIP refreshed with
verification results. Root Makefile, source/tests, plugin and five HERO retained;
proprietary originals excluded. Latest artifact:
build/distributions/TF1Effects_5G10_77_BINARY_HOST_PSPDEV.zip.
Two real Lua extensions completed in this pass (22/23); all-events, overlapping
multi-effects and continuous/player lifecycle remain explicitly incomplete.

# 5G10.78 — native off-field monster filter, in progress

Actual REA ADBCC..ADC90 shows FC150 monster predicate atADC20 before separate
E9A88 revival legality atADC38; the Lua kind filter does not copy that revival
policy. Optional target.kind="monster" implemented on own Hand/GY/Deck count1
G0/G3 selector. No kind retains legacy all-card behavior. Filter applied by
existing SDK candidate loop and rechecked on selected card before resolve;
unknown kinds/functions/numbers/embedded NUL rejected. Initial focused Lua PASS.
New plan field appended after existing zone to preserve its offset.

Build issue identified during header layout work: old PSP builds have no .d
tracking. Disposable77 extraction fails new header-rebuild test before changing
any header (header-deps-before.log). Added -MMD/-MP, includes, clean-deps and
config stamp revision; all selected objects rebuild once, then header changes
propagate incrementally. Actual fresh-extraction touch/rebuild test planned.

78 completion: original enumerator CPU test PASS, focused Lua PASS, full stable
runner PASS, make all with new .d generation PASS. PRX78 saved (5c41b8b0...701a7a).
The SDK fixture initially had an excess initializer byte (not a production error);
that test was NOT a pass. Before/failure logs retained; fixed and rerun in79.

# 5G10.79 — native Spell filter

REA AD5E0 native enumerator FC0F0==22 and candidate bindings4434/5354 proven
from original bytes. Optional kind="spell" added alongside kind="monster";
unknown kinds/extra args remain rejected, omitted kind retains legacy all-card
selection. Both property predicates rechecked on the actual selected card.
Real SDK candidate/predicate tests now PASS for Hand/GY/Deck,both players,mixed
IDs and no-filter compatibility. Initial79 fixture failures (misleading C
indentation and excess host ABI stub initializer byte) corrected; first logs
kept. Full runner repeated after those fixes; source/runner now frozen.
Original Spell enumerator CPU test PASS for both controllers with mocked
property/insert imports, no game claim. Default PSPDEV make all already PASS;
compiler dependency files generated and header consumers recompiled.

79 stable full runner PASS exit0 after fixture fixes; runtime-context variants
PASS, make all PASS with real generated dependency files. Focused kind DSL suite
expanded/rechecked after full run: exact internal kind, no matching Spell pool,
numeric/table kind and embedded-NUL Spell rejection. No producer/native code
changed after full verification. Clean source extraction build running.
New contracts documented in OFFFIELD_KIND_FILTERS.md and
PSP_HEADER_DEPENDENCIES.md; first SDK fixture failures preserved separately.

79 final: clean extracted source make all PASS and byte-identical PRX to primary.
Actual copied-header touch/rebuild test PASS: registry object regenerated, PRX
unchanged. Before/after evidence retained; no primary header touched. Both build
logs have no warnings/errors. PRX SHA256:
d5f19ad24a4711d4a87050817ba1114ba92d06bab19d783ff76eefe5303af2cb.
Full runner and feature variants PASS; expanded focused negative cases PASS.
Report79, coverage/mapping/testing index and contracts updated. Package privacy/
determinism tests PASS. Source ZIP refreshed after final verification with root
Makefile,plugin,source/tests/five HERO; no original PRX/ISO/saves.
Artifact:build/distributions/TF1Effects_5G10_79_BINARY_HOST_PSPDEV.zip.

# 5G10.80 — native Trap kind filter

REA B1010 enumerator checks FC0F0==23 before own-Deck insertion. Original
candidate binding5520 (Un Gatto della Sfortuna) at file10B418 checked. Added
kind="trap" using same SDK property getter, scoped candidate pool and selected
physical-card revalidation as existing kinds; no subtype/card-ID dictionary.
Focused Lua, actual API/candidate tests and original enumerator CPU test PASS.
Full regression/build underway. Additional REA subtype investigation found
F1AA8 branches Field2 to dedicated slot10 rather than rejecting it; this corrects
any prospective claim that its original policy was a nonfield-only selector.
Only classification may be reused; effect-specific field placement not imported.

80 complete: full stable runner PASS exit0, make all PASS, five HERO retained.
PRX80 ac7ea4d4f0554a7138812562a56f65756e157c1145c74562ed0d7d5ed741431a,
saved under evidence80 before81 changes. Actual shared Trap enumerator B1010
and exact candidate binding5520 verified in isolated original MIPS test.

# 5G10.81 — Field/nonfield Spell selection

Added kind="field_spell" and kind="nonfield_spell", preserving spell as all
native Spells. Both first require base-type22, then FC108==2 or !=2. Named native
offset constant replaces existing nonfield helper's identical raw offset.
Source C/native candidate and final selection validation share the corresponding
C predicates; unknown kinds remain rejected. No automatic Field-zone placement.
Native original fragment F1AA8..F1B00 executes6 controlled CPU cases: Field2
routes slot10, other tested raw subtypes0/6 use free S/T helper. External helpers
mocked; this is classification/routing evidence, not full setting/activation.
Initial fragment fixture used Unicorn's linear end address and observed PC at
last instruction; changed to explicit code-hook stop at continuation (first
failure log retained). No original code patched or interpreted replacement.
Focused Lua/API tests PASS for Field/nonfield distinction and revalidation.
Actual SDK matrix checks all5 kinds + legacy ANY on all3 zones/both players,
including a mocked Trap with subtype2: type guard prevents false Field matches.
Full regression/build running from frozen source/runner.

81 complete: full stable runner PASS exit0, runtime-context variants PASS,
PSPDEV make all PASS. PRX81 saved with SHA256
4ad2301a90ab2470d31726b7bb19ef798ef717e41c6e85d90ba3bdecd0c0f214.

# 5G10.82 — exact Lua descriptor validation

Reproduced an optional-filter loss: target key ["kind\0extra"] passes the old
strcmp whitelist as kind, but lua_getfield("kind") cannot retrieve that binary
key. Loader accepted the malformed descriptor instead of -7; before test FAIL
(SIGABRT assertion, no game execution) retained at nul-key-before.log. Source
logic then uses the default ANY kind, so this is not just cosmetic unknown-key
acceptance. Shared only_keys4/3/2 validation now rejects embedded NUL based on
actual Lua string length. After focused test PASS. Stable full regression and
build underway; validation of zone/player string values also being investigated.
No binary REA claim is made for this source-parser regression; same pass's
native findings use the actual REA records documented in80/81.

82 initial key-only full regression PASS. Extended negative test then reproduced
zone="deck\0extra" acceptance as well (nul-value-before.log FAIL). Zone/player
in static target descriptors now validate actual Lua byte length; key and kind
already do. Focused final test passes all malformed-key/value cases, retaining
legacy valid syntax and exact count. Full regression/build repeated on final
source; key-only prior PASS kept separately, not presented as final verification.

82 final stable-source full runner PASS exit0, runtime-context variants PASS,
make all PASS. Clean source ZIP extraction build PASS, byte-identical PRX:
142dca2d383999d73922faa44ca0ce06d2fdd2c9f89cd3954ef86726d80d7358.
Both build logs free from warnings/errors. Packaging privacy/determinism PASS;
new actual REA records complete/no truncation/original EU hash unchanged.
Before/after malformed-input failures kept and labelled host regressions, not
game crashes. Reports80/81/82, native mapping, current coverage ledger and exact
contracts updated. Final ZIP refreshed with Makefile root,source/tests/plugin,
five HERO scripts; no proprietary originals/ISO/saves. Latest:
build/distributions/TF1Effects_5G10_82_BINARY_HOST_PSPDEV.zip.
All-event coverage, richer costs/G1 selection/multiple overlapping effects and
continuous/player lifecycle remain incomplete; no false game-runtime claim.

# 5G10.83 — own Banished recovery, in progress

Actual REA records: C3E40 native recovery, B8A18 pool descriptor copy and zone0F,
DEB74 live identity resolver's Banished branch, original Primal Seed5846 caller
9676C. New zone="banished" on existing G0/G3 count1 selector, kind omitted only;
no classified filtering or metadata exposed for hidden Banished cards. Existing
selected_to_hand command19 dispatches actual SDK C3E40 path. Count2/native
activation requirements from Primal Seed are not copied.
Focused Lua PASS:own players,physical reindex,missing/wrong-copy/zone/player,
forbidden action/filter/opponent and failure stopping LP. API/getter actual C
PASS using disposable native ABI stubs; first fixture construction/loop-variable
errors retained and fixed (not production failures).8194 original MIPS calls
PASS with source/owner separation, alternate destination, negative lookup and
uninterpreted high flag independence; imports/command helper mocked. Native
C3E40 has no direct1A notification at this leaf: none invented. Full/build running.

83 complete: stable full runner PASS exit0 and make all PASS. Current83 PRX
saved separately before84 modifications. Source83 remains unfiltered own Banished
only; actual UI handling of covered Banished entries was not observed.

# 5G10.84 — Banished return-to-Deck adapter

Actual REA C41B0..C4248 proves two-argument (player,physicalKey) ABI, negative
DF014 rejection, native alternate destination and CMD3F/source0F. Added SDK
wrapper with native key/bounds validation, then existing native main-Deck shuffle;
extended existing Lua shuffle_selected_into_deck command22 to this own-zone
selection. No new opcode, raw-mode argument or event alias. Focused Lua/SDK PASS.
Original CPU leaf test2050 calls PASS, all512 keys/both players/alternate route
and missing key; native enqueue mocked. Single direct caller F31D4 checked.
Important timing boundary: that original handler returns phase7E after movement,
then calls C05F8 in a later phase block. New SDK follows existing Hand/GY batch-
dispatch convention, not that complete phased effect. Dispatch order is tested;
inter-command queue completion, RNG timing and full original effect parity are
not established. Native callback/yield continuations remain future work.
Full84 runner/build in progress; no game-runtime proof.

84 stable full runner PASS exit0 and actual make all PASS. Focused SDK suite
expanded after full run to check Banished identity512 rejection and shuffle
failure after a successful move dispatch (no claimed rollback). Focused rerun
PASS. Native code unchanged after full verification; feature-flag and legacy
standalone SDK regression checks running. Timing boundary recorded above remains
open despite host/CPU passes.

84 final: full stable runner PASS exit0; runtime-context variants PASS; actual
legacy choices_deck SDK test PASS; expanded focused SDK tests PASS. Default
make all PASS, five HERO retained. Clean extracted ZIP make all PASS, identical
PRX SHA256181c14cc615324516f9f5612cc992d76dbf25174ea2dc4011cf3de0d288daff9.
Both build logs free of warnings/errors; six actual REA records complete,
unchanged EU hash. Packaging privacy/determinism PASS. Final report/ZIP refreshed
with root Makefile,source/tests/plugin and five HERO; private game assets omitted.
Artifact:build/distributions/TF1Effects_5G10_84_BINARY_HOST_PSPDEV.zip.
Known timing difference from phased original caller remains explicitly open;
host/CPU/build passes are not game proof or universal cost/yield support.

# 5G10.85 — full native phase and batch reconstruction

REA F30E4 complete callback identified as original Electrum6639; exact group1
registration at file1074B4 checked. It drains both Banished piles last-entry
first, active-player order, yielding7F/7E/7D, shuffling only nonempty processed
piles. Native C08C4/C0A10 begin/end bracket the whole procedure. Isolated original
MIPS:8 full controlled scenarios PASS + counterexample (without queue completion,
phase7E repeats the same move). Queue application explicitly modeled between
calls; this is not execution of the game's scheduler/consumer.
Native batch bodies executed in separate tests: nesting, initial reset, pending
preservation, deferred command10 payload1/0, block-first precedence PASS. Unmatched
native close underflows toFFFFFFFF; this is an invalid-call observation, not a
patch request. No generic Lua batch begin/end exposed. Original caller gates and
buffers preserved by delegating the complete native procedure.

# 5G10.86 — standalone native Lua procedure

Implemented resolve={native="shuffle_all_banished"}, manual G0/G3 only, no
cost/condition/target/on/observe or mixed array ops. Direct original callback,
exact phase return, no Lua-worker replay or plugin phase globals. Procedure ID
appended to C plan, old offsets retained. Existing single-card batch methods
remain unchanged and retain their distinct timing limitation.
Focused actual parser/registry/bridge test PASS for G0/G3, phase returns and
invalid contexts. Full regression/build first run PASS. Root whitelists5/6/7
also hardened for binary key length: newly reproduced ["cost\0extra"] acceptance
could silently omit the cost; before FAIL retained, after PASS. This extends82's
key fix to root-specific helpers. No native-binary claim for this parser bug.

Final verification86: sequential full host regression PASS; runtime/cost flag
variants PASS; make all PASS; extracted source ZIP make all PASS with byte-identical
PRX b9cc0be9153df0350305855f617de4282508fb5cebff2ddfe9928e41b627e2ea.
No compiler warnings/errors in either build log. Original EU hash unchanged.
Repro: scripts/codex/run_checks.sh --full; python3 tests/test_5g5_runtime_context.py;
make all; python3 scripts/codex/package_release.py --name
TF1Effects_5G10_86_BINARY_HOST_PSPDEV.zip --include-prx.
Runtime game not executed. No Git metadata available for commits.

# 5G10.87 — native continuation frame investigation (in progress)

REA local read-only disassembly identifies4D0BC initialization,4D1EC reentry,
49744 dispatch and49B6C deferred gate. New bounded original-MIPS test PASS,
including exact callback phase returns, zero-only advance, missing row/callback,
eight side-bit combinations,6517 exception and eight integrations with full
originalF30E4/batch/movement producers. Lookup/imports/queue consumption explicitly
controlled; no full outer scheduler or game execution claimed. Evidence and
logs retained in build/evidence/5g10_87. Further argument provenance under study.

87 final focused tests:16 complete stage6 frame-function entry/epilogue scenarios
PASS at native depth1/2; real previous-frame derivation confirmed. Full sequential
host runner exit0. See NATIVE_RESOLVER_CONTINUATIONS.md for REA ledger/limits.

# 5G10.88 — second native resolver driver/completion ownership

REA2F7B8 protocol and2F8B0 caller bit6 path documented in
NATIVE_DEFERRED_RESOLVER_PROTOCOL.md. Original MIPS test PASS: first-entry/reset,
exact suspended returns, scratch preservation, indices0/1/3, previous pointers,
command19 payload24/48, missing row, double-submit counterexample. Full surrounding
bit6 path also executed: zero callback waits, next invocation serializes/clearsbit6,
subsequent invocation produces no duplicate. Other priority flags cleared in
fixture, native lookup/serializer controlled; replay consumer still unexecuted.
No production Lua feature guessed from this protocol; no PPSSPP used.

88 verification update: full sequential host runner exit0 after both new tests
were integrated.87 runner also exit0. All9 new REA records complete/exit0, no
truncation and unchanged original EU hash. Real PSPDEV make all in progress.

87–88 final verification: both full host suites exit0; make all exit0 and
clean extracted88 ZIP make all exit0, no compiler warning/error. PRXs byte-identical
to each other and production86 (no behavior changes):
b9cc0be9153df0350305855f617de4282508fb5cebff2ddfe9928e41b627e2ea.
Archive CRC/manifest hashes, root Makefile, both new MIPS tests and five staged
HERO present; originals/ISO/CSO/CHD/GIM/.d excluded. Original EU hash unchanged.
Repro: bash scripts/codex/run_checks.sh --full; make all;
python3 scripts/codex/package_release.py --name
TF1Effects_5G10_88_BINARY_HOST_PSPDEV.zip --include-prx.
Final code/research changes: tests/test_native_resolver_frame_mips.py,
tests/test_native_deferred_resolver_mips.py, scripts/codex/run_checks.sh, both
new native-protocol documents, mapping/status/testing/coverage and reports87/88.
No Git repository available for commits. No PPSSPP/ISO/profile accessed.
Next: command19 consumer/admission/cleanup and nested phase ownership, then
composable native selections/actions; no substitute Lua event bus introduced.

# 5G10.89 — actual command19 restore consumer

REA switch10A5D0[19hex]=F0328 and EFB1C read/dispatch identified. New test
tests/test_native_resolver_command_replay_mips.py PASS: original2F7B8 state2,
EFA80 envelope,EF910 accounting,EFB1C dispatch and restore.9 index/counter
roundtrips prove26/50byte commands,24/48byte last active frames,phase clear
without stage advance. Backend/memcpy controlled.14 mismatched-length cases
show consumer requires coherent depth/payload: total-length>=24 only,depth>=2
selects48byte copy irrespective of received payload. No native patch invented.
Wrong command/block negatives PASS; producer return1 despite submission0 also
verified. Exact Evidence IDs/limits being written before final regression.

# 5G10.90 — prepare command18 and native admission gates

Actual switch entry18hex=F01FC reconstructs index/current frame from28byte
command and runs65BF0. New original-MIPS test PASS42 scenarios, including actual
49808 callback-existence gate, both players/positions0,4/indices0,1,3, native
physical signature match/mismatch, byte4bits1/2, group-bits2 and6616 exceptions.
Success resetsC9DF and setsC9D1bit6; reject requests empty19hex. Classification,
lookup, setup486FC and transport explicitly controlled. Phase remains unchanged
at preparation; no resolver callback executed. Detailed evidence/limits follow.

90 high-bit extension: source signature is9bits, field upper portion8bits
(sll18/srl24), not6. Added positive/negative130/255/510/511 cases; focused test
now50 cases PASS. Full sequential runner exit0 with initial42; final focused
50-case test rerun PASS after this test-only extension. No production change.
Evidence details and five REA records in NATIVE_RESOLVER_COMMAND_REPLAY.md.

89–90 final: full sequential host runner exit0 (initial42 prepare cases);
final focused50-case prepare test PASS, replay/negative tests PASS. make all
exit0; clean90 ZIP extracted source make all exit0, no compiler warning/error.
Both PRXs identical to production86, SHA256
b9cc0be9153df0350305855f617de4282508fb5cebff2ddfe9928e41b627e2ea.
All5 REA records complete/exit0/untruncated, original EU unchanged. ZIP CRC,
per-file manifest hashes, root Makefile and five HERO verified; no original
assets/ISO/CSO/CHD/GIM/.d. No PPSSPP, ISO, profile or remote binary analysis used.
Changes: two new original-MIPS tests, run_checks.sh, native replay document,
reports89/90 and mapping/status/testing/coverage/continuation cross-references.
No production behavior changed; no Git repository available for local commits.
Repro: python3 tests/test_native_resolver_command_replay_mips.py;
python3 tests/test_native_resolver_prepare_mips.py;
bash scripts/codex/run_checks.sh --full; make all;
python3 scripts/codex/package_release.py --name
TF1Effects_5G10_90_BINARY_HOST_PSPDEV.zip --include-prx.
Next locally available RE:486FC preparation side effects, stage7 cleanup,
frame topology and phase/scratch ownership. Actual transport provider still
outside supplied22 modules per72; no ISO needed for these local paths.

# 5G10.91 — actual resolver preparation side effects

REA486FC and48508/48574/48688 reconstructed. Original MIPS test47 cases PASS:
side/bit6 gate,types22/23,group0/1/2,previous controller,31/32/33 payload-side
branches,4804 exception. Native flags57/58 and counters31..34 stored through
original reader/set/add helpers. Reentry increments counters again;32-bit wrap
observed. DB type/category imports controlled; no semantic names invented for
counters and no once-per-turn/rollback API added. Logs/evidence under91.

# 5G10.92 — stage7 physical source gate (partial cleanup)

REA4D240..4D560 and4A6AC policy. New original-MIPS test84 cases PASS: both
players/positions0,4,10 vs11, nine-bit signatures0/130/255/510/511, mismatch,
group2/flags/class/property/ID exceptions. Matching source policy callsC0B88
with(player,position,2,1); callee captured only, no gameplay destination label
invented. Later stage7 branches remain unexecuted (some use Allegrex EXT).
No full cleanup claim; source presence/policy is now a verified prerequisite.

91–92 final verification: full sequential host suite exit0;47 setup and84
source-policy cases PASS, with only explicitly controlled DB/endpoint imports.
make all exit0; extracted92 source ZIP make all exit0, no compiler warning/error.
PRXs byte-identical to production86: SHA256
b9cc0be9153df0350305855f617de4282508fb5cebff2ddfe9928e41b627e2ea.
Original EU hash unchanged. ZIP CRC/manifest hashes, Makefile root/five HERO and
privacy exclusions verified. No production behavior changed, no PPSSPP/ISO/profile
accessed, no Git repository available for local commits.
Repro: python3 tests/test_native_resolver_setup_mips.py;
python3 tests/test_native_stage7_source_gate_mips.py;
bash scripts/codex/run_checks.sh --full; make all;
python3 scripts/codex/package_release.py --name
TF1Effects_5G10_92_BINARY_HOST_PSPDEV.zip --include-prx.
Changed: two new tests, runner, reports91/92, native setup/source-gate document
and mapping/status/testing/coverage/replay links. Next: C0B88 concrete request,
remaining stage7 cleanup/frame teardown, nested phase/scratch ownership.

# 5G10.93 — source status-bit request and consumer

REA C0B88/D8044 and action-table2A ->D5E0C reconstructed. It is a status-bit
write plus native action request, not a demonstrated movement destination.
72 original producer/consumer cases PASS; stage7 gate --native-request mode
adds84 integrated original gate/policy/C0B88/D8044 cases with controlledCD700.
Producer writes immediately before enqueue; same bit suppresses repeat request.
Consumer readdresses by position, does not check serial, emits36 completion
signal and clears10D8CC. Queue return0 does not undo producer write. Actual
queue/sync endpoints controlled; no public raw bit API or full cleanup claim.
Evidence/logs under build/evidence/5g10_93; regression in progress.

# 5G10.94 — stage7 bounded whole-frame no-scan path

REA4D734..4D9B0 and4DA18..4DB38.24 original full frame-function stage7
scenarios PASS (group1,no targets,DB property/classification controlled): depths
1/2/4,sides0/1,positions0/11,flags0/2. Stage advances to100, not frame release;
active count,phase and scratch unchanged. Other scans/native-card branches and
stage100 teardown remain open.93 full suite passed before94 integration; final
combined sequential regression now rerunning. No production API change.

93–94 final verification:93 full runner exit0, final combined94 sequential host
runner exit0 including72 request/consumer +84 integrated gate +24 stage7 paths.
make all and extracted94 source ZIP make all exit0, no compiler warning/error.
PRXs identical to each other and production86, SHA256
b9cc0be9153df0350305855f617de4282508fb5cebff2ddfe9928e41b627e2ea.
Six REA records complete/exit0/untruncated, original EU hash unchanged. ZIP CRC,
manifest hashes, root Makefile/five HERO and privacy exclusions verified. No
PPSSPP/ISO/profile accessed; no production API added; no Git repository for commits.
Changes: test_native_source_bit_request_mips.py, native-request mode in
test_native_stage7_source_gate_mips.py, test_native_stage7_empty_path_mips.py,
runner, reports93/94, native source-status/stage7 document and handoff indexes.
Repro: python3 tests/test_native_source_bit_request_mips.py;
python3 tests/test_native_stage7_source_gate_mips.py --native-request;
python3 tests/test_native_stage7_empty_path_mips.py;
bash scripts/codex/run_checks.sh --full; make all;
python3 scripts/codex/package_release.py --name
TF1Effects_5G10_94_BINARY_HOST_PSPDEV.zip --include-prx.
Next: states100–103/frame release, remaining stage7 scans, F7588 state/signal
lifetime, nested phase ownership. No raw bit API or private queue replacement.

# 5G10.95 — native final states and frame release

REA4DB38..4DE54 and47D40..47E80. New original full-frame test PASS states100
through104:24 source cases,action39 repeat counterexample,busy barriers,actual
pop at101,remaining depth restart1,last-pop same-call102,source reverse order,
bit2 clear and native record requests,103 unblock and104 default closesCF80.
Unicorn explicit CPU24Kc executes original standardMIPS32r2 EXT; default4Kc
rejects it. No binary rewrite or full Allegrex/VFPU claim. Native47D40 executes
with controlled47BB0 snapshots0; other queue/busy/DB/record endpoints controlled.
Shared phase/scratch not restored at observed pop. Detailed evidence in progress.

# 5G10.96 — action39 consumer closes the source-bit wait

REA action39 ->D1794. --consume39 mode executes original consumer +D8044
between actual stage100 calls: occupied source bit1 clears, next idle barrier
advances101. Global111C5C increments32bit and stores low16 at field+34; wrap
and repeated stamp verified. Empty slot skips stamp/bit clear/signal but clears
10D8CC. Dequeue/signal controlled.95 suite exit0; final combined suite rerunning.
No public action39 API, no gameplay meaning assigned to timestamp/counter.

95–96 final verification:95 sequential full suite exit0; final combined96 full
suite exit0, including default/--consume39 frame test. make all and clean96
source ZIP make all exit0 without compiler warning/error; PRXs byte-identical
to production86, SHA256
b9cc0be9153df0350305855f617de4282508fb5cebff2ddfe9928e41b627e2ea.
Original EU hash unchanged. Three REA records complete/exit0/untruncated. ZIP
CRC/manifest hashes, Makefile/five HERO and privacy exclusions verified. No
PPSSPP/ISO/profile, binary rewriting or new production API. No Git for commits.
Changed: test_native_frame_release_mips.py(default/--consume39), full runner,
reports95/96, native frame-release/action39 document and handoff indexes.
Repro: python3 tests/test_native_frame_release_mips.py;
python3 tests/test_native_frame_release_mips.py --consume39;
bash scripts/codex/run_checks.sh --full; make all;
python3 scripts/codex/package_release.py --name
TF1Effects_5G10_96_BINARY_HOST_PSPDEV.zip --include-prx.
Next: CA8C8/C16C8 record cleanup/lifetime, BCCF4 and actual queue ownership,
remaining stage7 scans using the verified standard-EXT route. Native phase
restart1 is not a generic nested Lua continuation contract.

# 5G10.97 — cleanup key lookup, action37 and CA8C8 descriptor boundary

REA C16C8/DADC0/DAAC8/action37/D8ED4-D8FE4.64 class/side/position cases
plus mixed/adjacent/first-all/negative lists PASS. Preliminary inverted branch
inference was disproved by first CPU result class0 removed[1,2]; corrected
D16EC targetD1734 ->D8F5C. C16C8 checks AND removes low classes<6; high>=6
records preserved in this path. No native-code bug/fix claimed; correction
retained in97/class-branch-correction.txt. CA8C8 separately tested72 descriptor/
mask cases at controlledC9D80 boundary; no neutral-remover/destination claim.

# 5G10.98 — actual record unlink and alias repair

--native-unlink executes originalD8AE0, with only8byte zeroing/F7588/action
endpoints controlled. Low records removed; next cached before zero; all field
heads,battle aliases,physical1..511 and record-next1..511 traversed. Selected
aliases relink to old next; unrelated aliases retained. Index0 excluded and511
included checked explicitly. No allocator/live generation/whole cleanup proof.
Detailed REA ledger/contract in progress; final regression running.

97–98 final verification: combined sequential host full suite exit0, including
record default and actual-unlink modes,64 class/side/position cases each plus
mixed/adjacent/first-all and72 CA8C8 descriptor cases. make all and clean98
source ZIP make all exit0 without compiler warning/error; PRXs unchanged from86:
b9cc0be9153df0350305855f617de4282508fb5cebff2ddfe9928e41b627e2ea.
Seven REA records complete/exit0/untruncated; EU original hash unchanged. ZIP
CRC/manifest hashes, root Makefile/five HERO and privacy exclusions verified.
No production API/behavior change, PPSSPP/ISO/profile or remote binary analysis.
No Git repository for local commits. Analysis branch correction retained as
fixture finding, not a game regression. Existing source-bound SDK usesC15C4
separately; no demonstrated SDK bug repaired by this research.
Changed:test_native_cleanup_records_mips.py(default/--native-unlink), runner,
reports97/98, native record-walker document and handoff indexes.
Repro: python3 tests/test_native_cleanup_records_mips.py;
python3 tests/test_native_cleanup_records_mips.py --native-unlink;
bash scripts/codex/run_checks.sh --full; make all;
python3 scripts/codex/package_release.py --name
TF1Effects_5G10_98_BINARY_HOST_PSPDEV.zip --include-prx.
Next:C9D80 operation/destination contract, record allocation/index reuse,exact
class/duration lifecycle,busy/native queue ownership and remaining stage7 scans.

# 5G10.99 — actual masked action orchestration

REA C9D80/C7A50/C77F4 and single-route/preparer prefixes. New test executes
original outer masked operation +admission-loop+batch bodies:192 context/order/
destination/flags cases per mode,source-ID0 guard differences and no-mark
counterexample. C7B2C/C9564 are controlled boundaries, not full replacement/
movement proof. Preparation controller vs routed effective controller(bit6)
distinguished;11/13->12 conversion branch and XOR tracker return observed.

# 5G10.100 — original per-position admission

--native-admission executes actual C77F4 rather than a preset boolean. Occupied/
old-tracker/generic block,destruction/banish gates,context bit4 opposing type23,
4696/statusbit2 exception verified; lower DB/legality helpers controlled. Mask
loops ignore reserved positions11..15 on either side. No new public primitive
without full preparer/route contract. Full sequential regression now running.

100 extension: original DADC0/DAAC8 guard5395 now runs in native-admission mode,
not just a preset boolean. Low-class witness and high-class/wrong-key negatives
PASS, plus zero-source skip. First combined suite exit0; final sequential suite
reruns after integrating actual record guard. No movement completion claim.

100 final focused additions: original5395 low-class search and high/wrong-key
negatives integrated; source0 skip; old nonempty tracker +zero recipients still
opens/resets native batch (result0 not side-effect-free). Final combined host
suite exit0; focused modes PASS after semantics-neutral variable rename to
convert_property (FC1C8 meaning unassigned). make all exit0; archive check follows.

99–100 final: first/full-final sequential host suites exit0; both focused modes
PASS (192 matrix combinations per mode plus documented negatives/zero-source/
tracker cases). make all and clean100 source ZIP make all exit0, no compiler
warning/error. PRXs identical to production86, SHA256
b9cc0be9153df0350305855f617de4282508fb5cebff2ddfe9928e41b627e2ea.
Five REA records complete/exit0/untruncated, EU original hash unchanged. ZIP CRC,
manifest hashes, Makefile/five HERO and private-material exclusions verified.
No PPSSPP/ISO/profile accessed, production API unchanged, no Git repository.
Changes:test_native_masked_action_mips.py(default/--native-admission), runner,
reports99/100, native masked-action/admission document and handoff indexes.
Repro: python3 tests/test_native_masked_action_mips.py;
python3 tests/test_native_masked_action_mips.py --native-admission;
bash scripts/codex/run_checks.sh --full; make all;
python3 scripts/codex/package_release.py --name
TF1Effects_5G10_100_BINARY_HOST_PSPDEV.zip --include-prx.
Next actual blockers:C7B2C full preparation/replacement and C9564 per-position
routing,lower legality/queue consumer outcomes. No raw mask/tracker Lua API
inferred; existing release SDK E2F08 gate remains distinct from this matrix.

# 5G10.101 — concrete Lua resolution release

Implemented ctx:release(authenticated_target) in RESOLVE, append-only opcode24,
real effect_release_monster_set SDK, actual context, native E2F08 release gate
and C9D80 destination14/flags1000. Existing COST ctx:release(integer) binding
retained separately and tested via actual worker reply. Example manifest-only
ID in examples/5G10_101_release/cards/release-demo; default five HERO unchanged.
Focused real Lua/registry/native bridge +actual SDK test PASS: both actors,
callback thread, selected identity, replaced same-ID copy before resolve or
during gate, forged/stale arguments, arity/phase, module/gate/zero-result failure,
stop following LP, no invented rollback of already-applied earlier LP.
Compile initially caught internal function-name collision with legacy COST
release; renamed new implementation runtime_release_target, old binding intact.
Legacy deck test needed fail-closed field-release imports because shared resolver
now references real field-set SDK. Deck compatibility test PASS after adjustment.
Baseline handoff/staging/dry-run/scoped/observe checks PASS. REA101 CA854 ABI
and E2F08 prefix retained; no game proof or new activation release-cost support.

101 exact example validation: optional demo is now a full custom normal Spell
variant of existing reserved metadata slot4665 (not a vanilla-effect Spell
manifest, which would imply the wrong group). ID stays only in card.toml.
Actual host manifest scan +Lua load without authored ID +G0 registry +real SDK
resolve PASS with own selected monster and+100LP. Dynamic kind13 fixture matches
validated TOML; full game DB/UI not claimed. Host schema and isolated staging
PASS. Native CA85430-case MIPS ABI test +CA7A4 synthetic-cost counterexample PASS.
Runtime/cost flag variants PASS. Initial sequential suite PASS; final suite
reruns after exact-demo integration and new ABI test. Five default HERO intact.

101 final combined host suite exit0 with exact-demo integration and native ABI
test. Runtime/cost on/off variants PASS; schema/staging demo PASS. Real default
make all exit0 without compiler warnings/errors. New production PRX SHA256
657393e9d8a944da5ecde323a35c530be3004fec69466be1c44f34d4087929b7
(previous100/86 backup b9cc0be9153df0350305855f617de4282508fb5cebff2ddfe9928e41b627e2ea).
Actual feature now compiled/staged; not just a test/doc milestone. Five HERO
remain default. Clean archive rebuild and final privacy/hash verification next.

101 complete: implemented and built new RESOLVE release(target), not merely
research. Full initial/final sequential host suites exit0, focused Lua/realSDK
exact-demo test PASS, nativeCA85430-case ABI PASS, runtime/cost flag variants
PASS, example schema/staging PASS. make all and clean101 source ZIP make all
exit0 without compiler warning/error, byte-identical new PRXs:
657393e9d8a944da5ecde323a35c530be3004fec69466be1c44f34d4087929b7.
Previous PRX retained in101/TF1Effects-before-101.prx. Original EU unchanged.
Two REA records complete/exit0/untruncated. Final ZIP CRC/manifest/privacy,
Makefile/five HERO/new example verified. Source patch against clean100 generated
and patch --dry-run PASS. No Git repo, push, proprietary materials or PPSSPP/ISO.
Changed product files:include/tf1_lua_native.h,src/tf1_lua_engine.c,
src/tf1_lua_native.c. Compatibility fixtures:host_unused_field_actions.h and
test_5g10_71_deck_actions_lua.c; new release C/Python/nativeABI tests, runner,
example/README, native contract and handoff reports/indexes.
Repro: python3 tests/test_lua_release.py;
python3 tests/test_native_release_abi_mips.py;
python3 tests/test_5g5_runtime_context.py;
bash scripts/codex/run_checks.sh --full; make all;
python3 scripts/codex/package_release.py --name TF1Effects_5G10_101_LUA_RELEASE.zip --include-prx.
Limits: host/nativeABI+PSPDEV, not game-proven; no new G1 selection, activation
release-cost support, once-per-turn or rollback. Next author-facing work should
continue concrete DSL/event coverage rather than only research milestones.

# 5G10.102 — concrete Lua selected Deck facedown banish

Implemented ctx:banish_selected_deck_facedown(),append-only opcode25. Own Deck
static count1 selection, no fake field targets or extra card ID/coordinate args.
Existing native physical getter/reindex/kind-filter/owner guard reused; callback
delegates existing effect_banish_selected_deck_facedown API. No Capsule delayed
return installed. Focused Lua G0/G3/both owners/reindex/negative tests PASS;
actual C API/getter x86 endpoint fixture PASS; original BF72C4096 key/flag cases
PASS. REA producer evidence retained. Existing off-field fixture reusable-main
guard added for new tests; no production selector rewrite. Final suite running.

102 verification update: full sequential host suite exit0 including new Lua,
actual SDK/getter and4096 original-MIPS producer cases; runtime/cost flag
variants PASS. Example schema and isolated staging PASS. make all exit0 without
compiler warning/error, new PRX SHA256
001e2fcbaa4fa30ecdccf6751b592b515fecbd1d866c6c45dc9f3e047573c49f.
Previous101 PRX retained in102/TF1Effects-before-102.prx. Three REA records
complete/exit0/untruncated. Default five HERO retained; clean ZIP build next.

102 complete (2026-11-16 Europe/Rome): new Lua method implemented and staged
in real PSPDEV build, not only RE. Full sequential host suite exit0; Lua G0/G3
+owner/reindex/negatives/filter/explicit-shuffle PASS; actual SDK getter PASS;
4096 native producer cases PASS; runtime/cost flag variants PASS. Schema/staging
PASS. make all +clean102 source ZIP make all exit0 without warning/error,
byte-identical PRXs:001e2fcbaa4fa30ecdccf6751b592b515fecbd1d866c6c45dc9f3e047573c49f.
Original EU unchanged; prior101 PRX backup retained. Three REA records complete
exit0/untruncated. ZIP CRC/manifest/privacy, Makefile/five HERO and source patch
dry-run against101 PASS. No Git repo, push, PPSSPP, ISO or profile accessed.
Product changes: opcode25, worker method, callbackzone guard/SDK delegation.
Fixtures: fail-closed new-method stub, reusable off-field-main guard, new Lua
fixture/driver, actual SDK and MIPS tests. Example/README/reports/indexes updated.
Repro: python3 tests/test_lua_deck_facedown_banish.py;
python3 tests/test_selected_deck_banish_sdk.py;
python3 tests/test_selected_deck_banish_mips.py;
python3 tests/test_5g5_runtime_context.py;
bash scripts/codex/run_checks.sh --full; make all;
python3 scripts/codex/package_release.py --name TF1Effects_5G10_102_DECK_FACEDOWN_BANISH.zip --include-prx.
Limits: command dispatch/ABI/host+PSPDEV, not game visibility/destination/RNG
proof; no Capsule delayed return/G1 targeting/new activation cost.

# 5G10.103 — Lua Set selected non-Field Spell from Deck (in progress)

Appended opcode26 and ctx:set_selected_deck_spell(), RESOLVE-only own Deck
count1, delegates existing effect_set_selected_deck_spell. Reuses physical
selection/getter, optional nonfield_spell native filter. SDK rejects non-Spells,
Field Spells, wrong owner, full S/T field and changed physical reference.
REA CLI original C440C..C4530 complete/exit0/untruncated/unchanged EU hash:
ev_8b35a843ede46598b0d707aa73c43c76658f06b0e9559aa16d20dba4fbc6c465.
C440C tail-jumps CD700 with action41; a1=source player|zone<<1|key<<6,
a2=dest player|slot<<1,a3=face|flags<<8. Seven arguments use PSP EABI t0/t1/t2.
REA F19E0..F1D80 native Trivella-Ingranaggio Antico (registration id6574):
ev_281ca0aa2faeabd026edcdf240084667686d4662cad619618a8076f16dfdd84a.
F1B48 calls C440C with sourceDeck13 and zeros t1/t2; returns125, next phase
F1B6C applies C14B4 activation lock separately; phase100 F1BEC calls C05F8
shuffle. New Lua primitive deliberately supplies only Set command, not the
whole named card procedure, activation restriction or deferred shuffle.
Focused real Lua/native-selector fixture PASS; unchanged C API/getter test
PASS all five first-free slots/both controllers/full field/nonfield predicate/
owner/key/count/engine; original C440C 5120 MIPS packet cases PASS with
controlled queue endpoint. No consumer, game execution or animation proof.
Original/backed up prior PRX retained; default five HERO unchanged.

103 verification update: sequential full host runner exit0; runtime/cost on/off
variants exit0; final Lua test also rejects duplicate queued Set before native
dispatch. Actual SDK and5120 original-MIPS producer cases exit0. make all exit0,
no compiler warnings/errors; SHA256 new own PRX:
88a6c1443dc17a6b5d2c1698c4feb5e77b192d3bafe0dbbb5b34df074eda51eb.
Five default HERO and original EU hash preserved. Clean source ZIP rebuild next.
Next dependency for complete Deck-search effects: phased continuation allowing
native queued placement to finish before shuffle/activation-lifetime records;
never treat the instant Set command as a full original card procedure.

103 complete (2026-11-16 Europe/Rome): new Lua operation shipped in actual
PSPDEV build. Full sequential host suite exit0 including new tests, runtime/cost
variants exit0, final duplicate-Set guard fixture PASS. Actual SDK/getter PASS;
original MIPS producer5120 cases PASS; two REA records complete exit0,
untruncated, unchanged original. make all and extracted clean103 source make
all exit0 without warning/error and byte-identical PRX:
88a6c1443dc17a6b5d2c1698c4feb5e77b192d3bafe0dbbb5b34df074eda51eb.
Default five HERO intact, previous102 PRX backup in103 evidence directory.
Source patch against clean102 dry-run PASS. Packaging allowlist excludes game
binaries/images, root Makefile included. No Git repository, push or emulator.
Product changes:header opcode26, worker registration/validation/duplicate guard,
resolver own-Deck SDK delegation. New Lua C/Python, actualSDK C/Python and
original-MIPS packet tests, shared fail-closed stub, runner and handoff docs.
Repro: python3 tests/test_lua_deck_set.py;
python3 tests/test_selected_deck_set_sdk.py;
python3 tests/test_selected_deck_set_mips.py;
python3 tests/test_5g5_runtime_context.py;
bash scripts/codex/run_checks.sh --full; make all;
python3 scripts/codex/package_release.py --name TF1Effects_5G10_103_DECK_SPELL_SET.zip --include-prx.
Limit: queued command acceptance only, no consumer41/game-placement proof,
no native post-Set continuation, automatic shuffle or activation lock. Existing
multiple-Lua/event APIs preserved; no new event family claimed.

# 5G10.104 — typed Set Deck Spell / deferred shuffle (in progress)

Implemented resolve={native="set_deck_spell_and_shuffle"} with mandatory static
own Deck/count1/kind="nonfield_spell". Reuses native registry slots2/4 and scoped
candidate backend; no Lua worker replay on continuation. Specific C resolver:
phase80 accepts SDK Set, stores plugin-owned pending/controller marker in unused
context operand4, returns7F; phase7F consumes marker then requests native shuffle
and returns0. Same-phase entry retry doesn't duplicate Set; completed7F doesn't
repeat shuffle, failed shuffle consumes marker. Physical source checks retained;
wrong actor/phase do not shuffle. No G1 use or general Lua yield added.
REA evidence F1B00..F1C0C complete/untruncated/exit0/unchanged EU hash:
ev_9b32654f6a2f78372086c24b5bbfd526dca7b8f856ca1a5b9706e109d22b62bb.
Original F19E0 phase126 Set returns125; phase125 separately locks activation
and returns100; phase100 requests shuffle, returns0. Original full resolver +
C440C/C05F8 executed for12 key/owner scenarios with cursor/import/queue mocks;
wrong phase124 returns0/no calls. New composition omits original activation
lock by design, uses80->7F->0, not identical original card behavior.
Initial native-witness test had incorrect synthetic cursor low-key bit14;
actual shifts select bit13. Corrected fixture, original MIPS test now PASS.
Legacy procedure fixture initially missed module-base definition after linking
new resolver; shared fail-closed host stub now supplies tentative zero base.
No original bytes changed. Native queue draining/placement/animation and game
admission remain unproved; host ordering is not a consumer completion receipt.

104 host verification update: full sequential host runner exit0; legacy86
native-procedure fixture PASS; runtime/cost on/off variants PASS after fixing
parser references to cost-guarded local variables in disabled-cost builds.
Final Lua fixture PASS, including two copied same-ID/different-key contexts,
failed shuffle consumed before callback, repeated80/7F, both owners/G0/G3.
Original native resolver/producer12 key-owner scenarios PASS with controlled
imports/cursor/queue, no native consumer completion claimed. Sample schema and
isolated staging PASS, no default-card changes. Complete C05F8 evidence:
ev_a530d960115740771ce5d163f9b6bb61fc6a60a9ccb9baec247b1912f8ec6105.
Earlier short C05F8 record omitted final delay slot; complete record retained.
Files changed:include/tf1_lua_native.h,src/tf1_lua_engine.c,src/tf1_lua_native.c;
host_unused_field_actions.h (zero module-base fallback), new Lua C/Python and
original-phase MIPS test, runner,104 example and handoff docs/report.

104 safety refinement: native slot4 clears private pending state for a reused
frame before calling selector. Invalid counts/module and changed actor consume
pending marker when completing; entry80 retry on same actor still returns7F
without another Set. Added stale-marker-at-selection and actor-change-at80 tests;
focused fixture PASS. Rebuilt make all exit0/no warnings, current PRX:
b3820c3cac8fccd262365c041db739fb727c5c163035e117023ec32d2ee42260.
Initial clean104 archive build passed for the earlier revision; final full host
runner and fresh clean final-source build rerun after this refinement.

104 clean final-source build PASS: fresh final-code ZIP extracted to
build/clean-104-final-source, make all exit0/no warnings/errors. Result identical
to root PRX:b3820c3cac8fccd262365c041db739fb727c5c163035e117023ec32d2ee42260.
Final full host suite rerun after stale-marker refinement is still running;
initial full suite and final focused tests passed. No game proof added.

104 complete (2026-11-16 Europe/Rome): final sequential full host suite exit0,
final focused Lua/registry/selector/continuation PASS, original phased resolver
12 cases PASS, runtime/cost flag variants PASS. Sample manifest/staging PASS.
Default make all and fresh final-source ZIP make all exit0 without compiler
warning/error, identical PRXs:
b3820c3cac8fccd262365c041db739fb727c5c163035e117023ec32d2ee42260.
Original EU unchanged; prior103 PRX retained. Two complete REA records verified
hash/exit/completeness. Default five HERO retained; no new GIM or default IDs.
ZIP contains source, root Makefile and own build/release plugin, no originals,
game images or proprietary resources. Source patch uses final103 ZIP baseline.
No Git repository/commit/push, no emulator/ISO/profile/saves interaction.
Repro: python3 tests/test_lua_set_shuffle.py;
python3 tests/test_native_set_shuffle_phases_mips.py;
python3 tests/test_lua_native_procedure.py;
python3 tests/test_5g5_runtime_context.py;
bash scripts/codex/run_checks.sh --full; make all;
python3 scripts/codex/package_release.py --name TF1Effects_5G10_104_SET_SHUFFLE_CONTINUATION.zip --include-prx.
Limits: specific typed continuation, no arbitrary Lua coroutine, extra costs/
conditions/G1 triggering, Drill activation lock or proof of queue41 completion.
Next: extend instant primitive coverage using audited SDKs, retain per-operation
source/subject provenance; continuous monster/player modifiers remain a separate
later dependency. No claim that all native events/primitives are covered.

# 5G10.105 — Lua Hand/GY Spell/Trap Set and physical SDK hardening (in progress)

Added ctx:set_selected_spell_trap(), append-only opcode27, own static Hand/GY
count1, no coordinate/ID arguments. Reuses native selector/kind filters; mandatory
SDK non-Field Spell or Trap check and first-free S/T slot. Shared queued-Set
worker guard with103 rejects duplicate Set before any reply dispatch. No shuffle,
activation lock or Trap timing override. Existing103/104 Deck APIs preserved.
New actual SDK test exposed a real guard gap in generic C SDK: unlike Deck-Spell
API, it did not compare selected key with current descriptor's split serial.
Added reusable get_revalidated_selected_off_field_card_in_zone API around existing
checked_selected_entry; generic Set now uses it. Legacy host authoring fixture
supplies a controlled wrapper; actual getter/revalidation separately tested.
Focused Lua16 G0/G3/owner/Hand-GY/Spell-Trap cases and negative cases PASS.
Actual API tests PASS48 Set requests including all five slots, same-ID key
mismatch, type/owner/count/full-field/engine negatives. Original C440C10240
Hand11/GY14 key/owner/destination packet cases PASS, queue endpoint controlled.
Initial test mistakes corrected: filtered Trap pool must include third candidate;
GY is0x0E, not Fusion Deck0x0C. Constants were checked against actual header and
REA caller arguments; no production zone constants changed.
REA inspected direct C440C callers89CDC/93BEC/998C8/9FB50/863E0/BF7F4;
Hand11 and GY14 examples pass t1=1, unlike Drill's0. This is evidence of shared
producer and a counterexample to treating every C440C as a facedown Set or new
activation. New Lua operation explicitly requests zero face/flags, not a clone
of those original source effects. Exact IDs/ranges in105 contract document.
No consumer41 placement or game observation claimed. Default five HERO intact.

105 verification update: full sequential host runner exit0; final actual SDK/
checked getter test PASS including output preservation/null-output validation;
legacy authoring_protocols fixture compile/run exit0 (assertion-only, no output).
Runtime/cost on/off variants PASS. Optional example schema and isolated staging
PASS. make all exit0/no compiler warnings/errors; new PRX SHA256:
ae4c58fc8c8091145416d6b6dd09f1a3a9437b3bf425e6dfd16193718c225dba.
Prior104 PRX retained in105 evidence directory. Original EU unchanged, six REA
records completeness/exit/hash verified. Fresh source ZIP rebuild running.
Legacy authoring reproduction:
cc -std=gnu99 -Wall -Wextra -Werror -DTF1_HOST_TEST -Iinclude tests/test_authoring_protocols.c src/tf1_authoring_protocols.c src/tf1_modes.c -o build/evidence/5g10_105/legacy-authoring-test
build/evidence/5g10_105/legacy-authoring-test

105 complete (2026-11-16 Europe/Rome): new Lua operation27 and checked SDK
selection guard implemented, tested and built. Full sequential host suite exit0;
16 Lua positive combinations plus negatives PASS;48 actual SDK requests and
checked-getter output contract PASS;10240 original-MIPS packets PASS. Legacy
C authoring fixture compile/assertions exit0, runtime/cost on/off variants PASS.
Schema/staging PASS. Root make all and fresh105 source ZIP make all exit0 without
compiler warning/error, identical PRXs:
ae4c58fc8c8091145416d6b6dd09f1a3a9437b3bf425e6dfd16193718c225dba.
Six REA records verified complete/untruncated/exit0/unchanged EU original. Prior
104 PRX backed up; default five HERO retained; no new GIM/default-card IDs.
ZIP source/root Makefile/own build+release PRX; source patch baseline final104
ZIP. No Git repo/commit/push or emulator/ISO/profile/saves activity.
Repro:python3 tests/test_lua_spell_trap_set.py;
python3 tests/test_selected_spell_trap_set_sdk.py;
python3 tests/test_selected_spell_trap_set_mips.py;
python3 tests/test_5g5_runtime_context.py;
bash scripts/codex/run_checks.sh --full; make all;
python3 scripts/codex/package_release.py --name TF1Effects_5G10_105_HAND_GY_SPELL_TRAP_SET.zip --include-prx.
Limit: request admission into controlled endpoint, not game placement/covered
visibility/Trap activation timing. No new G1 family, summon provenance tag or
continuous player modifier claimed. Next author-facing work should continue
instant SDK primitives and their strict selection/phase contracts.

# 5G10.106 — Lua selected off-field public reveal request (in progress)

Added ctx:reveal_selected(), append-only opcode28. Existing own static
Hand/GY/Deck/Banished count1 G0/G3 selector reused; physical identity distinct
from printed ID, no Lua raw coordinates. Generic reveal SDK now uses105 checked
getter so stale same-ID descriptor/key mappings fail before command submission.
No modification of old getter or claim of permanent face-up knowledge.
REA disambiguation: literal2B atA1438/CB9EC calls F7588; literal2B atCFCF8
calls48688, not CD700. They cannot prove native command2B semantics. Real native
command table10A21C+2B*4 pointsCDBAC, which JALD6580. D6580 reads first command
parameter10D0C2, calls F7588(UI event36,key,0,0), clears work flag10D8CC.
Original handler tested512 physical keys, writes bounded to stack/work flag;
UI endpoint controlled, full queue decoder and visual behavior excluded.
Historical coverage register reports one user-observed C SDK reveal probe; no
such runtime evidence is transferred to the new Lua method or current build.
Focused Lua/actual SDK and final regressions pending; no game-proof claim.

106 validation update (2026-11-17 Europe/Rome): full sequential host suite exit0.
Initial Lua16 G0/G3/player/zone positives plus negatives PASS; actual SDK16
requests PASS using105 checked getter; original D6580 handler512 keys PASS.
Final focused Lua fixture adds same-controller/same-ID/different-key requests
and CHECK-phase misuse test. Native-handler test initially expected NOP at
D659C, but original delay slot is movea3,zero(00003821); assertion corrected,
original bytes unchanged. Five REA records complete/exit0/untruncated; first
three exploratory records are namespace counterexamples, not reveal producers.
Schema/staging of optional106 demo PASS. Legacy authoring/runtime variants and
PSPDEV build running. Renderer/game admission still excluded.

106 verification update: final focused Lua test PASS, including consecutive
same-controller/same-ID/different-key requests and CHECK-phase misuse rejection.
Legacy C authoring fixture compile/run exit0; runtime/cost on/off variants PASS.
make all exit0/no warnings/errors; current own PRX SHA256:
3dfe62b8c91efa2f7a99a379120227b27d12b63b59eb95c3ea3f0bb166d712e6.
Default five HERO unchanged, prior105 backup retained. Fresh106 source ZIP
rebuild running. Checked off-field getter invariant and literal-namespace guard
also recorded in KNOWN_BUGS_AND_GUARDS.md, without claiming all SDK migration.

106 complete (2026-11-17 Europe/Rome): native-backed Lua operation28 implemented
and tested. Full sequential host suite exit0, final focused Lua16 positives/
identity/phase/negative cases PASS, actual SDK16 requests PASS, original handler
512 key cases PASS. Legacy authoring fixture exit0; runtime/cost variants PASS.
Optional demo schema/staging PASS. Root make all and fresh extracted106 source
make all exit0 with no compiler warning/error and byte-identical PRXs:
3dfe62b8c91efa2f7a99a379120227b27d12b63b59eb95c3ea3f0bb166d712e6.
Original EU unchanged; five REA records complete/untruncated/exit0/hash verified.
Prior105 PRX retained, default five HERO unchanged. Source patch baseline final
105 ZIP. ZIP source/root Makefile/own build+release PRX, no proprietary assets.
No Git repo/commit/push or emulator/ISO/profile/saves interaction.
Changed product:include/tf1_lua_native.h,src/tf1_lua_engine.c,
src/tf1_lua_native.c,src/tf1_authoring_protocols.c. Fixtures:shared fail-closed
reveal stub, new Lua C/Python, actual SDK C/Python and native-handler MIPS tests;
runner, example, handoff ledgers/guards and report updated.
Repro:python3 tests/test_lua_reveal_selected.py;
python3 tests/test_selected_reveal_sdk.py;
python3 tests/test_selected_reveal_handler_mips.py;
python3 tests/test_5g5_runtime_context.py;
bash scripts/codex/run_checks.sh --full; make all;
python3 scripts/codex/package_release.py --name TF1Effects_5G10_106_SELECTED_REVEAL.zip --include-prx.
Boundary: dispatcher entry static, original handler executed, UI endpoint
controlled. No full queue decode, actual rendering, permanent visibility,
native admission or new G1 event coverage claimed. Continue instant SDK/DSL
coverage before continuous monster/player modifiers, preserving these limits.

# 5G10.107 — two Lua mass Spell/Trap operations (in progress)

Added ctx:return_all_spells_traps_to_hand() and ctx:destroy_all_spells_traps(),
append-only opcodes29/30. No target/coordinates/player argument, both players'
S/T+Field positions5..10, real SDK constructs one native field mask and excludes
only a currently matching physical source. Same-ID replacement remains included;
Monster positions are excluded. Empty non-source set or missing engine returns
SDK failure and stops following operations, preserving existing SDK semantics.
Native C SDK unchanged, delegatesCA5FC /CA0C0 with actual effect context.
REA wrappers:CA5FC ->C9D80(ctx,mask,11,0); CA0C0 ->C9D80(ctx,mask,14,2).
Native rows4891 Tempesta Potente and4910 Ritorno Totale use7837C/81EB0,
which call4901C for native selected mask, delegate wrappers and return0. New
SDK supplies its own zone mask, not a fake native selection or per-card loop.
Native generic wrappers accept Monster masks too; zone semantics come from
SDK mask construction/native caller selection, not guessed helper names.
Actual SDK/source-capture fixture PASS24 request cases; original callback/
wrapper test PASS32 policy/mask/entry cases with collector/C9D80 controlled.
New Lua+real SDK fixture initially failed compile because current snapshot
pointer was declared later under FIELD_QUERY. Moved existing worker-local
snapshot pointer next to building reply; set/clear now independent of field
queries (including OOM/shutdown cleanup), so phase guard works in flag variants.
Final focused Lua and regressions follow; no game batch/replacement proof.

107 verification update: full sequential host suite exit0; real Lua+SDK fixture
PASS including captured C method CHECK-phase rejection and over-budget reply
never dispatched. Actual SDK/source-reader24 request cases PASS; original
callback/wrapper32 cases PASS. Optional demo schema and isolated staging PASS.
Complete native callback records include final SP delay slots:
ev_1e3acc3eef274348c2bbb6eefb3790586048e00b6d2329c399806903af7df20b
and ev_c30478a063ab41baa21d39631b0d0856d9c2d40af257c6cc5536443971800a66.
All four main records and two earlier shorter records retained; byte/hash/
completeness checks follow. Legacy extended SDK, runtime variants and PSPDEV
build running. No source SDK behavior was changed for these two operations.

107 verification update: final Lua+real SDK fixture PASS, including nine-action
reply rejected before native dispatch. Legacy extended_tools fixture compile/
run exit0, runtime/cost on/off variants PASS after worker snapshot refactor.
Root make all exit0 without compiler warning/error; own PRX SHA256:
33b887f0f191d04f67d1f4cf7818ee93ea08e55df23b28a2f8fe841804dcadf0.
Six REA records complete/exit0/untruncated/hash verified; no originals changed.
Previous106 PRX retained. Default five HERO intact. Fresh107 ZIP build running.
Legacy SDK reproduction:
cc -std=gnu99 -Wall -Wextra -Werror -DTF1_HOST_TEST -Iinclude tests/test_extended_tools.c src/tf1_extended_tools.c -o build/evidence/5g10_107/legacy-extended-test
build/evidence/5g10_107/legacy-extended-test

107 complete (2026-11-17 Europe/Rome): two Lua mass operations29/30 implemented
with unchanged native SDK. Full sequential host suite exit0; final Lua+SDK
phase/budget/positive/negative fixture PASS; actual SDK/source-identity24 requests
PASS; original callbacks/wrappers32 cases PASS. Legacy extended SDK fixture and
runtime/cost variants exit0. Optional demo schema/staging PASS. Root make all
and fresh107 source ZIP make all exit0 without compiler warning/error, identical
PRXs:33b887f0f191d04f67d1f4cf7818ee93ea08e55df23b28a2f8fe841804dcadf0.
Six REA records complete/exit0/untruncated/original hash unchanged. Prior106
backup retained, default five HERO preserved, no new GIM/default-card IDs.
Final ZIP source/root Makefile/own build+release PRX, source patch baseline
final106 ZIP. No Git repo/commit/push or emulator/ISO/profile/saves interaction.
Product changes:include/tf1_lua_native.h,src/tf1_lua_engine.c,
src/tf1_lua_native.c. Worker snapshot pointer phase scope/cleanup refactored,
SDK mass implementation unchanged. New Lua C/Python, actualSDK C/Python and
MIPS tests; fail-closed stubs, runner, example and handoff docs/report updated.
Repro:python3 tests/test_lua_mass_spells_traps.py;
python3 tests/test_mass_spells_traps_sdk.py;
python3 tests/test_mass_spells_traps_mips.py;
python3 tests/test_5g5_runtime_context.py;
bash scripts/codex/run_checks.sh --full; make all;
python3 scripts/codex/package_release.py --name TF1Effects_5G10_107_MASS_SPELL_TRAP_ACTIONS.zip --include-prx.
Limit: both-player zone mask/request contracts; actual collector admission,
immunity/replacement outcomes, moved-card counts and animation not proven in
current game. Empty set follows existing SDK failure semantics. No G1 coverage,
summon provenance or continuous player policy claimed by these two methods.

# 5G10.108 — selected standard Special Summon, face-down Defense request

Added ctx:special_summon_selected_facedown(), append-only opcode31, native own
Hand/GY/Deck/Banished count1 selection. Mandatory Monster predicate and standard
capacity/player/Hand-Deck/GY/Banished native authorization remain in SDK; no
ignore-conditions argument or Fusion/Ritual method label. One such request per
worker reply; duplicate calls discard the reply before dispatch.
Hardened existing C SDK using105 checked getter before and after native gates;
post-query identity/card/player/index and effect controller must still match.
Pre-call reindex is supported; a changed/reindexed selection during a native
query fails closed rather than reusing stale authorization/pointer.
REA219D8 captures(a0=destination,a1=descriptor,a2=faceUp,a3=position,t0=flags).
Original caller82734 passes0/1/0. Counterexample: nativeE0F04(4957) nonzero
forces faceUp=1; native E2D00 negative exits before constructing a request.
Original288 constructor cases tested with controlled imports/next stage; no
placement or proper-Summon classification inferred. GY origin sets20hex in
request10D0A8 after physical key resolution, not a new event method contract.
Actual SDK tests17 requests and112 denial/mutated-gate cases PASS. Native
constructor return is still ignored by legacy SDK; OK is invocation/request,
not a Summon receipt. No game/observer/runtime proof transferred.

108 safety refinement: saved effect card ID around permission queries; if owner
ID disappears/changes during a query, constructor is not called. Added ninth
mutation case (owner ID0), making120 SDK denial/mutation combinations. Existing
owner ID0 compatibility at entry is unchanged; Lua requires a registered owner.
Additional REA gate prefixes confirm E9A88/E9C9C consume(destination,source,index),
select source-player GY/Banished descriptor arrays at710/A80; D85B8 preserves
(destination,cardID,mode0). Full legality/proper-Summon branches not executed by
these prefix checks. Final host regressions will include refinement.

108 validation update: both initial and final full sequential host suites exit0;
final suite includes disappeared-owner guard. Focused Lua16 combinations PASS,
actual SDK17 invocations/120 rejects PASS, original constructor288 cases PASS.
Optional example manifest/schema and isolated staging PASS. Legacy monster SDK
and runtime flag/build checks follow. REA additionally inspects our own compiled
src/tf1_api.o: symbol.text1D24..1EBC,size408; sequence1E9C..1EB0 passes EABI
 t0=0,a3=1,a2=0,a1=descriptor,a0=destination (JALR delay), target module+219D8.
Evidence ev_cbbd161374cbe3927b3bb048b40d4aea05090a94c90a0bb3332196e01b4a1cf0.
These are own object-relative offsets/hash, not original PRX addresses/hash.

108 build verification update: legacy monster API extension fixture compile/
run exit0; runtime/cost on/off variants PASS. Root make all exit0 without
compiler warning/error, own PRX SHA256:
50e7c6b12112385374639d16c49a22ef780729da8a3b50d58782032cb2e85fde.
Eight REA records verified complete/exit0/untruncated/unchanged: seven original
PRX records checked against EU hash; compiled-sdk record against own object hash.
Prior107 PRX retained, default five HERO unchanged. Fresh108 source build running.
CODEX_START_HERE now explicitly links current progress/coverage/report and marks
old67 notes historical, avoiding a misleading restart or runtime-proof inference.
Legacy SDK reproduction:
cc -std=gnu99 -Wall -Wextra -Werror -ffunction-sections -fdata-sections -Wl,--gc-sections -fno-pie -no-pie -DTF1_HOST_TEST -Iinclude tests/test_monster_api_extensions.c src/tf1_api.c src/tf1_extended_tools.c -o build/evidence/5g10_108/legacy-monster-api-test
build/evidence/5g10_108/legacy-monster-api-test

108 complete (2026-11-17 Europe/Rome): Lua operation31 implemented with standard
native gates and physical/query safety. Final sequential full host suite exit0,
Lua16 positive combinations/negative cases PASS; actual SDK17 invocations/120
rejects PASS; original constructor288 cases PASS. Legacy monster API fixture
and runtime/cost variants exit0. Optional demo schema/staging PASS. Root make all
and fresh108 source ZIP make all exit0 without compiler warning/error, identical
PRXs:50e7c6b12112385374639d16c49a22ef780729da8a3b50d58782032cb2e85fde.
Seven original REA records plus one own compiled-object record checked against
their respective hashes, all complete/exit0/untruncated/unchanged. Prior107
backup retained; default five HERO intact. Final ZIP source/root Makefile/own
build+release PRXs, no proprietary originals/images/GIM; patch baseline final107
ZIP. No Git repo/commit/push or emulator/ISO/profile/saves activity.
Changed product:include/tf1_lua_native.h,include/tf1_api.h,src/tf1_lua_engine.c,
src/tf1_lua_native.c,src/tf1_api.c. New Lua C/Python, actualSDK C/Python and
original MIPS tests; fail-closed stub, runner, example, guard/coverage ledgers,
CODEX_START_HERE current pointer and report updated.
Repro:python3 tests/test_lua_selected_special_facedown.py;
python3 tests/test_selected_special_facedown_sdk.py;
python3 tests/test_selected_special_facedown_mips.py;
python3 tests/test_5g5_runtime_context.py;
bash scripts/codex/run_checks.sh --full; make all;
python3 scripts/codex/package_release.py --name TF1Effects_5G10_108_SELECTED_SPECIAL_FACEDOWN.zip --include-prx.
Boundary: request/preflight/construction, not actual Summon receipt. Native rules
may force face-up; constructor can return on no slot; proper Fusion/Ritual and
current observer admission remain unproved. No new reliable summon_method or
all-event coverage is claimed. Continue instant primitives with these limits.

# 5G10.109 — selected face-up Special Summon, native position policy (in progress)

Added ctx:special_summon_selected(), append-only operation32, same existing own
four-zone/count1 native selector. Lua always passes STANDARD_EFFECT; no ignore
conditions/position/flags parameters. Existing C API routes21BE4(dest,entry,1,0),
whose tail jump219D8 sets native position2 and forwards flags through t0.
Shared private selected_special_summon_entry now supplies108 physical/query/
owner/permission checks to both face-up and face-down SDKs, removing duplicated
gate logic. C advanced ignore-conditions policy remains compatible but is not
exposed in Lua. New worker guard treats31 and32 as mutually exclusive per reply.
REA wrapper21BE4..21BEC complete. Initial caller7AB3C is a counterexample:
delay7AB40 setsa3=a2=1, not0 (earlier nearbyzero belongs to another call).
New exact positive caller7C180 hasface1 at7C178 and flags0 in delay7C184.
No source bytes changed; test anchor corrected to actual last argument write.
Focused Lua16 positives + cross-policy duplicate/ignore-argument negatives PASS;
actual face-up SDK17 standard invocations +1 legacy C ignore invocation and
120 denied/mutated states PASS;108 facedown SDK regression PASS. Original
wrapper+constructor288 cases PASS, selected policy2 captured, next213DC and
placement/permission endpoints controlled. No proper Summon classification.

109 verification update: full sequential host suite exit0, including108 Lua/
actualSDK/MIPS after shared-seam refactor. New Lua16 combinations and mixed
31/32 duplicate/ignore-argument tests PASS; new SDK18 invocations/120 rejects
PASS; new original wrapper+constructor288 cases PASS. Legacy monster SDK
compile/run exit0; runtime/cost variants PASS; optional demo schema/staging PASS.
Root make all exit0 without compiler warning/error. REA additionally verifies
our compiled face-up SDK symbol.text1DA8..1E04,size92: EABI shared-seam outputs,
module+21BE4,face1/flags0 and return seam status (not constructor result).
Evidence ev_4ca47733a9af0245d3bbec5c5b1910e8d42790144d7455b21e0d64059d652079.
Original addresses/hashes and own-object addresses/hash are not conflated.

109 focused native test extension: original7C168..7C198 caller path now executed
for both players using an explicitly supplied existing stack frame/cursor,
through21BE4 and219D8, with imports/213DC controlled. It returns0 regardless
of lower sentinel result, restoresS0/SP and suppliesface1/policy2/flags0.
Full callback entry/admission excluded. Extended test288+2 cases PASS.
REA complete path evidence:
ev_bc62679b3b4491f9dc07632ce38aa5157a760e0e4cfaf141adc2824204d6df1c.

109 root build PASS: make all exit0/no compiler warning/error, own PRX SHA256:
a2f45a3909cef6c85d5babff7fdce1e1570a8a177f303c5007bbf14f26cea233.
Five REA records complete/exit0/untruncated/unchanged; four original records
checked EU hash, one compiled SDK record checked own object hash. Previous108
PRX backed up, default five HERO intact. Fresh109 source ZIP build running.
CODEX_START_HERE current pointer updated to109,108 facedown compatibility kept.

109 complete (2026-11-17 Europe/Rome): Lua operation32 implemented, checked
SDK seam shared with108 and native position policy retained. Full sequential
host suite exit0; new Lua16 combinations/mixed31-32 negatives PASS; actualSDK
18 invocations/120 state combinations PASS; extended original MIPS288+2 PASS.
108 Lua/SDK/MIPS compatibility, legacy monster API and runtime/cost variants
PASS. Optional demo schema/staging PASS. Root make all and fresh109 source ZIP
make all exit0 without compiler warning/error, byte-identical PRXs:
a2f45a3909cef6c85d5babff7fdce1e1570a8a177f303c5007bbf14f26cea233.
Five REA records complete/exit0/untruncated/unchanged, four EU and one own object
hash checked. Previous108 PRX retained, five default HERO intact. ZIP source/
root Makefile/own build+release PRXs, no proprietary originals/images/GIM;
source patch baseline final108 ZIP. No Git repo/commit/push or emulator/ISO/
profile/saves activity. CODEX_START_HERE and guard/coverage ledgers updated.
Product:include/tf1_lua_native.h,include/tf1_api.h,src/tf1_lua_engine.c,
src/tf1_lua_native.c,src/tf1_api.c. New Lua C/Python, actualSDK C/Python and
native MIPS test; shared fail-closed stub, runner, example and handoff docs.
Repro:python3 tests/test_lua_selected_special_faceup.py;
python3 tests/test_selected_special_faceup_sdk.py;
python3 tests/test_selected_special_faceup_mips.py;
python3 tests/test_selected_special_facedown_sdk.py;
python3 tests/test_5g5_runtime_context.py;
bash scripts/codex/run_checks.sh --full; make all;
python3 scripts/codex/package_release.py --name TF1Effects_5G10_109_SELECTED_SPECIAL_FACEUP.zip --include-prx.
Boundary: native request and policy, not position-choice UI/arrival receipt.
Type-only pool is not complete Special eligibility/activation feasibility.
Advanced C ignore policy remains unavailable in Lua; proper Fusion/Ritual,
current observer admission and all-event coverage still incomplete/unproved.

# 5G10.110 — two selected Deck Summon / shuffle native sequences (in progress)

Added native descriptors special_summon_deck_and_shuffle and
special_summon_deck_facedown_and_shuffle, procedure IDs3/4. Mandatory own Deck/
count1/kindmonster, G0/G3, no extra cost/condition/on/observe/resolve keys.
Shared104 Deck-sequence resolver now delegates Set2/faceup3/facedown4 SDKs;
per-context markers and stale-selection reset remain, no Lua worker replay.
Source Deck player is captured before SDK invocation, not read back afterwards.
Native RE discovered extra continuation: original82734/8275C requests return120,
phase120 dispatches82784 shuffle and returns100, phase100 completes0. New SSR
procedures therefore80->7F(shuffle)->7E->0, while legacy Set2 keeps80->7F->0.
Completion marker prevents repeat constructor/shuffle on reentry80/7F; failure,
changed controller or unexpected phase consumes state. New protocol is request
ordering, not placement/queue-drain proof. Existing SDK constructor return is
still not a Summon receipt; a dispatched request schedules shuffle regardless.
Original generic recruit callback derives native route with byte3bit6 XOR and
has a raw byte4bit2 suppression branch; these card-specific paths are compared,
not blindly inherited by own-controller standard Lua SDK policy.
Focused both-mode Lua/registry/scoped-selector/sequence tests PASS;104 legacy
Set/shuffle test PASS. Original phase-chain32 cases PASS with cursor/constructor/
CD700 controlled; full native120/100 entry dispatch and C05F8 execute unchanged.
No proper Summon method/event label or new G1 target path introduced.

110 native provenance extension: main row file107B14 (4915,82460) and candidate
row virtual10B0F0 (4915,AE25C) linked independently. Original AE25C scans Deck
array3A0/count10hex and inserts(player,13,index);12 original enumerator tests
PASS with controlled Monster/ATK/attribute/native permission/exclusion queries.
Its D85B8 mode1 and source-specific filters are NOT borrowed by new standard
mode0 Lua sequence. Exploratory8257C code only shows generic UI mode6, not
Deck provenance alone. Original32 phase chains +12 enum cases now PASS;
initial full sequential host suite exit0, focused extended native test rerun
PASS. Example schema/staging PASS. No actual placement or native queue drain.


### 5G10.110 final verification (2026-11-17)

PASS: full sequential host runner, focused extended original-MIPS test
(32 construction/phase chains and 12 enumerator cases), both Lua Deck procedures,
legacy Set/shuffle regression and runtime-context build variants.
PASS: default `make all`, no compiler warnings, five HERO staged; extracted
source archive rebuilt with `make all` and its PRX is byte-identical.
PRX SHA-256: `79e4caa1082af69b5126a45cb26549773c48f9d3854a7698ead5db65a40a7538`.
Build logs: `build/evidence/5g10_110/make-all.log`,
`make-clean-source.log`; test logs in the same evidence directory.
Eight local REA original-binary records retained; original EU hash unchanged.
No PPSSPP/runtime proof, no ISO or profile interaction. Native endpoint mocks
and instruction execution do not prove game admission, queue drain or arrival.
Release: `build/distributions/TF1Effects_5G10_110_DECK_SUMMON_SHUFFLE.zip`;
patch against packaged109: `build/distributions/TF1Effects_5G10_110.patch`.
Next: extend instant operations/typed sequencing from native evidence while
keeping unknown summon provenance unknown; continuous player/monster policies
and complete event coverage remain incomplete.


## 5G10.111 — native Deck shuffle consumer and RNG

CMD54 table->CDE3C->D5568, UI wait, packet seed, DF794 permutation,
DE650 original COP1 descriptor swap and47884/478B8 original RNG now tested.
144 scenarios+2 unknown-stage negatives PASS;36 unmocked-RNG scenarios
(24 reach RNG), opposite player/tail/physical descriptors protected.
No new Lua operation; C/SDK contract unchanged. UI controlled, isolated MIPS
consumer execution is not game/outer-dispatcher proof. Initial24KC COP1 trap
resolved by24KF/CU1 for unchanged original instructions. Details:
[NATIVE_DECK_SHUFFLE_CONSUMER.md](NATIVE_DECK_SHUFFLE_CONSUMER.md).

111 build: `make all` PASS, five HERO retained; PRX unchanged from110
SHA-256 `79e4caa1082af69b5126a45cb26549773c48f9d3854a7698ead5db65a40a7538`.
Focused final consumer test PASS including40 raw-word/aliased COP1 swaps.
Logs: `build/evidence/5g10_111/native-consumer-final.log`, `make-all.log`.
Full sequential regression PASS (exit0). Final focused test also PASS after
adding40 raw-word swaps and2 replay counterexamples. No new runtime claims.

111 final artifacts: `build/distributions/TF1Effects_5G10_111_SHUFFLE_CONSUMER.zip`
and `TF1Effects_5G10_111.patch` (against final110 archive). Research/test/docs-only
change; product PRX remains identical110, whose clean-source rebuild was verified.
No new clean111 rebuild claimed. Package manifest/CRC/privacy checked separately.


## 5G10.112 — action queue lifecycle and integrated shuffle

REA verified CD700 admission (mode3 suppression/count<256/halfword payload),
CE07C FIFO fetch/compaction/reset, CD8C4 real dispatch and CMD54 consumer.
Five two-command scenarios, global/consumer busy retries, full256 compaction,
bit3 completion handshake, no replay, count/mode/truncation negatives PASS.
Original RNG/swap execute; UI/copy/packet-callback endpoints controlled.
No product changes or game proof. Alternate transport not covered. Details:
[NATIVE_COMMAND_QUEUE_LIFECYCLE.md](NATIVE_COMMAND_QUEUE_LIFECYCLE.md).

112 focused integrated test PASS (final packet-callback wording); `make all`
PASS/no warnings, five HERO preserved. Product PRX byte-identical110/111:
`79e4caa1082af69b5126a45cb26549773c48f9d3854a7698ead5db65a40a7538`.
Original EU digest unchanged. Logs: `build/evidence/5g10_112/native-queue-final.log`,
`make-all.log`. Full sequential regressions PASS (exit0); focused final no-eager-dispatch
assertions PASS after suite run. No PPSSPP/ISO interaction.

112 archive: `build/distributions/TF1Effects_5G10_112_QUEUE_LIFECYCLE.zip`;
patch against final111 source archive: `TF1Effects_5G10_112.patch`.
CRC/manifest/privacy/default HERO/rootMakefile checked; product binaries
unchanged from110 clean rebuild, no new112 clean rebuild claimed.


## 5G10.113 — alternate action mailbox and framing

REA+original-MIPS tests cover CD870->CE07C/CDF90->dispatcher/consumer,
outgoing header7, completion8 and original EF8DC/EFA80/EF910 framing/counter.
10 received+6 outgoing cases, busy/handshake/no replay, local FIFO preservation,
mailbox overwrite/truncation and96 counter cases PASS. Product unchanged;
transport/UI endpoints controlled, no network/game proof. Details:
[NATIVE_ALTERNATE_ACTION_DELIVERY.md](NATIVE_ALTERNATE_ACTION_DELIVERY.md).

113 focused test PASS; final register-preservation check (S0/S1/S2/SP) PASS.
`make all` PASS/no warnings; five HERO preserved. Product PRX unchanged:
`79e4caa1082af69b5126a45cb26549773c48f9d3854a7698ead5db65a40a7538`.
Original EU digest unchanged; local REA records complete/exit0.
Logs: `build/evidence/5g10_113/native-delivery-final.log`, `make-all.log`.
Full sequential suite PASS (exit0); final focused test PASS after explicit
S2 preservation assertion and removal of unused RNG-mock branch.
No PPSSPP/ISO/profile interaction.
Coverage table stale selected-offfield gaps corrected to reference current
per-method milestones; no broader completion percentage inferred.

113 final ZIP: `build/distributions/TF1Effects_5G10_113_ALTERNATE_DELIVERY.zip`;
patch against final112 archive: `TF1Effects_5G10_113.patch`.
CRC/manifest/privacy/rootMakefile/five HERO checked. Product byte-identical
to110 verified clean build; no new113 clean rebuild or game proof claimed.
Next substantive research: further instant-operation consumers and event
subject identity, retaining known queue/transport boundaries.


## 5G10.114 — native draw movement and physical trigger subject

REA+original MIPS: BEBFC/BE2B8 request,CMD55/D4CBC consumer,DFAD0/DF934
Deck pop,E9E0C Hand append,DE644 word copy.192 consumer combinations,
40 producer cases,prevention/shortfall/property/redirect negatives PASS.
Watapon6092 group2 record and9A8BC/DF088 physical-key resolver:16 cases PASS.
Collector25 is prepared before movement, not arrival receipt; admission controlled.
No generic custom draw trigger/API added; product unchanged. Details:
[NATIVE_DRAW_TRANSFER_AND_SUBJECT.md](NATIVE_DRAW_TRANSFER_AND_SUBJECT.md).


114 final verification (2026-11-17): full sequential runner PASS(exit0);
192 consumer+40 producer scenarios in full run. Extended16 Watapon resolver
cases PASS in final focused run, after full runner had passed this test.
Default `make all` PASS/no warnings, five HERO preserved. Product unchanged:
PRX SHA256 `79e4caa1082af69b5126a45cb26549773c48f9d3854a7698ead5db65a40a7538`.
Original EU digest unchanged;10 REA records complete/exit0/unchanged artifact.
Evidence/test/build logs: `build/evidence/5g10_114/`.
No PSP/PPSSPP/ISO/profile interaction; no generic draw admission or arrival proof.
Archive: `build/distributions/TF1Effects_5G10_114_NATIVE_DRAW.zip`, patch
`TF1Effects_5G10_114.patch` against final113 source archive. CRC/manifest/privacy/
rootMakefile/five HERO checked. Product matches110 verified clean rebuild;
no new114 clean rebuild claimed. Next: collector25 admission/registry and
Watapon native condition/prepare, preserving physical subject vs effect owner.


## 5G10.115 — draw eligibility and native Watapon admission/prepare

Original65AE0->654B0->49520->678B8/6779C tested with real group2 row;
72 cases preserve event25/location16/key/payload and XOR effectiveplayer.
Shared5C4D8 prepare phases, exact0/1/FFFFFFFF returns and A8C30 callback
covered. Notification eligibility25 exhaustively limited to IDs4947/5404.
Lookup/gates/UI controlled; no custom Group1 draw trigger or game proof.
[NATIVE_DRAW_ADMISSION_AND_PREPARE.md](NATIVE_DRAW_ADMISSION_AND_PREPARE.md).

115 focused tests PASS:72 admission chains,8 prepare chains,6 strict resource
threshold cases and2 cancellation/2 card-player callback cases. Eligibility
exhaustion PASS:32874 original-MIPS calls, code19hex allowset exactly4947/5404
for8192 IDs/both players; pending code1A still skipped. Logs in
`build/evidence/5g10_115/` (`native-watapon-final.log`,
`eligibility-id-domain.log`, `full-checks.log`, `make-all.log`).
Ten local REA records complete/exit0, original EU digest unchanged.
Full suite and build status finalized below after completion.


115 final verification (2026-11-17): full sequential host runner PASS(exit0),
including expanded8192-ID eligibility test; final focused native test PASS
after strict resource-boundary cases and actual-condition cancellation update.
Default `make all` PASS/no warnings, five HERO preserved. Product C/Lua
unchanged; PRX SHA256
`79e4caa1082af69b5126a45cb26549773c48f9d3854a7698ead5db65a40a7538`.
Original EU digest unchanged. No game/PPSSPP/ISO/profile interaction.
No generic custom Group1 draw admission or native full lookup/insertion proof.
Archive: `build/distributions/TF1Effects_5G10_115_DRAW_ADMISSION.zip`; patch
`TF1Effects_5G10_115.patch` against final114 archive. Manifest/CRC/privacy,
root Makefile and five HERO checked. Same product as110 verified clean build;
no new115 clean rebuild claimed. Next: native registry lookup/insertion for
group2 request, or independent remaining instant primitives/event subjects.


## 5G10.116 — real registry lookup and pending draw request insertion

48D74 binary search tested across65536 group/event/ID combinations; native
lookup bounds are last indices (765/455/176/214 actual rows). Group2/event35
routesgroup0.72 original49E40->admission->lookup->condition->49BB0 cases
and2 same-ID queue sequences preserve full24-byte context/key/payload.
No simulated lookup/insertion on this path; native resource/gate/zeroing imports
remain controlled. No new custom Group1 event or game proof.
[NATIVE_REGISTRY_LOOKUP_AND_DRAW_QUEUE.md](NATIVE_REGISTRY_LOOKUP_AND_DRAW_QUEUE.md).

116 focused native test PASS:65536 real-lookup cases,72 admission/insertion
cases,2 same-ID sequences. Lookup/insertion boundaries replaced by original
code; query gates and24-byte memory clear remain controlled. Initial boundary
fixture omitted last row; corrected inclusive index. JR delay49EC8 included.
Evidence:2 new local REA records plus reused71 insertion record. Original
EU hash unchanged. Logs in `build/evidence/5g10_116/`.
Full suite/build completion recorded below after processes finish.


116 final verification (2026-11-17): full sequential host suite PASS(exit0),
including65536 original registry lookups and72 native admission/insertion
cases. Final focused test PASS after removing unrelated helper/allow-ranges.
Default `make all` PASS/no warnings; five HERO preserved. Product unchanged:
PRX SHA256 `79e4caa1082af69b5126a45cb26549773c48f9d3854a7698ead5db65a40a7538`.
Original EU digest unchanged;2 new REA records+reused71 insertion evidence.
No PSP/PPSSPP/game/ISO/profile interaction. No custom Group1 draw trigger.
Archive `build/distributions/TF1Effects_5G10_116_REGISTRY_QUEUE.zip`;
patch `TF1Effects_5G10_116.patch` against final115 archive. CRC/manifest/privacy,
rootMakefile/five HERO checked. Product matches110 verified clean rebuild;
no new116 clean rebuild claimed. Next:0/1 serial normalization and queued
entry promotion/resolve association; keep actor/owner separate.


## 5G10.117 — native serial0/1 fallback identity

DEDA4 real ID-table search:preferred side first,then other;lowest matching
index per side,no location/liveness proof.1024 direct searches+96 queue
cases and boundary/duplicate cases PASS.49E40/49BB0 can derive twice and
no-match0 may still insert under allowed gates. Rawplayer vs route-XOR
condition separated. No native permissive fallback adopted for custom identity.
[NATIVE_SERIAL_NORMALIZATION.md](NATIVE_SERIAL_NORMALIZATION.md).

117 additional native test:4DE54 bulk promotion with actual constructed
queue entries,7 counts0/1/2/15/16/17/32. Full key/payload copied; native
16-limit retains last copied entry pending (n-15), confirming71 static finding.
Copy endpoint controlled; scheduler/filtered promotion remain unproved.
Details in [NATIVE_SERIAL_NORMALIZATION.md](NATIVE_SERIAL_NORMALIZATION.md).


117 final verification (2026-11-17): full sequential host suite PASS(exit0),
including new serial test. Final focused extension PASS:1024 searches,96
serial0/1 queue cases,14 mask-boundary cases and7 bulk-promotion boundaries,
plus duplicate/empty-table comparisons; full24-byte context equality asserted.
Promotion/last context assertions were added after full runner's serial test;
verified by final focused execution, not claimed as a repeated full suite.
Default `make all` PASS/no warnings; five HERO preserved. Product unchanged:
PRX SHA256 `79e4caa1082af69b5126a45cb26549773c48f9d3854a7698ead5db65a40a7538`.
Original EU digest unchanged; new REA normalization record+reused71 queue/
promotion and116 epilogue evidence. Logs: `build/evidence/5g10_117/`.
No PSP/PPSSPP/game/ISO/profile interaction. No new Lua operation/trigger.
Archive `build/distributions/TF1Effects_5G10_117_SERIAL_PROMOTION.zip`;
patch `TF1Effects_5G10_117.patch` against final116 archive. CRC/manifest/privacy,
rootMakefile/five HERO checked. Same product as110 verified clean rebuild;
no new117 clean rebuild claimed. Next: filtered promotion and exact queued
entry-to-resolver association with independent physical subjects.


## 5G10.118 — promoted draw entry to physical resolver

Actual49E40/admission/lookup/insertion->4DE54->49744->9A8BC/DF088
verified with two same-ID requests and separate keys/payloads.18 cases include
reorder between resolutions,missing/replaced cards,player routing and gates.
Four filtered4DF78 cases show at most one selected entry/call. Constructor/
queries/copy/filter predicate controlled; full scheduler/game not executed.
[NATIVE_DRAW_QUEUE_TO_RESOLVER.md](NATIVE_DRAW_QUEUE_TO_RESOLVER.md).

118 focused test PASS:18 two-request scenarios,missing-row negative,4 filtered
promotions. Includes between-resolver reindex and exact filter-call prefix.
No synthetic callback entry: real queued/promoted24-byte contexts used.
Dispatcher invoked directly for each active entry; full outer scheduler remains
unexecuted. Constructor/gates/copy/filter predicate controlled. Logs in
`build/evidence/5g10_118/`. New local REA49744 record plus matched71/114/
116 evidence reused. Original EU digest unchanged.
Full suite/build final statuses appended after processes complete.


118 final verification (2026-11-17): full sequential host suite PASS(exit0),
including18 two-copy resolver scenarios and4 filtered-promotion cases. Final
focused run PASS after helper cleanup and filter-call prefix assertion.
Default `make all` PASS/no warnings; five HERO preserved. Product unchanged:
PRX SHA256 `79e4caa1082af69b5126a45cb26549773c48f9d3854a7698ead5db65a40a7538`.
Original EU digest unchanged;new local REA dispatch record, prior matched
queue/lookup/Hand/promotion evidence reused. Logs in `build/evidence/5g10_118/`.
No PSP/PPSSPP/game/ISO/profile interaction; no new Lua event/API.
Archive `build/distributions/TF1Effects_5G10_118_QUEUE_RESOLVER.zip`; patch
`TF1Effects_5G10_118.patch` against final117 archive. CRC/manifest/privacy/
rootMakefile/five HERO checked. Product matches110 verified clean rebuild;
no new118 clean rebuild claimed. Next: full outer-frame selection, gate/reentry
and completion of actual native active entry; no generic Group1 draw claim.


## 5G10.119 — original outer-frame selected stages

Real4BA48 frame prologue selects last activeentry, passes previouspointer;
stages5/6 ownership/phase/Watapon resolution linked to constructed queue.
12 two-entry cases+2 preflight negatives,101 pop/empty102/103 barrier/104
default PASS. Earlier0..4 and7..100 explicitly fixture-skipped;4AC60 outer
selector only statically inspected. No full scheduler or game/custom-event proof.
[NATIVE_DRAW_OUTER_FRAME_STAGES.md](NATIVE_DRAW_OUTER_FRAME_STAGES.md).

119 focused native test PASS:12 two-entry cases+2 preflight negatives, selected
stages5/6/101/empty102/103/104 via actual4BA48 entry/prologue/epilogue.
Two new REA records(active selector static overview,actual49B6C gate), prior
87/95 frame evidence reused. Lookup/queue/Hand resolver original; explicit
fixture skips0..4/7..100,preflight/pophelper/barrier/constructor imports controlled.
Default `make all` PASS/no warnings,five HERO unchanged; PRX SHA256
`79e4caa1082af69b5126a45cb26549773c48f9d3854a7698ead5db65a40a7538`.
Original EU digest unchanged. Logs in `build/evidence/5g10_119/`.
Full sequential regression status finalized below after process completion.


119 final verification (2026-11-17): full sequential host suite PASS(exit0),
including12 two-entry selected-stage frame cases+2 negatives. Final focused
run PASS after removing unused filtered-promotion endpoint/allow-range.
Default `make all` PASS/no warnings; five HERO preserved. Product C/header/
assembly sources byte-identical to packaged118 (build .d/.o excluded).
PRX SHA256 `79e4caa1082af69b5126a45cb26549773c48f9d3854a7698ead5db65a40a7538`.
Original EU digest unchanged;2 new REA records+matched87/95 evidence.
Logs `build/evidence/5g10_119/`. No PSP/PPSSPP/game/ISO/profile interaction.
Archive `build/distributions/TF1Effects_5G10_119_OUTER_FRAME.zip`; patch
`TF1Effects_5G10_119.patch` against final118 archive. CRC/manifest/privacy/
rootMakefile/five HERO checked. Same product as110 verified clean rebuild;
no new119 clean rebuild claimed. No new Lua event/API or full scheduler proof.
Next: actual4AC60 selector/earlier stage contract and source obligations in
missing7..100. Keep explicit fixture transitions out of product code.


## 5G10.120 — active selector and prepare-result correction

Actual4AC60 stages0..3,real49690/49644/5C4D8/registry/condition:16
controller/route/cursor/outcome combinations+blocker+4 arranged handoffs PASS.
Caller treats prepare1 positively,FFFFFFFF negatively;111CB4 is not simply
busy.115 description corrected, native measured results unchanged. Initial
subtest stops3; natural extension below covers selected0..8.11..14/UI
acquisition/group0 scan remain unexecuted; no new Lua event.
[NATIVE_DRAW_ACTIVE_SELECTOR.md](NATIVE_DRAW_ACTIVE_SELECTOR.md).

120 natural extension:16 additional two-entry cases follow original0..8 with
actual cursor advance/keep-or-remove compaction/postprepare callback and
key/payload flags;stop11 or all-rejected exit. No cursor/terminal arrangement
in this extension. Action12 submission and blockers remain controlled;11..14
not executed. See NATIVE_DRAW_ACTIVE_SELECTOR.md natural-extension section.

120 focused PASS:16 bounded0..3 outcome cases+16 natural two-request0..8
cases,blocker/arranged handoff boundaries. Natural extension removes earlier
cursor arrangement and stops11 or all-rejected;action12 captured,not consumed.
Prepare1 is positive,FFFFFFFF negative in actualcaller;115 semantic correction
tracked without changing measured results or product. Extra middle/postprepare
REA reads complete;6 new local REA records+119 entry reused.
First full sequential suite PASS;final suite rerun after natural extension
status recorded below on completion. Focused final test and115 regression
PASS. Logs in `build/evidence/5g10_120/`; no game/ISO/profile interaction.


120 final verification (2026-11-17): first full sequential suite PASS; final
full suite repeated after natural0..8 extension PASS(exit0),including both
16-case selector subtests and115 regression. Focused tests also PASS.
Default `make all` PASS/no warnings; five HERO preserved. Product C/header/
assembly sources byte-identical to packaged119; PRX SHA256
`79e4caa1082af69b5126a45cb26549773c48f9d3854a7698ead5db65a40a7538`.
Original EU digest unchanged;6 new REA records+119 entry evidence reused.
Logs:`build/evidence/5g10_120/full-checks-final.log`,`native-selector-final.log`,
`watapon-prepare-regression.log`,`make-all.log`. No game/ISO/profile interaction.
Archive `build/distributions/TF1Effects_5G10_120_ACTIVE_SELECTOR.zip`; patch
`TF1Effects_5G10_120.patch` against final119 archive,including115 documentation/
test-comment semantic correction. CRC/manifest/privacy/rootMakefile/five HERO
checked. Same product as110 verified clean rebuild;no new120 clean rebuild.
No new Lua event/API or full scheduler proof. Next:natural11..14 and final
frame handoff,then missing frame/source stages.


## 5G10.121 — natural late-selector handoff to frame0

32 sourceplayer/routebit/turnplayer/outcome combinations follow original
selector0..8/11..15 to frame0 or all-rejected exit. Actual4A524/4A800
entry/earlyreturn; fixed routeword1 and controlled responsequery0. Field scan
turnplayer order separate from opposite/self response query order. Key/payload
preserved. No arranged cursor/terminal/frame phase in natural test.
[NATIVE_DRAW_NATURAL_HANDOFF.md](NATIVE_DRAW_NATURAL_HANDOFF.md).

121 focused final test PASS:32 natural sourceplayer/routebit/turnplayer/
outcome pairs,real late gate/response entry/natural frame0 handoff. All-rejected
exit also original. No arranged cursor/terminal/frame state in this test.
Fixed routeword1,controlledAA7FC0/queries/UI/barriers/command submission.
Default `make all` PASS/no warnings,five HERO preserved;product sources
byte-identical120 and PRX SHA256 unchanged110/120. Six new local REA
records complete/exit0/unchangedEUhash;prior120 records reused.
Logs under `build/evidence/5g10_121/`;full suite final status appended below.


121 final verification (2026-11-17): full sequential host suite PASS(exit0),
including32 natural-selector handoff cases. Final focused run PASS after
removing unused capture helper;scope/results unchanged. Default `make all`
PASS/no warnings;five HERO preserved. Product sources unchanged120;PRX SHA256
`79e4caa1082af69b5126a45cb26549773c48f9d3854a7698ead5db65a40a7538`.
Original EU digest unchanged;six local REA records+matched120 evidence.
Logs:`build/evidence/5g10_121/full-checks.log`,`native-handoff-final.log`,
`make-all.log`. No PSP/PPSSPP/game/ISO/profile interaction.
Archive `build/distributions/TF1Effects_5G10_121_NATURAL_HANDOFF.zip`;patch
`TF1Effects_5G10_121.patch` against final120 archive. CRC/manifest/privacy/
rootMakefile/five HERO checked. Same product as110 verified clean rebuild;
no new121 clean rebuild or new Lua API/event claimed. Next:actual frame0..4
and7..100 source obligations;positive reactions/other routes remain open.


## 5G10.122 — natural selector to first frame resolver

64 sourceplayer/routebit/turnplayer/outcome/Hand-order combinations connect
actual selector to actual4BA48 stages0..6,real dispatcher/Hand lookup,reach7
without arranged phases/cursor. Zero-target/source-unmarked path,controlled
66ED0/486FC/65BF0/constructor and other query/UI boundaries remain explicit.
All-negative exit andlast-retained key/payload/previouspointer verified.
[NATIVE_DRAW_NATURAL_FRAME_ENTRY.md](NATIVE_DRAW_NATURAL_FRAME_ENTRY.md).

122 natural focused test PASS:64 source/route/turn/outcome/Hand-order cases
connect selector through natural frame0..6 tofirst resolver,stop7; no phase
or cursor arrangement. Final focused run also PASS after removing unused
transport endpoint. Two new local REA records,prior87/119/121 evidence reused;
original EU hash unchanged. Full sequential host suite PASS(exit0),including
64 cases. Default build/staging completion recorded below. Logs under
`build/evidence/5g10_122/`. No game/ISO/profile interaction or new Lua API.


122 final verification (2026-11-17): full sequential host suite PASS(exit0),
including64 natural frame-entry cases;final focused run PASS. `make all`
ran AFTER full suite and PASS/no warnings,five HERO preserved. Product
C/header/assembly unchanged121;PRX SHA256
`79e4caa1082af69b5126a45cb26549773c48f9d3854a7698ead5db65a40a7538`.
Original EU digest unchanged;two new local REA records+prior matched evidence.
Logs:`build/evidence/5g10_122/full-checks.log`,`native-frame-natural-final.log`,
`make-all.log`. No game/PSP/PPSSPP/ISO/profile interaction.
Archive `build/distributions/TF1Effects_5G10_122_NATURAL_FRAME_ENTRY.zip`;
patch `TF1Effects_5G10_122.patch` against final121 archive. CRC/manifest/
privacy/rootMakefile/five HERO checked. Same product as110 verified clean
rebuild;no new122 clean rebuild claimed. No new Lua event/API or full
helper/frame/game proof. Next:frame7 and intermediate source/target
obligations,then original completion/pop without phase arrangements.


## 5G10.123 — step1/3: natural stage7 completion boundary

User requested three consecutive steps. First focused test PASS64 cases:
original natural selector/frame through7 reaches100 directly,group2/zero
targets/controlledFC108=0. No invented frame8..99 traversal. Physical key,
payload,previouspointer and one constructor request preserved. New reusable
host fixture plus stage7 wrapper; product unchanged. REA records retained
under build/evidence/5g10_123/. Full checkpoint in progress before step2.

Step1 checkpoint: focused64 cases PASS;full sequential host suite PASS;
`make all` PASS,five HERO staged. Helper snapshot retained locally under
build/evidence/5g10_123/native_draw_completion_fixture.checkpoint.py.
No product source change or game proof. Proceeding to step2/3.


## 5G10.124 — step2/3: completion barrier100->101

64 natural cases PASS. Stage100 holds twice under controlled busyBCCF4
without repeating constructor/dispatcher or changing entry/count/phase;idle
advances101,without popping yet. Original47D40 local zero-snapshot path now
executes instead of prior helper mock (47BB0 reads controlled0,110454=0).
Step123 regression PASS with updated shared fixture. Full checkpoint started
before step3. Original95 final-state/pop-helper evidence reused.

Step2 checkpoint:64 focused barrier cases PASS;step123 regression PASS;
full sequential host suite PASS;`make all` PASS,five HERO staged. Helper
snapshot retained under build/evidence/5g10_124/. Proceeding to step3/3.


## 5G10.125 — step3/3: natural pop,remaining frames and outer-pump idle

64 focused natural cycle cases PASS:actual101 pop,restart1,remaining physical
resolver,empty102 cleanup,103 busy/idle,104 clear. Exactly one constructor
request per retained physical key,reverse active order,payload/previouspointer
preserved;Hand fixture reindexed after first pop without phase writes.
First full125 suite and makeall PASS. Additional extension now PASS64 cases
uses actual4E0A0 outerpump for initial pending promotion,selector and frame
selection through idle return0,instead of host choosing native component.
New local REA outer-pump record retained. Final suite after extension started.
No game proof;preflight/constructor/source/query/UI/command/barrier/snapshot
endpoints remain controlled. No product source change.

Final125 checkpoint: all four focused64-case matrices PASS; final full
sequential suite PASS (`build/evidence/5g10_125/full-checks-final.log`);
`make all` PASS (`make-all-final.log`). Steps123/124 also have independent
full-suite/build PASS logs. No PPSSPP execution; no new product Lua API.


## 5G10.126 — passo1/4: Preflight nativo nel ciclo

64 cicli +66 casi limite: flag, registro originale, firma fisica9-bit e bypass group2. PASS mirato: `build/evidence/5g10_126/focused.log`.
REA locale e contratti dettagliati: [NATIVE_DRAW_NATIVE_DEPENDENCIES.md](NATIVE_DRAW_NATIVE_DEPENDENCIES.md).
Fixture condivisa estesa con livello cumulativo, default storico invariato.
Nessun C/Lua del prodotto modificato; provider DB/query/constructor controllati,
nessuna prova di gioco. Suite completa e make all cumulativi avviati dopo129.


## 5G10.127 — passo2/4: Bookkeeping nativo con scritture reali

192 cicli: classificazioni controllate0/22/23, gate giocatore/route e bit3/4 a10C380. PASS mirato: `build/evidence/5g10_127/focused.log`.
REA locale e contratti dettagliati: [NATIVE_DRAW_NATIVE_DEPENDENCIES.md](NATIVE_DRAW_NATIVE_DEPENDENCIES.md).
Fixture condivisa estesa con livello cumulativo, default storico invariato.
Nessun C/Lua del prodotto modificato; provider DB/query/constructor controllati,
nessuna prova di gioco. Suite completa e make all cumulativi avviati dopo129.


## 5G10.128 — passo3/4: Snapshot nativo e guardie

64 cicli +24 casi limite: stati0/1/2/3/4/6/7/8/9, priorità e scrittura110454. PASS mirato: `build/evidence/5g10_128/focused.log`.
REA locale e contratti dettagliati: [NATIVE_DRAW_NATIVE_DEPENDENCIES.md](NATIVE_DRAW_NATIVE_DEPENDENCIES.md).
Fixture condivisa estesa con livello cumulativo, default storico invariato.
Nessun C/Lua del prodotto modificato; provider DB/query/constructor controllati,
nessuna prova di gioco. Suite completa e make all cumulativi avviati dopo129.


## 5G10.129 — passo4/4: Controllo sorgente nativo

64 cicli +19 casi limite: gate5533/6073, posizione fisica e query controllate. PASS mirato: `build/evidence/5g10_129/focused.log`.
REA locale e contratti dettagliati: [NATIVE_DRAW_NATIVE_DEPENDENCIES.md](NATIVE_DRAW_NATIVE_DEPENDENCIES.md).
Fixture condivisa estesa con livello cumulativo, default storico invariato.
Nessun C/Lua del prodotto modificato; provider DB/query/constructor controllati,
nessuna prova di gioco. Suite completa e make all cumulativi avviati dopo129.


Final cumulative checkpoint126–129: PASS all493 focused scenarios; PASS
sequential full host suite (`build/evidence/5g10_129/full-checks.log`),
including handoff verification, staging, make dry-run, legacy67 Lua/observer
checks and historical native tests. PASS `make all` (`make-all.log`), no
compiler warning/error text; five HERO staged. Build is incremental; product
PRX unchanged79e4caa1082af69b5126a45cb26549773c48f9d3854a7698ead5db65a40a7538.
All186 product C/header/assembly files byte-identical to125 release; original
EU SHA unchanged. Python compile checks PASS. No PPSSPP/ISO/profile touched.
Deliverable: TF1Effects_5G10_129_NATIVE_DEPENDENCIES.zip and cumulative patch
against125 under build/distributions; Makefile root, five HERO, private game
assets excluded. Full-suite validation is cumulative after the four steps;
focused logs are separate per step. No individual clean rebuild claim.


## Continuazione130–139 — dieci passi di reverse delle query native

Obiettivo: rimuovere risposte simulate dalle query locali di snapshot/source
policy, conservando espliciti import esterni e constructor. Provider libehsys
assente dai22 PRX disponibili (confine già noto72); verificati ora i NID
delle cinque query DB rimaste esterne. Nessuna ISO/EBOOT cercata o aperta.

### 5G10.130 — Conteggio globale sui due lati

PASS 530 scenari mirati, originale `E0F04`.
Test: `python3 tests/test_native_query_global_count_mips.py`.
Log: `build/evidence/5g10_130/focused.log`.
Dettagli/limiti: [NATIVE_STATE_QUERY_HELPERS.md](NATIVE_STATE_QUERY_HELPERS.md).

### 5G10.131 — Ricerca del primo indice5..10

PASS 75 scenari mirati, originale `E0988`.
Test: `python3 tests/test_native_query_field_index_mips.py`.
Log: `build/evidence/5g10_131/focused.log`.
Dettagli/limiti: [NATIVE_STATE_QUERY_HELPERS.md](NATIVE_STATE_QUERY_HELPERS.md).

### 5G10.132 — Conteggio per giocatore con esclusione

PASS 531 scenari mirati, originale `E0C90`.
Test: `python3 tests/test_native_query_player_count_mips.py`.
Log: `build/evidence/5g10_132/focused.log`.
Dettagli/limiti: [NATIVE_STATE_QUERY_HELPERS.md](NATIVE_STATE_QUERY_HELPERS.md).

### 5G10.133 — Conteggio nella mano tramite predicato importato

PASS 33 scenari mirati, originale `EA298`.
Test: `python3 tests/test_native_query_hand_count_mips.py`.
Log: `build/evidence/5g10_133/focused.log`.
Dettagli/limiti: [NATIVE_STATE_QUERY_HELPERS.md](NATIVE_STATE_QUERY_HELPERS.md).

### 5G10.134 — Filtro da posizione a record

PASS 60 scenari mirati, originale `DAF9C`.
Test: `python3 tests/test_native_query_position_filter_mips.py`.
Log: `build/evidence/5g10_134/focused.log`.
Dettagli/limiti: [NATIVE_STATE_QUERY_HELPERS.md](NATIVE_STATE_QUERY_HELPERS.md).

### 5G10.135 — Conteggio occupazione dei cinque slot

PASS 128 scenari mirati, originale `E2354`.
Test: `python3 tests/test_native_query_occupied_count_mips.py`.
Log: `build/evidence/5g10_135/focused.log`.
Dettagli/limiti: [NATIVE_STATE_QUERY_HELPERS.md](NATIVE_STATE_QUERY_HELPERS.md).

### 5G10.136 — Maschera dai bersagli e rami originali

PASS 36 scenari mirati, originale `DDB88`.
Test: `python3 tests/test_native_query_context_mask_mips.py`.
Log: `build/evidence/5g10_136/focused.log`.
Dettagli/limiti: [NATIVE_STATE_QUERY_HELPERS.md](NATIVE_STATE_QUERY_HELPERS.md).

### 5G10.137 — Identità effettiva letta dal terreno

PASS 130 scenari mirati, originale `DF3F0`.
Test: `python3 tests/test_native_query_effective_id_mips.py`.
Log: `build/evidence/5g10_137/focused.log`.
Dettagli/limiti: [NATIVE_STATE_QUERY_HELPERS.md](NATIVE_STATE_QUERY_HELPERS.md).

### 5G10.138 — Ricerca nella catena di record

PASS 201 scenari mirati, originale `DAB1C`.
Test: `python3 tests/test_native_query_record_query_mips.py`.
Log: `build/evidence/5g10_138/focused.log`.
Dettagli/limiti: [NATIVE_STATE_QUERY_HELPERS.md](NATIVE_STATE_QUERY_HELPERS.md).

### 5G10.139 — Ciclo e snapshot con query native

PASS 86 scenari mirati, originale `query integrate`.
Test: `python3 tests/test_native_query_integrated_queries_mips.py`.
Log: `build/evidence/5g10_139/focused.log`.
Dettagli/limiti: [NATIVE_STATE_QUERY_HELPERS.md](NATIVE_STATE_QUERY_HELPERS.md).

Totale1810 casi mirati PASS. Nove corpi di query sostituiscono ulteriori
endpoint simulati; decimo passo verifica64 cicli naturali e22 integrazioni
positive/negative degli snapshot/source gate. Suite completa sequenziale e
make all cumulativi avviati dopo i dieci passi; risultato finale da registrare.


Final130–139 cumulative validation: PASS1810 focused scenarios in ten separate
logs, PASS sequential full host regression suite
(`build/evidence/5g10_139/full-checks.log`), PASS incremental `make all`
(`make-all.log`), five HERO staged, no compiler warning/error text. Host checks
include handoff hashes,stage-cards,make dry-run,legacy67 observers/Lua,old native
paths and all ten new wrappers. Python compile checks PASS. No individual
clean PSP rebuild claim. No emulator,ISO,EBOOT or profile interaction.
Product PRX remains79e4caa1082af69b5126a45cb26549773c48f9d3854a7698ead5db65a40a7538;
186 product C/header/assembly files unchanged from129. EU reference hash
unchanged. Source/test fixture snapshots retained under139 evidence.
Delivery: TF1Effects_5G10_139_NATIVE_STATE_QUERIES.zip and cumulative patch
against129 in build/distributions; Makefile root,five HERO,only our own PRXs,
no original game modules/resources. Native tests require private originals.


## Continuazione140–149 — constructor, posizione fisica e protocolli

Lavoro in corso, solo REA locale/originale MIPS e test host; nessun gioco/ISO.
140 PASS110 casi: E2AC4 +E2778, occupazione/prenotazione/record tag6.
141 PASS64 casi: E2D00 e ordine originale2,3,1,4,0 per32 bitmap e due lati.
142 PASS131 casi: DEA14, terreno e cinque array, chiave9-bit, precedenza,
contatore/nonzero ID e fallback degli snapshot di battaglia.
143 PASS66 casi:21BE4/219D8 con slot/lookup/query nativi, record azione,
forzatura4957 reale dai dati e full-field senza scritture.
144 PASS8192 ID: leaf1D54C, quattro positivi originali, niente etichette metodo.
145 PASS24 casi:C0AF4 +D7FD0, scrittura immediata per giocatore, comando22
solo al cambio del bit, nessuna emissione duplicata per richiesta già applicata.
146 PASS26 casi:213DC locale/remoto, flag e28 byte, snapshot chiavi bersagli;
ritorno del trasporto controllato0 non ripristina lo stato preparato.
147–149 in corso:ricezione15,consumer22,integrazione ciclo/constructor.
Shared tests:tests/native_constructor_cases.py; wrapper per passo. Record REA
provvisori in build/evidence/5g10_140/, da organizzare per milestone.
Non dichiarare movimento/arrivo:constructor e submission preparano stato.


### Checkpoint mirato140–149 completato

Dieci passi PASS,8744 scenari complessivi:8192 riguardano il solo predicato
1D54C su tutti gli ID13-bit; gli altri552 coprono i diversi percorsi.
147 PASS18 casi:ricezione originale15/16,blocco globale e short-read controllato.
148 PASS49 casi:dispatcher/consumer22, bit/player, nonzero, shift32, ripetizioni.
149 PASS64 integrazioni:48 cicli con <=1 richiesta accettata per scenario e16
percorsi constructor->record15->ricevitore, I/O simulato. Il record rimane
pendente anche dopo idle0 della pompa G1:nessuna prova di arrivo.
Fixture copy estesa correttamente da24 a24/28 byte secondo argomento; default
storico resta24. Nessuna regressione del prodotto rilevata nelle prove mirate.
Regressioni complete sequenziali e make all cumulativi avviati dopo i dieci passi.


Final140–149 cumulative validation:8744 focused scenarios PASS in ten separate
logs;8192 of these are the ID-domain leaf test. PASS full sequential host suite
(`build/evidence/5g10_149/full-checks.log`), PASS incremental `make all`
(`make-all.log`), five HERO staged, no compiler warning/error text. Suite includes
handoff/staging/dry-run,legacy67 tests,all ten new wrappers and prior native
regressions. Python compile checks PASS. No separate clean rebuild claim.
186 product C/header/assembly files byte-identical to139; PRX unchanged
79e4caa1082af69b5126a45cb26549773c48f9d3854a7698ead5db65a40a7538.
Original EU hash unchanged. No PPSSPP/ISO/profile or remote binary service used.
Fixture snapshots retained under149 evidence. Deliverable:
TF1Effects_5G10_149_NATIVE_CONSTRUCTOR_PROTOCOL.zip and cumulative patch from139,
under build/distributions,root Makefile,five HERO,own PRXs only,no proprietary
game modules/assets. Native tests require private original binaries.


## Continuazione150–159 — rimozione dalla mano e inserimento nativo

Dieci passi mirati PASS,732 scenari:150 scheduler66;151 scelta Special64;
152 emissioni60/2D256;153 getter zona52;154 copy/equality/swap36;
155 cancellazione Hand25;156 wrapper rimozione6;157 piazzamento campo161;
158 consumer2D48;159 percorso integrato18. Solo REA locale/MIPS originale.
Scoperta di routing:kind3 del constructor usa1F324;1D910/1D590 appartengono
ad altri percorsi. Comando4F da mano è confronto,non la routeSpecial2D.
Consumer originaleCC428 esegue davvero rimozione/compattazione Hand e
piazzamento su Monster slot con chiave fisica preservata. Due copie6092,
chiavi258/511,mano riordinata fra producer e consegna:si muove la copia giusta.
Coda/consegna,DB/UI/busy/copy-zero restano controllati;nessuna prova nel gioco
né ammissione G1 Special generica. Il percorso159 si ferma a phase9 dopo
emissione45; non esegue i predicati successivi che portano a200A0.
Avviate regressioni complete sequenziali e make all cumulativi.


Final150–159 validation:732 focused scenarios PASS in ten separate logs;
full sequential host regressions PASS (`build/evidence/5g10_159/full-checks.log`),
incremental `make all` PASS (`make-all.log`),five HERO staged. No individual
clean rebuild claim. Handoff/staging/dry-run,legacy67 and all historical/native
regressions included. Python compile checks PASS. Product C/Lua unchanged;
186 C/header/assembly files equal149 and PRX remains
79e4caa1082af69b5126a45cb26549773c48f9d3854a7698ead5db65a40a7538.
Original EU hash unchanged. No emulator/ISO/profile or remote binary upload.
Deliverable:TF1Effects_5G10_159_NATIVE_PENDING_MOVEMENT.zip and cumulative patch
from149 under build/distributions,root Makefile,five HERO,own PRXs only,private
game modules/assets excluded. Native tests require private original binaries.


## Continuazione160–179 — fase9, broker G1 e altre sorgenti

Primi dieci passi mirati implementati.160 gateE0B38;161 attesa/phase9;
162 predicati carta/origine senza etichette Fusion/Ritual;163 callback6550
con leaf D8914/B8C28 controllate;164 producer->broker->coda G1 originale.
Il primo tentativo164 con LP0 è stato respinto prima della callback:fixture
corretta a8000LP e mantenuto il caso0 come negativo. Nessun fix del prodotto.
165–168 rimozioni originali GY/banish/Deck/Extra:tail stale e sidecar banish
esplicitamente verificati.169 wrapperE0650 composto sui quattro array.
Proseguono170–179 su cleanup,query,consumer45 e FIFO nativa. Solo binario
privato/REA locale e host MIPS;nessun runtime nel gioco o nuova API Lua.


### Checkpoint mirato160–179 completato

Tutti20 wrapper PASS.170/174 selezionano cleanup di riferimenti con freeD8AE0
controllato;173 verifica ordine cleanup/zero importato,non allocator nativo.
171 lettori stato sorgente;172/176 query record con filtri diversi;
175 posa S/T;177 consumer45 muta flag/metadata/counter nativi.
178 FIFO originale su due movimenti,copie stesso ID e Hand riordinata;
17920 integrazioni(2player x5array x2chiavi) usano constructor,Specialscheduler,
FIFO/consumer22/60/2D/45,poi producer e broker G1 reali con predicatiD8914 e
B8C28 controllati. Nessuna consegna manuale nel179;G1 rimane pending,no resolve.
Gli array sono fixture del percorso interno,non prova di legalità della carta
6550 in ciascuna zona né metodi Fusion/Ritual. Avviati suite completa e make all.

### Chiusura analisi160–179 — integrità (2026-11-18)

Verificati20 wrapper mirati:1041 scenari PASS,inclusi32 del169
(otto nuovi controesempi di alias). Hash originale EU invariato. Confronto
con ZIP159:186 file C/header/assembly/include del prodotto identici; PRX
prodotto SHA25679e4caa1082af69b5126a45cb26549773c48f9d3854a7698ead5db65a40a7538.
py_compile dei due helper e dei20 wrapper PASS. Integrità e checkpoint fixture
in build/evidence/5g10_179/. Prima suite cumulativa e make all PASS; secondo
run finale avviato per includere nel cumulativo gli otto controesempi aggiunti.
Nessuna modifica C/Lua,nessun nuovo metodo summon o prova PPSSPP.

### Batch160–179 completato

Verifica finale160–179: `bash scripts/codex/run_checks.sh --full` PASS
sequenziale, inclusi tutti i20 wrapper aggiornati (1041 casi mirati);
`make all` reale PSPDEV/Docker PASS con staging dei cinque HERO.
Log cumulativi: `build/evidence/5g10_179/full-checks-final.log` e
`build/evidence/5g10_179/make-all-final.log`. Questi sono controlli finali
dell’intero batch, non venti ricostruzioni pulite indipendenti.
Integrità:28 osservazioni REA locali con digest EU coerente,186 file del prodotto
invariati rispetto a159,PRX invariato. Nessun test PPSSPP eseguito,come richiesto.

Distribuzione:TF1Effects_5G10_179_POST_MOVE_G1_FIFO.zip e patch cumulativa179
contro159 in build/distributions/. Makefile alla radice, sorgenti e cinque
HERO; originali e immagini del gioco esclusi. La patch riguarda test/documenti/
runner,nessuna nuova implementazione C/Lua. Prossima priorità:query condizione
G1 ancora controllate e cammino pending->prepare/resolve,non nuove etichette.

## Continuazione180–183 — query della condizione G1 (2026-11-18)

REA locale su EU invariato: D8914, B8C28, B8B58, B64DC e B88B4.
Quattro wrapper nuovi PASS:16+366+96+64=542 scenari. Non più simulati
D8914/B8C28 nel percorso183; restano controllati E0C90/E0F04 e FC0F0.
La callback6550 legge il GY opposto, filtra classificazione22 e accumula
descrittori interi con codice zona14. Query B8C28 restituisce delta e ripristina
solo il contatore,non le celle scritte. Saturazione511 con scritture ripetute
nella cella511:controesempio registrato,nessuna affermazione di bug raggiungibile.
Lookup364 righe normali più sentinella65535 a indice364/callbackB87A0.
Prima aspettativa host (65535 assente) corretta dopo confronto con bytes:non
regressione del prodotto. EsplorazioneAE670 non è la callback6550:record
rea-enumerator.json conservato ma escluso dalle evidenze positive.
Avviati regressione cumulativa sequenziale e build PSPDEV. Nessuna modifica
C/Lua,nessun prepare/resolve dimostrato e nessun test PPSSPP per scope utente.

### Verifica finale180–183

Suite cumulativa sequenziale `bash scripts/codex/run_checks.sh --full`:PASS.
`make all` reale PSPDEV/Docker:PASS,cinque HERO presenti nello staging.
Durante il cumulativo è stata affinata soltanto la fixture mista182:classificazione
deterministica per ID6092/6093 invece che per occorrenza. Dopo il cumulativo
sono stati rieseguiti in sequenza tutti e quattro i wrapper nella versione
finale:16+366+96+64=542 PASS. Nessuna modifica a fixture condivise precedenti
o codice prodotto. py_compile PASS;186 file C/header/assembly/include invariati
rispetto a179 e PRX SHA256 invariato:
`79e4caa1082af69b5126a45cb26549773c48f9d3854a7698ead5db65a40a7538`.
Log:build/evidence/5g10_180/full-checks.log,make-all.log,focused-*.log.
Sette osservazioni REA conservate localmente;una pista AE670 esplicitamente
esclusa. Nessun test PPSSPP eseguito nello scope corrente.

Archivio183 completo e patch contro179 in build/distributions/. Originali
privati esclusi,Makefile alla radice e cinque HERO inclusi. Priorità successiva:
E0C90/E0F04 e classificazione originale,poi promozione/prepare/resolve6550;
non presentare il conteggio dei test come copertura di tutti gli eventi.

## Continuazione184–186 — terreno reale e promozione G1 (2026-11-18)

Tre nuovi wrapper PASS:1372 condizioni su stati reali del terreno,128 ammissioni
G1 e4 promozioni con due richieste ammesse. E0C90/E0F04 e getter DF3F0 originali
sostituiscono le relative query simulate; FC150/FC108/FC0F0 restano import
controllati,deterministici per ID. Il providerlibehsys non è fra i22 PRX locali:
ricontrollato inventario export,stubFC0F0 jr ra/nop non spacciato per funzione.
Il percorso186 promuove due copie6550 con chiavi258/511 e titolari uguali/diversi,
confrontando tutti48 byte prima/dopo. Modificando il terreno dopo l’ammissione,
la promozione4DE54 copia i record già ammessi senza rieseguire la condizione;
questo non dimostra assenza di controlli successivi. Non è una nuova scoperta
del meccanismo4DE54,già studiato:ora è composto con la condizione6550 più ampia.
Avviata suite cumulativa sequenziale e make all. Nessuna modifica C/Lua.

### Aggiunto187 dopo il cumulativo iniziale

30 casi originalA5A54 fasi0–3 PASS:queryB8C28 nativa, helper UI/selezione/A300C
controllati. Non è invocazione dal scheduler e non prova l’effetto applicato.
Aspettativa host fase1/flag0 corretta:V0 resta1,non0;registrato nel rapporto.
Batch finale184–187:1534 mirati. Suite completa sui primi tre nuovi wrapper
PASS e make all PASS;aggiunto il quarto wrapper e avviata riesecuzione finale
sequenziale di tutti e quattro più build. Non dichiarate due suite complete.

### Chiusura184–187

1534 casi mirati finali PASS,py_compile PASS. Suite cumulativa PASS prima
dell’aggiunta del wrapper187;poi tutti e quattro i wrapper rieseguiti in
sequenza e make all finale PASS,cinque HERO preparati. L’ultima asserzione
della riga registro187 verificata separatamente PASS. Corretta distinzione
CSV file offset107304 vs VA1072A4 (differenza60hex):non modifica al binario.
186 file prodotto identici a183,PRX invariato. Nessuna prova PPSSPP.
Log in build/evidence/5g10_184/:full-checks.log,focused-*.log,make-all-final.log.
Archivio187 e patch contro183 in build/distributions/,senza originali privati.

## Continuazione188–191 — selezione e richiesta29 (2026-11-18)

Quattro wrapper PASS:90 getter47820,144 operandiA300C/A2E18/C45C8,16
callbackA5A54 fase3 fino alla codaCD700 e12 initializer470F0 con queryB8BC8
nativa. Totale262. Missing ordinal restituisce one-past-count,nonNULL;ordine
deriva dal byte alto nei metadata e non dall’indice dell’array. Operando
memorizza chiave low9 e zona low4 mentre il pacchetto conserva low16;campioni
fuori dominio non sono input sicuri. Contatore context+6 può avvolgersi a255.
Fase3 esegue getter e costruttori nativi:solo le scelte/rank sono predisposti
nella fixture,non prodotti dalla UI. Initializer470F0 segue entrambe le route
locale/notification con helperUI/importati controllati. Nessun consumer29 o
spostamento effettivo dimostrato. Corretta nel test190 la prima aspettativa:
CD700 usa queue10D0C8/count10D8C8,non lo staginglocale110C58/111CF4. Nessun
fix del prodotto. Avviata suite completa con tutti e quattro i nuovi wrapper
registrati e successivo make all.

### Verifica finale188–191

Suite cumulativa sequenziale `bash scripts/codex/run_checks.sh --full`:PASS
con tutti e quattro i wrapper registrati prima dell’avvio,262 casi mirati
inclusi nel log. `make all` reale PSPDEV/Docker:PASS,staging cinque HERO integro.
py_compile PASS. Log:build/evidence/5g10_188/full-checks.log,make-all.log,
focused-*.log. Sei osservazioni REA locali con digest EU verificato.
186 file C/header/assembly/include del prodotto invariati rispetto a187;
PRX SHA256 invariato:
`79e4caa1082af69b5126a45cb26549773c48f9d3854a7698ead5db65a40a7538`.
Nessuna prova PPSSPP,consumer29 o applicazione effettiva di un effetto.
Archivio191 completo e patch contro187 in build/distributions/:Makefile
alla radice,cinque HERO e sorgenti,nessun binario originale del gioco.

## Continuazione192–195 — consumer nativo29 (2026-11-18)

Quattro wrapper PASS:48 lookup DEFA0/DF014,48 riordini E91C0/E92B4,24
consumer D1D80 fasi0/1/2,12 percorsi stage3->CD700/CE07C->dispatch->consumer29.
Totale132. Table10A21C[29hex]=CDB8C,JAL0C034760->D1D80. GY/banish
riordinati a conteggio invariato,banish mantiene sidecar;non è banishment.
Correzione dopo i test sui bit alti:lookup usa bit13 e bits22..29,quindi
il riferimento9bit completo;la lettura iniziale a7bit era errata. Missing lookup -1 può generare notify16
senza riordino:consumer non è validatore di subject valido. Consumer attese
F75D0 controllate;ring128 per rank>=6,provenienza e stato preservati nei
bounded test. Allowlist scritture estesa soloCE74..CF78 perring128,dopo stop
host controllato suCF76. Nessun bug prodotto dichiarato. Avviata regressione
cumulativa con tutti e quattro i wrapper registrati e successivo make all.

### Correzione192:larghezza identità e suite iniziale

La prima interpretazione7bit era sbagliata:((hword<<18)&FFFFFFFF)>>24
estrae8bit,bits22..29 del descrittore;con ownerbit13 ottiene9bit. Aggiunti
quattro scenari per due descrittori che differiscono al bit29:lookup riconosce
entrambi agli indici0/1 con riferimenti distinti di256.192 passa52 casi;batch
finale136. Corrette anche le descrizioni dei bit in rapporti184–191 e l’oracolo
del vecchio test190 (i suoi casi piccoli non cambiano esito). La suite iniziata
ha intercettato l’aspettativa errata durante questa modifica e si è fermata;
log conservato full-checks-initial-failed.log. Riesecuzione completa finale
avviata con codice corretto e congelato. Nessuna regressione C/Lua del prodotto.

### Verifica finale192–195

Suite completa corretta `bash scripts/codex/run_checks.sh --full`:PASS
sequenziale con tutti e quattro i nuovi wrapper,136 casi mirati inclusi.
Prima suite:FAIL per aspettativa errata nel test192,conservata separatamente;
non è un fallimento del plugin. `make all` reale PSPDEV/Docker:PASS con
staging cinque HERO. py_compile PASS;regressione vecchio190 aggiornata PASS.
Log:build/evidence/5g10_192/full-checks-initial-failed.log,full-checks-final.log,
make-all.log,focused-*.log,regression-stage3.log.
186 file C/header/assembly/include prodotto e PRX identici a191;SHA256 PRX:
`79e4caa1082af69b5126a45cb26549773c48f9d3854a7698ead5db65a40a7538`.
Nessun nuovo evento/API Lua o effetto completo,nessuna prova PPSSPP.
Archivio195 e patch contro191 in build/distributions/,Makefile alla radice
e cinque HERO inclusi,senza binari originali del gioco.

## 5G10.196 — Risoluzione 6550 fino alla coda

Venti verifiche host attraversano il dispatcher originale, le fasi 127/128
e i produttori di 0x33 e 0x36. La fixture controlla regola e posizione.
Il consumer 0x33 è mappato fino a D3710 e il consumo resta da testare.
[Rapporto, offset e riproduzione](../../RAPPORTO_5G10_196.md)

Suite cumulativa e make all PASS. Le due prove supplementari sul
consumer sono state eseguite separatamente dopo il passaggio del wrapper
nella suite. Log in build/evidence/5g10_196/.

## Riordino della documentazione dopo la 5G10.196

Il README e la guida di avvio sono stati ridotti ai passaggi correnti.
L’indice in docs/README.md collega API, build, reverse e verifiche.
216 rapporti e note di versione sono stati accorpati in nove volumi in
docs/STORICO/. Le sezioni conservano i risultati e i nomi di provenienza.
I documenti di riferimento per l’handoff 5G10.67 e il rapporto corrente
restano consultabili dalla radice. Il backup locale della documentazione
precedente è build/doc-cleanup-before.zip. Rimossi i cache Python generati
da test e strumenti. Gli artefatti storici e i log di reverse restano
disponibili per riprodurre le verifiche.

Secondo passaggio di pulizia. I 26 documenti storici rimasti in radice
sono confluiti nei volumi Prove storiche, Carte e grafica, Stato e release.
Il backup di questo passaggio è in build/doc-cleanup-phase2-before.zip.
Le directory di verifica delle patch rimosse contenevano esclusivamente
file identici a quelli negli ZIP di release. La corrispondenza per il
ripristino è registrata in build/doc-cleanup-patch-bases.json.

Terzo passaggio di pulizia. Accorpate 25 copie storiche di build pulite.
Per ciascuna copia, i file identici sono recuperabili dallo ZIP di release
locale e i file differenti sono conservati in
`build/clean-build-snapshot-deltas.zip`. Verificati tutti gli SHA-256 prima
della rimozione e provato il ripristino della 5G10.110 con
`python3 build/restore-clean-build-snapshot.py clean-110-source`.
Il risparmio netto sui contenuti è circa 683 MB. Il ripristino conserva
contenuto, permessi dei file e struttura delle directory.

Ultima passata di pulizia. Le due copie storiche package-rebuild-check e
package-rebuild-check70 sono raccolte in
`build/package-rebuild-snapshots.tar.gz`. Il confronto ricorsivo con
un’estrazione di prova è passato prima della rimozione delle directory.
Per ripristinarle usa `tar -xzf build/package-rebuild-snapshots.tar.gz -C build`.

Alla ripresa dello sviluppo, partire dal [rapporto 5G10.196](../../RAPPORTO_5G10_196.md).
Il consumer `0x33` è verificato fino all’ingresso in fase 2. I prossimi
confini sono la scrittura nelle zone da quel punto e il consumer `0x36`,
che riceve la richiesta del bonus.

## 5G10.197–198 — Consumer 0x36 e 0x33

56 casi host verificano dispatch e record di tipo 3 per 0x36. Quattro
casi eseguono la fase 2 di 0x33, compresi rimozione GY e inserimento banish
quando la richiesta è pronta. Il lettore del bonus ATK e il percorso composto
con FIFO e scheduler restano aperti. [Evidenze e riproduzione](NATIVE_6550_CONSUMERS.md)

Regressione cumulativa e make all PASS. Build e staging dei cinque HERO
verificati. Log in build/evidence/5g10_197/.

## 5G10.199–200 — Bonus ATK della carta 6550

48 casi dal consumer 0x36 all’accumulatore ATK nativo e 8 casi di
selezione dei record da rimuovere. [Evidenze, offset e limiti](NATIVE_6550_BONUS_READER.md)

Regressione cumulativa e make all PASS con staging dei cinque HERO.
Log in build/evidence/5g10_199/.

La 5G10.201 esegue lo scollegamento originale del record di tipo 3 in
12 scenari. Registrato il wrapper nella suite. La prova dedicata è PASS.
[Rapporto](NATIVE_6550_BONUS_READER.md)

## 5G10.202 — Rimozione del bonus tramite copertura

Sei casi host verificano attesa, copertura, scopertura e FIFO originale
per i comandi 0x36/0x35. Il record di tipo 3 viene scollegato e la
scopertura lascia la lista vuota. [Evidenze e riproduzione](NATIVE_6550_BONUS_READER.md)

Regressione completa e make all PASS, inclusi i cinque HERO.
Log in build/evidence/5g10_202/.

## 5G10.203–204 — Risultato nativo ATK e DEF

32 casi dal lettore dei record alle scritture nel contesto, inclusi
accumulo di più record e limite a zero. 18 casi per i due cicli di
dimezzamento. Regole controllate e frame sintetico.
[Evidenze e riproduzione](NATIVE_STAT_OUTPUT.md)

Regressione cumulativa e make all PASS con i cinque HERO.
Log in build/evidence/5g10_203/.

## 5G10.205 — Ingresso del calcolo delle statistiche

18 scenari e 54 invocazioni di 0xEB5A8 fino al ritorno. Verificati il
caricamento dallo slot, l'accumulo del bonus e l'isolamento rispetto
alla copia vicina con lo stesso ID. Catalogo e query controllati.
[Evidenze e riproduzione](NATIVE_STAT_OUTPUT.md)

5G10.205: regressione cumulativa e make all PASS con i cinque HERO.
L’estensione ai getter è PASS nella prova mirata finale.
Log in build/evidence/5g10_205/.

## 5G10.206 — Statistiche e punto di vista

20 scenari e 80 query verificano il wrapper 0x143C, i valori stimati
e il calcolo effettivo con il record della carta 6550. Registrato il
wrapper nella suite cumulativa. [Evidenze e riproduzione](NATIVE_STAT_OUTPUT.md)

## 5G10.207 — Scansione originale dell'ATK massimo

20 scenari e 60 scansioni verificano 0x1478 attraverso la vista 0x143C.
Entrambi i predicati sono controllati. Provati slot escluso, carta
respinta e nessun candidato. [Evidenze e riproduzione](NATIVE_STAT_OUTPUT.md)

Regressione cumulativa fino alla 5G10.206 e make all PASS. Il wrapper
5G10.207 è stato aggiunto durante la regressione e provato separatamente.
Log in build/evidence/5g10_206/.

## 5G10.208 — Decisione basata sull'ATK massimo avversario

50 casi host compongono il consumer 0x36, il calcolo dello slot,
la vista e la scansione attraverso il chiamante 0x1580. Il test
discrimina il minimo 1500 e il cambio di ritorno a 1501.
Le risposte dei predicati restano controllate.
[Evidenze e riproduzione](NATIVE_STAT_OUTPUT.md)

5G10.208: regressione cumulativa e make all PASS, cinque HERO inclusi.
Log in build/evidence/5g10_208/.

## 5G10.209 — Confronto a partire dallo slot

40 scenari e 80 chiamate a 0x17F0. Verificati il passaggio di ATK e DEF
a 0x1580, i ritorni 0/1/-1 e il ripristino dello stato dello slot.
[Evidenze e riproduzione](NATIVE_STAT_OUTPUT.md)

5G10.209: regressione completa e make all PASS con i cinque HERO.
Log in build/evidence/5g10_209/.

## 5G10.210–212 — Arrivi Special e confronto con il legacy C

40 arrivi Special distinguono movimento e richiesta G1 del soggetto.
48 casi verificano due salti diretti alla coda con prefissi diversi.
Il sorgente C v0.4 e l'handoff REV4 hanno fornito il caso Sakuretsu,
verificato con 80 invocazioni della condizione originale di gruppo 0.
[Evidenze, riferimenti legacy e riproduzione](LEGACY_EVENT_CROSSCHECK.md)

Regressione cumulativa 210–211 e make all PASS. Il test 212 è stato
aggiunto durante la regressione e ripetuto separatamente con esito PASS.
Log in build/evidence/5g10_210/.

## 5G10.213–215 — Armatura Sakuretsu dal registro al bersaglio

250 casi host verificano candidato, preparazione, registro di gruppo 0,
maschera e rilettura del bersaglio. La chiave e i due bit dei metadati
bloccano il resolve dopo sostituzione della carta o modifica dello slot.
Il consumer della distruzione e il producer di battaglia restano aperti.
[Evidenze e riproduzione](NATIVE_SAKURETSU_CALLBACKS.md)

Regressione completa e make all PASS con i cinque HERO.
Log in build/evidence/5g10_213/.

## 5G10.216–217 — Movimento di Armatura Sakuretsu

20 casi dal resolve alla maschera e 10 fino allo svuotamento dello slot
e all'append nel Cimitero tramite 0x31 originale. La preparazione della
maschera, alcuni predicati e gli import restano controllati.
[Evidenze e riproduzione](NATIVE_SAKURETSU_CALLBACKS.md)

Regressione cumulativa finale e make all PASS con i cinque HERO.
Log in build/evidence/5g10_216/.

## 5G10.218–219 — Producer di battaglia 0x12

360 casi host verificano il ramo G1 legato all'attaccante, la
scansione G1 degli osservatori e la pubblicazione separata
0xA9E94. Chiave del candidato e payload booleano sono distinti.
Il matcher di gruppo 0 resta da comporre con Sakuretsu.
[Evidenze e riproduzione](NATIVE_ATTACK_PRODUCERS.md)

## 5G10.220 — Pubblicazione 0x12 nel buffer originale

120 scenari aggiungono l'esecuzione di 0xA9E94 e verificano i dati
nel buffer locale. La coda G1 è intercettata per osservare gli
argomenti. [Evidenze e riproduzione](NATIVE_ATTACK_PRODUCERS.md)

Regressione cumulativa 218–219 e make all PASS con cinque HERO.
La 220 è PASS nella prova mirata finale. Log in build/evidence/5g10_218/.

## 5G10.221 — Ammissione di Sakuretsu dal buffer 0x12

224 casi MIPS host collegano il publisher originale al matcher di gruppo
0, alla condizione di Sakuretsu e alla coda originale. Metà attraversa
la callback di attivazione originale con lo stato di selezione predisposto. Verificati ordine
di ammissione, sostituzione e append, e conservazione del payload
separato dalla chiave della trappola. Suite registrata in
`scripts/codex/run_checks.sh --full`. Artefatto REA e log locali in
`build/evidence/5g10_221/`.
[Offset, limiti e riproduzione](NATIVE_ATTACK_PRODUCERS.md#5g10221--dal-buffer-alla-richiesta-di-armatura-sakuretsu)

Regressione completa e `make all` PASS, con staging dei cinque HERO.
PPSSPP fuori dal perimetro di questa fase.

## 5G10.222 — Promozione e dispatch di Sakuretsu

La suite `tests/test_native_attack_group0_matcher_mips.py` aggiunge
224 scenari MIPS. La richiesta prodotta dalla conferma nativa passa
per la promozione e i due dispatcher di registro. Verificati copia
integrale, distinzione fra payload, chiave della trappola e operando
dell’attaccante, e rifiuto della sostituzione con stesso ID e chiave
diversa. Evidenze locali in `build/evidence/5g10_222/`.
[Offset, limiti e riproduzione](NATIVE_ATTACK_PRODUCERS.md#5g10222--promozione-e-dispatch-della-richiesta-di-sakuretsu)

Regressione completa e `make all` PASS, inclusi i cinque HERO.
PPSSPP fuori dal perimetro della fase.

## 5G10.223 — Sakuretsu dalla conferma al movimento

224 nuovi casi MIPS in `tests/test_native_attack_group0_matcher_mips.py`
estendono il dispatch fino al pump FIFO. Verificati ordine dei comandi
0x29/0x31, conservazione di ID e chiave fisica in Cimitero e
rifiuto della sostituzione con lo stesso ID. La configurazione
del ramo di movimento è condivisa con la regressione 5G10.216–217.
[Offset, riproduzione e limiti](NATIVE_ATTACK_PRODUCERS.md#5g10223--dalla-richiesta-al-cimitero-tramite-fifo-nativa)

Regressione completa e `make all` PASS, inclusi i cinque HERO.
Evidenze REA e log in `build/evidence/5g10_223/`.

## 5G10.224 — Sakuretsu nel frame di catena

224 nuovi scenari in `tests/test_native_attack_group0_matcher_mips.py`
verificano gli stadi 5–6 originali di `0x4BA48`, la fase 128,
il puntatore alla richiesta attiva e la consegna al dispatcher
originale. Conservate le verifiche di movimento e sostituzione.
[Evidenze e limiti](NATIVE_ATTACK_PRODUCERS.md#5g10224--frame-di-risoluzione-stadi-56)

## 5G10.225 — Conferma di Sakuretsu sul campo

112 casi MIPS aggiungono la callback originale `0x2FA20`
e il producer 0x35. Verificati slot ricavato da base+offset,
stato temporaneo ripristinato, pulizia del flag e ingresso
nel matcher. Il consumer del comando 0x35 resta da comporre.
[Evidenze e limiti](NATIVE_ATTACK_PRODUCERS.md#5g10225--conferma-di-una-trappola-già-sul-campo)

## 5G10.226 — Composizione del percorso di campo

224 scenari MIPS aggiungono il consumo del comando 0x35
alla conferma nativa di campo, poi verificano il frame 5–6
e la FIFO del movimento nei casi ammessi. La scelta iniziale
dello slot e l'avvio della catena fino allo stadio 5 sono
predisposti. Evidenze e log sotto `build/evidence/5g10_226/`.
[Mappa e riproduzione](NATIVE_ATTACK_PRODUCERS.md#5g10226--conferma-sul-campo-comando-0x35-e-risoluzione)

Regressione completa e `make all` PASS con i cinque HERO.
La versione finale della fixture usa anche l'inizializzatore
originale `0x314B8`. Ripetizione mirata finale PASS nei log
`focused.log`. Verifica host-only.

## 5G10.227 — Stadi iniziali di Sakuretsu

224 casi host aggiungono l'ingresso allo stadio 0. Nei casi
ammessi il frame attraversa 0 → 2 → 4 → 5 → 6 → 7.
Confermati movimento e rifiuto della sostituzione.
[Evidenze e limiti](NATIVE_ATTACK_PRODUCERS.md#5g10227--ingresso-del-frame-allo-stadio-0)

Suite completa e `make all` PASS con cinque HERO.
Log ed evidenze locali in `build/evidence/5g10_227/`. Stato host-only.

## 5G10.228 — Scansione e conferma delle copie di Sakuretsu

Otto casi in `tests/test_native_set_trap_selector_mips.py`
eseguono il chiamante `0x10C20`, distinguono due copie
e confermano il candidato nella coda originale. Test incluso
in `scripts/codex/run_checks.sh --full`.
[Evidenze e limiti](NATIVE_ATTACK_PRODUCERS.md#5g10228--selezione-di-due-copie-sul-campo)

Suite completa, `make all` e staging dei cinque HERO PASS.
Log ed evidenze REA locali in `build/evidence/5g10_228/`.

## 5G10.229 — Disponibilità e conferma di risposta

96 casi MIPS verificano `0xAA698` e il filtro originale delle
notifiche. Gli otto casi di selezione attraversano ora il
gestore `0xAAD84`, che instrada la copia scelta al matcher
attraverso gli stati 11 e 30. Con selezione assente torna
allo stato 5 senza accodare. Rimangono da riprodurre scelta
e annullamento dell'interfaccia. Prova host-only.
[Evidenze e riproduzione](NATIVE_ATTACK_PRODUCERS.md#5g10229--disponibilità-di-risposta-e-dispatch-di-conferma)

Suite completa e `make all` PASS, con staging dei cinque HERO.
Test mirati finali PASS. Log in `build/evidence/5g10_229/`.

## 5G10.230 — Distinzione dei trigger 0x12, 0x13 e 0x14

Classificata la dichiarazione d'attacco 0x12. Il confronto
host MIPS fra i tre producer aggiunge 24 scenari e distingue
il flag di 0x12, lo zero di 0x13 e la coppia di combattenti
di 0x14. Riproduzione e limiti nel [rapporto](NATIVE_ATTACK_PRODUCERS.md#5g10230--classificazione-dei-trigger-di-battaglia).

## 5G10.231 — Ammissione G1 per 0x12 con attaccante distinto

Otto casi eseguono la coda e l'ammissione originali,
con callback controllato. Verificati rifiuto, inserimento
e trasporto separato di titolare e attaccante. Il nuovo
test è registrato nella suite completa e passa in esecuzione
mirata. Stato host-only, hook di produzione ancora da integrare.
[Evidenze e riproduzione](NATIVE_ATTACK_PRODUCERS.md#5g10231--ammissione-g1-con-attaccante-separato)

## 5G10.232 — Nuovi candidati: uscita dal campo e trasferimento al Cimitero

48 casi MIPS distinguono la notifica 0x1B dalle destinazioni
sul campo e verificano i bit di destinazione e identità
del producer 0x1C. La 0x1B copre anche Mano e banish.
I risultati riguardano il producer. L'ammissione Lua resta
aperta. [Evidenze e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md#5g10232--distinct-field-departure-and-graveyard-transfer-routes)

## 5G10.233 — Verifica di ammissione 0x1B e 0x1C

Verificati tutti gli ID per la disponibilità di risposta e 72
scenari nel matcher di gruppo 0. La riga originale 6825 ammette
0x1B per il Cimitero nei casi positivi e rifiuta 0x1C.
0x1C viene saltato anche nel filtro di disponibilità.
[Offset, riproduzione e limiti](NATIVE_EVENT_REQUEST_AUDIT.md#5g10233--movement-eligibility-and-original-group-0-admission)

## 5G10.234 — 0x1B dal movimento completato alla coda G1

Otto scenari host compongono la pubblicazione, lo spostamento
effettivo al Cimitero e l'ammissione originale G1 dopo la
conferma dell'identità fisica. La fixture invoca esplicitamente
la richiesta, con callback controllato. Restano da integrare
il punto di consegna di produzione e il simbolo Lua.
[Prova e limiti](NATIVE_EVENT_REQUEST_AUDIT.md#5g10234--completed-field-departure-followed-by-g1-admission)

## 5G10.235 — Distruzione e invio generico al Cimitero

24 casi del mover originale distinguono, a parità di
destinazione, i comandi 0x31 e 0x40 e il bit 15 del
payload 0x1B. Il matcher 6825 rifiuta il bit zero
nella matrice ampliata a 144 casi. Test mirati PASS.
[Evidenze e limiti](NATIVE_EVENT_REQUEST_AUDIT.md#5g10235--destruction-route-inside-the-0x1b-payload)

## 5G10.236 — Controesempio battaglia al filtro per causa

16 casi MIPS verificano che il producer 0x16 imposta
anch'esso bit 15. Il ramo sotto il predicato 6039 cambia
destinazione a Deck 13 e conserva il flag. Verificati
chiave dell'osservatore separata dal soggetto e ramo senza
enqueue. [Evidenze e limiti](NATIVE_EVENT_REQUEST_AUDIT.md#5g10236--battle-destruction-shares-the-destruction-bit)

## 5G10.237 — Cambio di posizione 0x0B e ramo 0x09

128 casi host MIPS separano comando 0x34, notifica e
scritture del consumer. Identità fisica nel payload,
controesempio 0x09 e filtri nativi G1 per ID verificati.
Test mirati PASS. Esposizione Lua del trigger ancora aperta.
[Evidenze e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md#5g10237--position-command-and-notification-split)

## 5G10.238 — Scoperta del mostro, distinto dal Flip Summon

48 casi host confermano il producer 0x0C, il ramo
contrario 0x09 e la richiesta G1 opzionale, con identità
fisica conservata. L'ammissione Lua resta aperta.
[Evidenze e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md#5g10238--reveal-notification-and-optional-native-self-request)

## 5G10.239 — Dieci producer e filtro delle risposte

Passati 40 frammenti di pubblicazione e 400 interrogazioni
di disponibilità per Set Magia/Trappola, i tre tempi del
danno di battaglia, danno da effetto, guadagno LP, fine
Battle Phase, relazione, aggiunta alla Mano e rivalutazione
del Deck. Nessuna ammissione G1 dedotta dal filtro.
[Evidenze e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md#5g10239--ten-publication-and-eligibility-contrasts)

## 5G10.240 — Backlog del filtro e payload del danno 0x0F

I codici ignorati dal filtro sono registrati nel [backlog](NATIVE_NOTIFICATION_ELIGIBILITY.md#codici-rinviati-dal-filtro).
32 casi host verificano importo saturato, lati, slot,
CMD25 e payload originale. Resta da verificare il
consumer per il momento esatto della perdita LP.
[Evidenze e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md#5g10240--battle-damage-amount-and-command-boundary)

## 5G10.241 — Dieci verifiche del commit del danno di battaglia

10 casi host collegano 0x0F, CMD25 e scrittura LP nello
stadio 4. Verificati entrambi i lati, danno letale, saturazione
e attesa del consumer. Test mirati PASS.
[Evidenze e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md#5g10241--ten-battle-damage-completion-scenarios)

## 5G10.242 — Dieci contrasti fra danno imminente e danno da effetto

Cinque scenari 0x0E e cinque 0x10 verificano payload,
saturazione, importo zero e due blocchi nativi. Il confronto
distingue il campo modalità di CMD25 e il momento di
notifica dalla scrittura dei LP. Test mirati PASS.
[Evidenze e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md#5g10242--pending-battle-damage-versus-effect-damage)

## 5G10.243 — Scarto e codici dinamici di Evocazione

10 casi host verificano due callsite dinamici: scarto
0x1D contro movimento 0x1E e tre risultati 0x06–0x08.
Confermata anche la disponibilità di risposta per
0x1F–0x21. I producer dei tentativi, il confine costo/effetto,
cambio di controllo e attivazione/catena restano aperti.
[Evidenze e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md#5g10243--dynamic-discard-and-summon-notifications)

## 5G10.244–245 — Cambio di controllo e negazione

50 scambi di controllo verificano slot, descrittore e chiave
fisica. Dieci slot vuoti impediscono il comando. Altri 20
casi di catena verificano marcatura della richiesta precedente
e dispatch di distruzione limitato al campo, con caso nullo
separato. Nessun evento Lua aggiunto. Prove host.
[Evidenze e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md#5g10244--control-exchange-command-and-physical-transition)

Suite completa e `make all` PASS, con staging dei cinque HERO.
La 245 passa anche nella prova mirata. Log sotto
`build/evidence/5g10_244/` e `build/evidence/5g10_245/`.

## 5G10.246 — Cambio di controllo unilaterale

Dieci casi verificano CMD3D e il movimento allo stadio 1.
Sei trasferimenti conservano ID e chiave fisica. Quattro
negativi coprono origine vuota e destinazione occupata.
Il punto di scrittura è identificato. Il trigger Lua e la
riconciliazione a scadenza restano aperti.
[Evidenze e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md#5g10246--one-way-control-transfer-preserves-the-physical-key)

## 5G10.247 — Conferma Magia/Trappola e promozione originale

Dieci scenari confrontano Anfora dell'Avidità e Sakuretsu.
La conferma crea una richiesta pending con codice distinto
(0x00/0x12). Lo scheduler la promuove solo dopo il gate
busy preservando chiave e voce completa. Test mirati PASS.
[Evidenze e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md#5g10247--common-confirmation-and-separate-chain-promotion)

## 5G10.248–250 — Selettore, callsite dinamici e risoluzione

34 casi host aggiungono il passaggio naturale dal selettore
al frame per Magia e Trappola, identificano i codici dei
callsite 0x3E634 e 0x8391C e verificano il dispatch singolo
per le richieste trattenute. I resolver della matrice 250
sono intercettati. Prove host-only.
[Evidenze e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md#5g10248--selector-handoff-for-a-confirmed-spell-or-trap)

## 5G10.251 — Producer dei tre tentativi di Evocazione

12 casi host verificano 0x1F/0x20/0x21, payload fisico
e transizione dello scheduler 7/8. Ricostruiti i tre
chiamanti nativi. Esito di negazione e Lua ancora aperti.
[Evidenze e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md#5g10251--native-attempt-producer-for-all-three-summon-classes)

Suite completa fino alla 250 e `make all` PASS con cinque
HERO. La 251, aggiunta durante la suite, passa nei controlli mirati.

## 5G10.252 — Quattro origini di Special nella costruzione nativa

16 casi eseguono i caller originali di Polimerizzazione,
Rituale del Luster Nero, Premature Burial e Giant Germ
fino al costruttore originale. Confermati zone, chiave
fisica, flag e collisione dei flag bassi Fusion/Ritual.
Resta aperta la provenienza end-to-end per una DSL generale.
[Evidenze e riproduzione](NATIVE_SUMMON_ORIGIN_AUDIT.md#5g10252--four-native-callers-executed-into-the-constructor)

## 5G10.253 — Risoluzione originale della negazione di Evocazione

12 casi eseguono Giudizio Solenne senza precedente in catena.
Verificata la chiave fisica nel ramo di marcatura e il ramo
separato di rimozione. La sostituzione con lo stesso ID evita
il marchio diretto ma raggiunge la richiesta di rimozione.
Esito del consumer ancora aperto. Prove mirate PASS,
`make all` PASS al checkpoint 252.
[Evidenze](NATIVE_EVENT_REQUEST_AUDIT.md#5g10253--original-summon-negation-target-and-split-identity-checks)

## 5G10.254 — Consumer CMD43 e richiesta di rimozione

12 casi aggiuntivi compongono Giudizio Solenne, coda FIFO,
CMD43 ed esecuzione del wrapper di rimozione. Il consumer
usa la chiave, poi può ripiegare sullo slot per la UI.
Il wrapper di rimozione inoltra una maschera per coordinate.
Movimento effettivo quando cambia l'occupante ancora aperto.
[Evidenze](NATIVE_EVENT_REQUEST_AUDIT.md#5g10254--cmd43-and-the-separate-removal-mask)

## 5G10.255 — Due producer di battaglia collegati a Lua

- `EVENT.ATTACK_DECLARED` e `EVENT.DAMAGE_STEP_STARTED` ricevono l’attaccante fisico in `event.card` tramite la coda G1 originale. `ctx.self` rimane il titolare della sottoscrizione.
- Modifiche in `src/tf1_normal_observe.c`, `include/tf1_normal_observe.h`, `src/tf1_lua_native.c`, `src/main.c` e nelle fixture host scoped. I cinque Eroi di release usano i file già presenti.
- Offset, payload, delay slot e comandi di riproduzione sono in [NATIVE_ATTACK_PRODUCERS.md](NATIVE_ATTACK_PRODUCERS.md). I log di regressione e build sono in `build/evidence/5g10_255/`.
- Prossima verifica sui trigger: portare alla stessa soglia la distruzione in battaglia, verificando momento e identità del mostro distrutto. Restano aperti draw, trasferimenti con causa e attivazioni o catene. Nessuna prova PPSSPP in questo passaggio.
- PASS `bash scripts/codex/run_checks.sh --full`, 305 righe PASS nel log sequenziale. PASS il test scoped ripetuto con il nuovo controllo di isolamento del delay slot.
- PASS `make all`, con PRX e release generati e i cinque Eroi presenti. PASS 24 confronti di pubblicazione MIPS e 8 casi di ammissione G1 dell’attacco con endpoint controllati.
- Per `0x16`, REA ha individuato il filtro per carta a monte della JAL `0x37FEC`. Il prossimo punto da verificare è la selezione del distrutto prima di quel filtro.

## 5G10.256 — Distruzione in battaglia collegata a Lua

- Hook opzionale `0xCABA0` per `EVENT.BATTLE_DESTROYED`. Collega l’istanza distrutta a `event.card` prima del trasferimento e mantiene il publisher originale con il payload intatto.
- I due caller nativi di `0xCAAD0` e il contratto delle chiavi sono documentati in [NATIVE_ATTACK_PRODUCERS.md](NATIVE_ATTACK_PRODUCERS.md). PRX originale, output REA, MIPS e test C/Lua coprono rispettivamente opcode, flusso, ordine e consegna host.
- Codice in `src/tf1_normal_observe.c`, `src/main.c`, `src/tf1_lua_native.c` e `include/tf1_normal_observe.h`. Test in `tests/test_5g10_67_scoped*` e `tests/test_native_battle_destruction_reason_mips.py`. Log in `build/evidence/5g10_256/`. PPSSPP non eseguito.
- Restano da integrare i trasferimenti con causa, la pescata e altri trigger con topologie native diverse. Il bit di distruzione compare sia nel percorso di combattimento sia in quello da effetto, quindi i relativi hook devono preservare la provenienza.
- PASS test scoped C/Lua, 12 casi di osservazione non valida, 34 casi MIPS di battaglia e `make all` con i cinque Eroi.

## 5G10.257 — Evento Lua di uscita dal terreno

- Aggiunto `EVENT.FIELD_DEPARTURE` attraverso la pubblicazione originale `0xC9D1C`, con soggetto fisico distinto dal titolare e filtro Lua `event.destruction_marked`. La condizione osserva l'uscita in preparazione.
- Lua, broker e publisher hook in `src/tf1_lua_engine.c`, `src/tf1_lua_native.c`, `src/tf1_multi_trigger_probe.c`, `src/tf1_normal_observe.c` e `src/main.c`. La release conserva i cinque Eroi originali del progetto.
- PASS test scoped C/Lua, 24 casi MIPS di confronto distruzione/trasferimento e `make all`. REA locale e log in `build/evidence/5g10_257/`. Nessuna esecuzione PPSSPP.
- Contratto e limiti in [NATIVE_EVENT_REQUEST_AUDIT.md](NATIVE_EVENT_REQUEST_AUDIT.md). Restano da distinguere il completamento del trasferimento, le singole cause marcate e gli altri producer.

## 5G10.258 — Arrivo effettivo in Cimitero

- REA e 16 prove MIPS delimitano l'arrivo nel consumer CMD `0x31`. A `0xD2784` la rimozione è già avvenuta e l'inserimento deve ancora avvenire. A `0xD278C` il conteggio e l'entry aggiunta confermano l'arrivo della stessa istanza.
- Esteso `tests/test_native_field_departure_g1_mips.py` con osservazione dei confini del consumer e una copia preesistente in Cimitero. PASS. Evidenze e limiti in [NATIVE_EVENT_REQUEST_AUDIT.md](NATIVE_EVENT_REQUEST_AUDIT.md).
- La pubblicazione Lua successiva all'arrivo richiede ancora il collegamento al broker. In questo passo sono cambiati solo test ed evidenze. PPSSPP non eseguito.

## 5G10.259 — Contratto G1 per arrivo in Cimitero

- REA conferma `0xBF20C` come richiesta G1 `0x1C` distinta dalla successiva pubblicazione `0xBF270`.
- Esteso `tests/test_native_field_departure_g1_mips.py`. PASS 16 casi originali `0x1C` con tag dopo un arrivo effettivo, 16 casi `0x1B` di regressione e 8 casi di append positivo o soppresso.
- Il contratto è in [NATIVE_EVENT_REQUEST_AUDIT.md](NATIVE_EVENT_REQUEST_AUDIT.md). Il successivo aggancio di produzione può verificare incremento e identità prima di chiamare G1. Nessun nuovo evento Lua o prova PPSSPP in questo passaggio.

## 5G10.260 — Invio al Cimitero collegato a Lua

- Implementato `EVENT.SENT_TO_GRAVEYARD` al confine post-inserimento del consumer CMD `0x31` con JAL rilocata e operazione originale preservata. Contratto in [NATIVE_EVENT_REQUEST_AUDIT.md](NATIVE_EVENT_REQUEST_AUDIT.md).
- C/Lua e fixture scoped aggiornati. PASS 40 casi MIPS fra append e ammissione G1, PASS scoped C/Lua con casi di append respinto, chiave diversa, destinazione 15 e arrivo su entrambi i lati. PASS `make all` con i cinque Eroi.
- REA e log in `build/evidence/5g10_260/`. Restano gli altri consumer e la verifica PPSSPP.

## 5G10.261 — Copertura estesa dell'arrivo in Cimitero

- Spostato il producer Lua al ramo comune `0xE0878 → 0xE8EFC`. Lo stesso hook ora serve distruzione `0x31` e trasferimento generico `0x40` nelle prove sul PRX originale.
- PASS 56 casi MIPS, test scoped C/Lua e `make all` con cinque Eroi. Registro e offset in [NATIVE_EVENT_REQUEST_AUDIT.md](NATIVE_EVENT_REQUEST_AUDIT.md). Nessuna prova PPSSPP. La chiamata diretta `0xD4C68` resta da integrare.

## 5G10.262 — Secondo sito di append per Lua

- Collegato il sito diretto `0xD4C68` a `EVENT.SENT_TO_GRAVEYARD` con lo stesso controllo post-inserimento. Le due JAL note a `0xE8EFC` hanno installazioni indipendenti.
- PASS suite mirata MIPS di 56 casi, test scoped C/Lua e `make all` con i cinque Eroi. PPSSPP non eseguito. Dettagli in [NATIVE_EVENT_REQUEST_AUDIT.md](NATIVE_EVENT_REQUEST_AUDIT.md).

## 5G10.263 — Pescata collegata a Lua

- Aggiunto `EVENT.DRAW` sul CMD `0x55` dopo l'arrivo in mano, con soggetto fisico e sottoscrizioni del solo lato che pesca. Hook `0xD4E1C`; contratto e prove in [NATIVE_DRAW_TRANSFER_AND_SUBJECT.md](NATIVE_DRAW_TRANSFER_AND_SUBJECT.md).
- PASS scoped C/Lua, regressioni MIPS del producer e consumer, otto casi G1 `0x19` con endpoint controllati e `make all` con cinque Eroi. Log sotto `build/evidence/5g10_263/`. PPSSPP non eseguito.

## 5G10.264 — Pescata osservabile da entrambi i lati

- `EVENT.DRAW` supporta avversario senza rivelare identità. Aggiunto `event.player` con lato 0/1. Il caso avversario passa in G1 solo lato e tag, e presenta `event.card == nil`. [Contratto](NATIVE_DRAW_TRANSFER_AND_SUBJECT.md)
- Verifiche scoped C/Lua, 8 casi originali G1 per il payload privato e i precedenti casi con identità. Log REA e build in `build/evidence/5g10_264/`. PPSSPP non eseguito.

## 5G10.265 — Cambio di posizione per Lua

- Aggiunto `EVENT.POSITION_CHANGED` al publisher `0xC29D4` (`0x0B`). Il wrapper controlla chiave fisica e conserva JAL originale, argomenti e delay `0x2404000B`. La condizione vede la pubblicazione mentre il CMD `0x34` è in preparazione, con commit separato.
- `event.player` identifica il lato della carta. Per un soggetto coperto, l'avversario riceve il lato e `event.card == nil`. Il ramo `0x09` resta distinto.
- PASS 128 casi MIPS, scoped C/Lua e `make all`. Evidenze in `build/evidence/5g10_265/`. PPSSPP non eseguito.
- Analizzato anche il consumer del cambio di controllo. La finestra `0xD05EC–0xD09D8` contiene il trasferimento e la chiamata di presentazione `0xD0988 → 0xF7588`, senza JAL diretta al publisher del broker. La mappatura di una consegna evento è ancora aperta.

## 5G10.266 — Scoperta di un mostro collegata a Lua

- Aggiunto `EVENT.MONSTER_REVEALED` sul publisher `0xC2398`, con chiave fisica, controllo sul bit di destinazione, JAL e delay validati. La condizione avversaria vede solo il lato durante la preparazione. [Contratto ed evidenze](NATIVE_EVENT_REQUEST_AUDIT.md)
- Log MIPS, C/Lua e build in `build/evidence/5g10_266/`. PPSSPP non eseguito.

## 5G10.267 — Scoperta consegnata dopo la scrittura dello stato

- Spostato `EVENT.MONSTER_REVEALED` da `0xC2398` a `0xD14C8`, dopo che CMD `0x35` scrive lo stato scoperto. Entrambi i lati possono leggere l'identità. [Contratto e confini](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS sei casi MIPS con osservazione del confine, test scoped C/Lua e `make all` con cinque Eroi. PPSSPP non eseguito. Restano le altre vie native di scoperta.

## 5G10.268 — Cambio di posizione dopo il commit

- Spostato `EVENT.POSITION_CHANGED` al rientro del consumer CMD `0x34`. Richiede variazione effettiva della posizione con la stessa chiave fisica. [Contratto e test](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS 144 casi MIPS, scoped C/Lua e `make all` con i cinque Eroi. Evidenze REA e log in `build/evidence/5g10_268/`. PPSSPP non eseguito.

## 5G10.269 — Danno da battaglia collegato a Lua

- Aggiunto `EVENT.BATTLE_DAMAGE` al consumer CMD `0x25` in fase 4 con discriminante nativo di battaglia. Espone lato e LP realmente persi. [Contratto ed evidenze](NATIVE_EVENT_REQUEST_AUDIT.md)
- Dieci casi MIPS di commit, test scoped C/Lua e build PSP. PPSSPP non eseguito.
- Cambio controllo: il trasferimento unilaterale chiama `0xD9994` a `0xD0910`. Lo scambio lo chiama tre volte a `0xD0B88/9C/A8`. L'helper analizzato non chiama il publisher. Evidenze REA in `build/evidence/5g10_269/`. Il trigger resta da integrare.

## 5G10.270 — Danno da effetto collegato a Lua

- Aggiunto `EVENT.EFFECT_DAMAGE` al commit condiviso del CMD `0x25`. Conserva la distinzione nativa dalla battaglia tramite il terzo halfword. [Evidenze e contratto](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS 20 casi MIPS, scoped C/Lua e `make all` con i cinque Eroi. PPSSPP non eseguito.

## 5G10.271 — Recupero LP collegato a Lua

- Aggiunto `EVENT.LP_GAINED` sul commit del CMD `0x24`. Espone lato e incremento verificato. [Contratto ed evidenze](NATIVE_EVENT_REQUEST_AUDIT.md)
- Sei nuovi casi MIPS del recupero e 20 regressioni MIPS del danno. Test scoped C/Lua e build PSP in `build/evidence/5g10_271/`. PPSSPP non eseguito.

## 5G10.272 — Fine della Battle Phase collegata a Lua

- Aggiunto `EVENT.BATTLE_PHASE_END` sul publisher `0x39C4C`, con lato di turno nel payload G1. [Evidenze e contratto](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS due ingressi MIPS originali, 40 pubblicazioni e 400 controlli di ammissione nativa preesistenti, scoped C/Lua e `make all` con i cinque Eroi. PPSSPP non eseguito.

## 5G10.273 — Posa di Magie/Trappole collegata a Lua

- Aggiunto `EVENT.SPELL_TRAP_SET` dopo il piazzamento coperto negli slot 5–10, sui due siti `0xD748C` e `0xE08E4`. Contratto ed evidenze in [NATIVE_EVENT_REQUEST_AUDIT.md](NATIVE_EVENT_REQUEST_AUDIT.md).
- PASS 48 casi MIPS di piazzamento, scoped C/Lua e build PSP. PPSSPP non eseguito. Terzo caller `0xD4BB0` da classificare.

## 5G10.274 — Posa e invio separati dalla costruzione CMD 0x44

- REA e dieci prove MIPS identificano `0xD4BB0` e `0xD4C68` come rami di costruzione. Rimosso il falso positivo del secondo da `EVENT.SENT_TO_GRAVEYARD`. [Evidenze e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS 48 regressioni MIPS, scoped C/Lua e `make all` con i cinque Eroi. PPSSPP non eseguito.

## 5G10.275 — Aggiunta alla mano collegata a Lua

- Aggiunto `EVENT.ADDED_TO_HAND` al trasferimento CMD `0x3F`, con conferma dell'append e identità nascosta all'avversario. [Evidenze e contratto](NATIVE_EVENT_REQUEST_AUDIT.md)
- Test al confine MIPS, scoped C/Lua e `make all` in `build/evidence/5g10_275/`. PPSSPP non eseguito.

## 5G10.276 — Notifica di scarto collegata a Lua

- Aggiunto `EVENT.HAND_DISCARD` sul codice originale `0x1D` con chiave autenticata in mano, consegna privata e separazione da `0x1E`. [Contratto ed evidenze](NATIVE_EVENT_REQUEST_AUDIT.md)
- Test MIPS, scoped C/Lua e build sotto `build/evidence/5g10_276/`. PPSSPP non eseguito. Il commit e la distinzione costo/effetto restano aperti.

## 5G10.277 — Destinazione prevista dello scarto

- Sedici contrasti MIPS dimostrano pacchetti identici per scarto e movimento a parità di destinazione. Aggiunto `event.banishment_scheduled` alla notifica Lua, senza esporre l'identità all'avversario. [Evidenze e contratto](NATIVE_EVENT_REQUEST_AUDIT.md)
- Regressioni C/Lua e build in `build/evidence/5g10_277/`. PPSSPP non eseguito. Per la consegna al commit servirà conservare la provenienza per singola richiesta.

## 5G10.278 — Bando collegato a Lua

- Aggiunto `EVENT.CARD_BANISHED` dopo l'inserimento verificato nel CMD `0x33`, con lato e identità oscurata all'avversario. [Contratto ed evidenze](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS sei casi MIPS del confine, scoped C/Lua e `make all` con i cinque Eroi. PPSSPP non eseguito.

## 5G10.279 — Visibilità delle carte bandite

- `EVENT.CARD_BANISHED` usa il controllo nativo `0xD7C70` per esporre `event.face_up` e rendere pubblica l'identità solo dove il motore la rende visibile. [Contratto e verifiche](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS otto casi MIPS di append e visibilità, scoped C/Lua e `make all`. Restano altri consumer di bando e la verifica PPSSPP.

## 5G10.280 — Bando esteso al piazzamento comune

- Spostato `EVENT.CARD_BANISHED` sul ramo destinazione 15 di `0xE07F8`. Copre il confine condiviso dei CMD `0x33` e `0x3F`. [Contratto ed evidenze](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS 16 casi MIPS con visibilità, scoped C/Lua e `make all` con cinque Eroi. PPSSPP non eseguito.

## 5G10.281 — Aggiunta alla mano estesa al ramo comune

- `EVENT.ADDED_TO_HAND` passa al ramo comune `0xE089C` per coprire `0x3F` e `0x40`. La pescata passa da una JAL diretta distinta. [Contratto ed evidenze](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS 16 casi MIPS al confine, regressioni della pescata, scoped C/Lua e `make all`. PPSSPP non eseguito.

## 5G10.282 — Commit delle relazioni CMD 0x42

- REA distingue le coordinate del publisher `0x18` dal commit `0xD4630`, che inserisce un record nella lista del bersaglio. [Evidenze e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS 16 casi MIPS del commit, con busy e liste preesistenti, più 56 regressioni del consumer dei bonus. Solo test/documentazione in questo passo. Il trigger Lua resta aperto.

## 5G10.283 — ABI e ammissione G1 delle relazioni

- PASS 16 casi con verifica di a0–a3, t0 e indice restituito dal commit di relazione, più 8 casi G1 originali `0x18` con callback controllato. [Contratto e limiti](NATIVE_EVENT_REQUEST_AUDIT.md)
- Estese le fixture MIPS. Il trigger Lua e il trasporto di entrambe le identità restano aperti. Nessuna esecuzione PPSSPP.

## 5G10.284 — Relazione stabilita collegata a Lua

- Aggiunto `EVENT.RELATION_ESTABLISHED` dopo il CMD `0x42`, con entrambe le identità distinte dal titolare. [Contratto e prove](NATIVE_EVENT_REQUEST_AUDIT.md)
- Verificati commit, busy, sostituzione e doppie copie dello stesso ID tramite MIPS e fixture C/Lua. Build PSP e log in `build/evidence/5g10_284/`. PPSSPP non eseguito.

## 5G10.285 — Battle Step collegato a Lua

- Aggiunto `EVENT.BATTLE_STEP` sul publisher `0x348C4`, con istanza fisica dell'attaccante. [Contratto e prove](NATIVE_ATTACK_PRODUCERS.md)
- PASS 28 casi MIPS di pubblicazione, scoped C/Lua e `make all` con cinque Eroi. PPSSPP non eseguito.

## 5G10.286 — Calcolo del danno collegato a Lua

- Aggiunto `EVENT.DAMAGE_CALCULATION` al publisher `0x35FB0`. Espone l'attaccante e preserva publisher e richieste originali. [Contratto e prove](NATIVE_ATTACK_PRODUCERS.md)
- Log MIPS, scoped e build in `build/evidence/5g10_286/`. PPSSPP non eseguito.

## 5G10.287 — Danno da battaglia previsto collegato a Lua

- Aggiunto `EVENT.BATTLE_DAMAGE_PENDING` come osservazione di lato e importo prima del commit. [Contratto e prove](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS MIPS, scoped C/Lua e build PSP. PPSSPP non eseguito.

## 5G10.288 — Rimescolamento collegato a Lua

- Aggiunto `EVENT.DECK_SHUFFLED` al commit del CMD `0x54`. Estese le maschere di sottoscrizione e isolamento degli errori a 64 bit, anche per gli effetti su file distinti. [Contratto e prove](NATIVE_DECK_SHUFFLE_CONSUMER.md)
- PASS consumer MIPS, otto casi G1 `0x24`, scoped C/Lua, dispatch e isolamento bundle e `make all`. PPSSPP non eseguito.

## 5G10.289 — Tentativi di evocazione collegati a Lua

- Aggiunti i tre eventi di tentativo Normal, Flip e Special tramite il publisher condiviso `0x1D8D0`. Il broker trasporta l'identità fisica con oscuramento del soggetto avversario coperto. [Contratto, RE e comandi](NATIVE_EVENT_REQUEST_AUDIT.md)
- Aggiornati observer e installazione in `src/tf1_normal_observe.c` e `src/main.c`, definizioni e dispatch Lua/G1 in `include/` e `src/tf1_*lua*` e `src/tf1_multi_trigger_probe.c`, fixture MIPS e C/Lua in `tests/`.
- PASS producer e ammissione MIPS, scoped C/Lua, build PSP e staging. Log in `build/evidence/5g10_289/`. PPSSPP non eseguito. Restano aperti l'uso per la negazione e i trigger di attivazione/catena senza contratto Lua.

## 5G10.290 — Confini nativi dell'attivazione in catena

- Individuati con REA i due writer del bit di attivazione. La fixture MIPS verifica il primo writer con Magia e Trappola originali e distingue il cambio di bit allo stadio 2 dalla consegna al resolver. [Opcode, matrici e copertura](NATIVE_EVENT_REQUEST_AUDIT.md)
- Esteso `tests/test_native_spell_trap_activation_promotion_mips.py`. PASS 30 casi di conferma, selezione e risoluzione. Secondo writer, catene con più anelli e interfaccia Lua ancora aperti.

## 5G10.291 — Esiti nativi della preparazione in catena

- Verificato il secondo writer `0x4B180` con esiti positivo, negativo, zero e differito. I test distinguono due anelli con stesso ID e seriali diversi e verificano gli argomenti passati al callback. [Tabella degli esiti e limiti](NATIVE_EVENT_REQUEST_AUDIT.md)
- Esteso `tests/test_native_spell_trap_activation_promotion_mips.py`. PASS 16 nuovi casi MIPS, 30 regressioni sull'attivazione, 20 sulla negazione più il caso nullo. Build e log in `build/evidence/5g10_291/`. Il trigger Lua resta aperto.

## 5G10.292 — Preparazione tramite scheduler a più anelli

- REA e scheduler MIPS originali distinguono cursore e profondità. Verificati gli esiti 3/4/6, l'identità dell'anello precedente e la ripresa senza mutare gli altri record. L'ingresso reale dello stadio 3 salta il prologo del frammento isolato nella 5G10.291. [Evidenze e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS 80 casi a profondità 1–3, 40 riprese e 30 regressioni Magia/Trappola estendendo la fixture di promozione. Build e log in `build/evidence/5g10_292/`. PPSSPP non eseguito.

## 5G10.293 — Selezione effettiva e compattazione della catena

- Verificato con REA il filtro a due bit dello stadio 6. L'anello accettato fa avanzare il cursore. Il rifiuto rimuove il record e compatta i successivi, con arresto del selettore se la catena si svuota. [Evidenze, indirizzi e limiti](NATIVE_EVENT_REQUEST_AUDIT.md)
- Estesa la fixture Magia/Trappola con 24 casi originali su catene preallestite. PASS regressioni precedenti e `make all`. L'aggancio della notifica Lua resta aperto.

## 5G10.294 — Confine del wrapper e isolamento della coda

- REA e fixture MIPS confermano il JAL comune `0x4E0B8` con delay nop e ritorno diretto dallo scheduler. Otto casi aggiuntivi verificano che l'ammissione G1 conservi catena attiva e richieste pendenti preesistenti. [Contratto candidato e prove](NATIVE_EVENT_REQUEST_AUDIT.md)
- Estese le fixture di promozione e ammissione G1. PASS regressioni e `make all`. Il wrapper e la consegna Lua restano da implementare. PPSSPP non eseguito.

## 5G10.295 — Trigger Lua di accettazione dell'anello

- Aggiunto `EVENT.CHAIN_LINK_ACCEPTED` con wrapper facoltativo
  del selettore, consegna G1 e identità fisica per le sorgenti
  scoperte validate. [Contratto ed evidenze](NATIVE_EVENT_REQUEST_AUDIT.md)
- Aggiornati installazione, observer, ABI G1 e Lua e fixture
  scoped/admission. PASS C/Lua, ammissione MIPS, regressione dello
  scheduler e `make all` con cinque Eroi. PPSSPP non eseguito.
  Restano aperti negazione, esito della risoluzione e sorgenti
  fuori campo, attualmente rappresentate dal solo giocatore.

## 5G10.296 — Trigger Lua di negazione dell'anello

- Aggiunto `EVENT.CHAIN_LINK_NEGATED` con wrapper facoltativo
  del dispatcher, rilevazione della transizione e consegna
  dell'identità dell'anello negato a G1. [Contratto ed evidenze](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS 24 casi MIPS con due resolver originali, 16 ammissioni
  G1, regressioni C/Lua e `make all` con cinque Eroi. Log locali
  in `build/evidence/5g10_296/`. PPSSPP non eseguito.

## 5G10.297 — Fine del dispatch di un anello per Lua

- Aggiunto `EVENT.CHAIN_LINK_RESOLUTION_ENDED` condividendo
  l'hook con la negazione. REA e MIPS distinguono ritorno zero,
  attesa e salto dello stadio 5. [Contratto ed evidenze](NATIVE_EVENT_REQUEST_AUDIT.md)
- Corretto il limite della lista Lua `on` per la maschera a 64 bit.
  PASS scoped, frame, ammissione G1, reject observe, multi-effetto
  e `make all` con cinque Eroi. PPSSPP non eseguito.

## 5G10.298 — Negazione di evocazione e ripresa dell'azione

- Verificati con REA la scrittura del bit fisico e il comportamento
  dei tre percorsi di ripresa. Il flag da solo non arresta lo stadio 8.
  [Evidenze, test e confine ancora aperto](NATIVE_EVENT_REQUEST_AUDIT.md)
- Estesa `tests/test_native_summon_negation_target_mips.py`. PASS
  16 casi del writer e 18 contrasti di ripresa, più regressioni e build.
  API Lua di negazione dell'evocazione ancora aperta.

## 5G10.299 — Rimozione effettiva dopo la marcatura

- Verificati il consumer CMD `0x2A` e il movimento mascherato.
  Nei casi controllati lo slot può perdere una copia sostitutiva
  il cui seriale differisce da quello del tentativo.
  [Evidenze e test riproducibili](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS quattro nuovi percorsi resolver–Cimitero, 12 riprese,
  regressione Sakuretsu e build. L'evento Lua di evocazione
  negata resta aperto. PPSSPP non eseguito.

## 5G10.300 — Controprova della provenienza nel CMD 0x31

- REA e test FIFO distinguono seriale del tentativo nel
  CMD `0x43` e seriale rimosso nel CMD `0x31`. Lo stesso
  pacchetto di rimozione è prodotto da un contesto senza
  tentativo di evocazione. [Evidenze](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS quattro contrasti, movimenti, riprese e regressione
  Sakuretsu. Il trigger Lua richiede ancora correlazione
  verificata con il tentativo. PPSSPP non eseguito.

## 5G10.301 — Accettazione anche nella finestra di risposta

- Collegato il secondo caller del selettore `0x4E230` allo
  stesso trigger Lua. [Evidenze e copertura](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS 24 nuovi casi MIPS, scoped C/Lua, regressione negazione
  e build con cinque Eroi. PPSSPP non eseguito.

## 5G10.302 — Promozione della risposta di negazione

- REA e MIPS confermano che la promozione filtrata conserva
  il payload del tentativo e le richieste pendenti estranee.
  [Contratto, opcode e casi](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS 24 casi aggiuntivi, regressioni del resolver e del
  selettore e `make all`. Correlazione fino al commit e
  trigger Lua ancora aperti.

## 5G10.303 — Risposta promossa, resolver e commit

- Collegati nella fixture la promozione, il resolver originale
  e il drain FIFO con un comando estraneo. [Prove e limiti](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS 24 scenari, regressioni frame e build con cinque Eroi.
  Consegna Lua ancora aperta. PPSSPP non eseguito.

## 5G10.304 — Il tick nativo drena i comandi prima della fase

- Eseguito il tick originale al posto del drain isolato.
  Verificati ritardo di trasporto e conservazione del frame
  fino al commit locale. [Evidenze e limiti](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS 18 dispatch con tick originali, sei esclusioni dal
  filtro, regressioni del selettore e `make all`. PPSSPP
  non eseguito. Il trigger Lua resta aperto.

## 5G10.305 — Pubblicazione iniziale di fine Main Phase

- Aggiunto `EVENT.MAIN_PHASE_END_EARLY` al broker Lua tramite
  il publisher `0x3E634`, riusando l'adattatore di fase.
  [Contratto e prove](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS producer MIPS, otto casi G1, scoped e reject C/Lua,
  build PSP e staging dei cinque Eroi. PPSSPP non eseguito.
  Fine fase finale e negazione di evocazione restano aperte.

## 5G10.306 — Pubblicazione finale di fine Main Phase

- Aggiunto `EVENT.MAIN_PHASE_END_FINAL` a Lua sul publisher
  `0x3E79C`. Il publisher viene raggiunto dopo la scansione
  nativa quando nessuna richiesta del ramo viene ammessa.
  [Contratto e casi](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS 18 casi MIPS di pubblicazione, otto G1, scoped e reject
  C/Lua, build PSP e staging dei cinque Eroi. PPSSPP non eseguito.

## 5G10.307 — Pubblicazione della Draw Phase

- Aggiunto `EVENT.DRAW_PHASE` tramite il publisher
  `0x3AFC8`. REA e MIPS separano la pubblicazione
  dalla richiesta di pescata. [Contratto e casi](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS producer, otto casi G1, scoped e reject C/Lua
  e build con i cinque Eroi. PPSSPP non eseguito.

## 5G10.308 — Mostro girato a faccia coperta

- Aggiunto `EVENT.MONSTER_TURNED_DOWN` per i commit
  CMD `0x34` e `0x35` con filtro di visibilità.
  [Contratto e prove REA](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS prove del binario, G1, scoped C/Lua e `make all`
  con cinque Eroi. Posa iniziale ancora aperta.

## 5G10.309 — Posa iniziale del mostro

- Aggiunto `EVENT.MONSTER_SET` sul risultato coperto di
  `0x211E8`, con validazione del seriale e visibilità per lato.
  [Contratto, evidenze e limiti](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS quattro casi fisici MIPS, 16 G1, scoped C/Lua e
  `make all` con cinque Eroi. PPSSPP non eseguito.

## 5G10.310 — Soggetto fisico del codice battaglia 0x15

- REA e MIPS localizzano due richieste G1 con soggetti
  distinti nei due stadi del producer `0x36A80`.
  [Evidenze e test riproducibili](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS 20 casi aggiuntivi e build PSP. Il contratto
  Lua resta aperto. PPSSPP non eseguito.

## 5G10.311 — Richiesta di scoperta in battaglia per Lua

- Aggiunto `EVENT.BATTLE_REVEAL_REQUESTED` sui tre
  callsite G1 nativi, con identità fisica, visibilità
  per lato e installazione isolata. [Contratto e prove](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS producer, ammissione G1, C/Lua e `make all`.
  PPSSPP non eseguito.

## 5G10.312 — Richiesta di attivazione forzata

- Aggiunto `EVENT.FORCED_ACTIVATION_REQUESTED` su
  `0x8BB20`, con verifica del soggetto e privacy per lato.
  [Contratto ed evidenze REA](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS copie native in coda, G1, C/Lua e build con cinque
  Eroi. PPSSPP non eseguito.

## 5G10.313 — Richiesta del proxy Diamond Dude

- Aggiunto `EVENT.DIAMOND_DUDE_PROXY_REQUESTED` dopo
  l'ammissione nativa del codice `0x23`.
  [Contratto, prove e limiti](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS condizione nativa, coda, G1, C/Lua e build con
  cinque Eroi. PPSSPP non eseguito.

## 5G10.314 — Copia della Magia del proxy

- Estesa la notifica Diamond Dude con `event.card`
  per una coppia ID/seriale confermata nel Cimitero.
  [Evidenze e test](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS scoped, G1, prove native precedenti e build;
  risoluzione del proxy ancora aperta.

## 5G10.315 — Identità del proxy al termine del dispatch

- Verificato il dispatch nativo del proxy alla funzione
  di risoluzione della Magia. Riutilizzata l'identità del
  Cimitero negli eventi di catena. [Contratto e prove](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS otto casi nativi aggiuntivi, frame, scoped e build
  con cinque Eroi. Selettore e runtime PPSSPP non eseguiti
  per la nuova matrice.

## 5G10.316 — Cambio di controllo per Lua

- Aggiunto `EVENT.CONTROL_CHANGED` sul commit del CMD
  `0x3D`, verificando lato, slot e seriale.
  [Contratto ed evidenze REA](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS consumer MIPS, G1, C/Lua e build con cinque Eroi.
  Resta aperta la copertura dello scambio e dei percorsi
  di ritorno. PPSSPP non eseguito.

## 5G10.317 — Scambio simultaneo di controllo

- Esteso `CONTROL_CHANGED` alla fase di ripristino
  degli ID nel CMD `0x3E`. Un evento per copia.
  [Contratto ed evidenze REA](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS consumer MIPS, regressioni trasferimento,
  scoped C/Lua e build PSP. Ritorno di controllo
  ancora da verificare. PPSSPP non eseguito.

## 5G10.318 — Verifica del ritorno di controllo

- REA e MIPS confermano che il ritorno verificato usa
  lo stesso CMD `0x3D` già agganciato a Lua.
  [Evidenze e test](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS 10 casi aggiuntivi, regressione scambio e build.
  Scadenza e interazioni con effetti sovrapposti ancora
  da verificare. PPSSPP non eseguito.

## 5G10.319 — Dal Deck al Cimitero per Lua

- Aggiunto `EVENT.DECK_MILLED` attraverso il commit
  condiviso, con identificazione del CMD nativo
  `0x56`. [Contratto ed evidenze](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS append MIPS, G1, scoped e build. Il test
  della sostituzione della destinazione resta aperto.

## 5G10.320 — Verifica di Cimitero e bando da Deck

- PASS 12 casi del consumer CMD `0x56` con busy e
  instradamento verso i due append nativi. [Evidenze](NATIVE_EVENT_REQUEST_AUDIT.md)
- Estesa la fixture `test_native_field_departure_g1_mips.py`.
  Build PSP passata. PPSSPP non eseguito.

## 5G10.321 — Censimento effettivo dei trigger Lua

- Aggiornato [EFFECT_SYSTEM_COVERAGE.md](EFFECT_SYSTEM_COVERAGE.md)
  dal parser Lua e dai codici del broker. Verificati 42 simboli con
  valori distinti. Registrate le lacune per produttore.
- REA locale ha riesaminato `0xD4FFC–0xD5568`. Output in
  `build/evidence/5g10_321/deck-mill-consumer.json`.
  `python3 tests/test_native_field_departure_g1_mips.py`: PASS 76 scenari,
  inclusi 12 commit CMD `0x56` con retry busy. Hash PRX conforme.
- `make stage-cards`: PASS, tutti e cinque gli Eroi presenti.
  Aggiornamento documentale. Nessun nuovo trigger. PPSSPP non eseguito.

## 5G10.322 — Dispatch di risoluzione fuori dal frame di catena

- REA e MIPS verificano i caller `0x2F84C` e `0x9BFEC` di
  `0x49744`. Il primo può ripetere la risoluzione dello stesso
  record. Il secondo sostituisce temporaneamente l'ID nel
  contesto. [Contratti e prove](NATIVE_EVENT_REQUEST_AUDIT.md)
- Aggiunta `tests/test_native_direct_resolution_routes_mips.py`.
  PASS 16 scenari nativi del caller e 158 regressioni del
  selettore/frame. Gli endpoint della nuova fixture sono controllati.
- Restano da tracciare l'ammissione a monte e il consumer della
  notifica `0x19`. Nessun nuovo simbolo Lua in questo passaggio.
- `make all` PASS con tutti e cinque gli Eroi. REA conferma
  anche il gate del parent a `0x2F9BC` nel byte `0x10C9D1`.
  PPSSPP non eseguito.

## 5G10.323 — Ammissione nativa della copia di un effetto Magia

- Individuata la riga `0x103BE4` e verificati tre wrapper
  che ripristinano l'ID originale dopo condizione, preparazione
  o risoluzione. Verificati i filtri di `0x73240` e il ramo
  raw `0x23` di `0x67844`. [Evidenze](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS 28 nuovi casi MIPS, 16 precedenti e 158 regressioni
  del selettore/frame. `make all` PASS con i cinque Eroi.
- Il commit dell'attivazione fisica resta da collegare al
  record sorgente. Trigger Lua invariati. PPSSPP non eseguito.

## 5G10.324 — Provenienza del record nella fattibilità della copia

- Verificato il producer `0x4A16C` attraverso il lookup
  originale. Gruppo 2 e codice pendente `0x23` selezionano
  la riga di copia, mentre codice zero segue un'altra
  ammissione. [Contratto e prove](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS 26 nuovi scenari MIPS fino al confine di enqueue
  e 158 regressioni del selettore/frame. Resta da tracciare
  chi fornisce la Magia sorgente al producer. Nessun nuovo
  trigger Lua. PPSSPP non eseguito.
- `make all` PASS con i cinque Eroi. L'inventario dei JAL
  individua tre caller del producer da confrontare in seguito
  a `0x2FAF8`, `0x2FC24` e `0x2FD70`.

## 5G10.325 — Caller con e senza carta sorgente nel selettore

- REA ha identificato l'argomento che porta la Magia
  sorgente lungo i tre caller di `0x4A16C` e i parent
  che passano zero. [Contratto e prove](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS 16 nuovi scenari MIPS di inoltro e 158 regressioni
  del selettore/frame. `make all` PASS con i cinque Eroi.
- Il prossimo confine è il record di ingresso di
  `0x4A800`. Trigger Lua invariati. PPSSPP non eseguito.

## 5G10.326 — Identità del record sorgente nel selettore

- REA e MIPS collegano `0x4A800` all'ultimo record della
  catena attiva, anche con cursore altrove. I due ingressi
  distinguono lato della carta e lato opposto.
  [Contratti e prove](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS 12 nuovi casi MIPS con stesso ID e seriali distinti.
  Restano ammissione, categoria e durata dell'identità
  fisica. Trigger Lua invariati. PPSSPP non eseguito.
- PASS 158 regressioni del selettore/frame e `make all`
  con tutti e cinque gli Eroi.

## 5G10.327 — Selezione della sorgente dopo ammissione e rifiuto

- REA e MIPS collegano l'ammissione allo stadio 6 al
  record letto allo stadio 14. Il rifiuto sposta la
  sorgente sull'anello sopravvissuto, distinguibile
  per seriale anche con lo stesso ID. [Evidenze](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS quattro nuovi casi, 158 regressioni e `make all`
  con i cinque Eroi. La fixture imposta lo stadio 14.
  Trigger Lua invariati. PPSSPP non eseguito.

## 5G10.328 — Isolamento delle notifiche di catena

- Corretto il filtro per gli anelli prodotti dagli
  eventi Lua di catena. Accettazione, negazione e
  risoluzione escludono tutti e tre i codici custom.
  [Evidenze e test](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS test scoped C/Lua, inclusi i casi su ciascun
  codice e il mantenimento del flag di negazione
  originale. La categoria della carta rimane da
  collegare alla copia fisica per il trigger dedicato.
- PASS reject-observe, 158 regressioni del selettore
  e 102 casi del dispatch diretto e della copia.
  `make all` PASS con i cinque Eroi. PPSSPP non eseguito.

## 5G10.329 — Filtro Lua per categoria dell'anello accettato

- `CHAIN_LINK_ACCEPTED` espone `event.card_category` come
  `"spell"` o `"trap"` quando il record identifica la
  carta sorgente. REA verifica il getter e i due valori
  usati dal motore. [Contratto e test](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS scoped C/Lua per Magia, Trappola, mostro e sorgente
  coperta o non corrispondente. Il getter nella fixture
  è simulato. Restano 42 simboli. PPSSPP non eseguito.
- PASS reject-observe, identity, battle e multi-effect.
  `make all` PASS con tutti e cinque gli Eroi.

## 5G10.330 — Stato provvisorio e gruppi nella conferma sul terreno

- REA e MIPS verificano la biforcazione di `0x2FA20`,
  la scrittura provvisoria di visibilità e il ripristino
  dopo il matcher per entrambi i percorsi.
  [Evidenze e test](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS 12 nuovi casi, 158 regressioni e `make all` con
  i cinque Eroi. La conferma precede l'ammissione.
  Trigger Lua invariati. PPSSPP non eseguito.

## 5G10.331 — Corrispondenza fisica dell'anello con lo slot

- REA e MIPS verificano che il selettore conserva il
  seriale confermato quando una seconda copia dello
  stesso ID occupa lo slot prima dello stadio 6.
  [Contratto e prove](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS 10 casi aggiuntivi, inclusi quattro con sostituzione.
  PASS scoped C/Lua, che esclude la categoria quando la
  sorgente fisica è cambiata. PPSSPP non eseguito.
- `make all` PASS con i cinque Eroi. Trigger Lua invariati.

## 5G10.332 — Commit del record ammesso nella coda

- REA identifica il commit a `0x49DDC` e i due
  percorsi del matcher dal sito `0x2FB60`.
  [Contratto e prove](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS 10 nuovi scenari con prefisso omonimo,
  quattro append e sei rifiuti. Identità, payload
  e preservazione del prefisso verificati.
- L'evento Lua dedicato resta da collegare al
  confine verificato. PPSSPP non eseguito.
- PASS regressione di normalizzazione e `make all`
  con tutti e cinque gli Eroi.

## 5G10.333 — Evento Lua di ammissione Magia/Trappola

- Aggiunto `EVENT.SPELL_TRAP_REQUEST_ADMITTED` sul
  matcher del ramo senza sorgente a `0x2FB60`.
  Il broker verifica commit, seriale fisico e visibilità
  per lato. [Contratti e comandi](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS 16 casi MIPS di ammissione G1 per `0x2B` con
  coda preesistente, payload con identità o solo lato.
  Il ramo con sorgente collegata resta aperto.
- PASS scoped C/Lua, rifiuti, hook con delay errato,
  seriale incoerente, regressione del matcher e
  `make all` con i cinque Eroi. 43 trigger Lua.
  PPSSPP non eseguito.

## 5G10.334 — Ammissione Magia/Trappola con sorgente collegata

- Esteso `SPELL_TRAP_REQUEST_ADMITTED` all'append nella
  catena attiva dal ramo collegato a `0x2FAF8`.
  Verificati con REA il matcher e il commit della coda.
  [Contratto e prove](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS 10 nuovi scenari MIPS, quattro append e sei
  rifiuti. PASS C/Lua per identità, privacy, risposta
  del matcher, assenza di append e sorgente diversa dalla coda della catena.
  PPSSPP non eseguito.
- PASS reject-observe, G1 originale e `make all` con
  tutti e cinque gli Eroi. Restano 43 simboli Lua.

## 5G10.335 — Altri due siti di ammissione Magia/Trappola

- Esteso `SPELL_TRAP_REQUEST_ADMITTED` ai rami
  `0x2FD70` e `0x2FDB8`. REA verifica JAL e delay.
  Riutilizzati i controlli di commit e identità,
  con installazione isolata per sito.
  [Contratto e prove](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS 20 casi MIPS aggiuntivi e verifica C/Lua
  con fallimento isolato del delay. Il percorso
  speciale di gruppo 2 a `0x2FC24` resta aperto.
  43 simboli Lua. PPSSPP non eseguito.
- PASS regressione G1 originale e `make all` con
  tutti e cinque gli Eroi.

## 5G10.336 — Il ramo speciale conserva il seriale della mano

- REA e MIPS collegano la conferma su posizione 11
  alla richiesta di gruppo 2 codificata come slot 14.
  Una copia omonima nel Cimitero non sostituisce il
  seriale della mano. [Contratto e prove](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS otto casi originali con append collegato o
  pendente e rifiuto della riga alternativa. PASS
  regressione dei caller e `make all` con i cinque Eroi.
  Nessun nuovo simbolo Lua. PPSSPP non eseguito.

## 5G10.337 — Ammissione dell'effetto dalla mano per Lua

- Aggiunto `EVENT.HAND_EFFECT_REQUEST_ADMITTED` per il
  matcher pendente e quello collegato. Verifica selezione,
  descrittore e seriale. Lua riceve soltanto il lato.
  [Contratto e prove](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS C/Lua su append, copia sostitutiva, zona
  diversa e proxy escluso. I due percorsi originali
  sono verificati in MIPS. 44 simboli Lua.
- PASS otto casi G1 originali per `0x2C`, regressioni
  dei rifiuti e `make all` con i cinque Eroi. PPSSPP
  non eseguito.

## 5G10.338 — Append di risposte native nello stadio 11

- REA distingue tre append diretti per l'ID 6001,
  dal terreno e da due descrittori salvati. Verificati
  seriali, ordine e conservazione del prefisso attivo.
  [Contratti e prove](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS otto matrici MIPS per il percorso positivo
  rimasto aperto nella ricerca precedente. Query
  foglia controllate. Il significato dei descrittori
  resta da ricostruire. 44 simboli Lua. PPSSPP non eseguito.
- PASS regressione G1 e `make all` con i cinque Eroi.

## 5G10.339 — Selezione e svuotamento dei descrittori di battaglia

- REA distingue i descrittori virtuali, le posizioni
  live e l'array Cimitero. Verificato che il fallback
  al secondo descrittore può avvenire anche con slot
  diverso. [Contratto e prove](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS dieci lookup MIPS e due svuotamenti con
  endpoint controllati. Rimane aperto il writer
  iniziale. 44 simboli Lua. PPSSPP non eseguito.
- PASS regressione G1 e `make all` con i cinque Eroi.

## 5G10.340 — Writer originale dei descrittori di battaglia

- Individuato il CMD `0x21`, che copia l'istanza fisica
  prima di svuotare lo slot. PASS 12 casi MIPS per lato,
  ruolo e stadio. [Evidenze](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS regressione G1 e `make all` con i cinque Eroi.
  44 simboli Lua. PPSSPP non eseguito.

## 5G10.341 — Selezione del ruolo nel producer del CMD 0x21

- REA e MIPS verificano il producer `0xD4388` e il
  ripiego sullo slot occupato quando la query della
  chiave restituisce uno slot diverso. PASS otto casi.
  [Evidenze e test](NATIVE_EVENT_REQUEST_AUDIT.md)
- 44 simboli Lua. Restano da legare restituzione e
  uscita definitiva. PPSSPP non eseguito.
- PASS `make all` con i cinque Eroi.

## 5G10.342 — Rimozione per ruolo dal buffer di battaglia

- REA e MIPS verificano il consumer completo `0xE0650`
  per la posizione virtuale. PASS otto casi con controllo
  del descrittore opposto e della maschera del terreno.
  [Contratto e prove](NATIVE_EVENT_REQUEST_AUDIT.md)
- Restano da verificare i caller che fissano la destinazione.
  44 trigger Lua. PPSSPP non eseguito.
- PASS `make all` con i cinque Eroi.

## 5G10.343 — Rientro dei partecipanti di battaglia sul terreno

- Verificato il CMD `0x2D` dalla posizione virtuale
  allo slot fisico. PASS quattro casi MIPS, con query
  sorgente controllata e busy prima del commit.
  [Evidenze e test](NATIVE_EVENT_REQUEST_AUDIT.md)
- 44 simboli Lua. PPSSPP non eseguito.
- PASS `make all` con i cinque Eroi.

## 5G10.344 — Lookup nativo prima del rientro dal buffer

- La fixture del CMD `0x2D` usa ora `0xDEA14`
  originale. PASS quattro trasferimenti e lookup
  per ruolo, chiave assente e precedenza dello slot live.
  [Contratto e prove](NATIVE_EVENT_REQUEST_AUDIT.md)
- 44 simboli Lua. PPSSPP non eseguito.
- PASS regressione del selettore e `make all` con i cinque Eroi.

## 5G10.345 — Producer nativo del comando di rientro

- Collegato `0xCBA1C → 0xCBC5C` al consumer del
  CMD `0x2D`. PASS quattro casi con busy e cattura
  di lato, slot, seriale e opzioni.
  [Contratto e prove](NATIVE_EVENT_REQUEST_AUDIT.md)
- La fixture traduce il pacchetto al confine di
  trasporto. 44 simboli Lua. PPSSPP non eseguito.
- PASS `make all` con i cinque Eroi.

## 5G10.346 — Evento Lua di rientro dalla battaglia

- Aggiunto `EVENT.BATTLE_PARTICIPANT_RETURNED` su
  `0xCDBCC`. Verifica ruolo, posizione, ID, seriale
  e commit nella fase successiva.
  [Contratto e prove](NATIVE_EVENT_REQUEST_AUDIT.md)
- 45 simboli Lua. PPSSPP non eseguito.
- PASS C/Lua su commit, busy, seriale sostitutivo e delay
  inatteso. PASS 16 ammissioni G1, quattro trasferimenti
  originali e `make all` con i cinque Eroi.

## 5G10.347 — Supporto dei seriali agli estremi nel rientro

- Estesa la copertura di `BATTLE_PARTICIPANT_RETURNED`
  a 0–511 dopo verifica REA e 12 trasferimenti MIPS.
  La chiave zero con descrittore vuoto resta esclusa.
  [Contratto e prove](NATIVE_EVENT_REQUEST_AUDIT.md)
- 45 simboli Lua. PPSSPP non eseguito.
- PASS scoped C/Lua e `make all` con i cinque Eroi.

## 5G10.348 — Arrivo in Cimitero dal buffer di battaglia

- REA e quattro casi MIPS collegano il CMD `0x31`
  dal buffer all'append già coperto da
  `SENT_TO_GRAVEYARD`. [Evidenze](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS regressione movimenti e `make all` con i cinque
  Eroi. 45 simboli Lua. PPSSPP non eseguito.

## 5G10.349 — Percorsi integrati attraverso il buffer di battaglia

- Le fixture usano ora il writer originale del CMD
  `0x21`. PASS 12 rientri sul terreno e quattro
  arrivi in Cimitero. [Evidenze](NATIVE_EVENT_REQUEST_AUDIT.md)
- 45 simboli Lua. PPSSPP non eseguito.
- PASS regressione movimenti e `make all` con i cinque Eroi.

## 5G10.350 — Controprova di provenienza per CMD 0x4F

- REA e MIPS verificano due trasferimenti dalla mano
  con copia omonima nel buffer. Il lookup ignora la
  chiave del buffer. [Evidenze](NATIVE_EVENT_REQUEST_AUDIT.md)
- 45 simboli Lua. PPSSPP non eseguito.
- PASS `make all` con i cinque Eroi.

## 5G10.351 — Rientro sul lato opposto per Lua

- Esteso `BATTLE_PARTICIPANT_RETURNED`. Il ruolo
  deriva dal lato sorgente e il payload indica il
  lato di destinazione. [Contratti e test](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS 12 nuovi trasferimenti MIPS sul lato opposto
  e 12 sullo stesso lato. PPSSPP non eseguito.
- PASS scoped C/Lua e `make all` con i cinque Eroi. 45 simboli Lua.

## 5G10.352 — Lato di provenienza del rientro dal buffer

- Aggiunto `event.previous_player` per
  `BATTLE_PARTICIPANT_RETURNED`. PASS C/Lua e prove
  della copia G1 del flag con e senza identità.
  [Contratto e test](NATIVE_EVENT_REQUEST_AUDIT.md)
- 45 simboli Lua. PPSSPP non eseguito.
- PASS `make all` con i cinque Eroi.

## 5G10.353 — Evento Lua di ingresso nel buffer di battaglia

- Aggiunto `BATTLE_PARTICIPANT_BUFFERED` su `0xCDB0C`.
  Il broker verifica la stessa copia nello slot e
  nel descrittore del ruolo. [Contratto e prove](NATIVE_EVENT_REQUEST_AUDIT.md)
- 46 simboli Lua. PPSSPP non eseguito.
- PASS C/Lua su commit, mancato commit, seriale diverso e
  delay inatteso. PASS 16 casi G1 e `make all` con i cinque Eroi.

## 5G10.354 — Visibilità Lua all'ingresso nel buffer

- `BATTLE_PARTICIPANT_BUFFERED` espone
  `event.face_up` e conserva l'identità pubblica
  catturata prima dello svuotamento.
  [Evidenze e prove](NATIVE_EVENT_REQUEST_AUDIT.md)
- 46 simboli Lua. PPSSPP non eseguito.
- PASS test C/Lua, G1 e `make all` con i cinque Eroi.

## 5G10.355 — Ammissione originale delle risposte dello stadio 11

- Eseguita la condizione originale di 6001. Una
  copia conteggiata dell'ID 5106 blocca gli append.
  PASS otto matrici MIPS con entrambi i lati,
  descrittori virtuali e stato degli slot fisici.
  [Contratto e prove](NATIVE_EVENT_REQUEST_AUDIT.md)
- 46 simboli Lua. PPSSPP non eseguito.
- PASS `make all` con i cinque Eroi.

## 5G10.356 — Negazione di un anello precedente non adiacente

- Esteso `CHAIN_LINK_NEGATED` dopo aver verificato
  l'ordinale del resolver `0x98890`. PASS sei casi
  MIPS e regressione C/Lua su identità e duplicati.
  [Contratto e prove](NATIVE_EVENT_REQUEST_AUDIT.md)
- 46 simboli Lua. PPSSPP non eseguito.
- PASS `make all` con i cinque Eroi.

## 5G10.357 — Negazione per ordinale alla profondità massima

- PASS 30 casi MIPS di preparazione e risoluzione su
  entrambi i lati, fino a 16 anelli. PASS C/Lua sulla
  stessa profondità. [Contratto e prove](NATIVE_EVENT_REQUEST_AUDIT.md)
- 46 simboli Lua. PPSSPP non eseguito.
- PASS `make all` con i cinque Eroi.

## 5G10.358 — Negazione da una risposta presente sul terreno

- Esteso `tests/test_native_chain_negation_transition_mips.py`.
  PASS otto nuovi casi MIPS con lookup fisico originale e
  verifica dell'anello adiacente con lo stesso ID.
  [Offset, contratto e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS `make all` con i cinque Eroi.
- 46 simboli Lua. PPSSPP non eseguito.

## 5G10.359 — Esito del filtro di slot dopo la negazione

- PASS 16 casi MIPS. Il filtro nativo dello slot non
  annulla il commit della negazione quando la maschera
  restituita contiene un altro slot.
  [Offset e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS `make all` con i cinque Eroi.
- 46 simboli Lua. PPSSPP non eseguito.

## 5G10.360 — Publisher di fase fuori dai blocchi locali

- Risolti tre callsite dinamici con REA e sei prove
  MIPS riproducibili. Raw 3 a `0x117C`, raw 2 a
  `0x40840`, raw 5 a `0x3D70C`.
  [Condizioni e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS `make all` con i cinque Eroi.
- 46 simboli Lua. PPSSPP non eseguito.

## 5G10.361 — Dispatch indiretto di raw 3 prima della macchina di battaglia

- PASS sei prove MIPS sul dispatcher originale. Due voci
  della tabella condividono il publisher a `0x117C`.
  [Tabelle, condizioni e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS `make all` con i cinque Eroi.
- 46 simboli Lua. PPSSPP non eseguito.

## 5G10.362 — Separazione dei percorsi raw 3 nel frame di fase

- PASS dieci prove MIPS del frame originale. Lo stadio 2
  seleziona il dispatcher alternativo per lato e il suo
  completamento salta allo stadio 30. Lo stadio 21 usa il
  publisher già collegato a Lua.
  [Condizioni, offset e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS `make all` con i cinque Eroi.
- 46 simboli Lua. PPSSPP non eseguito.

## 5G10.363 — Sequenza degli indici 3–6 per raw 3

- PASS due sequenze MIPS del dispatcher su entrambi i lati.
  Con gli helper foglia controllati, lo stesso valore di
  fase accompagna due notifiche native distinte.
  [Offset, limiti e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS `make all` con i cinque Eroi.
- 46 simboli Lua. PPSSPP non eseguito.

## 5G10.364 — Fine anticipata Main Phase nel percorso alternativo

- Collegato `0x117C` a `EVENT.MAIN_PHASE_END_EARLY` tramite
  hook opzionale. Il dispatcher originale di CMD `0x10`
  separa le pubblicazioni di fase 2 e 4 nei test MIPS.
  [Offset, contratto e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS regressioni MIPS e C/Lua, `make all` e staging dei cinque Eroi.
- 46 simboli Lua con un percorso nativo in più. PPSSPP non eseguito.

## 5G10.365 — Provenienza della notifica Standby

- PASS quattro casi MIPS. Il bridge G1 esistente precede
  la notifica a `0x40840` nella stessa Standby Phase.
  [Dispatcher, gate e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS `make all` con i cinque Eroi.
- 46 simboli Lua. PPSSPP non eseguito.

## 5G10.366 — Ordine della notifica End Phase e della scansione G1

- PASS quattro casi MIPS. La notifica a `0x3D70C`
  precede la scansione del produttore già collegato
  al bridge End Phase, che distingue i lati.
  [Offset, limiti e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS `make all` con i cinque Eroi.
- 46 simboli Lua. PPSSPP non eseguito.

## 5G10.367 — Distruzione marcata e trasferimento fino al commit

- PASS 24 casi MIPS attraverso la FIFO originale,
  con copie omonime e verifica dei seriali prima
  e dopo il trasferimento. REA ha verificato altri
  costruttori di CMD 0x31 con payload diversi.
  [Offset, risultati e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS `make all` con i cinque Eroi.
- 46 simboli Lua. PPSSPP non eseguito.

## 5G10.368 — Identità della sorgente al consumo della FIFO

- PASS 24 nuovi controlli MIPS con sostituzione omonima.
  L'arrivo riflette il seriale della copia effettivamente
  trasferita, la notifica conserva quello precedente.
  [Offset e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS `make all` con i cinque Eroi.
- 46 simboli Lua. PPSSPP non eseguito.

## 5G10.369 — Collisione fra costruttori CMD 0x31

- PASS quattro confronti MIPS. Due costruttori originali
  possono accodare gli stessi otto byte con percorsi
  di pubblicazione distinti.
  [Offset e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS `make all` con i cinque Eroi.
- 46 simboli Lua. PPSSPP non eseguito.

## 5G10.370 — Costruzione del comando 0x31 da un descrittore reale

- PASS otto casi MIPS. La collisione del pacchetto
  si riproduce partendo dall'ingresso di `0xBF8E0`.
  Dimostrata anche la destinazione alternativa 15.
  [Condizioni e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS `make all` con i cinque Eroi.
- 46 simboli Lua. PPSSPP non eseguito.

## 5G10.371 — Notifica raw 0x1E nel percorso di campo omonimo

- PASS otto casi MIPS fino al ritorno del produttore.
  A parità di pacchetto diretto al Cimitero, i percorsi
  emettono notifiche raw 0x1B e raw 0x1E distinte.
  [Offset, limiti e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS `make all` con i cinque Eroi.
- 46 simboli Lua. PPSSPP non eseguito.

## 5G10.372 — Sorgenti native del costruttore BF8E0

- PASS sei casi MIPS sui tre ingressi nativi.
  Il codice sorgente in FIFO distingue i wrapper.
  Circoscritta la collisione osservata invocando
  direttamente il costruttore.
  [Offset, correzione e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS `make all` con i cinque Eroi.
- 46 simboli Lua. PPSSPP non eseguito.

## 5G10.373 — Identità fuori campo dopo riordino della sorgente

- PASS sei casi MIPS attraverso la FIFO originale. Le
  sorgenti 11, 12 e 13 trasferiscono la copia selezionata
  per seriale anche dopo lo scambio con una copia omonima.
  [Offset e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS `make all` con i cinque Eroi.
- 46 simboli Lua. PPSSPP non eseguito.

## 5G10.374 — Nessun arrivo con seriale fuori campo scomparso

- PASS sei controprove MIPS. Una copia omonima residua
  resta nella zona anche dopo il consumo del comando.
  [Offset, condizioni e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS `make all` con i cinque Eroi.
- 46 simboli Lua. PPSSPP non eseguito.

## 5G10.375 — Destinazione di FIELD_DEPARTURE in Lua

- Il broker C/Lua espone `event.destination_zone` per
  Cimitero e zona delle carte bandite. Il filtro host
  separa la destinazione e la marcatura di distruzione.
  [Contratto, offset e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS prove MIPS e C/Lua, `make all` e staging dei cinque Eroi.
- 46 simboli Lua con un nuovo campo. PPSSPP non eseguito.

## 5G10.376 — Verifica della destinazione bandita nel payload

- PASS otto prove MIPS e regressione C/Lua sui valori 14
  e 15. Destinazione richiesta e marcatura sono indipendenti.
  [Offset e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS `make all` e staging dei cinque Eroi.
- 46 simboli Lua. PPSSPP non eseguito.

## 5G10.377 — Corrispondenza fra destinazione e commit nella FIFO

- PASS otto casi MIPS fino al commit in Cimitero o nella
  zona delle carte bandite. Verificato il passaggio
  per il relativo sito già usato dal broker Lua.
  [Callsite, limiti e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS `make all` e staging dei cinque Eroi.
- 46 simboli Lua. PPSSPP non eseguito.

## 5G10.378 — Bando diretto nella costruzione CMD 0x44

- Collegato `0xD4C78` a `EVENT.CARD_BANISHED` con
  verifica di commit e visibilità condivisa.
  [Offset, condizioni e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS quattro prove MIPS, regressione C/Lua,
  `make all` e staging dei cinque Eroi.
- 46 simboli Lua con un percorso aggiunto. PPSSPP non eseguito.

## 5G10.379 — Inventario verificabile degli append diretti

- PASS inventario statico delle JAL e dei J verso i
  commit di Mano, Cimitero e zona bandita. Verificata
  con REA la provenienza separata della pescata.
  [Offset, limiti e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS regressioni MIPS di piazzamento, `make all`
  e staging dei cinque Eroi. 46 simboli Lua.

## 5G10.380 — Rami nativi per Deck e Fusion Deck

- PASS inventario dei dieci ingressi diretti a
  `0xE07F8` e delle sei voci della tabella di
  destinazione. Identificati tre punti candidati
  per gli eventi di arrivo nei due Deck.
  [Offset, limiti e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS `make all` e staging dei cinque Eroi.
- 46 simboli Lua. PPSSPP non eseguito.

## 5G10.381 — Commit dei tre ingressi Deck

- PASS 12 casi MIPS con confronto di seriali, conteggio
  e ordine. Verificati testa e coda del Deck e inserimento
  nel Fusion Deck attraverso il piazzamento comune.
  [Offset e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS `make all` e staging dei cinque Eroi.
- 46 simboli Lua. PPSSPP non eseguito.

## 5G10.382 — Distinzione dei percorsi diretti verso i due Deck

- PASS otto casi MIPS per creazione via CMD 0x44 e
  reindirizzamento da Mano a Fusion Deck. Mappati con
  REA i due ingressi condizionati a testa e coda.
  [Offset, limiti e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS `make all` e staging dei cinque Eroi.
- 46 simboli Lua. PPSSPP non eseguito.

## 5G10.383 — Riordino nativo dentro il Deck

- PASS otto casi MIPS con lookup originale, zona
  corretta o errata e riordino in testa o in coda.
  [Offset e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS `make all` e staging dei cinque Eroi.
- 46 simboli Lua. PPSSPP non eseguito.

## 5G10.384 — Arrivi nei due Deck collegati al broker Lua

- Aggiunti `ADDED_TO_DECK` e `ADDED_TO_FUSION_DECK`
  sui tre callsite del piazzamento comune. La regressione
  C/Lua controlla commit, seriale errato e assenza di
  identità della carta nella condizione.
  [Offset, copertura e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS regressioni MIPS e C/Lua, `make all` e staging dei cinque Eroi.
- 48 simboli Lua. PPSSPP non eseguito.

## 5G10.385 — Tre percorsi diretti per gli arrivi nei Deck

- Integrati CMD 0x44 e reindirizzamento Mano verso
  Fusion Deck, con verifica del commit originale.
  [Offset e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS MIPS, C/Lua, `make all` e staging dei cinque Eroi.
- 48 simboli Lua. PPSSPP non eseguito.

## 5G10.386 — Evento Lua per il riordino del Deck

- Aggiunto `DECK_REORDERED` per il comando 0x57,
  con hook distinti per testa e coda.
  [Contratto, offset e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS regressioni MIPS e C/Lua, `make all` e staging
  dei cinque Eroi. 49 simboli Lua. PPSSPP non eseguito.

## 5G10.387 — Riordino attraverso la FIFO originale

- PASS otto casi MIPS dal comando accodato al commit,
  con verifica del singolo sito e della zona errata.
  [Offset, limiti e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS `make all` e staging dei cinque Eroi.
- 49 simboli Lua. PPSSPP non eseguito.

## 5G10.388 — Mescolamento nativo della Mano

- Individuato CMD 0x4E. PASS sei casi MIPS attraverso
  la FIFO, con confronto delle due Mani e dei Deck.
  [Offset, controlli e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS `make all` e staging dei cinque Eroi.
- 49 simboli Lua. PPSSPP non eseguito.

## 5G10.389 — Mescolamento della Mano collegato a Lua

- Aggiunto `HAND_SHUFFLED` dopo l'esito positivo del
  consumer originale. Lo script riceve solo il lato.
  [Offset, contratto e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS MIPS, C/Lua, `make all` e staging dei cinque Eroi.
  50 simboli Lua. PPSSPP non eseguito.

## 5G10.390 — Commit nativo del passaggio di turno

- PASS quattro casi MIPS con cambio lato e aumento
  del contatore attraverso CMD 0x04.
  [Offset, limiti e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS `make all` e staging dei cinque Eroi.
- 50 simboli Lua. PPSSPP non eseguito.

## 5G10.391 — TURN_CHANGED dopo il commit CMD 0x04

- Aggiunto `TURN_CHANGED` con verifica di lato e
  contatore. Lua riceve il nuovo lato di turno.
  [Contratto, offset e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS MIPS, C/Lua, `make all` e staging dei cinque Eroi.
- 51 simboli Lua. PPSSPP non eseguito.

## 5G10.392 — Preparazione delle Mani iniziali

- PASS quattro casi MIPS. Il motore imposta il lato
  iniziale e accoda due lotti di pescata CMD 0x55.
  [Offset, limiti e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS `make all` e staging dei cinque Eroi.
- 51 simboli Lua. PPSSPP non eseguito.

## 5G10.393 — Consegna delle Mani iniziali attraverso la FIFO

- PASS quattro casi MIPS dalla preparazione dei due
  lotti al commit. Entrambi passano per il consumer
  di pescata già coperto dal broker.
  [Offset, limiti e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS `make all` e staging dei cinque Eroi.
- 51 simboli Lua. PPSSPP non eseguito.

## 5G10.394 — Uscita di preparazione dipendente dalla modalità

- PASS quattro contrasti MIPS. Verificati la transizione
  a fase 7 e i due comandi aggiuntivi della modalità 3.
  [Offset, limiti e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS `make all` e staging dei cinque Eroi.
- 51 simboli Lua. PPSSPP non eseguito.

## 5G10.395 — CMD 0x66 nella preparazione del duello

- PASS sei tick MIPS. La richiesta UI parte una sola
  volta per sequenza e il completamento lascia intatti
  lato, fase e contatore.
  [Offset e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS `make all` e staging dei cinque Eroi.
- 51 simboli Lua. PPSSPP non eseguito.

## 5G10.396 — Ripresa di fase attraverso i comandi finali di apertura

- PASS due sequenze MIPS. Il cambio fase precede la
  richiesta UI accodata dalla modalità 3 e conserva
  lato e contatore del turno.
  [Offset e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS `make all` e staging dei cinque Eroi.
- 51 simboli Lua. PPSSPP non eseguito.

## 5G10.397 — Commit fase 3 e ripetizione senza transizione

- PASS sei casi MIPS via FIFO. Il consumer aggiorna
  la fase anche con valore precedente identico.
  Identificato anche un writer diretto.
  [Offset, limiti e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS `make all` e staging dei cinque Eroi.
- 51 simboli Lua. PPSSPP non eseguito.

## 5G10.398 — Dispatch della fase tramite indice indipendente

- PASS nove contrasti MIPS. Il campo fase e l'indice
  dello scheduler hanno ruoli distinti.
  [Offset, limiti e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS `make all` e staging dei cinque Eroi.
- 51 simboli Lua. PPSSPP non eseguito.

## 5G10.399 — Origine di CMD 0x0F nello scheduler di battaglia

- PASS quattro casi MIPS. Lo scheduler accoda CMD
  0x0F solo nel ramo che ammette l'ingresso.
  [Offset, condizioni e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS `make all` e staging dei cinque Eroi.
- 51 simboli Lua. PPSSPP non eseguito.

## 5G10.400 — BATTLE_PHASE_STARTED sul commit CMD 0x0F

- Aggiunto il trigger Lua di ingresso in Battle Phase
  sul consumer verificato, con controllo di transizione.
  [Contratto, limiti e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS MIPS, C/Lua, `make all` e staging dei cinque Eroi.
- 52 simboli Lua. PPSSPP non eseguito.

## 5G10.401 — Assegnazione testuale della fase distinta dall'ingresso di battaglia

- PASS tre casi MIPS. Classificato il writer diretto
  `0x463A4` come parte del parser `Phase`.
  [Offset, condizioni e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS `make all` e staging dei cinque Eroi.
- 52 simboli Lua. PPSSPP non eseguito.

## 5G10.402 — Percorsi nativi di ingresso in Main Phase

- PASS otto contrasti dei produttori e 18 commit nella
  FIFO. Confermati i siti per Main Phase 1 e 2.
  [Offset, condizioni e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS `make all` e staging dei cinque Eroi.
- 52 simboli Lua. PPSSPP non eseguito.

## 5G10.403 — Main Phase 1 e 2 collegate al broker Lua

- Aggiunti `MAIN_PHASE_1_STARTED` e `MAIN_PHASE_2_STARTED`.
  Riutilizzato l'adattatore di transizione della Battle Phase.
  [Contratto, offset e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS MIPS, C/Lua, `make all` e staging dei cinque Eroi.
- 54 simboli Lua. PPSSPP non eseguito.

## 5G10.404 — Evento Lua all'ingresso in End Phase

- Aggiunto `END_PHASE_STARTED` al commit di CMD 0x11.
  [Contratto, offset e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS MIPS, C/Lua, `make all` e staging dei cinque Eroi.
- 55 simboli Lua. PPSSPP non eseguito.

## 5G10.405 — Confini nativi di ingresso in Draw e Standby

- PASS quattro prove dei produttori e 48 commit FIFO
  su sei comandi. Distinti dai punti Lua esistenti.
  [Offset e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS `make all` e staging dei cinque Eroi.
- 55 simboli Lua. PPSSPP non eseguito.

## 5G10.406 — Draw e Standby all'ingresso della fase

- Aggiunti `DRAW_PHASE_STARTED` e `STANDBY_PHASE_STARTED`
  con verifica del contesto dello scheduler.
  [Contratto, limiti e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS MIPS, C/Lua, `make all` e staging dei cinque Eroi.
- 57 simboli Lua. PPSSPP non eseguito.

## 5G10.407 — Ordine del frame per Draw e Standby

- PASS quattro prove MIPS. Il commit precede la
  ripresa del callback di fase e conserva gli indici
  usati dal broker Lua.
  [Offset, limiti e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS `make all` e staging dei cinque Eroi.
- 57 simboli Lua. PPSSPP non eseguito.

## 5G10.408 — Condizioni native di salto della Battle Phase

- PASS sei casi MIPS attraverso il controllo originale
  `0x31F00`. Distinte le due ricerche di regola e il ramo
  che accoda l'ingresso.
  [Offset, condizioni e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS `make all` e staging dei cinque Eroi.
- 57 simboli Lua. PPSSPP non eseguito.

## 5G10.409 — Salto della Battle Phase collegato a Lua

- Aggiunto `BATTLE_PHASE_SKIPPED` sul dispatcher
  ordinario con verifica della transizione.
  [Contratto, limiti e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS MIPS, C/Lua, `make all` e staging dei cinque Eroi.
- 58 simboli Lua. PPSSPP non eseguito.

## 5G10.410 — Salto della Battle Phase anche sul percorso alternativo

- Collegato il secondo sito `0x119C` al broker.
  PASS sei nuovi casi MIPS e regressione C/Lua.
  [Offset, contratto e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS `make all` e staging dei cinque Eroi.
- 58 simboli Lua. PPSSPP non eseguito.

## 5G10.411 — Provenienza degli altri ingressi di battaglia

- PASS MIPS sui due callsite ancora aperti. Individuato
  il ramo di `0x3EC4C` che può raggiungere il gate
  di salto all'indice zero.
  [Offset, limiti e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS `make all` e staging dei cinque Eroi.
- 58 simboli Lua. PPSSPP non eseguito.

## 5G10.412 — Terzo percorso di salto della Battle Phase

- Collegato anche `0x3EC4C`. PASS sei casi MIPS e
  regressione C/Lua di consegna e ripetizione.
  [Offset e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS `make all` e staging dei cinque Eroi.
- 58 simboli Lua. PPSSPP non eseguito.

## 5G10.413 — Gate dell'attaccante dopo la risposta

- PASS 20 casi MIPS nel percorso originale `0x350B4–0x35128`.
  Il gate distingue record utilizzabile e uscita anticipata.
  [Offset, casi e limite semantico](NATIVE_EVENT_REQUEST_AUDIT.md)
- Il catalogo resta a 58 simboli Lua. PPSSPP non eseguito.
- PASS `make all` e staging dei cinque Eroi.

## 5G10.414 — Bersaglio dopo la finestra di risposta

- REA più 24 contrasti MIPS sul controllo separato del bersaglio
  a `0x35370`. Documentati la selezione fisica e i due rami.
  [Offset e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS `make all` e staging dei cinque Eroi.
- 58 simboli Lua. PPSSPP non eseguito.

## 5G10.415 — Provenienza del campo di battaglia

- REA ha individuato 14 store candidati. Quattro casi MIPS verificano
  il ramo che scrive `0x10C5A8=1` e porta lo scheduler a 5.
  [Offset e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS `make all` e staging dei cinque Eroi.
- 58 simboli Lua. PPSSPP non eseguito.

## 5G10.416 — Selezione del difensore

- PASS 14 prove MIPS percorrendo `0x33248 → 0xE6CE0 → 0xE6BF4`.
  Il campo viene alzato anche con il lato avversario vuoto.
  [Offset e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)
- 58 simboli Lua. PPSSPP non eseguito.
- PASS `make all` e staging dei cinque Eroi.

## 5G10.417 — Comando 0x20 nel resolve delle trappole

- PASS 48 casi MIPS sul resolve originale. Cilindro Magico e
  Scudo Prosciugante producono 0x20 con lato e slot dell'attaccante.
  Lancia Incantata funge da confronto, usando lo stesso callback.
  [Offset e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)
- 58 simboli Lua. PPSSPP non eseguito.
- PASS `make all` e staging dei cinque Eroi.

## 5G10.418 — Consumer di negazione attacco verificato

- PASS 12 prove MIPS sul consumer 0x20 e il commit del word di
  stato dello slot. Identificato il callsite specifico.
  [Offset e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)
- 58 simboli Lua. PPSSPP non eseguito.
- PASS `make all` e staging dei cinque Eroi.

## 5G10.419 — Identità durante il comando di negazione

- PASS otto prove MIPS dal producer di pacchetti alla scrittura
  di stato. Con sostituzione sintetica, il consumer modifica lo
  slot occupato dalla seconda copia dello stesso ID.
  [Limite del contratto e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)
- 58 simboli Lua. PPSSPP non eseguito.
- PASS `make all` e staging dei cinque Eroi.

## 5G10.420 — Controprova del comando 0x1B

- PASS 12 prove MIPS sul comando 0x1B. Il dispatcher ordinario
  raggiunge lo stesso writer usato dal comando di negazione 0x20.
  [Offset e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)
- 58 simboli Lua. PPSSPP non eseguito.
- PASS `make all` e staging dei cinque Eroi.

## 5G10.421 — Negazione dell'attacco in Lua

- Collegato `EVENT.ATTACK_NEGATED` al consumer CMD 0x20 con
  identità fisica del record al consumo. Il confronto verifica
  l'uguaglianza del seriale anche a ID invariato.
  [Contratto, casi e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS C/Lua e MIPS. 59 simboli Lua. PPSSPP non eseguito.
- PASS `make all` e staging dei cinque Eroi.

## 5G10.422 — Chiusura del frame di replay

- PASS sei casi MIPS del parent con completamento immediato o
  differito e pubblicazione singola del frame 0x19.
  [Offset, payload e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)
- 59 simboli Lua. PPSSPP non eseguito.
- PASS `make all` e staging dei cinque Eroi.

## 5G10.423 — Ripresa dello stadio 6 sul ricevente

- PASS otto prove MIPS. Ricezione di 0x19 e avanzamento allo
  stadio 7 anche quando il gate salta il callback locale.
  [Evidenze, controprova e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)
- 59 simboli Lua. PPSSPP non eseguito.
- PASS `make all` e staging dei cinque Eroi.

## 5G10.424 — Risposta corta e commit differito

- PASS sei prove MIPS. Il passaggio 6→7 si verifica anche
  senza payload e il punto di copia accetta un frame corto.
  [Provenienza della lunghezza e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)
- 59 simboli Lua. PPSSPP non eseguito.
- PASS `make all` e staging dei cinque Eroi.

## 5G10.425 — Ricezione prima della FIFO

- PASS quattro casi MIPS sul tick originale. Individuato il
  confine di ricezione entro cui raccogliere la lunghezza e
  verificare il record prima che la FIFO lo possa cambiare.
  [Offset e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)
- 59 simboli Lua. PPSSPP non eseguito.
- PASS `make all` e staging dei cinque Eroi.

## 5G10.426 — Trigger Lua sul ricevente differito

- Esteso `CHAIN_LINK_RESOLUTION_ENDED` al commit ricevuto per
  CMD 0x19. Filtrati lunghezza, percorso, fase e identità fisica.
  [Contratto, offset e verifica](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS MIPS, C/Lua, rollback del hook opzionale, `make all` e
  staging dei cinque Eroi. 59 simboli Lua. PPSSPP non eseguito.

## 5G10.427 — Selezione del percorso mittente

- PASS otto casi MIPS sulla scelta nativa tra replay e tick
  ordinario. Verificato anche il gate che abilita il dispatch
  diretto soltanto quando il bit 6 è impostato.
  [Offset e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)
- 59 simboli Lua. PPSSPP non eseguito.
- PASS `make all` e staging dei cinque Eroi.

## 5G10.428 — Controprova di durata della route

- PASS due casi MIPS con setter originale. Il percorso può
  cambiare tra tick mentre il flag di replay rimane pendente.
  [Offset e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)
- 59 simboli Lua. PPSSPP non eseguito.
- PASS `make all` e staging dei cinque Eroi.

## 5G10.429 — Import nativi del setter di route

- Verificato NID e censiti 19 callsite diretti in manager,
  tutorial e draw. REA conferma valori e lati nei tre
  frammenti disassemblati.
  [Mappa intermodulo](NATIVE_EVENT_REQUEST_AUDIT.md)
- 59 simboli Lua. PPSSPP non eseguito.
- PASS regressione MIPS, `make all` e staging dei cinque Eroi.

## 5G10.430 — Riassegnazione della route nel manager

- REA sui callsite rimanenti del manager e su due blocchi del
  tutorial. PASS 12 casi MIPS sulle assegnazioni 0, 1 e 2.
  [Offset e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)
- 59 simboli Lua. PPSSPP non eseguito.
- PASS `make all` e staging dei cinque Eroi.

## 5G10.431 — Notifica del manager collegata al cambio turno

- PASS quattro prove MIPS del dispatch del manager. REA
  collega la voce 5 al setter e a una pubblicazione nativa
  del cambio turno.
  [Offset, NID e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)
- 59 simboli Lua. PPSSPP non eseguito.
- PASS `make all` e staging dei cinque Eroi.

## 5G10.432 — Trigger di negazione dal frame ricevuto

- Esteso `CHAIN_LINK_NEGATED` all'anello immediatamente precedente
  nel percorso differito. PASS C/Lua e regressioni MIPS.
  [Contratto, casi e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS `make all` e staging dei cinque Eroi.
- 59 simboli Lua. PPSSPP non eseguito.

## 5G10.433 — Trigger di catena sul mittente

- Esteso il broker di fine risoluzione e negazione alla
  JAL di replay `0x2F84C`. PASS MIPS e C/Lua.
  [Contratto, offset e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS `make all` e staging dei cinque Eroi.
- 59 simboli Lua. PPSSPP non eseguito.

## 5G10.434 — Sostituzione della distruzione marcata

- PASS otto prove MIPS sul ramo ricorsivo del mover `0xC9564`.
  Il record iniziale e il record passato al trasferimento
  possono differire prima ancora dell'ingresso in FIFO.
  [Offset e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)
- 59 simboli Lua. PPSSPP non eseguito.
- PASS `make all` e staging dei cinque Eroi.

## 5G10.435 — Produttori specifici di distruzione marcata

- PASS 28 prove MIPS su due siti che instradano le carte
  selezionate al Cimitero o alla zona delle bandite.
  [Offset, argomenti e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)
- 59 simboli Lua. PPSSPP non eseguito.
- PASS `make all` e staging dei cinque Eroi.

## 5G10.436 — ID causa prima della notifica di partenza

- PASS 12 casi MIPS con tre origini. Individuato l'ID
  nel terzo argomento di `0xC55DC` e verificata la
  collisione di pacchetto e notifica con origine diversa.
  [Evidenze, limiti e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)
- 59 simboli Lua. PPSSPP non eseguito.
- PASS `make all` e staging dei cinque Eroi.

## 5G10.437 — Richieste di uscita del notificatore interno

- PASS otto prove MIPS. Le due richieste terminali
  conservano il payload del movimento e il seriale.
  L'ID di origine non viene passato nei loro argomenti.
  [Offset, gruppi e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)
- 59 simboli Lua. PPSSPP non eseguito.
- PASS `make all` e staging dei cinque Eroi.

## 5G10.438 — Richiesta di distruzione in Lua

- Aggiunto `DESTRUCTION_REQUESTED` con identità fisica e
  destinazione richiesta. PASS C/Lua e MIPS.
  [Contratto, offset e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)
- 60 simboli Lua. PPSSPP non eseguito.
- PASS `make all` e staging dei cinque Eroi.

## 5G10.439 — Attivazioni Magia e Trappola in Lua

- Aggiunto `SPELL_TRAP_ACTIVATED` sul percorso G0 con
  soggetto fisico visibile e categoria nativa.
  [Contratto, casi e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)
- 61 simboli Lua. PPSSPP non eseguito.
- PASS C/Lua, MIPS, `make all` e staging dei cinque Eroi.

## 5G10.440 — Attivazione dell'effetto Magia/Trappola

- Aggiunto `SPELL_TRAP_EFFECT_ACTIVATED` per gli anelli G3
  con carta visibile e identità valida. Verificata la
  distinzione dagli anelli G0 e G2.
  [Contratto, offset e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)
- 62 simboli Lua. PPSSPP non eseguito.
- PASS C/Lua, MIPS, `make all` e staging dei cinque Eroi.

## 5G10.441 — Trasporto di un possibile codice di estensione

- PASS otto casi MIPS della coda G1 originale, compresi
  ammissione e promozione di 0x3F con payload distinto.
  [Contratto osservato e verifiche aperte](NATIVE_EVENT_REQUEST_AUDIT.md)
- 62 simboli Lua. PPSSPP non eseguito.
- PASS `make all` e staging dei cinque Eroi.

## 5G10.442 — Materializzazione differita del codice candidato

- PASS quattro casi MIPS nel produttore e nel ramo ricevente
  di CMD 0x14. Codice e payload arrivano integri.
  [Offset, formato e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)
- 62 simboli Lua. PPSSPP non eseguito.
- PASS `make all` e staging dei cinque Eroi.

## 5G10.443 — Collisioni del codice candidato

- Censiti 146 JAL, con 60 codici interamente ricostruiti
  e 39 siti ancora compatibili con ciascuno dei tag
  candidati. Evidenze locali REA e inventario hash-gated.
  [Confini e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)
- 62 simboli Lua. PPSSPP non eseguito.
- PASS regressione MIPS, `make all` e staging dei cinque Eroi.

## 5G10.444 — Riduzione dei candidati a collisione

- REA collega otto produttori di uscita ai codici 0x16
  e 0x1B. Con le prove di battaglia, rimangono 28
  callsite diretti candidati per ciascun tag.
  [Offset, evidenze e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)
- 62 simboli Lua. PPSSPP non eseguito.
- PASS regressione MIPS, `make all` e staging dei cinque Eroi.

## 5G10.445 — Provenienza dei codici dinamici di evocazione

- PASS 48 prove MIPS sul mapper 6–9. Risolti nove
  candidati a collisione, con 19 siti diretti residui.
  [Offset, campi e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)
- 62 simboli Lua. PPSSPP non eseguito.
- PASS `make all` e staging dei cinque Eroi.

## 5G10.446 — Chiusura dei candidati JAL diretti

- Ricostruiti i prefissi degli ultimi 19 siti con REA
  e confronto dei byte. Nessuno dei prefissi osservati
  codifica 0x3F. Restano ingressi indiretti e costruttori
  alternativi.
  [Mappa dei siti e limiti](NATIVE_EVENT_REQUEST_AUDIT.md)
- 62 simboli Lua. PPSSPP non eseguito.
- PASS regressione MIPS, `make all` e staging dei cinque Eroi.

## 5G10.447 — Tail call e costruttori G1 alternativi

- Censiti due salti alla coda e nove chiamate al
  costruttore. I salti azzerano il payload. Restano da
  verificare due rami dei matcher e gli indirizzi indiretti.
  [Siti, ABI e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)
- 62 simboli Lua. PPSSPP non eseguito.
- PASS regressione MIPS, `make all` e staging dei cinque Eroi.
- I due matcher leggono codice e payload dal buffer delle notifiche nativo.

## 5G10.448 — Boundary CMD 9 del codice candidato

- Risolti gli otto publisher dinamici locali. PASS quattro
  prove MIPS del ricevente, che può conservare anche
  0x3F con entrambi i tag in ingresso controllato.
  [Evidenze, offset e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)
- 62 simboli Lua. PPSSPP non eseguito.
- PASS `make all` e staging dei cinque Eroi.

## 5G10.449 — Esito Special e regressioni del catalogo

- PASS quattro nuove prove MIPS sull'identità del
  soggetto notificato a `0x211E8`.
  [Offset, limiti e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)
- Aggiornato il registro della copertura e inserite nel runner
  sequenziale le suite MIPS per negazione dell'attacco e replay.
- 62 simboli Lua. PPSSPP non eseguito.
- PASS regressioni mirate, `make all` e staging dei cinque Eroi.

## 5G10.450 — Convergenza Special dopo la fase 9

- PASS due prove MIPS. La richiesta 0x200A0 può essere
  presente o saltata e lo scheduler del modo 3 raggiunge
  comunque il costruttore del risultato.
  [Offset e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)
- 62 simboli Lua. PPSSPP non eseguito.
- PASS `make all` e staging dei cinque Eroi.

## 5G10.451 — Observer Special sul risultato comune

- Collegato `SPECIAL_SUMMON` per gli observer di
  modo 3 al risultato fisico, lasciando la coda
  originale e il caller alternativo operativi.
  [Contratto, offset e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)
- 62 simboli Lua. PPSSPP non eseguito.
- PASS C/Lua, MIPS, `make all` e staging dei cinque Eroi.

## 5G10.452 — Observer Special anche sul modo 4

- Esteso l'hook di risultato al percorso `0x20698`.
  PASS MIPS e C/Lua con e senza wrapper opzionale.
  [Contratto, offset e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)
- 62 simboli Lua. PPSSPP non eseguito.
- PASS `make all` e staging dei cinque Eroi.

## 5G10.453 — Esiti Flip e Special nel modo 2

- PASS otto prove MIPS sul risultato fisico riprodotto
  con entrambi i codici. Verificata la provenienza
  degli import tramite NID.
  [Offset, casi e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)
- 62 simboli Lua. PPSSPP non eseguito.
- PASS `make all` e staging dei cinque Eroi.

## 5G10.454 — Variante nativa di CMD 0x2C

- PASS sei prove MIPS con la stessa classificazione
  a richiesta e risultato. Individuata la variante
  2 che accompagna il risultato raw 0x08.
  [Offset, argomenti e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)
- 62 simboli Lua. PPSSPP non eseguito.
- PASS `make all` e staging dei cinque Eroi.

## 5G10.455 — Consumer Flip/Special del modo 2

- PASS otto prove MIPS sul consumer nativo del
  comando 0x2C. Varianti 1 e 2 inoltrano
  rispettivamente 0x33 e 0x34. Verificati attesa
  busy e rilascio per entrambi i lati.
  [Offset, argomenti e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS regressione scoped C/Lua, `make all` e
  staging dei cinque Eroi. Catalogo Lua a 62
  simboli. PPSSPP non eseguito.

## 5G10.456 — Collector nativo condiviso del modo 2

- PASS otto prove MIPS sul produttore e sulla
  successiva ammissione. Flip e Special conservano
  la stessa richiesta originale per Burattinaio
  Misterioso. Busy esclude entrambi.
  [Offset, limiti e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS inventario statico, `make all` e staging
  dei cinque Eroi. Catalogo Lua a 62 simboli.
  PPSSPP non eseguito.

## 5G10.457 — Flip e Special del modo 2 collegati a Lua

- Il risultato nativo 7 o 8 seleziona gli observer
  Flip o Special. Il collector originale viene
  chiamato comunque. Senza il hook di risultato,
  il percorso Flip preesistente resta disponibile.
  [Contratto e offset](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS replay MIPS, regressione C/Lua con fallback,
  seriale errato, due copie dello stesso ID e due
  evocazioni consecutive. PASS rigetti observe e
  `make all` con staging dei cinque Eroi.
- Il catalogo resta a 62 simboli. PPSSPP non
  eseguito. L'ammissione in gioco al risultato
  resta da verificare.

## 5G10.458 — Promozione Group1 dopo il risultato del modo 2

- PASS quattro replay del PRX EU. Lo scheduler
  chiude il tick di evocazione, conserva la
  richiesta durante busy e la promuove al tick
  pronto successivo per Flip e Special.
  [Offset, limiti e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS regressione C/Lua, `make all` e staging
  dei cinque Eroi. Catalogo Lua a 62 simboli.
  PPSSPP non eseguito.

## 5G10.459 — Due richieste per lo stesso risultato del modo 2

- PASS quattro replay MIPS con due osservatori
  dello stesso ID per Flip o Special. Busy conserva
  entrambe le voci, poi il motore le promuove
  nell'ordine di invio, con seriali distinti.
  [Offset e test](NATIVE_EVENT_REQUEST_AUDIT.md)
- Aggiornata la copertura degli observer di modo 2
  nel [registro Lua](EFFECT_SYSTEM_COVERAGE.md).
- PASS regressione C/Lua, `make all` e staging dei
  cinque Eroi. PPSSPP non eseguito.

## 5G10.460 — Provenienza persa nel payload Special

- PASS 24 replay MIPS. Il publisher conserva un
  solo bit derivato dall'ID sorgente. I valori
  dei caller Polymerization e Black Luster Ritual
  producono lo stesso payload a parità di record.
  [Offset e riproduzione](NATIVE_SUMMON_ORIGIN_AUDIT.md)
- PASS regressioni dei caller e dell'audit origine,
  `make all` e staging dei cinque Eroi. Catalogo
  Lua a 62 simboli. PPSSPP non eseguito.

## 5G10.461 — Zona sorgente prima dello spostamento Special

- PASS 40 casi MIPS con cinque zone, due lati,
  due chiavi e due combinazioni di flag. Il locator
  distingue le zone. Il record di evocazione
  perde l'origine precisa e il bit Cimitero può
  essere già presente negli argomenti.
  [Offset e riproduzione](NATIVE_SUMMON_ORIGIN_AUDIT.md)
- PASS 18 casi del consumer `0x2D`, inclusi 16
  controlli prima/dopo dello stesso seriale da
  Mano a Terreno. PASS regressioni MIPS e
  `make all` con staging dei cinque Eroi.
- Catalogo Lua a 62 simboli. PPSSPP non eseguito.

## 5G10.462 — Zona sorgente conservata dal consumer 0x2D

- PASS 20 replay sulle cinque zone, entrambi i lati
  e due seriali. Il consumer salva la zona a
  `0x10D8D4` prima del trasferimento e la rilegge
  nel tick successivo. Il pump azzera la cella
  quando carica il prossimo comando.
  [Offset, durata e riproduzione](NATIVE_SUMMON_ORIGIN_AUDIT.md)
- PASS regressioni dei caller, consumer e movimento
  integrato, `make all` e staging dei cinque Eroi.
  Catalogo Lua a 62 simboli. PPSSPP non eseguito.

## 5G10.463 — Uso nativo della provenienza Mano

- PASS 40 casi MIPS col record 5575 presente o
  assente. Solo un trasferimento da Mano con
  regola attiva copia il record sul mostro
  evocato. Verificati registri e valore inoltrato.
  [Offset e riproduzione](NATIVE_SUMMON_ORIGIN_AUDIT.md)
- PASS regressione consumer, `make all` e staging
  dei cinque Eroi. Catalogo Lua a 62 simboli.
  PPSSPP non eseguito.

## 5G10.464 — Durata della zona sorgente nella FIFO nativa

- PASS replay FIFO con due carte dallo stesso ID,
  prima da Mano e poi da Deck, su entrambi i lati.
  Tracciati azzeramento e cattura per ciascuna
  chiave. L'ultimo valore resta anche a coda
  vuota, quindi serve identificarne il comando.
  [Offset e prova](NATIVE_SUMMON_ORIGIN_AUDIT.md)
- PASS regressioni consumer e ciclo FIFO,
  `make all` e staging dei cinque Eroi.
  Catalogo Lua a 62 simboli. PPSSPP non eseguito.

## 5G10.465 — Zona e seriale alla conferma del terreno

- PASS 40 replay sul ritorno di `0xE07F8` e
  sulla transizione fase 0→1. Zona sorgente,
  seriale e packet attivo restano correlabili
  dopo il posizionamento.
  [Offset e controesempio](NATIVE_SUMMON_ORIGIN_AUDIT.md)
- PASS replay del rientro da buffer battaglia
  e della FIFO, `make all` e staging dei cinque
  Eroi. Catalogo Lua a 62 simboli.
  PPSSPP non eseguito.

## 5G10.466 — Dal producer Special al posizionamento

- PASS 40 replay con pacchetto catturato dal
  producer originale `0x1F730`. Al termine del
  posizionamento il record Special è ancora
  in fase 8 e coincide per lato, slot e seriale
  col pacchetto attivo e il mostro sul terreno.
  [Offset e limiti](NATIVE_SUMMON_ORIGIN_AUDIT.md)
- PASS regressioni producer e consumer,
  `make all` e staging dei cinque Eroi.
  Catalogo Lua a 62 simboli. PPSSPP non eseguito.

## 5G10.467 — Occorrenze distinte per pacchetti identici

- PASS due replay FIFO. Due pacchetti con gli
  stessi byte occupano posizioni diverse in
  accodamento, poi riusano lo stesso indirizzo
  attivo. Il secondo cambia indirizzo dopo
  la compattazione.
  [Offset e riproduzione](NATIVE_SUMMON_ORIGIN_AUDIT.md)
- PASS regressioni FIFO e posizionamento,
  `make all` e staging dei cinque Eroi.
  Catalogo Lua a 62 simboli. PPSSPP non eseguito.

## 5G10.468 — Ammissione effettiva del comando Special

- PASS otto replay con producer originale.
  Il passaggio a fase 8 avviene anche a FIFO
  piena o senza enqueue locale in modo 3.
  Il contatore e la scrittura del pacchetto
  distinguono l'ammissione, e lo slot vuoto
  non genera un risultato.
  [Offset e riproduzione](NATIVE_SUMMON_ORIGIN_AUDIT.md)
- PASS regressione FIFO, `make all` e staging
  dei cinque Eroi. Catalogo Lua a 62 simboli.
  PPSSPP non eseguito.

## 5G10.469 — L'osservatore Special verifica l'identità dell'azione

- PASS due replay MIPS. Dopo un enqueue rifiutato,
  lo slot occupato da una seconda copia può far
  pubblicare il seriale della seconda copia.
- Aggiunto il confronto di lato, slot, ID e seriale
  con l'azione nativa per gli observer di modo 3/4.
  Il publisher originale conserva il suo percorso.
  [Offset e test](NATIVE_SUMMON_ORIGIN_AUDIT.md)
- PASS regressione C/Lua con sostituzione stesso ID,
  `make all` e staging dei cinque Eroi. Catalogo
  Lua a 62 simboli. PPSSPP non eseguito.

## 5G10.470 — Contrasto positivo per il filtro d'identità Special

- PASS 20 replay mode 3, dal costruttore alla
  pubblicazione originale. Anche con reindicizzazione
  della zona sorgente la stessa chiave fisica
  attraversa FIFO, arrivo, ammissione e risultato.
  [Offset e limiti](NATIVE_SUMMON_ORIGIN_AUDIT.md)
- PASS controesempio con sostituzione, regressione
  C/Lua, `make all` e staging dei cinque Eroi.
  Catalogo Lua a 62 simboli. PPSSPP non eseguito.

## 5G10.471 — Seriali 0/1 nel risultato Special

- PASS 20 replay mode 3, cinque zone e due lati.
  L'azione e il publisher conservano le chiavi
  0 e 1. La richiesta Group1 di fase 9 può
  scegliere l'altra copia per la regola
  nativa di ricerca per ID e lato.
  [Offset e limiti](NATIVE_SUMMON_ORIGIN_AUDIT.md)
- PASS regressione normalizzazione, `make all`
  e staging dei cinque Eroi. PPSSPP non eseguito.

## 5G10.472 — Seriali 0/1 espliciti per i titolari Lua

- L'observer Lua trasporta le chiavi 0/1 come
  0x200/0x201. La coda evita la ricerca per ID,
  poi i suoi costruttori conservano nove bit.
  [Offset e test](NATIVE_SERIAL_NORMALIZATION.md)
- PASS regressione MIPS della normalizzazione
  e due prove C/Lua con due copie dello stesso
  ID. PASS `make all` e staging dei cinque Eroi.
  PPSSPP e trasporto alternativo non eseguiti.

## 5G10.473 — Ammissione e promozione Flip/Special con seriali 0/1

- PASS quattro replay in modo 2 con due copie dello
  stesso ID sullo stesso lato. La coda verifica le
  chiavi esplicite prima della selezione, conserva
  entrambe durante busy e le promuove in ordine.
  [Offset e test](NATIVE_SERIAL_NORMALIZATION.md)
- PASS regressioni MIPS, `make all` e staging dei
  cinque Eroi. PPSSPP non eseguito.

## 5G10.474 — Producer distinto per lo Special di modo 4

- PASS 36 replay MIPS. Il modo 4 emette CMD
  `0x2D` da un sito distinto e per due ID
  sorgente inverte il lato, mantenendo la
  stessa chiave fisica. Il ramo successivo
  sceglie fase 3 o 8.
  [Offset e riproduzione](NATIVE_SUMMON_ORIGIN_AUDIT.md)
- PASS regressioni, `make all` e staging
  dei cinque Eroi. PPSSPP non eseguito.

## 5G10.475 — Modo 4 dal trasferimento al publisher

- PASS 24 replay con FIFO originale e chiavi
  0/1/258/511. Anche con inversione di lato,
  il risultato Special conserva il seriale e
  le coordinate dell'azione riscritta.
  [Offset, limiti e riproduzione](NATIVE_SUMMON_ORIGIN_AUDIT.md)
- PASS regressioni producer, `make all` e
  staging dei cinque Eroi. Il replay integrato
  riguarda la continuazione diretta a fase 8.
  PPSSPP non eseguito.

## 5G10.476 — Finestra di tentativo del modo 4

- PASS 24 replay dal producer al risultato via
  fase 3. Il tentativo 0x21 e il risultato 0x08
  conservano seriale, lato e slot, anche dopo
  inversione del lato e attesa controllata.
  [Offset, limiti e riproduzione](NATIVE_SUMMON_ORIGIN_AUDIT.md)
- PASS regressioni producer, `make all` e staging
  dei cinque Eroi. PPSSPP non eseguito.

## 5G10.477 — Esito Special con slot svuotato durante la risposta

- PASS 24 replay negativi. Dopo il tentativo
  di modo 4, la fixture svuota lo slot mentre
  la fase 7 attende. Il mapper nativo salta
  la pubblicazione finale.
  [Offset e limiti](NATIVE_SUMMON_ORIGIN_AUDIT.md)
- PASS `make all` e staging dei cinque Eroi.
  PPSSPP non eseguito.

## 5G10.478 — Seconda copia dopo il tentativo di modo 4

- PASS 24 controesempi MIPS. Il publisher usa il
  seriale del mostro sostitutivo. Il tentativo e
  l'azione conservano quello originale.
  [Offset e prove](NATIVE_SUMMON_ORIGIN_AUDIT.md)
- La regressione C/Lua verifica il rigetto del
  sostituto da parte della guardia esistente.
  PPSSPP non eseguito.

## 5G10.479 — Risultato Special senza tentativo a profondità 2

- 48 replay MIPS attraversano il trasferimento
  del modo 4. A profondità 1 il motore pubblica
  tentativo e risultato. A profondità 2 pubblica
  solo il risultato per lo stesso soggetto fisico.
  [Offset e riproduzione](NATIVE_SUMMON_ORIGIN_AUDIT.md)

## 5G10.480 — Guardia d'identità estesa al modo 2

- Il costruttore nativo del modo 2 conserva il seriale
  fisico. Flip e Special confrontano ora l'azione con
  il soggetto pubblicato prima di inoltrare a Lua.
  [Offset e prove](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS replay MIPS, regressione C/Lua con copia
  sostitutiva, `make all` e staging dei cinque Eroi.
  PPSSPP non eseguito.

## 5G10.481 — Identità verificata anche al tentativo Special

- Il tentativo Special di modo 4 confronta
  il soggetto con l'azione prima dell'inoltro Lua.
  PASS fixture C/Lua con copia sostitutiva e
  confronto positivo, regressione MIPS e `make all`.
  [Contratto e offset](NATIVE_SUMMON_ORIGIN_AUDIT.md)

## 5G10.482 — Sostituzione prima del tentativo Special

- PASS 24 replay MIPS. Tentativo e risultato
  del modo 4 usano il seriale sostitutivo, mentre
  l'azione conserva quello originale. Il replay
  verifica il caso coperto dal filtro Lua 5G10.481.
  [Offset e riproduzione](NATIVE_SUMMON_ORIGIN_AUDIT.md)
- PASS `make all` e staging dei cinque Eroi.
  PPSSPP non eseguito.

## 5G10.483 — Guardia d'identità al tentativo Flip

- PASS quattro replay MIPS. Il tentativo Flip legge
  il seriale dallo slot anche se l'azione conserva
  quello della copia precedente. La guardia estesa
  al modo 2 blocca il falso trigger Lua.
  [Offset e prova](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS regressione C/Lua, `make all` e staging
  dei cinque Eroi. PPSSPP non eseguito.

## 5G10.484 — Guardia d'identità al tentativo Normale

- PASS quattro replay MIPS sul costruttore
  Normale e la sostituzione di una copia.
  I tre tentativi Lua ora verificano il
  record d'azione sui rispettivi percorsi nativi.
  [Offset e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.485 — Identità nel wrapper del collector di evocazione

- Il collector Normale di modo 1 e il fallback Flip
  di modo 2 usano lo stesso confronto di identità
  con l'azione. Il collector originale viene
  chiamato anche quando il controllo Lua fallisce.
  [Offset e verifica](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS regressioni MIPS e C/Lua, `make all` e
  staging dei cinque Eroi. PPSSPP non eseguito.

## 5G10.486 — Richiesta originale del collector Normale

- PASS quattro replay del collector Normale.
  Con la fixture di lookup 4172, la coda nativa
  riceve la stessa richiesta anche con una copia
  sostituita. Il filtro Lua 5G10.485 lascia
  intatto quel percorso.
  [Offset e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.487 — Regressione del fallback Flip

- PASS tre casi C/Lua senza hook del risultato.
  Seriale o ID discordante esclude Lua e il
  collector originale gira sempre. Con identità
  coincidente Clayman e Sparkman ricevono +700 LP
  complessivi nella fixture.
  [Contratto e limite](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS regressioni MIPS, `make all` e staging
  dei cinque Eroi. PPSSPP non eseguito.

## 5G10.488 — Priorità del ritorno di controllo

- PASS quattro replay MIPS. La scansione parte
  dal lato di turno e accoda un ritorno per volta
  tramite CMD 0x3D. Una routine precedente può
  prendere il tick prima del ritorno.
  [Offset e limiti](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.489 — Lato di ritorno e bit di inversione

- PASS 16 replay della query nativa 0xE74F4.
  Il bit 13 del descrittore fornisce il lato
  base. Il bit 0 del record +16 lo inverte
  quando la query della regola 5682 non
  chiude il calcolo.
  [Offset e limiti](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.490 — Record che cambiano l'esito del ritorno di controllo

- PASS 40 replay della query e del producer di ritorno.
  Verificati tre record con esiti distinti e due
  controlli negativi. Il producer accoda 0x3D quando
  il lato effettivo differisce da quello occupato.
  [Offset e limiti](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.491 — Precedenza fra due record di controllo

- PASS otto replay con due record 4898 in conflitto.
  Prevale l'ultimo record valido visitato. Il producer
  genera il ritorno solo se cambia il lato effettivo.
  [Offset e limiti](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.492 — Inserimento nativo dei record di controllo

- PASS quattro replay con l'allocatore originale.
  Il nuovo record viene aggiunto in coda e la
  query restituisce il suo valore nella coppia
  4898 verificata.
  [Offset e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.493 — Rimozione e ripristino del controllo precedente

- PASS quattro replay con unlink originale.
  Rimuovere la testa o la coda lascia attivo
  il record superstite. Il producer accoda il
  ritorno solo se cambia lato.
  [Offset e limiti](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.494 — Countdown nativo dei record di controllo

- PASS quattro replay. Un record classe 1
  conserva il controllo al tick in cui arriva
  a zero e viene rimosso al passaggio
  successivo. La query ripristina il record
  superstite.
  [Offset e limiti](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.495 — Dispatcher del countdown

- PASS quattro replay via CMD 0x03. Il consumer
  esegue il countdown e chiude il comando.
  Verificato il percorso fino all'unlink.
  [Offset e limiti](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.496 — Producer del countdown nella fase nativa

- PASS quattro replay con il producer 0x2F334.
  Lo stadio zero emette CMD 0x03 col lato di
  turno e avanza. Il consumer rimuove il
  record al secondo passaggio della fixture.
  [Offset e limiti](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.497 — Countdown dal dispatcher di fase

- PASS quattro scenari attraverso l'indice 5
  della tabella nativa. Al primo tick esce
  CMD 0x03, al successivo non viene duplicato.
  [Offset e limiti](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.498 — Riarmo del countdown al cambio turno

- PASS quattro replay con i producer dei comandi
  0x03 e 0x04. Il secondo consumer cambia lato
  e azzera lo stadio. Il countdown successivo
  rimuove il record scaduto.
  [Offset e limiti](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.499 — Scadenza fino al commit CONTROL_CHANGED

- PASS quattro contrasti MIPS. La scadenza
  accoda il ritorno solo se cambia lato. Nei
  casi positivi il consumer sposta lo stesso
  seriale, sul percorso già osservato da Lua.
  [Offset e limiti](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.500 — Commit unico del ritorno dopo scadenza

- PASS replay del consumer da fase 0 a fase 2.
  Gli slot restano invariati al primo tick e
  il trasferimento avviene una sola volta.
  [Offset e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.501 — FIFO nativa dalla scadenza al cambio di controllo

- PASS quattro scenari attraverso enqueue e pump
  originali. Nei casi positivi il comando di
  cambio turno già accodato precede il ritorno,
  che trasferisce il seriale una sola volta.
  [Offset e limiti](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.502 — Scansione nativa del ritorno per scadenza

- PASS quattro replay. La scansione trova
  la carta anche sul lato opposto al turno,
  e accoda il trasferimento solo se il record
  superstite cambia il lato effettivo.
  [Offset e limiti](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.503 — Walker nativo prima del ritorno di controllo

- PASS quattro replay con il walker 0xC0DB4
  originale. Per il record superstite verificato,
  il walker lascia proseguire al controllo di
  ritorno. Quattro query restano controllate.
  [Offset e limiti](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.504 — Firma di commit CONTROL_CHANGED verificata in C/Lua

- La fixture ora riproduce le fasi 0→1→2 del
  consumer 0x3D verificate nel PRX. In fase 0
  nessuna richiesta. Al commit, tre observer
  ricevono l'evento e la carta conserva il
  seriale. Un tick successivo non duplica
  le richieste né tocca il nuovo slot.
- Aggiornato il [registro di copertura](EFFECT_SYSTEM_COVERAGE.md).
  Riproduzione con `python3 tests/test_5g10_67_scoped.py --original originals/gmodule/libduel_eng.prx`.

## 5G10.505 — Passaggi per lato prima della scansione del ritorno

- PASS quattro replay da 0xBD014. Entrambi i
  lati passano da 0xC0528 prima della scansione
  sul terreno. Le query di questo passaggio
  restano controllate.
  [Offset e limiti](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.506 — CMD 0x52 prima del ritorno di controllo

- PASS 16 replay su entrambi i lati. Il
  passaggio 0xC0528 accoda 0x52 solo se
  varia il bit verificato del giocatore.
  Resta da tracciare il commit del consumer.
  [Offset e limiti](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.507 — Commit del comando 0x52

- PASS producer e consumer MIPS. La fase 0
  scrive il bit 1 del giocatore e, quando
  abilita, anche il bit 2. La fase 1
  attende la presentazione a stato già aggiornato.
  [Offset e limiti](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.508 — Il bit di CMD 0x52 blocca il mescolamento della Mano

- PASS replay del writer e del lettore originali.
  Il bit attivo fa uscire la routine prima
  della lettura della Mano. Il bit disattivo
  lascia proseguire.
  [Offset e limiti](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.509 — 0x52 modifica la visibilità della Mano

- PASS replay writer e lettore nativi per entrambi
  i lati. Il bit scritto da 0x52 determina se
  l'avversario vede la Mano e blocca il
  mescolamento quando attivo.
  [Offset e limiti](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.510 — Cambio di visibilità della Mano in Lua

- Integrato `EVENT.HAND_VISIBILITY_CHANGED` nel broker G1. L'hook
  opzionale in `tf1_normal_observe.c` viene installato da `main.c`.
  Il broker, l'API native e il parser Lua trasportano il lato
  interessato e il valore booleano della visibilità.
- PASS regressione C/Lua e staging cinque HERO
  (`python3 tests/test_5g10_67_scoped.py --original originals/gmodule/libduel_eng.prx`).
  PASS `python3 tests/test_native_control_transfer_mips.py`,
  `python3 tests/test_5g10_67_reject_observe.py` e `make all`.
  PPSSPP escluso. Il censimento dei percorsi ancora aperti resta
  nella matrice di copertura.
  [Offset e contratto Lua](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.511 — Decodifica G1 centralizzata e replay di compatibilità

- `tf1_lua_native_source_code` centralizza l'estrazione dai bit 6–11
  per ammissione G1, snapshot native e dispatch Lua, inclusa
  l'isolazione degli errori dei bundle. Il formato resta a sei bit.
- PASS `python3 tests/test_native_field_departure_g1_mips.py`
  con 16 casi locali e otto differiti per payload correnti e
  sperimentali. PASS regressione Lua scoped e `make all`.
  [Offset e limiti](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.512 — Due richieste G1 con lo stesso codice e titolare

- PASS replay PRX EU con sei coppie locali e sei differite.
  Due richieste `0x3F` per la stessa copia fisica raggiungono
  entrambe la coda attiva nell'ordine di inserimento.
- Esito applicabile al disegno del catalogo esteso. Il catalogo
  Lua rimane a 63 simboli. PPSSPP escluso.
  [Riproduzione e limiti](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.513 — Isolamento dei bundle per file Lua

- Il worker indicizza ciascun file una volta e mappa ogni evento
  sottoscritto al relativo file. Un errore disabilita quel file
  per il duello, anche se sottoscrive più eventi tramite OR.
  I file fratelli mantengono le proprie attivazioni. La registrazione
  G1 resta una per carta.
- Questo rimuove la maschera degli eventi dal meccanismo che
  disabilita un file. Le maschere di sottoscrizione e gli ID
  pubblici mantengono ancora la capacità precedente.
- Riproduzione con `python3 tests/test_multi_effect_runtime.py`.
  Un errore da `DECK_SHUFFLED` disabilita anche
  `HAND_VISIBILITY_CHANGED` nello stesso file. Un file separato
  risolve ancora dopo l'errore. La suite verifica anche il reset
  al nuovo duello. PPSSPP escluso.

## 5G10.514 — Spazio delle sottoscrizioni logiche fino a 127

- I piani Lua distinguono gli ID logici 1–63 e 64–127.
  Il loader aggrega entrambe le maschere, rileva sovrapposizioni
  in entrambe e associa gli ID al file del bundle.
- Validati in C gli ID 63, 64 e 127, un piano con sola maschera
  estesa e i limiti 0 e 128. Il parser Lua respinge 64 finché
  è privo di un evento registrato, e respinge 128 fuori intervallo.
- Il formato G1 resta a sei bit. Il catalogo pubblico resta a
  63 eventi. La decodifica da codice e payload G1 a ID logico
  esteso richiede ancora un produttore con contratto verificato.
- Riproduzione con `python3 tests/test_multi_effect_runtime.py`,
  regressione scoped e `make all`. PPSSPP escluso.

## 5G10.515 — Primo evento Lua oltre il codice G1 a sei bit

- `EVENT.CONTROL_EXCHANGED = 0x40` usa il commit CMD 0x3E,
  il tag G1 dedicato e la seconda maschera delle sottoscrizioni.
  Il wrapper conserva la notifica preesistente `CONTROL_CHANGED`.
- PASS `test_multi_effect_runtime.py`, `test_native_control_exchange_mips.py`,
  `test_native_field_departure_g1_mips.py`, regressione scoped e
  `make all` con staging dei cinque HERO. PPSSPP escluso.
  [Contratto ed evidenze](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.516 — Scambio Deck/Cimitero in Lua

- Integrato `EVENT.DECK_GRAVEYARD_EXCHANGED` nel commit di CMD
  `0x5B`. ID logico 65 e un evento per giocatore.
- Verifiche REA hash-gated, replay MIPS delle due zone, bundle
  C/Lua, regressione scoped e `make all`. PPSSPP escluso.
  [Contratto ed evidenze](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.517 — Pagamento LP in Lua

- Integrato `EVENT.LP_PAID` al commit di CMD 0x25 modo 2.
  Il hook dei danni è riutilizzato e si installa anche quando
  l'unica sottoscrizione del gruppo è il pagamento.
- PASS `test_native_battle_damage_completion_mips.py`,
  `test_multi_effect_runtime.py`, regressione scoped e
  `make all` con staging dei cinque HERO. PPSSPP escluso.
  [Contratto ed evidenze](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.518 — Sottrazione diretta dei LP in Lua

- Integrato `EVENT.LP_DEDUCTED` al commit di CMD 0x25 modo 3.
  `LP_PAID` resta specifico del modo 2.
- Riproduzione con `test_native_battle_damage_completion_mips.py`,
  `test_multi_effect_runtime.py`, regressione scoped e
  `make all`. PPSSPP escluso.
  [Contratto ed evidenze](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.519 — Richiesta di rivelazione in Lua

- Integrato `EVENT.CARD_REVEAL_REQUESTED` dopo il consumer del
  comando `0x2B` con payload privo di identità.
- Riproduzione con `test_selected_reveal_handler_mips.py`,
  `test_multi_effect_runtime.py`, regressione scoped e
  `make all`. PPSSPP escluso.
  [Contratto ed evidenze](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.520 — Il difensore nella dichiarazione d'attacco

- PASS 24 replay MIPS. Il produttore G1 nominativo legge
  il difensore fisico prima della pubblicazione generale.
  Il publisher è comune ai casi con difensore e con bypass.
  Il catalogo resta a 68 simboli.
  [Offset ed evidenze](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.521 — Bersaglio dell'attacco in Lua

- Integrato `EVENT.ATTACK_TARGETED` sul publisher originale
  `0x34870`, con controllo della copia fisica del difensore.
- PASS `test_native_attack_g1_producer_mips.py`,
  `test_multi_effect_runtime.py`, regressione scoped e
  `make all` con i cinque HERO. PPSSPP escluso.
  [Contratto ed evidenze](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.522 — Attacco diretto in Lua

- Integrato `EVENT.DIRECT_ATTACK_DECLARED` sulla forma con
  bypass 1 e sentinel 5 verificata dal consumer di CMD 0x1A.
  Il wrapper conserva la dichiarazione generale.
- Riproduzione MIPS con `test_native_attack_g1_producer_mips.py`,
  test del bundle, regressione scoped e `make all`.
  [Contratto ed evidenze](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.523 — Normalizzazione del percorso senza difensore

- PASS 12 replay fra selezione, consumer e dichiarazione.
  La selezione inoltra anche un bypass non unitario al
  CMD 0x1A, che produce lo stato osservato dal trigger
  `DIRECT_ATTACK_DECLARED`. Catalogo Lua a 70 simboli.
  [Offset e limiti del replay](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.524 — Writer alternativi delle coordinate d'attacco

- PASS sei replay di salvataggio, sostituzione temporanea
  e ripristino delle coordinate. PASS dodici replay di
  ammissione della scelta precedente al ritorno allo stadio 5.
  [Offset e limiti del replay](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.525 — Nuova dichiarazione d'attacco in Lua

- Integrato `EVENT.ATTACK_REDECLARED` sul publisher originale
  quando la scelta viene riaperta e il motore ripubblica 0x12.
- Riproduzione MIPS, test C/Lua del bundle, regressione scoped
  e `make all`. PPSSPP escluso.
  [Contratto ed evidenze](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.526 — Draw Phase saltata in Lua

- Integrato `EVENT.DRAW_PHASE_SKIPPED` sul ramo di uscita
  dello scheduler Draw che salta la richiesta di pesca.
- Riproduzione MIPS con `test_native_phase_position_dynamic_codes_mips.py`,
  test del bundle, regressione scoped e `make all`.
  [Contratto ed evidenze](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.527 — Standby Phase saltata in Lua

- Integrato `EVENT.STANDBY_PHASE_SKIPPED` sulla transizione
  0→200 del callback nativo. Il wrapper usa una voce
  della tabella scheduler verificata indipendentemente.
- Riproduzione MIPS con `test_native_phase_position_dynamic_codes_mips.py`,
  test del bundle, regressione scoped e `make all`.
  [Contratto ed evidenze](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.528 — Main Phase 1 saltata in Lua

- Integrato `EVENT.MAIN_PHASE_1_SKIPPED` alla conclusione
  anticipata del callback di Main Phase 1.
- Riproduzione MIPS con `test_native_phase_position_dynamic_codes_mips.py`,
  test del bundle, regressione scoped e `make all`.
  [Contratto ed evidenze](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.529 — End Phase saltata in Lua

- Integrato `EVENT.END_PHASE_SKIPPED` all'uscita del tick
  che omette l'ingresso nella End Phase.
- Riproduzione MIPS con `test_native_phase_position_dynamic_codes_mips.py`,
  test del bundle, regressione scoped e `make all`.
  [Contratto ed evidenze](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.530 — Applicazione del salto di turno in Lua

- Integrato `EVENT.TURN_SKIP_APPLIED` quando il consumer
  di CMD 0x22 imposta il bit 24 del giocatore.
- Riproduzione MIPS con `test_native_phase_position_dynamic_codes_mips.py`,
  test del bundle, regressione scoped e `make all`.
  [Contratto ed evidenze](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.531 — Fine della regola di salto turno in Lua

- Integrato `EVENT.TURN_SKIP_CLEARED` dopo la pulizia
  nativa del lato uscente, prima del cambio di turno.
- Riproduzione MIPS con `test_native_control_transfer_mips.py`,
  test del bundle, regressione scoped e `make all`.
  [Contratto ed evidenze](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.532 — Chiusura della Standby Phase in Lua

- Integrato `EVENT.STANDBY_PHASE_ENDED` al ritorno
  positivo del callback che fa avanzare lo scheduler.
- Riproduzione MIPS con `test_native_phase_position_dynamic_codes_mips.py`,
  test del bundle, regressione scoped e `make all`.
  [Contratto ed evidenze](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.533 — Chiusura della Draw Phase in Lua

- Integrato `EVENT.DRAW_PHASE_ENDED` al ritorno positivo
  dopo l'eventuale ripetizione del publisher nativo.
- Riproduzione MIPS con `test_native_phase_position_dynamic_codes_mips.py`,
  test del bundle, regressione scoped e `make all`. PPSSPP escluso.
  [Contratto ed evidenze](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.534 — Chiusura della End Phase in Lua

- Integrato `EVENT.END_PHASE_ENDED` dopo i cleanup
  della fase, al confine con lo scheduler di fine turno.
- Riproduzione MIPS con `test_native_phase_position_dynamic_codes_mips.py`,
  test del bundle, regressione scoped e `make all`. PPSSPP escluso.
  [Contratto ed evidenze](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.535 — Fine della sequenza Main/Battle in Lua

- Integrato `EVENT.MAIN_SEQUENCE_ENDED` al ritorno
  positivo dello stadio 30, con lato e Main Phase finale.
- PASS `test_native_phase_position_dynamic_codes_mips.py`,
  test del bundle, regressione scoped e `make all` con i
  cinque HERO. PPSSPP escluso.
  [Contratto ed evidenze](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.536 — Audit delle rilocazioni dei trigger di fase

- Verificate sul PRX EU quattro rilocazioni di puntatore
  e cinque rilocazioni JAL con i rispettivi delay slot.
- Rafforzato il controllo del segmento nell'installer
  per coprire lo stato letto dagli hook. Riproduzione con
  il test scoped e il test del bundle.
  [Contratto ed evidenze](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.537 — Protezione di battaglia applicata in Lua

- Integrato `EVENT.BATTLE_PROTECTION_APPLIED` sul
  commit del flag usato dal resolver nativo di Waboku.
- Riproduzione MIPS con `test_native_phase_position_dynamic_codes_mips.py`,
  test del bundle, regressione scoped e `make all`. PPSSPP escluso.
  [Contratto ed evidenze](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.538 — Prevenzione Waboku nel calcolatore

- PASS 20 replay MIPS dei due store di azzeramento e
  confronto con il record 6149. Il producer originale
  salta il danno nullo. Catalogo Lua a 82 simboli.
  [Offset e limiti del replay](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.539 — Chiamanti del calcolatore di battaglia

- PASS sei replay MIPS che distinguono lo stadio 4
  dai due comandi che richiamano il calcolatore con
  argomenti diversi. Catalogo Lua a 82 simboli.
  [Offset e limiti del replay](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.540 — Consegna del danno di battaglia al producer LP

- Otto replay MIPS verificano i due record di danno.
  La notifica `0x0E` esclude gli importi nulli, mentre
  il producer LP riceve entrambi i record. Resta da
  verificare la transizione tra gli stadi con calcolo
  e modificatori nel percorso integrato.
  [Offset e limiti del replay](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.541 — Continuità del replay del danno

- Sedici replay attraversano gli stadi 0–2 senza
  forzare lo stadio 2. Il gate `0x10C5B4` può
  sopprimere la notifica senza sopprimere la consegna
  al producer LP. Catalogo Lua a 82 simboli.
  [Offset e limiti del replay](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.542 — Rami 4780 e 5067 del danno di battaglia

- Dodici replay MIPS verificano le richieste native
  prima del producer LP e distinguono il campo che
  controlla il ramo 5067 dall'importo LP separato.
  Suite MIPS e `make all` superati.
  [Offset e limiti del replay](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.543 — Guerriero Razzo attraverso la coda G1

- Quattro replay verificano ammissione, promozione e
  risoluzione per entrambi i lati. Un cambio di seriale
  a parità di slot impedisce la chiamata finale.
  [Offset e limiti del replay](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.544 — Commit del record di Guerriero Razzo

- Il replay segue G1 fino al FIFO nativo e verifica
  il collegamento del record di classe 2 al bersaglio
  per entrambi i lati. I casi con seriale sostituito
  lasciano il FIFO vuoto. Catalogo Lua a 82 simboli.
  [Offset e limiti del replay](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.545 — Penalità ATK di Guerriero Razzo

- Il reader nativo sottrae 500 dall'accumulatore ATK
  dopo avere letto il record 5067 di classe 2 prodotto
  dal FIFO. Sei replay coprono entrambi i lati e i
  controlli di chiave e classe. Catalogo Lua a 82 simboli.
  [Offset e limiti del replay](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.546 — Rimozione della penalità dallo slot bersaglio

- Il replay del record 5067 ora prosegue fino al
  percorso nativo di pulizia per carta coperta.
  Lo slot adiacente conserva il record e lo slot
  bersaglio lo scollega e lo azzera. Catalogo Lua
  a 82 simboli.
  [Offset e limiti del replay](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.547 — Scadenza del record 5067

- Il record classe 2 viene rimosso al primo sweep
  `0xD9404` di CMD `0x03`, su entrambi i lati.
  Catalogo Lua a 82 simboli.
  [Offset e limiti del replay](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.548 — Inserimento ripetuto di record classe 2

- Due commit identici producono due nodi distinti
  per entrambi i lati. Il secondo inserimento
  conserva la testa della lista. Uno sweep rimuove
  entrambi i nodi. Catalogo Lua a 82 simboli.
  [Offset e limiti del replay](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.549 — ABI del commit record

- Verificate le rilocazioni delle JAL `0xCDC5C` e
  `0xD15CC`, i delay slot e la dipendenza da t0.
  Il replay cattura i due link distinti al commit.
  [Offset e limiti del replay](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.550 — Trigger Lua di applicazione della penalità ATK

- Integrato `EVENT.ROCKET_WARRIOR_PENALTY_APPLIED`
  sul commit nativo di classe 2. Il bersaglio è
  trasportato come istanza distinta dal titolare
  dell'effetto Lua. Catalogo a 83 simboli.
  [Contratto, offset e prove](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.551 — Controprove del trigger della penalità

- Test C/Lua con bersaglio sostituito durante
  il commit, indice fuori pool, ciclo e classe
  diversa. Suite MIPS e build superate.
  [Evidenza e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.552 — Commit della penalità Amazoness

- Sei replay attraversano il callback di 5646 e
  il FIFO originale. La selezione assente o
  respinta impedisce il record e il caso
  positivo condivide lo stesso consumer di 5067.
  [Offset e limiti del replay](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.553 — Trigger della penalità di Cerbottaniera Amazoness

- Integrato `EVENT.AMAZONESS_BLOWPIPER_PENALTY_APPLIED`
  sul commit condiviso con Guerriero Razzo. Il
  bundle controlla separatamente i due payload
  e la chiave estranea. Catalogo a 84 simboli.
  [Contratto, offset e prove](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.554 — Verifica della penalità Amazoness nel reader ATK

- Otto replay coprono anche il rifiuto
  dell'adapter `0xC14E4` dopo la selezione.
  Nei positivi il reader applica −500 ATK
  al record osservato dal trigger Lua.
  [Offset e limiti del replay](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.555 — Commit e lettura della penalità Exarion

- Sei replay verificano che Universo Exarion
  applica −400 ATK alla propria istanza attiva.
  Il record usa lo stesso consumer delle altre
  penalità e conserva la chiave 5452.
  [Offset e limiti del replay](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.556 — Trigger della penalità di Universo Exarion

- Integrato `EVENT.EXARION_UNIVERSE_PENALTY_APPLIED`
  sul commit nativo condiviso. Il test C/Lua
  verifica bersaglio e delta −400. Catalogo a
  85 simboli.
  [Contratto, offset e prove](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.557 — Record 5245 nel calcolo ATK

- Dodici replay distinguono due percorsi di
  battaglia. Entrambi creano un record di
  classe 3, letto come −200 ATK, dopo due
  controlli. Rimane da identificare il
  produttore a monte della chiave 5245.
  [Offset e limiti del replay](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.558 — Gate del dispatcher per il record 5245

- Venti replay partono prima dei confronti
  chiave. Il gate di dispatch disattivato o
  la chiave 5246 impediscono il commit.
  [Offset e limiti del replay](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.559 — Selezione della scheda fisica di battaglia

- I replay di 5245 ora usano i puntatori
  calcolati dal prologo originale e distinguono
  i due record contemporanei.
  [Offset e limiti del replay](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.560 — Trigger della penalità di battaglia classe 3

- Integrato `EVENT.BATTLE_ATK_PENALTY_APPLIED`
  per la chiave 5245 e il delta −200. Il bundle
  esclude la stessa chiave in classe 2.
  Catalogo a 86 simboli Lua.
  [Contratto, offset e prove](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.561 — Record di classe 1 di Insetto Regina

- Otto nuovi replay distinguono il commit di 4768
  dalla penalità 5245. Il reader dei record lascia
  invariati gli accumulatori per 4768.
  [Offset e limiti del replay](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.562 — Consumer del record di Insetto Regina

- La condizione originale a `0x72BB8` legge
  il record 4768 dal lato e dallo slot del
  contesto. I replay verificano anche i
  rifiuti e la scadenza.
  [Offset e limiti del replay](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.563 — Richiesta nativa del token di Insetto Regina

- Sei replay verificano il descrittore 5115,
  il lato e la provenienza 4768 nel resolver
  con entrambi i predicati superati.
  [Offset e limiti del replay](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.564 — Azione token di Insetto Regina

- Sei replay entrano nel costruttore originale.
  Il pacchetto conserva origine 4768 e modo 3.
  Senza slot disponibile la scheda non cambia.
  [Offset e limiti del replay](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.565 — Sottomissione del token nativo

- I replay entrano nella sottomissione e
  verificano il bit pendente e la provenienza
  del token. Il placement resta da seguire.
  [Offset e limiti del replay](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.566 — Comando di placement del token

- Il ramo della scheda pendente accoda CMD
  `0x48` e passa allo stadio 8. Quattro
  replay verificano i parametri del FIFO.
  [Offset e limiti del replay](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.567 — Scrittura fisica del token sul terreno

- Quattro replay drenano CMD `0x48` e
  verificano ID, seriale assegnato e notifica
  nativa. Catalogo Lua a 86 simboli.
  [Offset e limiti del replay](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.568 — Trigger Lua di placement del token

- Integrato `EVENT.TOKEN_PLACED` dopo la
  scrittura nativa. Il bundle verifica
  identità e fase. Catalogo a 87 simboli.
  [Contratto, offset e prove](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.569 — Controllo della categoria token

- Il commit riusa il predicato nativo di
  categoria. Il bundle verifica il rifiuto
  con placement e identità validi.
  [Contratto e prova](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.570 — Evento Lua generico per le penalità ATK

- Integrato `EVENT.ATK_PENALTY_APPLIED` per
  quattro commit, con chiave e variazione ATK.
  Doppia iscrizione nello stesso file consegnata
  una volta, sovrapposizione fra file rifiutata.
  [Contratto e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.571 — Regressione Lua con sola sottoscrizione generica ATK

- Il bundle viene eseguito anche con il solo
  `EVENT.ATK_PENALTY_APPLIED` per tutta la famiglia.
  Lua controlla il tipo generico e la corrispondenza
  di ciascuna chiave con il proprio delta. La
  variante con doppia iscrizione verifica ancora
  la consegna singola.
- Riproduzione con `python3 tests/test_multi_effect_runtime.py`
  e `make all`. Evidenze native REA e contratto
  nella sezione 5G10.570 dell'audit.
  [Contratto](NATIVE_EVENT_REQUEST_AUDIT.md#5g10570--sottoscrizione-generica-alle-penalità-atk)

## 5G10.572 — Prosecuzione del token dopo il placement

- Il dispatcher originale accoda CMD `0x45`
  dopo aver trovato lo slot popolato e avanza
  allo stadio 9. Lo slot svuotato viene rifiutato.
  [Offset e limiti del replay](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.573 — Risultato Special dopo il placement token

- Il risultato codice 8 usa il seriale del
  terreno già osservato da `TOKEN_PLACED`.
  Quattro replay verificano anche l'attesa
  busy allo stadio 9.
  [Offset e limiti del replay](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.574 — Lacuna della notifica di uscita per i token

- Otto replay confermano che il ramo token salta
  il publisher usato da FIELD_DEPARTURE e passa
  comunque al mover. Il commit resta da seguire.
  [Offset e limiti del replay](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.575 — Producer di rimozione del token

- Quattro replay verificano il comando `0x31`
  con destinazione 16, coordinate e seriale.
  [Offset e limiti del replay](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.576 — Scomparsa del token nel FIFO

- Otto replay verificano rimozione dallo slot
  e Cimitero invariato con destinazioni 16 e 14.
  Il nuovo evento dovrà riconoscere entrambi
  i percorsi.
  [Offset e limiti del replay](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.577 — Trigger Lua di rimozione del token

- Integrato `EVENT.TOKEN_REMOVED` per i due
  percorsi verificati di CMD `0x31`.
  La richiesta G1 conserva l'identità fisica
  del token rimosso. Catalogo a 89 simboli.
  [Contratto, offset e prove](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.578 — Identità effettiva nella rimozione token

- Sedici replay verificano anche la sostituzione
  dopo l'accodamento. Il trigger Lua consegna il
  seriale del token rimosso dal consumer.
  [Contratto e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.579 — Copertura del percorso di bando per i token

- `TOKEN_REMOVED` copre anche la destinazione 15,
  confermata da otto replay aggiuntivi.
  [Contratto e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.580 — Ritorno di un token in mano o Deck

- Sedici nuovi replay verificano che entrambe
  le richieste passino alla destinazione 16 già
  coperta da `TOKEN_REMOVED`. Le zone restano invariate.
  [Offset e limiti del replay](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.581 — Destinazione conservata per i token

- Esteso `TOKEN_REMOVED` al percorso mano con
  destinazione 11. Il percorso Deck con flag 2
  conserva invece un descrittore nel Deck.
  [Contratto e riproduzione](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.582 — Copertura dell'arrivo del token nel Deck

- Il trasferimento conservato raggiunge il callsite
  di `ADDED_TO_DECK` e preserva il seriale effettivo.
  [Offset e limiti del replay](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.583 — Secondo producer attraverso il placement token

- Macchina Genera Gelatina raggiunge lo stesso
  placement di Insetto Regina, con ID e origine
  distinti. Sei nuovi replay.
  [Offset e limiti del replay](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.584 — Copertura del resolver condiviso di placement token

- Sette origini aggiunte, 54 replay complessivi
  nella matrice delle nove origini. Verificati
  i due valori di posizione e il seriale Special.
  [Offset e limiti del replay](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.585 — Due producer token con origine zero

- Otto replay verificano i costruttori alternativi
  per 5368 e 6165, con campo origine zero.
  [Offset e limiti del replay](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.586 — Placement dei token 5368 e 6165

- Quattro replay positivi verificano il
  punto di hook e il seriale nativo per i
  due producer con origine zero.
  [Offset e limiti del replay](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.587 — Tre consumer alternativi di trasferimento

- Verificati dispatcher, rimozione e placement
  per CMD 0x32, 0x46 e 0x5A sul PRX EU.
  [Offset e limiti della prova](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.588 — CMD 0x5A ricicla dal Cimitero

- Quattro replay distinguono Cimitero vuoto e
  trasferimento dell'ultima entry nel Deck.
  [Offset e limiti del replay](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.589 — Riciclo nel Deck Fusione

- Sei replay verificano i due Deck e la
  conservazione esatta del descrittore dopo CMD 0x5A.
  Entrambi i callsite hanno già un trigger Lua.
  [Offset e limiti del replay](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.590 — Confine di uscita dal Cimitero

- Il consumer 0x5A decrementa il conteggio
  prima del placement. Il descrittore originale
  è ancora presente nel buffer a quel confine.
  [Offset e limiti del replay](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.591 — Trigger Lua di uscita dal Cimitero

- Integrato `EVENT.GRAVEYARD_DEPARTURE` sul
  commit di CMD 0x5A, prima dell'arrivo nel Deck.
  Catalogo a 90 simboli Lua.
  [Contratto, offset e prove](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.592 — Consumer di uscita durante Special

- Il replay segue `0xCC730 → 0xE0650`
  con indice fisico dopo il riordino della
  zona. Isolato il confine per estendere
  l'evento di uscita dal Cimitero.
  [Offset e limiti del replay](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.593 — GRAVEYARD_DEPARTURE durante Special

- L'evento copre ora anche la rimozione durante
  un'Evocazione Speciale dal Cimitero. La cattura
  precede la compattazione e conserva il seriale.
  [Contratto, offset e prove](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.594 — DECK_DEPARTURE

- Aggiunto `EVENT.DECK_DEPARTURE` per il percorso Special.
  Lua riceve il giocatore da cui esce la carta. Il Deck rimane
  privato. Catalogo a 91 simboli.
- La scansione delle chiamate REA ha individuato altri dieci
  siti di rimozione da classificare.
  [Contratto, offset e prove](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.595 — Uscite nei trasferimenti nativi

- Estesi i due trigger di uscita ai percorsi di trasferimento in
  mano, mill e bando dal Cimitero. Verifiche MIPS, host C/Lua e
  build PSP passate. Registrati tutti i 12 siti diretti e associati
  i sette ancora da coprire ai rispettivi comandi.
  [Percorsi e verifiche](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.596 — HAND_DEPARTURE

- Aggiunto `EVENT.HAND_DEPARTURE` per CMD 0x4F e 0x50.
  Lua riceve il giocatore senza l'identità della carta.
  Replay MIPS, verifiche C/Lua e build passati.
  [Percorsi e verifiche](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.597 — Uscita dalla Mano sul remover condiviso

- Sostituiti i due hook per comando con il sito comune
  E0710. Aggiunta copertura per CMD 0x2D da Mano,
  preservati gli altri percorsi e l'identità privata.
  Build PSP, replay MIPS e regressioni C/Lua passati.
  [Percorsi e verifiche](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.598 — Uscita dal Deck sul remover condiviso

- Agganciato il ramo di trasferimento della zona 13.
  Estesa la copertura di DECK_DEPARTURE ai producer
  che usano il ramo comune, con riordino separato.
  Replay MIPS, test C/Lua e build passati.
  [Percorsi e verifiche](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.599 — DECK_DEPARTURE durante la pescata

- Il consumer 0x55 emette l'uscita a decremento confermato.
  Coperti anche gli esiti in cui l'append in Mano manca.
  Replay MIPS, test C/Lua e build passati.
  [Percorsi e verifiche](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.600 — Uscita dal Cimitero sul remover condiviso

- Quattro hook di comando confluiscono nel confine E06E0.
  Il wrapper conserva il seriale prima della compattazione
  e pubblica dopo decremento confermato. Replay MIPS, test
  C/Lua e build passati.
  [Percorsi e verifiche](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.601 — FUSION_DECK_DEPARTURE

- Aggiunto il trigger sul remover comune della zona 12.
  Lua riceve il lato senza l'identità della carta.
  Replay MIPS, test C/Lua e build passati.
  [Percorsi e verifiche](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.602 — BANISHED_DEPARTURE

- Aggiunta l'uscita dalla zona bandita sul remover condiviso.
  Il trigger espone il lato dopo il decremento effettivo.
  Replay MIPS, test C/Lua e build passati.
  [Percorsi e verifiche](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.603 — Visibilità dell'uscita dalla zona bandita

- Il trigger legge la visibilità sull'indice risolto prima
  della compattazione. Lua riceve il riferimento fisico
  per le carte pubbliche e solo il lato per quelle private.
  [Percorsi e verifiche](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.604 — Commit di bando dalla Mano

- Il replay del consumer 0x33 verifica ora anche la
  rimozione dalla Mano e la conservazione del seriale.
  Coperti entrambi i lati e l'attesa UI.
  [Percorsi e verifiche](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.605 — Commit CMD 0x46 dalla Mano

- Il replay verifica quattro trasferimenti dalla Mano al
  Cimitero o alla zona bandita. Il consumer usa il ramo
  già agganciato da HAND_DEPARTURE dopo l'attesa UI.
  [Percorsi e verifiche](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.606 — Commit CMD 0x3F dalla Mano

- Quattro replay verificano l'ultimo consumer del producer
  di scarto censito, con entrambe le posizioni in Mano,
  i due lati e attesa UI. Il ramo comune consegna
  HAND_DEPARTURE.
  [Percorsi e verifiche](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.607 — Zona sorgente negli eventi Lua

- I cinque eventi di uscita fuori campo espongono
  `event.source_zone`. Documentato il contratto
  con lato e visibilità nell'API Lua.
  [Percorsi e verifiche](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.608 — Riservatezza di FIELD_DEPARTURE

- L'avversario riceve lato, destinazione richiesta e
  flag di distruzione per la partenza di carte coperte.
  L'identità rimane privata. Aggiunta regressione host.
  [Percorsi e verifiche](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.609 — Confine del commit sul terreno

- Individuato il punto in cui il remover azzera lo slot.
  Otto replay verificano slot Mostro e Magia/Trappola,
  con descrittore disponibile prima del commit.
  [Percorsi e verifiche](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.610 — FIELD_DEPARTURE_COMMITTED

- Il commit di uscita dal terreno ora ha un trigger Lua
  che verifica l'azzeramento effettivo dello slot.
  [Percorsi e verifiche](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.611 — Zona dello slot in FIELD_DEPARTURE_COMMITTED

- Il commit espone la zona sorgente Mostro o Magia/Trappola
  anche per una carta coperta. Aggiunti test di payload e Lua.
  [Percorsi e verifiche](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.612 — Cambio di controllo e svuotamento dello slot

- Verificato che il CMD 0x3D colloca lo stesso mostro
  nel nuovo slot prima di azzerare il precedente e
  non raggiunge il remover di uscita dal terreno.
  [Percorsi e verifiche](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.613 — Conteggi Deck e Cimitero dopo lo scambio

- DECK_GRAVEYARD_EXCHANGED consegna a Lua i due conteggi
  del lato interessato, acquisiti al commit di CMD 0x5B.
  [Percorsi e verifiche](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.614 — Confine dell'esito del duello

- Otto replay verificano come il motore combina i due
  motivi di esaurimento Deck nel risultato aggregato.
  Censiti i cinque chiamanti del valutatore.
  [Percorsi e verifiche](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.615 — Continuazioni dopo il risultato del duello

- Sei replay verificano che tre chiamanti escono
  anticipatamente con esito positivo. Registrato il
  limite per un nuovo trigger G1 di esito.
  [Percorsi e verifiche](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.616 — DRAW_SHORTFALL

- Aggiunto il trigger sul passaggio 0→1 del flag di
  pescata non soddisfatta. Copre anche il Deck vuoto
  prima del primo trasferimento.
  [Percorsi e verifiche](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.617 — Residuo della pescata non soddisfatta

- DRAW_SHORTFALL consegna il numero esatto di carte
  mancanti dal contatore del consumer, verificato con
  Deck vuoto e pescata parziale.
  [Percorsi e verifiche](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.618 — Group1 al confine terminale

- Con due richieste native già promosse, il risultato per
  shortfall tiene il selettore fermo prima del prepare.
  Il controllo senza esito raggiunge il prepare.
  [Percorsi e verifiche](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.619 — Ammissione della richiesta di pescata

- Otto replay distinguono richiesta ammessa, saturazione
  parziale, FIFO pieno e stato di blocco. Il ritorno del
  producer non può sostituire il riscontro nel FIFO.
  [Percorsi e verifiche](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.620 — DRAW_REQUEST_ADMITTED

- Il producer Lua di richiesta ammessa verifica il delta
  del FIFO e il pacchetto scritto. Coperta l'ultima cella
  senza emettere per rifiuti a FIFO pieno.
  [Percorsi e verifiche](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.621 — Lotti di pescata ammessi

- DRAW_REQUEST_ADMITTED copre due producer di mano
  iniziale ed espone la quantità del pacchetto.
  [Percorsi e verifiche](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.622 — Lotti iniziali fissi da cinque

- Aggiunti a DRAW_REQUEST_ADMITTED i due producer da
  cinque carte. Sei replay verificano ordine, capacità
  parziale e blocco remoto.
  [Percorsi e verifiche](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.623 — FIFO di pescata e promozione Group1

- Quattro replay mostrano che la pompa può promuovere
  Group1 con il CMD 0x55 ancora nel FIFO quando il gate
  permette di avanzare. Il gate resta controllato.
  [Percorsi e verifiche](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.624 — Latch nativo e promozione Group1

- Il gate originale distingue FIFO popolato e latch
  di lavoro. Quattro replay verificano i due lati e
  i rami che consentono o sospendono la promozione.
  [Percorsi e verifiche](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.625 — Latch tra ammissione e dispatch

- Quattro replay verificano che il FIFO di pescata si
  popola a latch invariato e che il dispatcher lo attiva
  prima del consumer, sui due lati e anche a Deck vuoto.
  [Percorsi e verifiche](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.626 — Trasporto delle richieste di pescata in Group1

- Il replay verifica richieste, shortfall e doppioni sullo
  stesso titolare attraverso coda locale e differita, con
  lato e conteggio preservati.
  [Percorsi e verifiche](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.627 — DRAW_BATCH_COMPLETED

- Aggiunto il trigger per il termine del pacchetto
  di pescata. Il broker distingue il residuo consumato
  dallo shortfall e dal singolo arrivo in Mano.
  [Percorsi e verifiche](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.628 — Replay del termine del lotto

- Dieci casi esercitano il dispatcher originale al
  confine di DRAW_BATCH_COMPLETED, con shortfall,
  quantità zero e deviazione dalla Mano.
  [Percorsi e verifiche](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.629 — Commit della pescata deviata

- Quattro replay verificano il Deck sorgente e l'append
  originale nel Deck Fusione, anche su lati opposti.
  [Percorsi e verifiche](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.630 — Ordine di uscita e arrivo della pescata

- DECK_DEPARTURE si accoda al ritorno dal pop originale,
  prima della notifica di arrivo. Replay conferma lo stato
  tra rimozione e append.
  [Percorsi e verifiche](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.631 — DRAW_REDIRECTED_TO_FUSION_DECK

- Aggiunto il trigger per la deviazione confermata.
  Lua distingue il lato della pescata dal lato che
  riceve la carta nel Deck Fusione.
  [Percorsi e verifiche](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.632 — Commit nativo dei segnalini

- Ventotto replay verificano il contatore sul terreno,
  delta effettivo, clamp, due canali e attesa UI.
  [Percorsi e verifiche](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.633 — COUNTERS_CHANGED

- Il commit dei segnalini nei canali 0 e 1 espone il
  delta effettivo e la carta fisica scoperta.
  [Percorsi e verifiche](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.634 — Segnalini rappresentati come record

- Otto replay verificano allocazione e rimozione per
  canali superiori a 1. Il caso con record omonimo di
  altro tipo spiega perché serve il delta effettivo.
  [Percorsi e verifiche](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.635 — COUNTERS_CHANGED per i canali con record

- Il commit misura le variazioni di record tipo 3 e
  consegna il canale completo. Disponibili la direzione
  e il delta unitario. Resta il delta multiplo esatto.
  [Percorsi e verifiche](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.636 — Reset dei segnalini quando si copre un mostro

- Verificato il writer che azzera il contatore e toglie
  record tipo 3 fuori dal CMD 0x3C. Otto replay coprono
  slot occupato, slot vuoto e conservazione dell'adiacente.
  [Percorsi e verifiche](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.637 — COUNTERS_CLEARED_ON_SET

- Aggiunto il trigger sul reset effettivo del contatore
  diretto. Lua riceve lato, posizione e quantità, con
  l'identità della carta coperta che rimane privata.
  [Percorsi e verifiche](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.638 — Ordine di copertura e reset

- Otto replay passano dai consumer originali 0x34/0x35.
  Il reset segue la copertura e attende la UI.
  [Percorsi e verifiche](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.639 — Direzione di POSITION_CHANGED

- Il consumer a `0xD0E88` ora trasmette a Lua posizione precedente e
  destinazione verificate su `field+6` tramite il payload G1.
- Aggiornati wrapper, ammissione G1, snapshot Lua e fixture di scope.
  Il caso coperto sul lato avversario conserva la consegna del solo
  giocatore. La condizione di prova mantiene il confronto fra istanze
  fisiche con lo stesso ID.
- [Evidenza e contratto Lua](NATIVE_EVENT_REQUEST_AUDIT.md).
- PASS in sequenza: `python3 tests/test_native_position_event_mips.py`
  (128 notifiche, 16 commit/busy), `python3 tests/test_5g10_67_scoped.py
  --original originals/gmodule/libduel_eng.prx`, `python3
  tests/test_5g10_67_reject_observe.py`, `make stage-cards`, `make all`.
  La release contiene i cinque HERO. Log in
  `build/evidence/5g10_639/verification.log`. PPSSPP non eseguito.

## 5G10.640 — Scoperta del mostro dal CMD 0x34

- Estesa la sottoscrizione `MONSTER_REVEALED` al commit
  di CMD `0x34`, oltre alla via CMD `0x35`. Aggiornati
  wrapper e installazione opzionale in `src/tf1_normal_observe.c`.
- Verificati 128 casi del producer, 48 del consumer CMD
  `0x34` e 48 del producer della via CMD `0x35`, più
  regressione C/Lua scoped e input observe invalidi.
  Comandi e log in `build/evidence/5g10_640/`.
  [Offset e contratto](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS `make all`, PRX generato e cinque HERO in staging.
  PPSSPP non eseguito.

## 5G10.641 — Via CMD 0x35 per gli slot Magia/Trappola

- Verificati 64 casi del gate di notifica e 16 replay
  del pacchetto prodotto per slot 5. Il commit di
  faccia avviene anche negli slot 5–10, fuori dal
  callback che alimenta i trigger Lua dei Mostri.
  [Offset e limiti](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS `python3 tests/test_native_g1_cover_bonus_mips.py`,
  `python3 tests/test_native_reveal_event_mips.py` e
  `python3 tests/test_native_position_event_mips.py`.
  Modificati i replay host. Build PSP e PPSSPP non rieseguiti.

## 5G10.642 — SPELL_TRAP_FACE_CHANGED in Lua

- Integrato il commit di faccia CMD `0x35` per gli
  slot 5–10. Modificati wrapper e installazione,
  ammissione G1, snapshot e binding Lua, fixture
  multi-effetto e verifica JAL rilocata.
- [Offset, contratto e limiti](NATIVE_EVENT_REQUEST_AUDIT.md).
- Comandi eseguiti in sequenza: `python3 tests/test_native_g1_cover_bonus_mips.py`,
  `python3 tests/test_native_reveal_event_mips.py`,
  `python3 tests/test_multi_effect_runtime.py`,
  `python3 tests/test_5g10_67_scoped.py --original originals/gmodule/libduel_eng.prx`,
  `make all`. Log in `build/evidence/5g10_642/`.

## 5G10.643 — Controprova CMD 0x34 su Magie/Trappole

- Otto replay distinguono il rifiuto del producer dal
  comportamento del consumer alimentato artificialmente.
  Documentato il contratto di `SPELL_TRAP_FACE_CHANGED`
  e `POSITION_CHANGED` nell'API Lua.
- PASS replay MIPS di posizione, reveal e copertura.
  [Evidenza e dettagli](NATIVE_EVENT_REQUEST_AUDIT.md).
  Log in `build/evidence/5g10_643/verification.log`.
  Modificati test e documentazione. Build PSP e PPSSPP non rieseguiti.

## 5G10.644 — Rimozione di relazioni via CMD 0x37

- Trentadue replay verificano producer, selezione per
  sorgente, prima/tutte e unlink di record 10/11.
  [Offset, contratto e limiti](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS `python3 tests/test_native_cleanup_records_mips.py`
  con e senza `--native-unlink`. Aggiornati replay e
  documentazione. Build PSP e PPSSPP non rieseguiti.

## 5G10.645 — RELATION_REMOVED in Lua

- Il wrapper opzionale di CMD `0x37` misura la perdita
  di record 10/11. Il broker G1 consegna a Lua sorgente
  e bersaglio fisici scoperti. Aggiornati installazione,
  ammissione G1, snapshot, API e fixture.
- [Offset, contratto e limiti](NATIVE_EVENT_REQUEST_AUDIT.md).
- Comandi eseguiti: `python3 tests/test_native_cleanup_records_mips.py --native-unlink`,
  `python3 tests/test_multi_effect_runtime.py`,
  `python3 tests/test_5g10_67_scoped.py --original originals/gmodule/libduel_eng.prx`,
  `make all`. Risultati in `build/evidence/5g10_645/verification.log`.

## 5G10.646 — Rimozione del legame con sorgente assente

- I replay di `0xC164C` verificano che il comando
  rimuove lo stesso legame dopo uscita o sostituzione
  controllata della sorgente. Corretto il contratto
  Lua per esporre le coordinate sorgente senza
  attribuire il legame al nuovo occupante.
  [Evidenza e contratto](NATIVE_EVENT_REQUEST_AUDIT.md)
- Verifiche in `build/evidence/5g10_646/verification.log`:
  replay unlink, suite multi-effetto, suite scoped
  con PRX EU e `make all`. PPSSPP non eseguito.

## 5G10.647 — RELATION_REMOVED dalla pulizia a faccia coperta

- I replay della pulizia D9730 verificano 24 liste
  bersaglio. Esteso il trigger ai due caller della
  copertura. Il broker usa la diminuzione dei record,
  il seriale del bersaglio e la chiave sorgente.
  [Offset ed evidenze](NATIVE_EVENT_REQUEST_AUDIT.md)
- Sequenza di verifica: replay MIPS unlink e cover,
  suite multi-effetto, suite scoped con PRX EU e
  `make all`. Log in `build/evidence/5g10_647/verification.log`.

## 5G10.648 — Continuità dei legami al cambio di controllo

- Otto replay verificano che il CMD `0x3D` conserva la
  lista in entrata e riscrive la chiave dei legami in
  uscita. Verificata la distinzione tra cambio di
  controllo e rimozione effettiva.
  [Offset ed evidenze](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS `python3 tests/test_native_control_transfer_mips.py`.
  Log in `build/evidence/5g10_648/verification.log`.
  Aggiornati replay e documentazione. Build PSP e PPSSPP non rieseguiti.

## 5G10.649 — Scambio dei riferimenti di relazione

- Il CMD `0x3E` riscrive entrambe le chiavi tramite un
  valore temporaneo. Verificata la continuità in 50
  replay, attraverso le tre fasi originali.
  [Offset ed evidenze](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS `python3 tests/test_native_control_exchange_mips.py`,
  `python3 tests/test_native_control_transfer_mips.py` e
  `python3 tests/test_native_g1_bonus_unlink_mips.py`.
  Log in `build/evidence/5g10_649/verification.log`.
  Modificati replay e documentazione. Build PSP e PPSSPP non rieseguiti.

## 5G10.650 — Ordine rimozione/creazione nel retarget

- Otto replay verificano che il percorso nativo
  riusa CMD `0x37` e `0x42` e inoltra la classe
  precedente o il default 10.
  [Offset ed evidenze](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS `python3 tests/test_native_cleanup_records_mips.py --native-unlink`
  e `python3 tests/test_native_g1_bonus_consumer_mips.py`.
  Log in `build/evidence/5g10_650/`. Aggiornati test e
  documentazione. Build PSP e PPSSPP non rieseguiti.

## 5G10.651 — Commit effettivo per RELATION_ESTABLISHED

- Il wrapper di CMD `0x42` richiede un nuovo record
  della classe esatta con la chiave sorgente attesa.
  La fixture verifica i falsi positivi da comando
  concluso senza scrittura e da ripetizione.
  [Offset ed evidenze](NATIVE_EVENT_REQUEST_AUDIT.md)
- Sequenza: `test_native_g1_bonus_consumer_mips.py`,
  `test_5g10_67_scoped.py --original originals/gmodule/libduel_eng.prx`,
  `test_multi_effect_runtime.py` e `make all`. Log in
  `build/evidence/5g10_651/verification.log`.

## 5G10.652 — Classe del legame stabilito

- `RELATION_ESTABLISHED` espone `event.relation_class`
  per le due classi native verificate. Aggiornati
  tag G1, snapshot, API Lua e fixture di condizioni.
  [Offset ed evidenze](NATIVE_EVENT_REQUEST_AUDIT.md)
- Sequenza di verifica: replay MIPS del commit,
  suite scoped con PRX EU, suite multi-effetto e
  `make all`. Log in `build/evidence/5g10_652/verification.log`.

## 5G10.653 — Classi dei legami rimossi

- Il CMD `0x37` e la pulizia del mostro coperto
  consegnano `event.relation_classes` tramite una
  sola richiesta per osservatore e bersaglio.
  Aggiornati wrapper, decoder, snapshot, API e fixture.
  [Offset ed evidenze](NATIVE_EVENT_REQUEST_AUDIT.md)
- Log e sequenza delle verifiche in `build/evidence/5g10_653/`.
- PASS replay MIPS `test_native_cleanup_records_mips.py --native-unlink`
  e `test_native_g1_bonus_unlink_mips.py`, fixture
  `test_multi_effect_runtime.py`, suite scoped con PRX EU
  e `make all` con i cinque HERO. PPSSPP non eseguito.

## 5G10.654 — Rimozione dei legami in difesa scoperta

- Aggiunta la consegna Lua per il ramo del CMD `0x34`
  che rimuove legami entrando in difesa. Otto nuovi
  replay, verifica del payload misto 10/11 e
  regressione C/Lua per la ripetizione.
  [Offset ed evidenze](NATIVE_EVENT_REQUEST_AUDIT.md)
- Verifiche MIPS di posizione e cleanup, suite
  multi-effetto e scoped con PRX EU, `make all`.
  Log in `build/evidence/5g10_654/verification.log`.

## 5G10.655 — Confine del CMD 0x37 per classe esatta

- Otto replay del caller nativo e due chiamate dirette
  al producer verificano la rimozione di classe 2
  e l'esclusione dei legami 10/11 da questa via.
  [Offset ed evidenze](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS `python3 tests/test_native_cleanup_records_mips.py --native-unlink`.
  Log in `build/evidence/5g10_655/verification.log`.
  Aggiornati replay e documentazione. Build PSP e PPSSPP non rieseguiti.

## 5G10.656 — Creazione e commit dei record interni 5346

- Distinte le due classi per seriale e valore.
  Sei replay verificano callback, adattatore e commit
  nello slot interno 11. Individuato il gate G1
  che consulta entrambe le classi.
  [Offset ed evidenze](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS `python3 tests/test_native_g1_bonus_consumer_mips.py`
  e `python3 tests/test_native_cleanup_records_mips.py --native-unlink`.
  Aggiornati replay e documentazione. Build PSP e PPSSPP non rieseguiti.

## 5G10.657 — Gate G1 e resolver di Super Ringiovanimento

- Dieci replay del gate e sei del resolver collegano
  il record 5346 alle richieste di pescata differite.
  Verificati seriale, conteggio, blocchi e ripetizione.
  [Offset ed evidenze](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS `python3 tests/test_native_cleanup_records_mips.py --native-unlink`
  e `python3 tests/test_native_g1_bonus_consumer_mips.py`.
  Log in `build/evidence/5g10_657/`. Build PSP e PPSSPP non rieseguiti.

## 5G10.658 — Producer delle marche di Super Ringiovanimento

- Diciotto replay distinguono i tre callsite che
  accodano la classe 2 per 5346. Stabiliti
  i filtri immediati e i campi da risalire prima
  della notifica Lua per carta fisica.
  [Offset ed evidenze](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS `python3 tests/test_native_cleanup_records_mips.py --native-unlink`.
  Log in `build/evidence/5g10_658/verification.log`.
  Aggiornati replay e documentazione. Build PSP e PPSSPP non rieseguiti.

## 5G10.659 — Flag di rilascio e commit dal terreno

- Risalita la provenienza del flag `0x1000` dal
  wrapper di rilascio alla marca 5346. Otto
  replay distinguono CMD `0x46` da `0x40`
  fino al Cimitero.
  [Offset ed evidenze](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS `python3 tests/test_native_effect_destruction_notification_mips.py`.
  Log in `build/evidence/5g10_659/verification.log`.
  Aggiornati replay e documentazione. Build PSP e PPSSPP non rieseguiti.

## 5G10.660 — Controprova della provenienza CMD 0x46

- Quattro replay del producer dal buffer di battaglia
  riproducono gli stessi pacchetti del rilascio dal
  terreno. Accertata la necessità della provenienza
  del producer per il trigger Lua di Tributo.
  [Offset ed evidenze](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS `python3 tests/test_native_effect_destruction_notification_mips.py`.
  Log in `build/evidence/5g10_660/verification.log`.
  Aggiornati replay e documentazione. Build PSP e PPSSPP non rieseguiti.

## 5G10.661 — TRIBUTE_REQUEST_ADMITTED in Lua

- Integrato il ramo nativo di rilascio al punto
  di ammissione FIFO. Aggiornati installazione,
  decoder G1, snapshot, API e fixture.
  [Offset ed evidenze](NATIVE_EVENT_REQUEST_AUDIT.md)
- Sequenza: `test_native_effect_destruction_notification_mips.py`,
  `test_multi_effect_runtime.py`, suite scoped
  con PRX EU e `make all`. Log in
  `build/evidence/5g10_661/verification.log`.

## 5G10.662 — Ordine FIFO e commit del rilascio

- Quattro replay verificano che l'ordinale a
  `0xCE124` distingue pacchetti identici. Il
  secondo clear raggiunge il callsite con slot
  vuoto, mentre il Cimitero cresce una volta.
  [Offset ed evidenze](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS `python3 tests/test_native_effect_destruction_notification_mips.py`.
  Log in `build/evidence/5g10_662/verification.log`.
  Aggiornati replay e documentazione. Build PSP e PPSSPP non rieseguiti.

## 5G10.663 — Inseritore alternativo e promozione FIFO

- Censiti i tre store diretti della conta.
  Quattro replay verificano che l'inseritore
  alternativo partecipa alla FIFO senza passare
  dalla callback di inserimento dell'altra via.
  [Offset ed evidenze](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS `python3 tests/test_native_command_queue_lifecycle_mips.py`.
  Log in `build/evidence/5g10_663/verification.log`.
  Aggiornati replay e documentazione. Build PSP e PPSSPP non rieseguiti.

## 5G10.664 — TRIBUTE_COMMITTED in Lua

- Integrato il commit di partenza per rilasci
  tracciati nella FIFO locale. Hook opzionale
  di promozione, annotazione per cella, verifica
  identità e clear, ammissione G1, API e fixture.
  [Offset ed evidenze](NATIVE_EVENT_REQUEST_AUDIT.md)
- Verifiche MIPS del movimento e della FIFO,
  suite multi-effetto e scoped con PRX EU,
  `make all`. Log in `build/evidence/5g10_664/`.

## 5G10.665 — Confine specifico del commit di Tributo

- Spostata l'osservazione da clear generico alla
  rimozione chiamata direttamente dal CMD `0x46`.
  Verificati ABI, rilocazione e clear estraneo
  con annotazione di Tributo attiva.
  [Offset ed evidenze](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS replay MIPS movimento, suite multi-effetto,
  suite scoped con PRX EU e `make all`.
  Log in `build/evidence/5g10_665/`.

## 5G10.666 — Rilascio dalla Mano

- Quattro replay verificano la via distinta di
  rilascio dalla Mano, dalla notifica 0x1E fino
  al Cimitero. Individuato il producer
  `0xC3350` per estendere i trigger di Tributo.
  [Offset ed evidenze](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS `python3 tests/test_native_effect_destruction_notification_mips.py`.
  Log in `build/evidence/5g10_666/verification.log`.
  Aggiornati replay e documentazione. Build PSP e PPSSPP non rieseguiti.

## 5G10.667 — Tributo dalla Mano in Lua

- Estesi ammissione e commit alla via Mano verificata.
  Aggiornati matcher del seriale, hook opzionale,
  decoder, API Lua e fixture di privacy.
  [Offset ed evidenze](NATIVE_EVENT_REQUEST_AUDIT.md)
- Sequenza MIPS, suite multi-effetto, suite scoped
  con PRX EU e `make all` in `build/evidence/5g10_667/`.

## 5G10.668 — Destinazione richiesta del Tributo dalla Mano

- Sedici replay contrastano Cimitero, Deck e
  Deck Fusione con seriale conservato. I trigger
  espongono la destinazione del pacchetto
  dopo l'eventuale sostituzione del producer.
  [Offset ed evidenze](NATIVE_EVENT_REQUEST_AUDIT.md)
- Verifiche MIPS del movimento, suite multi-effetto,
  suite scoped con PRX EU e `make all` in
  `build/evidence/5g10_668/final.log`.

## 5G10.669 — Maschera dei Tributi di Evocazione Normale

- Dieci replay provano il passaggio dalla
  lista nativa di coordinate alla maschera
  richiesta sul caller di Evocazione Normale.
  [Offset ed evidenze](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS `python3 tests/test_native_summon_origin_callers_mips.py`.
  Aggiornati replay e documentazione. Build PSP e PPSSPP non rieseguiti.

## 5G10.670 — Provenienza Evocazione Normale per il Tributo

- Entrambi i trigger di Tributo espongono
  `event.tribute_origin` per i materiali richiesti
  dal caller di Evocazione Normale. Verifiche MIPS,
  multi-effetto, scoped con PRX EU e build in
  `build/evidence/5g10_670/final.log`.
  [Offset ed evidenze](NATIVE_EVENT_REQUEST_AUDIT.md)

## 5G10.671 — Materiali Rituale dalla Mano e dal terreno

- Dodici replay isolano i caller dei due percorsi
  di rilascio per Black Luster Ritual e le
  coordinate passate ai mover.
  [Offset ed evidenze](NATIVE_EVENT_REQUEST_AUDIT.md)
- PASS `python3 tests/test_native_summon_origin_callers_mips.py`.
  Aggiornati replay e documentazione. Build PSP e PPSSPP non rieseguiti.

## 5G10.672 — Provenienza Rituale esposta a Lua

- Integrati i due hook opzionali in `src/main.c` e
  `src/tf1_normal_observe.c`. Il payload attraversa
  `src/tf1_lua_native.c` e `src/tf1_lua_engine.c`.
  [Contratto Lua](../TF1_API.md) e [mappa binaria](NATIVE_EVENT_REQUEST_AUDIT.md).
- PASS `python3 tests/test_native_summon_origin_callers_mips.py`.
  Dodici replay dei rami Mano e terreno del resolver di Black Luster Ritual.
- PASS `python3 tests/test_multi_effect_runtime.py`. Ammissione e
  commit osservabili via Lua per entrambi i percorsi nella simulazione host.
- PASS `python3 tests/test_5g10_67_scoped.py --original originals/gmodule/libduel_eng.prx`
  con verifica dei JAL e dei delay slot. SHA-256 EU verificato.
- PASS `make all` con staging dei cinque HERO.
  Log in `build/evidence/5g10_672/final.log`. PPSSPP non eseguito.
- Restano da verificare altri resolver, il completamento dell'Evocazione
  Rituale e le famiglie di eventi ancora aperte.

## 5G10.673 — Caller diretti dei rilasci Rituale

- Censiti i tre JAL relocabili verso gli helper Mano e terreno
  già analizzati. Isolato il percorso parallelo
  `0x2B21C → 0x282FC → 0x28504/0x28530`.
  [Offset e limiti](NATIVE_EVENT_REQUEST_AUDIT.md).
- PASS `python3 tests/test_5g10_67_scoped.py --original originals/gmodule/libduel_eng.prx`.
  Il test ora verifica anche il censimento dei caller diretti.
  Log in `build/evidence/5g10_673/verification.log`.
  Build PSP e PPSSPP non rieseguiti. La milestone aggiunge evidenze e un test.

## 5G10.674 — Dispatcher e materiali di Valkyrion

- Identificato il ramo `0x138A → 0x2B21C → 0x282FC` di
  Valkyrion con REA/PSPDEV objdump e replay MIPS. Otto casi
  confermano i rilasci dalla Mano e dal terreno con confronto
  di tre selezioni del dispatcher.
  [Offset ed evidenze](NATIVE_EVENT_REQUEST_AUDIT.md).
- PASS `python3 tests/test_native_summon_origin_callers_mips.py`.
  Milestone di reverse engineering. Build PSP e PPSSPP non rieseguiti.

## 5G10.675 — Provenienza Valkyrion disponibile in Lua

- Integrati i callsite opzionali Mano e terreno in
  `src/tf1_normal_observe.c` e `src/main.c`. Proiezione Lua
  in `src/tf1_lua_native.c` e `src/tf1_lua_engine.c`.
  [Contratto](../TF1_API.md) e [mappa nativa](NATIVE_EVENT_REQUEST_AUDIT.md).
- PASS `python3 tests/test_native_summon_origin_callers_mips.py`,
  `python3 tests/test_multi_effect_runtime.py` e
  `python3 tests/test_5g10_67_scoped.py --original originals/gmodule/libduel_eng.prx`.
  Le prove coprono richiesta e commit dei materiali, con verifica
  delle relocazioni e dei delay slot dei due JAL.
- PASS `make all` con staging dei cinque HERO.
  Log in `build/evidence/5g10_675/final.log`. PPSSPP non eseguito.

## 5G10.676 — Dalla procedura materiali al costruttore di Evocazione

- Isolato il confine comune `0x2B50C/0x2B54C` e verificata
  la chiave fisica del soggetto evocato. Riprodotti anche attesa,
  annullamento e mancanza di slot.
  [Offset ed evidenze](NATIVE_EVENT_REQUEST_AUDIT.md).
- PASS `python3 tests/test_native_summon_origin_callers_mips.py`
  con 18 nuovi replay. Milestone statica. Build PSP e PPSSPP non rieseguiti.

## 5G10.677 — Separazione Normal e Special alla costruzione

- Verificata la continuità lato/slot/chiave/ID fino al record
  azione. `0x2161C` scrive modalità 1, `0x21BF0` scrive
  modalità 4. Dal dispatcher condiviso va ancora provata la
  selezione del ramo Special nell'azione naturale di Valkyrion.
  [Offset ed evidenze](NATIVE_EVENT_REQUEST_AUDIT.md).
- PASS `python3 tests/test_native_summon_origin_callers_mips.py`
  con 24 nuovi replay. Milestone statica. Build PSP e PPSSPP non rieseguiti.

## 5G10.678 — Origine del selettore Normal/Special

- Identificato il writer `0x26528` e riprodotto il percorso
  dall'inizializzatore al costruttore selezionato. La chiave
  fisica e il lato attraversano entrambi i percorsi.
  [Offset ed evidenze](NATIVE_EVENT_REQUEST_AUDIT.md).
- PASS `python3 tests/test_native_summon_origin_callers_mips.py`
  con otto nuovi replay. Milestone statica. Build PSP e PPSSPP non rieseguiti.

## 5G10.679 — Selezione Special di Valkyrion dallo scanner Mano

- Collegati il controllo specifico di Valkyrion e il
  comando tipo 2 all'inizializzatore Special.
  [Offset ed evidenze](NATIVE_EVENT_REQUEST_AUDIT.md).
- PASS `python3 tests/test_native_summon_origin_callers_mips.py`
  con otto nuovi replay di ammissione e identità.
  Milestone statica. Build PSP e PPSSPP non rieseguiti.

## 5G10.680 — Replay continuo fino alla Special pendente di Valkyrion

- Estesi quattro casi positivi dallo scanner della Mano
  ai due tick del pump, con chiavi dei materiali distinte
  dalla chiave del soggetto. Il costruttore e la pubblicazione
  pendente `0x213DC` sono eseguiti nel replay.
  [Offset ed evidenze](NATIVE_EVENT_REQUEST_AUDIT.md).
- PASS `python3 tests/test_native_summon_origin_callers_mips.py`.
  La selezione manuale dei materiali, i mover e lo slot
  sono controllati. Posa e G1 restano aperti.
  Milestone statica. Build PSP e PPSSPP non rieseguiti.

## 5G10.681 — Posa di Valkyrion con due copie dello stesso ID

- I quattro replay positivi ora arrivano al producer `0x2D`,
  al consumer nativo di posa e all'emissione di `0x45`.
  Il consumer seleziona la copia con la chiave del comando
  anche dopo il cambio di indice in Mano.
  [Offset ed evidenze](NATIVE_EVENT_REQUEST_AUDIT.md).
- PASS `python3 tests/test_native_summon_origin_callers_mips.py`.
  Milestone statica. Build PSP e PPSSPP non rieseguiti.

## 5G10.682 — Notifica Special nativa di Valkyrion

- Prolungati i quattro replay fino al consumo di `0x45`
  e alla notifica 8 via `0x211E8`. Verificati lato,
  slot e seriale esatto. Nel contesto testato non compare
  una richiesta G1 propria di Valkyrion in fase 9.
  [Offset ed evidenze](NATIVE_EVENT_REQUEST_AUDIT.md).
- PASS `python3 tests/test_native_summon_origin_callers_mips.py`.
  La proiezione della provenienza in Lua resta da integrare.
  Milestone statica. Build PSP e PPSSPP non rieseguiti.

## 5G10.683 — Provenienza Special di Valkyrion in Lua

- Integrato il tracciamento per azione in `src/tf1_normal_observe.c`
  con hook opzionale a `0x48320`. Il broker G1 e il runtime
  proiettano il metodo nel risultato per gli osservatori.
  [Contratto](../TF1_API.md) e [mappa nativa](NATIVE_EVENT_REQUEST_AUDIT.md).
- PASS replay MIPS delle Evocazioni, suite scoped sul PRX EU,
  suite multi-effetto e `make all` con staging dei cinque HERO.
  Comandi e output in `build/evidence/5g10_683/final.log`.
  La verifica del campo Lua è host-only. PPSSPP non eseguito.

## 5G10.684 — Risultato Special di Valkyrion con scope self

- Estesa la consegna G1 di Valkyrion al soggetto evocato.
  Verificati ammissione, identità Lua e assenza di una
  seconda consegna self alla ripubblicazione del risultato.
  [Contratto](../TF1_API.md) e [mappa nativa](NATIVE_EVENT_REQUEST_AUDIT.md).
- PASS replay MIPS delle Evocazioni, suite scoped sul PRX EU,
  suite multi-effetto e `make all` con staging dei cinque HERO.
  Log in `build/evidence/5g10_684/final.log`. PPSSPP non eseguito.

## 5G10.685 — Famiglia delle 27 Magie Rituali a resolver condiviso

- Verificato il registro delle 27 Magie che puntano
  a `0xAC4A8` e riprodotta la fase `0x63` fino alla
  Special pendente su cinque coppie Magia/ricetta.
  [Offset ed evidenze](NATIVE_EVENT_REQUEST_AUDIT.md).
- PASS `python3 tests/test_native_summon_origin.py`
  e `python3 tests/test_native_summon_origin_callers_mips.py`
  con 20 replay nuovi. Milestone statica. Build PSP e PPSSPP non rieseguiti.

## 5G10.686 — Risultato Special del resolver Rituale condiviso

- Estesi i 20 replay dalla ricetta al risultato nativo
  di modo 3, con posa della copia fisica corretta.
  Nei cinque risultati testati la fase 9 non produce
  una richiesta G1 propria del soggetto.
  [Offset ed evidenze](NATIVE_EVENT_REQUEST_AUDIT.md).
- PASS audit origine, replay caller e regressione
  Special/G1. Log in `build/evidence/5g10_686/verification.log`.
  La proiezione Lua della provenienza resta da integrare.
  Milestone statica. Build PSP e PPSSPP non rieseguiti.

## 5G10.687 — Metodo Rituale esposto agli osservatori Special

- Integrati i callsite opzionali del resolver e della
  pubblicazione pendente. `summon_method` e `summon_type`
  espongono il risultato marcato per gli observer.
  [Contratto](../TF1_API.md) e [mappa nativa](NATIVE_EVENT_REQUEST_AUDIT.md).
- PASS replay MIPS delle Evocazioni, suite scoped sul PRX EU,
  suite multi-effetto e `make all` con staging dei cinque HERO.
  Log in `build/evidence/5g10_687/final.log`. PPSSPP non eseguito.

## 5G10.688 — Provenienza Fusione di Polymerization in Lua

- Otto replay dal caller di Polymerization al risultato
  Special con trasferimento fisico dal Deck Fusione.
  Integrato il metodo `fusion` per gli observer di
  `EVENT.SPECIAL_SUMMON`.
  [Contratto](../TF1_API.md) e [mappa nativa](NATIVE_EVENT_REQUEST_AUDIT.md).
- PASS replay MIPS delle Evocazioni, suite scoped sul PRX EU,
  suite multi-effetto e `make all` con staging dei cinque HERO.
  Log in `build/evidence/5g10_688/final.log`. PPSSPP non eseguito.

## 5G10.689 — Metodi Lua revival e deck

- Integrati i callsite di Sepoltura Prematura e i due
  di Germe Gigante. Verificato `$t0` con REA, PSPDEV
  e oggetto del plugin.
  [Contratto](../TF1_API.md) e [mappa nativa](NATIVE_EVENT_REQUEST_AUDIT.md).
- PASS 16 nuovi replay fino alla notifica, suite scoped
  sul PRX EU, suite multi-effetto e `make all` con
  staging dei cinque HERO.
  Log in `build/evidence/5g10_689/final.log`. PPSSPP non eseguito.

## 5G10.690 — Distinzione revival e banished_return

- Corretto il callsite condiviso da nove Magie/Trappole.
  La zona nativa 14 produce `revival`, la zona 15
  di Discesa Miracolosa produce `banished_return`.
  [Contratto](../TF1_API.md) e [mappa nativa](NATIVE_EVENT_REQUEST_AUDIT.md).
- PASS audit origine, 12 nuovi replay, suite scoped sul PRX EU,
  suite multi-effetto e `make all` con staging dei cinque HERO.
  Log in `build/evidence/5g10_690/final.log`. PPSSPP non eseguito.

## 5G10.691 — Fusione Futura e copertura del resolver Fusione condiviso

- Estesa la provenienza `fusion` a `0xA2C9C` di
  Fusione Futura. Verificate anche le Magie che riusano
  il callsite già coperto di Polimerizzazione.
  [Contratto](../TF1_API.md) e [mappa nativa](NATIVE_EVENT_REQUEST_AUDIT.md).
- PASS audit origine, 32 replay Fusione in
  `build/evidence/5g10_691/replay.log`, suite scoped sul PRX EU,
  suite multi-effetto e `make all` con staging dei cinque HERO.
  Log della build in `build/evidence/5g10_691/final.log`.
  PPSSPP non eseguito.

## 5G10.692 — Fusione Miracolo e Sovraccarico sul risultato già esposto

- Provata la delega a `0xA10C4` e la copertura Lua
  tramite il callsite esistente. Chimeratech conserva
  la richiesta G1 originale in fase 9.
  [Contratto](../TF1_API.md) e [mappa nativa](NATIVE_EVENT_REQUEST_AUDIT.md).
- PASS audit origine, otto replay aggiuntivi e suite scoped
  sul PRX EU. Log in `build/evidence/5g10_692/final.log`.
  Aggiornati test e documentazione. Build PSP e PPSSPP non rieseguiti.

## 5G10.693 — Specchio del Drago verificato sul resolver condiviso

- Quattro replay fino alla notifica Special e quattro
  contrasti del controllo materiali. Il percorso usa
  il callsite già collegato a Lua.
  [Contratto](../TF1_API.md) e [mappa nativa](NATIVE_EVENT_REQUEST_AUDIT.md).
- PASS audit origine e suite MIPS dei caller.
  Log in `build/evidence/5g10_693/verification.log`.
  Aggiornati test e documentazione. Build PSP e PPSSPP non rieseguiti.

## 5G10.694 — Nuovo trigger Lua per la risoluzione di una Magia copiata

- Integrato `EVENT.COPIED_SPELL_RESOLUTION_ENDED` per
  Magia in Serie, con identità fisica del titolare e
  ID della Magia copiata nella richiesta G1.
  [Contratto](../TF1_API.md) e [mappa nativa](NATIVE_EVENT_REQUEST_AUDIT.md).
- PASS replay MIPS delle risoluzioni dirette, suite scoped
  sul PRX EU, suite multi-effetto e `make all` con staging
  dei cinque HERO. Log in `build/evidence/5g10_694/final.log`.
  La consegna Lua è verificata in host. PPSSPP non eseguito.

## 5G10.695 — Commit dei materiali Fusione

- Individuato il commit della lista di materiali
  collegata alla chiave fisica del risultato.
  [Offset ed evidenze](NATIVE_EVENT_REQUEST_AUDIT.md).
- PASS `python3 tests/test_native_fusion_material_record_mips.py`
  con 12 nuovi replay e suite MIPS dei caller Special.
  Log in `build/evidence/5g10_695/verification.log`.
  Milestone statica. Build PSP e PPSSPP non rieseguiti.

## 5G10.696 — Materiali Fusione registrati disponibili in Lua

- Integrato `EVENT.FUSION_MATERIALS_RECORDED` su CMD
  `0x4D` con lato e conteggio. Verificate le condizioni
  di pubblicazione e la stabilità del pacchetto.
  [Contratto](../TF1_API.md) e [mappa nativa](NATIVE_EVENT_REQUEST_AUDIT.md).
- PASS replay MIPS del consumer, suite scoped sul PRX EU,
  suite multi-effetto e `make all` con staging dei cinque HERO.
  Log in `build/evidence/5g10_696/final.log`. PPSSPP non eseguito.

## 5G10.697 — Defusione legge e rianima i materiali registrati

- Collegato il writer `0x4D` al lettore di Defusione
  e la rianimazione al metodo Lua `revival`.
  [Contratto](../TF1_API.md) e [mappa nativa](NATIVE_EVENT_REQUEST_AUDIT.md).
- PASS 16 contrasti del lettore, quattro replay di
  rianimazione, suite scoped sul PRX EU, suite
  multi-effetto e `make all` con staging dei cinque HERO.
  Log in `build/evidence/5g10_697/final.log`. PPSSPP non eseguito.

## 5G10.698 — Verifica consecutiva dei due materiali di Defusione

- Quattro replay di Avian e Burstinatrix dalla ricetta
  originale a due pose e notifiche, con compattazione
  del Cimitero e una seconda copia di Avian esclusa.
  [Offset ed evidenze](NATIVE_EVENT_REQUEST_AUDIT.md).
- PASS suite MIPS dei materiali e dei caller Special.
  Log in `build/evidence/5g10_698/verification.log`.
  Aggiornati test e documentazione. Build PSP e PPSSPP non rieseguiti.

## 5G10.699 — Pubblicazione terminale dell'esito duello

- Identificato il confine `0x483C4` e verificati
  i getter nativi di esito e motivo. La consegna
  Lua resta da integrare nel ciclo di vita.
  [Offset ed evidenze](NATIVE_EVENT_REQUEST_AUDIT.md).
- PASS sei nuovi replay e regressione della pompa
  G1 terminale. Log in `build/evidence/5g10_699/verification.log`.
  Milestone statica. Build PSP e PPSSPP non rieseguiti.

## 5G10.700 — Esito finale osservabile in Lua

- Aggiunto `on_duel_result(event)` al formato a tabella singola.
  Il worker consegna al massimo uno snapshot per generazione, con esito,
  lato di turno, vincitore e motivo. `on_duel_end` resta il callback
  di scaricamento. [Contratto](../TF1_API.md#esito-finale-del-duello).
- `src/tf1_lua_engine.c`, `include/tf1_lua_engine.h` e `src/main.c`
  implementano la lettura del segmento EU con controllo di ampiezza,
  stadio 3, latch e motivo nativo. Il percorso usa l'evidenza REA
  registrata in 5G10.699. [Offset e istruzioni](NATIVE_EVENT_REQUEST_AUDIT.md#5g10699--pubblicazione-dellesito-finale-del-duello).
- Ripristinata la compilazione del bridge host senza `TF1_LUA_NATIVE_V2`.
  La suite ora verifica che l'isolamento degli errori Lua venga
  azzerato all'inizio di ogni generazione, come già implementato.
- PASS `python3 tests/test_5f1_bridge.py`,
  `python3 tests/test_native_duel_result_publication_mips.py`,
  `python3 tests/test_5g10_67_scoped.py --original originals/gmodule/libduel_eng.prx`
  e `make all` con staging dei cinque HERO.
  Log in `build/evidence/5g10_700/verification.log`.
  PPSSPP non eseguito. Restano da verificare la consegna in gioco
  e l'esposizione nel formato a file multipli.

## 5G10.701 — Ciclo di vita per effetti Lua in file separati

- `src/tf1_lua_effect_bundle.inc` accetta file dedicati a
  `on_duel_start`, `on_duel_result` e `on_duel_end` insieme
  ai file con trigger nativi. Una carta con soli callback di
  ciclo di vita non produce un piano G1. Una carta mista mantiene
  una sola registrazione G1.
- `src/tf1_lua_engine.c` consegna una tabella distinta a ciascun
  file, in ordine di nome. Un errore disabilita il file coinvolto
  fino alla generazione successiva. Il mapping REA è quello della
  tranche 5G10.699, senza nuovi offset.
- PASS `python3 tests/test_multi_effect_runtime.py`, inclusi bundle
  misti e solo osservatori, consegna singola, isolamento e
  rifiuto di callback o trigger malformati. PASS
  `python3 tests/test_5f1_bridge.py`,
  `python3 tests/test_native_duel_result_publication_mips.py`,
  `python3 tests/test_multi_effect_staging.py` e `make all`
  con i cinque HERO. Log in `build/evidence/5g10_701/verification.log`.
  [Contratto multieffetto](MULTI_EFFECT_AUTHORING.md#duel-lifecycle-callbacks).
  PPSSPP non eseguito.

## 5G10.702 — Esiti dei comandi 0x05, 0x23 e del confronto LP

- Usato REA con PSPDEV objdump locale per verificare i consumer,
  l'esito relativo al turno e la provenienza del motivo per lato.
  Il nuovo replay parte dal dispatcher originale e raggiunge
  entrambi i getter terminali. Il confronto LP pubblica il motivo
  9 soltanto sul ramo autorizzato.
  [Mapping ed evidenze](NATIVE_EVENT_REQUEST_AUDIT.md#5g10702--comandi-terminali-0x05-e-0x23).
- PASS `python3 tests/test_native_duel_result_commands_mips.py`
  con 50 contrasti, `python3 tests/test_native_duel_result_publication_mips.py`
  e `python3 tests/test_5f1_bridge.py`. Verificati
  `make stage-cards` e `make -n all`.
  Log in `build/evidence/5g10_702/verification.log`.
  Il codice del plugin è invariato. Build PSP e PPSSPP non rieseguiti.
- Aperta la verifica delle chiamate indirette o intermodulo ai
  setter pubblici e dell'ordine di inizializzazione rispetto al
  caricamento Lua.

## 5G10.703 — Export e chiamanti dell'esito nei PRX EU

- REA locale e nuova verifica `tests/test_native_duel_result_linkage.py`
  risolvono sei NID, tre importatori e le rilocazioni delle chiamate
  dirette nei 22 PRX locali. Il manager raggiunge lo stesso publisher
  già coperto dal Lua e invia richieste CMD 0x23. Il tutorial consuma
  la coppia pubblica. Nessun chiamante diretto rilevato per i setter.
  [Mapping, caveat ed evidenze](NATIVE_EVENT_REQUEST_AUDIT.md#5g10703--collegamento-psp-dei-risultati-del-duello).
- PASS test di collegamento, 50 replay dei percorsi terminali e
  sei replay del publisher. Log in
  `build/evidence/5g10_703/verification.log`.
  Milestone statica. Build PSP e PPSSPP non rieseguiti.

## 5G10.704 — Copertura verificata del catalogo eventi Lua

- Il test multieffetto ora carica singolarmente tutti i 107 simboli
  del catalogo. Controlla valore Lua, unicità degli ID, maschera
  esatta e ammissione del piano nel broker G1 per un mostro
  vanilla compatibile. Le sottoscrizioni aggregate deliberate,
  come la penalità ATK generica, restano coperte dai propri test.
  [Catalogo aggiornato](EFFECT_SYSTEM_COVERAGE.md#events-exposed-to-lua).
- Ricalcolato il censimento statico EU di 146 callsite diretti.
  Fra quelli risolti, 11 header gruppo 1 e quattro gruppo 2 hanno
  codice nativo zero. Il codice non identifica una singola
  semantica. REA ricontrolla il callsite del helper relazioni
  `0xC2E20` con JAL `0x0C012790` e delay
  `0x3045FFFF`. Evidenza
  `ev_6c92f762b7d5e0038653949784c079c0dfe66ed36452fd8dab9c8862a29af100`.
  La prossima verifica nativa deve distinguere i produttori
  per contesto prima di assegnare nuovi trigger.
- PASS `python3 tests/test_multi_effect_runtime.py`,
  `python3 tests/test_native_duel_result_linkage.py`,
  `make -n all`, `make stage-cards` e `make all`.
  Log ed inventario in `build/evidence/5g10_704/`.
  PPSSPP non eseguito.

## 5G10.705 — Richieste G1 a codice zero nel frame di battaglia

- REA locale e replay MIPS distinguono `0x39504` dal
  ramo relazione `0x39644` e dalla scansione del terreno
  `0x397BC`. Verificati lato, slot, seriale, gate e
  payload, con controlli per carta inattiva, flag e
  maschera. Le righe native identificano Lama Ciclone
  e Arena delle Amazzoni. Verificata anche la risoluzione
  condizionale dell'Arena.
  [Offset ed evidenze](NATIVE_EVENT_REQUEST_AUDIT.md#5g10705--tre-richieste-g1-con-codice-zero-nel-frame-di-battaglia).
- PASS `python3 tests/test_native_event_zero_battle_mips.py`
  con 68 contrasti, regressioni dei trigger di battaglia,
  verifica linkage, `make -n all` e `make stage-cards`.
  Log in `build/evidence/5g10_705/verification.log`.
  Nessun nuovo simbolo Lua in questa tranche. Build PSP
  e PPSSPP non rieseguiti.

## 5G10.706 — Arena fino al commit LP e uscite dal cleanup di battaglia

- Verificati con REA il producer LP `0xBD2E8` e il dispatcher
  `0x3A760`. Il nuovo test percorre resolve, FIFO e commit
  dell'Arena per entrambi i lati e contrasti negativi.
  Il decremento rientra nell'evento Lua `LP_PAID` già presente.
- Aggiunti dieci replay del dispatcher di battaglia per il
  ramo finale, il secondo attacco della carta 5835 e il
  ritorno alla selezione. CMD `0x1E` è comune. Lo stadio
  scritto dopo il suo invio permette di distinguere le uscite.
  [Offset ed evidenze](NATIVE_EVENT_REQUEST_AUDIT.md#5g10706--commit-lp-dellarena-e-uscite-dallo-stadio-11).
- PASS `test_native_arena_lp_commit_mips.py` (16 casi),
  `test_native_event_zero_battle_mips.py` (78 casi),
  suite del commit danno/LP, `make -n all` e staging.
  Log in `build/evidence/5g10_706/verification.log`.
  Build PSP reale e PPSSPP non rieseguiti.

## 5G10.707 — BATTLE_CLEANUP_COMPLETED disponibile in Lua

- Integrato il wrapper opzionale di `0x10AB68 → 0x38D6C`
  con guardia sul puntatore rilocato. Il Lua riceve
  `event.player` ed `event.continuation` per selezione,
  attacco aggiuntivo o ingresso nella fine fase, tramite
  il broker G1 esistente. [Contratto](../TF1_API.md#uscita-dal-cleanup-di-battaglia).
- PASS `tests/test_multi_effect_runtime.py` con installazione
  positiva e negativa, tre transizioni, deduplicazione,
  ammissione/resolve simulati e 108 simboli del catalogo.
  PASS replay MIPS delle uscite, suite scoped e reject,
  `make all` e staging dei cinque HERO.
  Log in `build/evidence/5g10_707/`. PPSSPP non eseguito.

## 5G10.708 — G1 a codice zero nel percorso Normal

- Identificato con REA il producer `0x1E3CC` di
  Carte Preziose dall'Aldilà e dimostrato il gate
  del conteggio di cambi adiacenti. La richiesta
  conserva il seriale dell'osservatore, anche per
  due copie. Il callback richiede due pescate.
  [Mapping ed evidenze](NATIVE_EVENT_REQUEST_AUDIT.md#5g10708--codice-zero-per-carte-preziose-dallaldilà).
- PASS `python3 tests/test_native_event_zero_normal_mips.py`
  (54 contrasti), replay codice zero di battaglia,
  `make -n all` e staging. Log in
  `build/evidence/5g10_708/verification.log`.
  Build PSP reale e PPSSPP non rieseguiti.

## 5G10.709 — Conteggio nativo dell'Evocazione Normale con tributi

- REA e 44 replay aggiuntivi collegano gli operandi
  lato/slot a `action+9` e confermano il valore
  nei bit 18–19 del payload self per la carta 6611.
  Il collector per osservatori vede lo stesso buffer
  nel ramo scoperto. [Mapping ed evidenze](NATIVE_EVENT_REQUEST_AUDIT.md#5g10709--conteggio-dei-tributi-fino-alla-pubblicazione-normal).
- PASS `test_native_event_zero_normal_mips.py` (98 casi),
  regressioni di negazione evocazione e battaglia,
  `make -n all` e staging. Log in
  `build/evidence/5g10_709/verification.log`.
  La pubblicazione Lua del conteggio resta aperta.
  Build PSP reale e PPSSPP non rieseguiti.

## 5G10.710 — Conteggio dei tributi in EVENT.NORMAL_SUMMON

- `src/tf1_normal_observe.c` trasporta il conteggio nel payload
  per gli osservatori Normal dopo confronto con l'azione fisica.
  `src/tf1_lua_native.c` legge il campo self da payload nativo
  validato e quello other dal tag. `src/tf1_lua_engine.c`
  espone `event.tribute_count` quando disponibile.
  [Contratto](../TF1_API.md#conteggio-dei-tributi-in-unevocazione-normale).
- PASS replay MIPS (98 casi), suite scoped con conteggi 0–3,
  seriale self discordante, conteggio other fuori limite e
  identità conservata, suite multieffetto (108 simboli),
  reject observe e `make all` con i cinque HERO.
  Log in `build/evidence/5g10_710/verification.log`.
  [Offset ed evidenze](NATIVE_EVENT_REQUEST_AUDIT.md#5g10710--conteggio-tributi-nel-payload-lua-normal).
  PPSSPP non eseguito.

## 5G10.711 — Richieste G1 da record pendenti del terreno

- REA e 96 replay distinguono tre produttori a codice zero.
  Due copiano e azzerano una word per slot via CMD 0x3A.
  Il terzo verifica il bit 4 e richiede un clear separato.
  Verificati ordine dei lati, due copie, seriale fisico,
  predicati negativi e commit del record.
  [Mapping ed evidenze](NATIVE_EVENT_REQUEST_AUDIT.md#5g10711--richieste-a-codice-zero-da-record-pendenti-sul-terreno).
- PASS `test_native_event_zero_pending_field_mips.py`,
  regressioni codice zero Normal e battaglia,
  `make -n all` e staging. Log in
  `build/evidence/5g10_711/verification.log`.
  Build PSP reale e PPSSPP non rieseguiti.

## 5G10.712 — Dal ritorno in Mano alla richiesta di Criosfinge

- Verificato con REA il ramo che alimenta i due byte
  per lato, l'accumulo CMD 0x3A, il drain e la lettura
  G1 con controllo del seriale. Il record è specifico
  della reazione di Criosfinge. Per l'osservazione
  Lua generica resta da verificare un confine che
  funzioni in assenza della carta.
  [Mapping ed evidenze](NATIVE_EVENT_REQUEST_AUDIT.md#5g10712--provenienza-del-record-di-criosfinge).
- PASS `test_native_criosphinx_record_mips.py` (36 casi),
  regressioni record e Normal, `make -n all` e staging.
  Log in `build/evidence/5g10_712/verification.log`.
  Build PSP reale e PPSSPP non rieseguiti.

## 5G10.713 — Provenienza dal terreno in ADDED_TO_HAND

- Il consumer CMD `0x40` raggiunge il clear e l'append
  senza Criosfinge. Il wrapper `E089C` identifica la classe
  dello slot svuotato e pubblica `event.source_field_zone`
  solo dopo un append confermato. I test C/Lua verificano
  entrambe le classi, destinazione non coerente e privacy
  del soggetto per gli osservatori avversari.
  [Contratto](../TF1_API.md#provenienza-dal-terreno-in-added_to_hand).
- PASS `test_native_field_to_hand_commit_mips.py` (16 casi),
  regressione Criosfinge (36 casi), suite scoped, catalogo
  multieffetto e `make all` con i cinque HERO.
  Log in `build/evidence/5g10_713/verification.log`.
  La classificazione riguarda il percorso verificato di
  CMD 0x40 sullo stesso lato. PPSSPP non eseguito.

## 5G10.714 — Provenienza fuori campo in ADDED_TO_HAND

- REA e 16 nuovi replay verificano Deck Fusione, Deck,
  Cimitero e zona bandita come sorgenti di CMD 0x40
  sullo stesso lato. I test seguono due copie dello
  stesso ID e la rimozione prima dell'append.
  `event.source_zone` espone la zona del trasferimento
  verificato. L'identità rimane privata per l'avversario.
  [Contratto](../TF1_API.md#provenienza-dal-terreno-in-added_to_hand).
- PASS `test_native_field_to_hand_commit_mips.py` (32 casi),
  regressione Criosfinge (36 casi), suite scoped,
  multieffetto e `make all` con i cinque HERO.
  Log in `build/evidence/5g10_714/`.
  PPSSPP non eseguito.

## 5G10.715 — ADDED_TO_HAND fra i due lati

- Verificati con REA i due campi di lato di CMD 0x40.
  Il wrapper preserva classe o zona originale e permette
  a Lua di distinguere `event.source_player` da
  `event.player`. La verifica C/Lua include privacy
  verso il lato sorgente quando è diverso dal destinatario.
  [Mapping ed evidenze](NATIVE_EVENT_REQUEST_AUDIT.md#5g10715--lato-sorgente-distinto-dal-destinatario-in-added_to_hand).
- PASS `test_native_field_to_hand_commit_mips.py` (56 casi),
  regressione Criosfinge, suite scoped, multieffetto e `make all` con i cinque HERO.
  Log in `build/evidence/5g10_715/verification.log`.
  PPSSPP non eseguito.

## 5G10.716 — Estensione di ADDED_TO_HAND ai comandi 0x31 e 0x46

- REA e 16 nuovi replay verificano la FIFO, lo slot
  svuotato, l'append e le fasi 2/3 dei due consumer.
  Il wrapper Lua espone la provenienza del terreno
  quando il seriale coincide. Il test C/Lua verifica
  anche il ritorno senza metadati con seriale discordante.
  [Mapping ed evidenze](NATIVE_EVENT_REQUEST_AUDIT.md#5g10716--append-in-mano-dai-comandi-0x31-e-0x46).
- PASS `test_native_field_to_hand_commit_mips.py` (72 casi),
  regressioni distruzione e rilascio, suite scoped e
  `make all` con i cinque HERO. Log in
  `build/evidence/5g10_716/verification.log`.
  PPSSPP non eseguito.

## 5G10.717 — ADDED_TO_HAND da zone fuori campo per CMD 0x31 e 0x46

- REA distingue lookup per seriale e indice esplicito.
  I due comandi espongono a Lua la provenienza da Deck
  Fusione, Deck, Cimitero e zona bandita quando il
  seriale del comando coincide con l'append.
  [Mapping ed evidenze](NATIVE_EVENT_REQUEST_AUDIT.md#5g10717--sorgenti-fuori-campo-di-cmd-0x31-e-0x46).
- PASS `test_native_field_to_hand_commit_mips.py` (104 casi,
  32 nuovi), suite scoped, multieffetto e `make all`
  con i cinque HERO. Log in
  `build/evidence/5g10_717/verification.log`.
  La verifica dei due comandi riguarda lo stesso lato.
  PPSSPP non eseguito.

## 5G10.718 — Provenienza Lua dei trasferimenti CMD 0x41

- `ADDED_TO_HAND` copre anche CMD 0x41 a fase 1.
  La provenienza deriva dal pacchetto e dal seriale
  verificato sul descrittore immesso in Mano.
  Le quattro combinazioni dei lati sono coperte.
  REA distingue inoltre il percorso da buffer di
  battaglia di 0x32 e le scritture a terreno di
  0x4F/0x50.
  [Mapping ed evidenze](NATIVE_EVENT_REQUEST_AUDIT.md#5g10718--provenienza-dellappend-in-mano-da-cmd-0x41).
- PASS `test_native_field_to_hand_commit_mips.py` (128 casi,
  24 nuovi), suite scoped, multieffetto e `make all`
  con i cinque HERO. Log in
  `build/evidence/5g10_718/verification.log`.
  PPSSPP non eseguito.

## 5G10.719 — ADDED_TO_HAND dal buffer di battaglia

- Il broker in `src/tf1_normal_observe.c` riconosce
  l'append CMD 0x32 e trasporta la provenienza fino
  al bridge Lua. Il contratto aggiunge
  `event.from_battle_buffer` e `event.source_player`.
  [Mapping ed evidenze](NATIVE_EVENT_REQUEST_AUDIT.md#5g10719--append-in-mano-dal-buffer-di-battaglia).
- PASS `test_native_field_to_hand_commit_mips.py` (132 casi,
  4 nuovi), `test_native_battle_descriptor_transfer_mips.py`,
  suite scoped e `make all` con i cinque HERO. Log in
  `build/evidence/5g10_719/verification.log`.
  PPSSPP non eseguito.

## 5G10.720 — Replay del commit di SPELL_TRAP_SET

- `tests/test_native_battle_descriptor_transfer_mips.py`
  esegue il placement originale CMD 0x50. Verifica
  posa coperta, seriale e ID sui due lati, con due
  negativi per attesa UI.
  [Mapping ed evidenze](NATIVE_EVENT_REQUEST_AUDIT.md#5g10720--commit-cmd-0x50-di-spell_trap_set).
- Verifiche MIPS, suite C/Lua scoped e build
  in `build/evidence/5g10_720/verification.log`.
  PPSSPP non eseguito.

## 5G10.721 — Copertura binaria delle pose da trasferimento

- `test_native_field_to_hand_commit_mips.py` verifica
  quattro pose CMD 0x41 e `test_native_after_st_place_mips.py`
  verifica l'esclusione delle costruzioni e sostituzioni
  CMD 0x44.
  [Mapping ed evidenze](NATIVE_EVENT_REQUEST_AUDIT.md#5g10721--posa-cmd-0x41-e-controprova-cmd-0x44).
- Log MIPS, suite C/Lua scoped e build in
  `build/evidence/5g10_721/verification.log`.
  PPSSPP non eseguito.

## 5G10.722 — Baseline del censimento e provenienza della posa

- [Censimento](NATIVE_EVENT_CENSUS.md) riproducibile con
  207 siti diretti ai cinque ingressi selezionati.
  Uno completo, uno parziale, 204 da riconciliare,
  uno escluso. Denominatore globale ancora aperto.
- `SPELL_TRAP_SET` espone zona e lato sorgente per
  CMD 0x41 da Cimitero. Il tag richiede pacchetto attivo
  a fase 1, destinatario esatto e corrispondenza seriale.
  Il wrapper conserva la visibilità della carta per lato.
  Quattro replay verificano il pacchetto nel sito
  `0xE08E4`. Il test Lua verifica seriale discordante
  e visibilità per entrambi i lati.
- REA, piazzamento `ev_14c0e722e17208c63ff1011fe7c6f2dbb6d4aacdd0752d97016c7cc3981df8f1`.
- PASS replay MIPS, suite C/Lua scoped, `make all`
  con cinque HERO. Log in
  `build/evidence/5g10_722/verification.log`.
  PPSSPP non eseguito.

## 5G10.723 — Prima riconciliazione dei publisher

- [Matrice](NATIVE_EVENT_CENSUS.md) con 207 siti diretti.
  Totali: 22 completi, 13 parziali, 0 mancanti accertati,
  170 sconosciuti, 2 esclusi. Dei 43 siti del publisher,
  21 completi, 12 parziali, 9 sconosciuti, uno escluso
  perché è un relay. Simboli Lua: 33 parzialmente
  riconciliati su 108.
- REA conferma CMD 0x31 prima di 0xCAF04 e CMD 0x46
  prima di 0xCB3D8. Entrambi emettono 0x1B su rami
  condizionali. La copertura del commit condiviso e
  quella dei publisher di richiesta sono distinte.
- Verifiche in build/evidence/5g10_723/verification.log.
  PPSSPP non eseguito.

## 5G10.724 — Censimento raw 0x24 e altri publisher

- [Matrice aggiornata](NATIVE_EVENT_CENSUS.md). I 207 siti
  comprendono 25 completi, 14 parziali, 0 mancanti
  accertati, 166 sconosciuti e 2 esclusi. Dei 43
  publisher, 24 completi, 13 parziali, 5 sconosciuti,
  uno escluso. Simboli Lua: 35 parzialmente riconciliati
  su 108.
- REA separa i publisher raw 0x24 dal commit di shuffle.
  Verificati anche 0xBEF9C (mill) e 0x8392C (raw 0x08,
  mismatch della chiave). Classificati 0xC23A8 e 0xC3AF4
  dai rispettivi consumer già coperti.
- Replay delle notifiche esteso a 56 pubblicazioni e
  560 controlli di eleggibilità. Log e output REA in
  build/evidence/5g10_724/. PPSSPP escluso.

## 5G10.725 — Publisher Special nel resolver 4962

- [Censimento](NATIVE_EVENT_CENSUS.md). 207 siti:
  25 completi, 15 parziali, 0 mancanti accertati,
  165 sconosciuti e 2 esclusi. Dei 43 publisher,
  24 completi, 14 parziali, 4 sconosciuti e uno
  escluso. Simboli Lua: 35 parzialmente riconciliati
  su 108.
- REA lega 0x8392C al resolver 0x83430 registrato
  per 4962. Otto replay verificano chiave, lato,
  slot e ordine delle notifiche dopo il confronto
  0x838B8. Nessun nuovo hook.
- Corrette due righe traced_codes che serializzavano
  una tupla di classificazione anziché un valore raw.
- Log in build/evidence/5g10_725/verification.log.
  PPSSPP escluso.

## 5G10.726 — Matcher abbinato e funzione del raw 0x24

- [Censimento](NATIVE_EVENT_CENSUS.md): 210 siti,
  25 completi, 21 parziali, 0 mancanti accertati,
  162 sconosciuti, 2 esclusi. Publisher invariato
  a 24 completi, 14 parziali, 4 sconosciuti, uno
  escluso. Simboli Lua: 37 parziali, 71 sconosciuti.
- REA e replay provano che raw 0x24 può raggiungere
  il confine di inserimento del matcher con seconda
  sorgente, malgrado il filtro di menu. Il caso 6206
  gruppo 2 passa con lookup nullo. Il caso 5799
  gruppo 0 lo respinge. Nessun nuovo hook.
- Log in build/evidence/5g10_726/verification.log.
  PPSSPP escluso.

## 5G10.727 — Prima riconciliazione delle richieste dirette G1

- [Censimento](NATIVE_EVENT_CENSUS.md) con 210 siti,
  28 completi, 35 parziali, 0 mancanti accertati,
  145 sconosciuti e 2 esclusi. Riconciliati 17 dei
  148 siti verso 0x49E40. Simboli Lua: 40 parziali,
  68 sconosciuti.
- REA e 16 replay verificano i rami Flip 0x1EE20
  (ID 6326) e Standby 0x3F0A0 (ID 6782). Nel replay
  si controllano la query Flip e l'inserimento.
- Log in build/evidence/5g10_727/verification.log.
  PPSSPP escluso.

## 5G10.728 — Salti di coda e ingressi di inserimento

- [Censimento](NATIVE_EVENT_CENSUS.md) con 210 siti,
  28 completi, 45 parziali, 0 mancanti accertati,
  133 sconosciuti e 4 esclusi. I 10 siti diretti
  a 0x49BB0 sono 8 parziali e 2 relay esclusi.
  Simboli Lua: 42 parziali, 66 sconosciuti.
- REA, 48 replay dei due salti diretti e otto
  righe del registro verificano gli header e i
  rispettivi seriali. Corretta la lettura ABI
  di 0x49BB0 nel generatore della matrice.
- Log in build/evidence/5g10_728/verification.log.
  PPSSPP escluso.

## 5G10.729 — Prima famiglia mancante accertata nel censimento

- [Censimento](NATIVE_EVENT_CENSUS.md) con 210 siti,
  28 completi, 43 parziali, 2 mancanti, 133 sconosciuti
  e 4 esclusi. La riga eventi conta 108 simboli Lua
  più la richiesta di attivazione fuori campo mancante.
- REA collega i chiamanti per zone 12–14 alla
  tabella di 23 righe a 0x10012C e alle due
  tail call già censite. I replay verificano
  fattibilità, seriale selezionato e commit pendente.
- Log in build/evidence/5g10_729/verification.log.
  PPSSPP escluso.

## 5G10.730 — Evento Lua di richiesta fuori campo

- `EVENT.OFF_FIELD_EFFECT_REQUEST_ADMITTED` (0x6D)
  espone lato e zona di una richiesta nativa ammessa
  con identità corrispondente. Quattro hook opzionali
  misurano il nuovo record dopo il dispatcher.
- [Censimento](NATIVE_EVENT_CENSUS.md) con 214 siti,
  28 completi, 49 parziali, 0 mancanti accertati,
  133 sconosciuti e 4 esclusi. Dei 109 simboli Lua,
  43 sono riconciliati parzialmente e 66 restano
  da riconciliare.
- PASS replay del dispatcher, relocazioni dei quattro
  hook, C/Lua scoped e multieffetto. Il nuovo test host
  prova ammissione, rifiuto, seriale diverso e payload
  senza identità. Log in build/evidence/5g10_730/.
  PPSSPP escluso.

## 5G10.731 — Richieste di fine turno e danno

- [Censimento](NATIVE_EVENT_CENSUS.md) con 214 siti,
  28 completi, 63 parziali, 0 mancanti accertati,
  119 sconosciuti e 4 esclusi. Riconciliati 33
  dei 148 siti a 0x49E40. Dei 109 simboli Lua,
  43 restano parziali e 66 da riconciliare.
- REA e 22 nuovi replay distinguono tre richieste
  automatiche da Mano in End Phase dalla richiesta
  da record di battaglia 5393. Nessun nuovo hook.
- Log in build/evidence/5g10_731/verification.log.
  PPSSPP escluso.

## 5G10.732 — Prima passata sui rami G1 a codice zero

- [Censimento](NATIVE_EVENT_CENSUS.md) con 214 siti,
  28 completi, 74 parziali, 0 mancanti accertati,
  108 sconosciuti e 4 esclusi. Riconciliati 44
  dei 148 siti a 0x49E40. Dei 109 simboli Lua,
  43 restano parziali e 66 da riconciliare.
- Otto nuovi replay distinguono a 0x4DA10/0x4DB1C
  il destinatario della richiesta dal lookup
  usato per il seriale. I due rami restano in
  analisi prima di introdurre un evento.
- Log in build/evidence/5g10_732/verification.log.
  PPSSPP escluso.

## 5G10.733 — Ultimi siti con raw zero staticamente risolto

- [Censimento](NATIVE_EVENT_CENSUS.md) con 214 siti,
  28 completi, 78 parziali, 0 mancanti accertati,
  104 sconosciuti e 4 esclusi. Riconciliati 48
  dei 148 siti a 0x49E40. Dei 109 simboli Lua,
  44 sono parzialmente riconciliati e 65 da
  riconciliare.
- REA e 26 nuovi replay coprono i quattro rami
  con raw zero già decodificato. La richiesta
  0xC513C scatta alla soglia prevista di quattro
  anche con ritorno zero del costruttore CMD 0x3B
  nel replay. Il commit resta distinto.
- Log in build/evidence/5g10_733/verification.log.
  PPSSPP escluso.

## 5G10.734 — Censimento delle richieste di risultato di evocazione

- [Censimento](NATIVE_EVENT_CENSUS.md) con 214 siti,
  28 completi, 86 parziali, 0 mancanti accertati,
  96 sconosciuti e 4 esclusi. Riconciliati 56
  dei 148 siti a 0x49E40. Dei 109 simboli Lua,
  44 sono parzialmente riconciliati e 65 da
  riconciliare.
- REA distingue la richiesta self dalle scansioni
  specifiche di carte osservatrici. Venti replay
  verificano la chiave fisica delle copie con
  stesso ID e la separazione del payload del soggetto.
- Log in build/evidence/5g10_734/verification.log.
  PPSSPP escluso.

## 5G10.735 — Censimento delle richieste native di pescata e mill

- [Censimento](NATIVE_EVENT_CENSUS.md) con 214 siti,
  28 completi, 93 parziali, 0 mancanti accertati,
  89 sconosciuti e 4 esclusi. Riconciliati 63
  dei 148 siti a 0x49E40. Dei 109 simboli Lua,
  44 sono parzialmente riconciliati e 65 da
  riconciliare.
- REA e quattro replay verificano 0xBEB68,
  un ingresso automatico da Cimitero non coperto
  dal dispatcher 0x31D18. Le due copie mantengono
  seriali distinti. Nessun nuovo hook.
- Log in build/evidence/5g10_735/verification.log.
  PPSSPP escluso.

## 5G10.736 — Provenienza fisica delle richieste raw 0x16

- [Censimento](NATIVE_EVENT_CENSUS.md) con 214 siti,
  28 completi, 97 parziali, 0 mancanti accertati,
  85 sconosciuti e 4 esclusi. Riconciliati 67
  dei 148 siti a 0x49E40. Dei 109 simboli Lua,
  44 sono parzialmente riconciliati e 65 da
  riconciliare.
- Otto nuovi replay distinguono il seriale salvato
  in battaglia da quello riletto dal terreno.
  Il helper di gruppo 2 resta senza simbolo.
- Log in build/evidence/5g10_736/verification.log.
  PPSSPP escluso.

## 5G10.737 — Richieste G1 del notificatore di movimento

- [Censimento](NATIVE_EVENT_CENSUS.md) con 214 siti,
  28 completi, 109 parziali, 0 mancanti accertati,
  73 sconosciuti e 4 esclusi. Riconciliati 79
  dei 148 siti a 0x49E40. Dei 109 simboli Lua,
  44 sono parzialmente riconciliati e 65 da
  riconciliare.
- Sedici nuovi replay di 0xC6580 distinguono
  destinazione Deck e Deck Fusione. Confermati
  gli header raw 0x16/0x1B e la separazione da
  gruppo e seriale. Nessun nuovo hook.
- Log in build/evidence/5g10_737/verification.log.
  PPSSPP escluso.

## 5G10.738 — Relazioni e richieste di ritorno in Mano

- [Censimento](NATIVE_EVENT_CENSUS.md) con 214 siti,
  28 completi, 113 parziali, 0 mancanti accertati,
  69 sconosciuti e 4 esclusi. Riconciliati 83
  dei 148 siti a 0x49E40. Dei 109 simboli Lua,
  45 sono parzialmente riconciliati e 64 da
  riconciliare.
- Otto replay distinguono a 0xC3DF0 titolare e
  carta trasferita e verificano che la notifica
  raw 0x1A usa il payload anche senza richieste
  G1. Nessun nuovo hook.
- Log in build/evidence/5g10_738/verification.log.
  PPSSPP escluso.

## 5G10.739 — Scarto e movimento tra zone

- [Censimento](NATIVE_EVENT_CENSUS.md) con 214 siti,
  28 completi, 118 parziali, 0 mancanti accertati,
  64 sconosciuti e 4 esclusi. Le richieste G1
  contano 3 completi, 85 parziali e 60 sconosciuti
  su 148. Il catalogo Lua conta 46 simboli
  parzialmente riconciliati e 63 da riconciliare su 109.
- Cinque siti riclassificati nella matrice. A
  0xC3628 il chiamante fornisce raw 0x1D oppure
  0x1E. Il seriale selezionato e il payload
  rimangono argomenti distinti. I rami raw 0x1E del
  movimento tra zone richiedono la destinazione al
  commit per l'attribuzione Lua. Nessun nuovo hook.
- Hash EU verificato. PASS per i replay in
  `tests/test_native_g1_card_specific_sites_mips.py` e
  `tests/test_native_effect_destruction_notification_mips.py`,
  per `make stage-cards`, `make -n all` e `make all`.
  La release contiene i cinque HERO e le due
  carte Standby. Log REA e verifica in
  `build/evidence/5g10_739/`. PPSSPP escluso.
- Restano da verificare il ramo 0xC014C e gli altri
  consumatori del descrittore per delimitare le
  condizioni di ammissione.

## 5G10.740 — Gate della richiesta terminale di movimento

- REA e otto replay confermano che `0xC014C` è condizionato
  dai rami per carta e dalla destinazione Cimitero. La notifica
  raw 0x1E a `0xC0158` resta comune anche al bando.
  Riclassificato un produttore e aggiornati matrice e test.
- Su 214 siti diretti, 28 completi, 119 parziali, 0 mancanti
  accertati, 63 sconosciuti e 4 esclusi. Le richieste G1
  contano 3 completi, 86 parziali e 59 sconosciuti su 148.
  Catalogo Lua a 46 parziali e 63 da riconciliare su 109.
- Evidenza e comandi di verifica in
  `build/evidence/5g10_740/`. PPSSPP escluso.

## 5G10.741 — Origine dei quattro publisher raw 0x24

- Quattro produttori riconciliati parzialmente con i commit
  di bando e ritorno al Deck. Nessun sito del publisher
  rimane sconosciuto entro i 43 ingressi J/JAL. Il matcher
  generico raw 0x24 rimane aperto oltre il confine 0x49BB0.
- Su 214 siti diretti, 28 completi, 123 parziali, 0 mancanti
  accertati, 59 sconosciuti e 4 esclusi. Le richieste G1
  contano 3 completi, 86 parziali e 59 sconosciuti su 148.
  Catalogo Lua a 51 parziali e 58 da riconciliare su 109.
- Il test dei ritorni selezionati estende i controlli di
  destinazione alternativa e lookup fallito a ogni seriale.
  Inventari, replay, staging e build PASS. Comandi e prove
  REA in `build/evidence/5g10_741/`. PPSSPP escluso.

## 5G10.742 — Richieste specifiche di Draw Phase ed End Phase

- Riclassificati nove siti G1 già censiti. REA ricostruisce
  header, seriale e payload. Sei replay provano il gate zona
  Cimitero del sito 0x3CC64 per i due lati.
- Su 214 siti diretti, 28 completi, 132 parziali, 0 mancanti
  accertati, 50 sconosciuti e 4 esclusi. Le richieste G1
  contano 3 completi, 95 parziali e 50 sconosciuti su 148.
  Catalogo Lua a 51 parziali e 58 da riconciliare su 109.
- Evidenza e comandi di verifica in
  `build/evidence/5g10_742/`. PPSSPP escluso.

## 5G10.743 — Percorsi G1 di Standby Phase

- Riclassificati dieci produttori con REA. Otto replay
  verificano il payload delle richieste dalla Mano.
  Rimane da provare il callback a valle dei singoli rami.
- Su 214 siti diretti, 28 completi, 142 parziali, 0 mancanti
  accertati, 40 sconosciuti e 4 esclusi. Le richieste G1
  contano 3 completi, 105 parziali e 40 sconosciuti su 148.
  Catalogo Lua a 51 parziali e 58 da riconciliare su 109.
- Evidenza e comandi di verifica in
  `build/evidence/5g10_743/`. PPSSPP escluso.

## 5G10.744 — Richieste G1 in battaglia

- Dieci siti riclassificati, compresi tre già agganciati
  da BATTLE_REVEAL_REQUESTED. Due richieste raw 0x15
  alternative trasportano un payload distinto e restano
  da verificare prima di estendere l'adattatore.
- Su 214 siti diretti, 31 completi, 149 parziali, 0 mancanti
  accertati, 30 sconosciuti e 4 esclusi. Le richieste G1
  contano 6 completi, 112 parziali e 30 sconosciuti su 148.
  Catalogo Lua a 53 parziali e 56 da riconciliare su 109.
- Quattro replay aggiunti per il payload raw 0x15.
  Evidenza e comandi di verifica in
  `build/evidence/5g10_744/`. PPSSPP escluso.

## 5G10.745 — Record speculari dopo la distruzione in battaglia

- Otto produttori parzialmente riconciliati. Il sito
  0x37FEC distingue la carta distrutta dal titolare.
  Sette richieste raw zero hanno codice e payload
  documentati e restano da seguire fino ai resolver.
- Su 214 siti diretti, 31 completi, 157 parziali, 0 mancanti
  accertati, 22 sconosciuti e 4 esclusi. Le richieste G1
  contano 6 completi, 120 parziali e 22 sconosciuti su 148.
  Catalogo Lua a 53 parziali e 56 da riconciliare su 109.
- Quattro replay aggiunti per le coordinate dei combattenti.
  Evidenza e comandi di verifica in
  `build/evidence/5g10_745/`. PPSSPP escluso.

## 5G10.746 — Richieste di Evocazione, posizione e trasferimento

- Sette siti G1 parzialmente riconciliati. Otto replay
  verificano il gate 5189 e i due codici di uscita nel
  costruttore originale 0xC6B64.
- Su 214 siti diretti, 31 completi, 164 parziali, 0 mancanti
  accertati, 15 sconosciuti e 4 esclusi. Le richieste G1
  contano 6 completi, 127 parziali e 15 sconosciuti su 148.
  Catalogo Lua a 53 parziali e 56 da riconciliare su 109.
- Evidenza e verifica in `build/evidence/5g10_746/`.
  PPSSPP escluso.

## 5G10.747 — Riconciliazione delle richieste di fase

- Dieci siti G1 parzialmente riconciliati. Otto replay
  verificano la richiesta 5316 a raw zero durante Draw
  Phase. Il ramo Main può ritardare il publisher raw 4.
- Su 214 siti diretti, 31 completi, 174 parziali, 0 mancanti
  accertati, 5 sconosciuti e 4 esclusi. Le richieste G1
  contano 6 completi, 137 parziali e 5 sconosciuti su 148.
  Catalogo Lua a 53 parziali e 56 da riconciliare su 109.
- Evidenza e verifica in `build/evidence/5g10_747/`.
  PPSSPP escluso.

## 5G10.748 — Ultimi siti G1 sconosciuti della matrice diretta

- Cinque produttori passano a parziali. Quattro replay
  verificano la copia indicizzata di codice e payload
  dal buffer originale per il sito 0xBC708.
- Su 214 siti diretti, 31 completi, 179 parziali,
  0 mancanti accertati, 0 sconosciuti e 4 esclusi.
  Le richieste G1 contano 6 completi e 142 parziali
  su 148. Il catalogo Lua conta 53 parziali e 56 da
  riconciliare su 109.
- Evidenza e verifica in `build/evidence/5g10_748/`.
  Restano da censire i percorsi fuori dai sette ingressi
  e da seguire i resolver dei siti parziali. PPSSPP escluso.

## 5G10.749 — Confini nativi di trasferimento

- Aggiunti 23 siti diretti a rimozione, inserimento e
  pescata. Il test statico confronta la matrice con
  l'inventario indipendente delle JAL.
- Su 237 siti diretti, 31 completi, 202 parziali,
  0 mancanti accertati, 0 sconosciuti e 4 esclusi.
  Catalogo Lua a 56 parziali e 53 da riconciliare su 109.
- Inventari, replay e build in `build/evidence/5g10_749/`.
  PPSSPP escluso.

## 5G10.750 — Foglie native di inserimento e rimozione

- Censiti 20 siti ai commit finali. Sedici completi nel
  perimetro statico e host, tre parziali e uno escluso
  dalla semantica di trasferimento. Il test statico
  verifica le liste di chiamanti per tutti gli ingressi
  di trasferimento aggiunti dalla 5G10.749.
- Su 257 siti diretti, 47 completi, 205 parziali,
  0 mancanti accertati, 0 sconosciuti e 5 esclusi.
  Catalogo Lua a 58 parziali e 51 da riconciliare su 109.
- Evidenza e verifica in `build/evidence/5g10_750/`.
  PPSSPP escluso.

## 5G10.751 — Dispatch, pagamento e commit LP

- Censiti 24 siti, inclusi due tail jump. Quattro
  completi nel perimetro statico e host, 20 parziali.
  Aggiunte al replay Arena le firme dei due adattatori
  e dei due store dei punti vita.
- Su 281 siti diretti, 51 completi, 225 parziali,
  0 mancanti accertati, 0 sconosciuti e 5 esclusi.
  Catalogo Lua a 60 parziali e 49 da riconciliare su 109.
- Evidenza e verifica in `build/evidence/5g10_751/`.
  PPSSPP escluso.

## 5G10.752 — Conversione nativa del recupero in danno

- Aggiunti 45 siti di richiesta per danno da effetto
  e recupero. Dodici replay verificano la deviazione
  della cura e l'esclusione della notifica raw 0x11
  quando il controllo nativo 4694 è positivo.
- Su 326 siti diretti, 51 completi, 270 parziali,
  0 mancanti accertati, 0 sconosciuti e 5 esclusi.
  Catalogo Lua a 60 parziali e 49 da riconciliare su 109.
- Evidenza e verifica in `build/evidence/5g10_752/`.
  PPSSPP escluso.

## 5G10.753 — Callback indiretti di fase e battaglia

- Censite e verificate le 20 voci rilocate delle
  due tabelle invocate via JALR. Due complete, dieci
  parziali e otto da riconciliare semanticamente.
- Totale 346 siti, 53 completi, 280 parziali,
  0 mancanti accertati, 8 sconosciuti e 5 esclusi.
  Catalogo Lua a 71 parziali e 38 da riconciliare su 109.
- Evidenza e verifica in `build/evidence/5g10_753/`.
  PPSSPP escluso.

## 5G10.754 — Riconciliazione dei callback residui

- Otto voci ora parziali. Dodici replay aggiunti per
  la scansione 5113 e le richieste di rimozione delle
  relazioni a fine battaglia.
- Totale 346 siti, 53 completi, 288 parziali,
  0 mancanti accertati, 0 sconosciuti e 5 esclusi.
  Catalogo Lua a 75 parziali e 34 da riconciliare su 109.
- Evidenza e verifica in `build/evidence/5g10_754/`.
  PPSSPP escluso.

## 5G10.755 — Rimozione delle relazioni a fine battaglia

- Dodici siti aggiunti. Otto replay collegano la
  scansione alla rimozione effettiva dei record
  10/11 nel CMD 0x37. Il percorso usa l'hook
  RELATION_REMOVED esistente.
- Totale 358 siti, 54 completi, 299 parziali,
  0 mancanti accertati, 0 sconosciuti e 5 esclusi.
  Catalogo Lua a 75 parziali e 34 da riconciliare su 109.
- Evidenza e verifica in `build/evidence/5g10_755/`.
  PPSSPP escluso.

## 5G10.756 — Richieste e commit dei segnalini

- Censiti 36 siti. Otto replay aggiunti verificano
  il pacchetto del canale esplicito e il delta firmato.
  La magnitudine dei cambi multipli a record resta
  un limite del payload Lua.
- Totale 394 siti, 55 completi, 334 parziali,
  0 mancanti accertati, 0 sconosciuti e 5 esclusi.
  Catalogo Lua a 77 parziali e 32 da riconciliare su 109.
- Evidenza e verifica in `build/evidence/5g10_756/`.
  PPSSPP escluso.

## 5G10.757 — Delta Lua per variazioni multiple dei segnalini

- `COUNTERS_CHANGED` espone il delta delle variazioni
  multiple fino a 64 record nei canali 2–1023.
  I casi fuori intervallo usano il formato esistente.
- Test C/Lua con +2 e −2 nel canale 513 e tag invalidi.
  Totale 394 siti, 55 completi, 334 parziali, 0 mancanti
  accertati, 0 sconosciuti e 5 esclusi. Catalogo Lua
  a 77 parziali e 32 da riconciliare su 109.
- Evidenza e verifica in `build/evidence/5g10_757/`.
  PPSSPP escluso.

## 5G10.758 — Delta dei segnalini sul canale nativo 6800

- REA e replay del producer 0xF601C confermano delta
  +2 nel canale 6800. Il formato G1 ora porta +2 e
  −2 per qualsiasi canale a record, con verifica
  C/Lua del caso 6800.
- Totale invariato a 394 siti, 55 completi, 334
  parziali, 0 mancanti accertati, 0 sconosciuti
  e 5 esclusi. Catalogo Lua a 77 parziali e 32
  da riconciliare su 109.
- Evidenza e verifica in `build/evidence/5g10_758/`.
  PPSSPP escluso.

## 5G10.759 — Produttori e consumer della pescata

- Aggiunti 44 siti, inclusi cinque ingressi CMD 0x55
  selezionati nel FIFO condiviso. Sei replay verificano
  il costruttore di una richiesta da tre carte, con
  ammissione per pacchetto sui due lati.
- Totale 438 siti, 62 completi, 371 parziali, 0 mancanti
  accertati, 0 sconosciuti e 5 esclusi. Catalogo Lua
  a 79 parziali e 30 da riconciliare su 109.
- Evidenza e verifica in `build/evidence/5g10_759/`.
  PPSSPP escluso.

## 5G10.760 — Produttori di catena

- Aggiunti undici siti tra selezione, risoluzione,
  replay, ricezione e negazione. Cinque completi
  nel perimetro statico e host, sei parziali.
- Totale 449 siti, 67 completi, 377 parziali,
  0 mancanti accertati, 0 sconosciuti e 5 esclusi.
  Catalogo Lua a 82 parziali e 27 da riconciliare su 109.
- Evidenza e verifica in `build/evidence/5g10_760/`.
  PPSSPP escluso.

## 5G10.761 — Commit Token e materiali Fusione

- Aggiunti tre siti verificati per posa, rimozione
  e registrazione dei materiali. Le evidenze
  distinguono registrazione e risultato della Fusione.
- Totale 452 siti, 69 completi, 378 parziali,
  0 mancanti accertati, 0 sconosciuti e 5 esclusi.
  Catalogo Lua a 85 parziali e 24 da riconciliare su 109.
- Evidenza e verifica in `build/evidence/5g10_761/`.
  PPSSPP escluso.

## 5G10.762 — Conferma e attivazione di Magie e Trappole

- Tre precursori aggiunti e due simboli Lua collegati
  ai siti di commit del selettore già agganciati.
- Totale 455 siti, 69 completi, 381 parziali, 0
  mancanti accertati, 0 sconosciuti e 5 esclusi.
  Catalogo Lua a 87 parziali e 22 da riconciliare su 109.
- Evidenza e verifica in `build/evidence/5g10_762/`.
  PPSSPP escluso.

## 5G10.763 — Scambio, reveal e visibilità

- Cinque ingressi diretti aggiunti per eventi esistenti,
  tutti completi nel perimetro statico e host documentato.
- Totale 460 siti, 74 completi, 381 parziali, 0
  mancanti accertati, 0 sconosciuti e 5 esclusi.
  Catalogo Lua a 92 parziali e 17 da riconciliare su 109.
- Evidenza e verifica in `build/evidence/5g10_763/`.
  PPSSPP escluso.

## 5G10.764 — Commit di turno e ingresso fase

- Otto siti aggiunti, con sette nuovi collegamenti ai
  simboli Lua già presenti nel catalogo.
- Totale 468 siti, 82 completi, 381 parziali, 0
  mancanti accertati, 0 sconosciuti e 5 esclusi.
  Catalogo Lua a 99 parziali e 10 da riconciliare su 109.
- Evidenza e verifica in `build/evidence/5g10_764/`.
  PPSSPP escluso.

## 5G10.765 — Provenienza e commit dei Tributi

- Otto siti selezionati aggiunti per ammissione,
  promozione e provenienza. Il sito di rimozione già
  censito associa ora il commit del Tributo.
- Totale 476 siti, 84 completi, 387 parziali, 0
  mancanti accertati, 0 sconosciuti e 5 esclusi.
  Catalogo Lua a 101 parziali e 8 da riconciliare su 109.
- Evidenza e verifica in `build/evidence/5g10_765/`.
  PPSSPP escluso.

## 5G10.766 — Ultimi collegamenti del catalogo Lua corrente

- Cinque ingressi aggiunti e otto simboli di battaglia
  collegati alla matrice, incluso l'evento ATK generico.
- Totale 481 siti, 85 completi, 391 parziali, 0
  mancanti accertati, 0 sconosciuti e 5 esclusi.
  Tutti i 109 simboli del catalogo Lua sono ora
  collegati ad almeno un sito, con copertura parziale.
- Evidenza e verifica in `build/evidence/5g10_766/`.
  PPSSPP escluso.

## 5G10.767 — Denominatore del dispatcher comandi locale

- Il limite nativo `CMD < 0x68` delimita 104 slot.
  Lo slot zero condivide il reset fuori intervallo.
  Gli altri 103 slot portano a 103 JAL distinti.
- La matrice aggiunge 78 siti, con tre percorsi di
  trasferimento parzialmente coperti e 75 da classificare.
  Totale 559 siti, 85 completi, 394 parziali, 0 mancanti
  accertati, 75 sconosciuti e 5 esclusi. Restano 109
  simboli Lua collegati con copertura parziale.
- Evidenza REA, conteggi e comandi di verifica in
  `build/evidence/5g10_767/` e nel censimento.
  PPSSPP escluso.

## 5G10.768 — Classificazione dei consumer comandi

- Dodici siti riclassificati nella matrice. Undici parziali,
  di cui due raggiungono `on_duel_result`, e uno escluso
  perché il ramo locale osservato si limita alla presentazione.
- Totale 559 siti, 85 completi, 405 parziali, 0 mancanti
  accertati, 63 sconosciuti e 6 esclusi. Il catalogo
  corrente conta ancora 109 simboli con copertura parziale.
- Evidenza REA e regressioni in `build/evidence/5g10_768/`.
  PPSSPP escluso.

## 5G10.769 — Presentazione e statistiche di danno

- Otto consumer riclassificati come esclusi. CMD `02` azzera
  un accumulatore di danno e gli altri gestiscono UI o attese.
- CMD `2E` resta sconosciuto. REA mostra la scrittura del bit
  20 nel record giocatore, assente nel vicino CMD `2F`.
- Totale 559 siti, 85 completi, 405 parziali, 0 mancanti
  accertati, 55 sconosciuti e 14 esclusi. Catalogo Lua
  corrente di 109 simboli con copertura parziale.
- Evidenza e verifica in `build/evidence/5g10_769/`.
  PPSSPP escluso.

## 5G10.770 — Predicato 5127 e trasferimenti alternativi

- Il replay del consumer CMD `2E` prova il collegamento
  tra il bit del lato di turno e il predicato nativo 5127
  in 16 contrasti. La semantica del trigger resta aperta.
- Quattro consumer ora collegati ai commit esistenti di
  entrata e uscita dalla Mano e Set Magia/Trappola.
  Totale 559 siti, 85 completi, 409 parziali, 0 mancanti
  accertati, 51 sconosciuti e 14 esclusi. Catalogo Lua
  corrente di 109 simboli con copertura parziale.
- Evidenza e verifica in `build/evidence/5g10_770/`.
  PPSSPP escluso.

## 5G10.771 — Writer generico e comandi di servizio

- CMD `22` imposta o cancella il bit 20 per il lato del
  pacchetto. Quattro replay controllano entrambi i lati e
  il predicato 5127. Il reset naturale resta aperto.
- Esclusi quattro consumer di bookkeeping, ricerca
  ausiliaria e UI. Su 559 siti ci sono 85 completi,
  409 parziali, 0 mancanti accertati, 47 sconosciuti
  e 18 esclusi. Catalogo Lua a 109 simboli parziali.
- Evidenza e verifica in `build/evidence/5g10_771/`.
  PPSSPP escluso.

## 5G10.772 — Consumer di battaglia e movimento

- Separati due ingressi di calcolo preliminare e un
  comando di presentazione dal confine definitivo.
  Collegati tre consumer ai percorsi di selezione,
  movimento e placement Token già esposti.
- Totale 559 siti, 85 completi, 412 parziali, 0 mancanti
  accertati, 41 sconosciuti e 21 esclusi. Catalogo Lua
  corrente di 109 simboli con copertura parziale.
- REA, replay e regressioni in `build/evidence/5g10_772/`.
  PPSSPP escluso.

## 5G10.773 — Due eventi mancanti nei comandi LP e battaglia

- CMD `26` assegna direttamente i LP, CMD `27` azzera
  il record di danno pendente del destinatario. Producer
  e commit verificati con REA e replay MIPS. I due
  percorsi non hanno ancora una sottoscrizione Lua.
- Aggiunti dodici ingressi produttori. Totale 571 siti,
  85 completi, 412 parziali, 14 mancanti, 39 sconosciuti
  e 21 esclusi. Le 14 righe mancanti rappresentano due
  semantiche. Il catalogo esposto resta a 109 simboli.
- Evidenza e verifica in `build/evidence/5g10_773/`.
  PPSSPP escluso.

## 5G10.774 — Annullamento del danno pendente in Lua

- Nuovo `EVENT.BATTLE_DAMAGE_CANCELLED` via hook opzionale
  CMD `27` e broker esistente. Lua legge destinatario e
  importo annullato tra 1 e 65535, senza riferimento carta.
- Totale 571 siti, 85 completi, 414 parziali, 12 mancanti,
  39 sconosciuti e 21 esclusi. I 12 mancanti appartengono
  all'assegnazione assoluta dei LP. Catalogo Lua 110 simboli.
- Evidenza REA e regressioni in `build/evidence/5g10_774/`.
  PPSSPP escluso.

## 5G10.775 — Assegnazione assoluta dei LP in Lua

- Nuovo `EVENT.LP_ASSIGNED` con lato, valore precedente
  e valore assegnato. Il payload G1 porta un token
  immutabile per evitare troncamento e sovrascrittura.
- Tutti i 12 siti dell'assegnazione assoluta passano
  da mancanti a parziali. Su 571 siti risultano 85
  completi, 426 parziali, 0 mancanti accertati, 39
  sconosciuti e 21 esclusi. Catalogo Lua 111 simboli.
- Evidenza REA e regressioni in `build/evidence/5g10_775/`.
  PPSSPP escluso.

## 5G10.776 — Mescolamento dei mostri coperti

- CMD `49` riproduce una permutazione fisica degli slot
  selezionati. Identificati producer, copia dei descrittori
  e confine successivo alla rimappatura.
- Un evento mancante su tre siti. CMD `4C` collegato
  al rientro di battaglia e quattro comandi di
  presentazione esclusi. Totale 573 siti, 85 completi,
  427 parziali, 3 mancanti, 33 sconosciuti e 25 esclusi.
  Catalogo Lua corrente di 111 eventi.
- Evidenza REA e regressioni in `build/evidence/5g10_776/`.
  PPSSPP escluso.

## 5G10.777 — Mescolamento sul terreno in Lua

- Nuovo `EVENT.FIELD_MONSTERS_SHUFFLED` sul confine
  `0xCC164` dopo copie e rimappature. G1 consegna
  lato e maschera degli slot senza identità coperte.
- I tre siti mancanti diventano parziali e la notifica
  di commit entra come completo nel perimetro statico
  e host. Totale 574 siti, 86 completi, 430 parziali,
  0 mancanti accertati, 33 sconosciuti e 25 esclusi.
  Catalogo Lua a 112 simboli.
- Evidenza REA e regressioni in `build/evidence/5g10_777/`.
  PPSSPP escluso.

## 5G10.778 — Riordino del Cimitero e delle carte bandite

- CMD `28` e `29` possono portare in coda alla zona
  il descrittore fisico, con conteggio invariato.
  Dodici replay aggiunti per CMD `28`, incluso il
  controesempio notifica UI con chiave assente.
- Una semantica Lua mancante su otto siti. CMD `39`
  e `58` esclusi. Totale 580 siti, 86 completi,
  430 parziali, 8 mancanti, 29 sconosciuti e 27 esclusi.
  Il catalogo conserva 112 simboli.
- Evidenza REA e regressioni in `build/evidence/5g10_778/`.
  PPSSPP escluso.

## 5G10.779 — Riordino di zona in Lua

- Nuovo `EVENT.SOURCE_ZONE_REORDERED` per CMD `28/29`.
  Lua riceve lato, zona e indici zero-based dopo lo
  spostamento effettivo del descrittore.
- Otto siti passano a due completi e sei parziali.
  Totale 580 siti, 88 completi, 436 parziali, 0
  mancanti accertati, 29 sconosciuti e 27 esclusi.
  Catalogo Lua a 113 simboli.
- Evidenza REA e regressioni in `build/evidence/5g10_779/`.
  PPSSPP escluso.

## 5G10.780 — Inversione nativa dei Deck

- CMD `59` inverte entrambi i Deck e scrive il bit 2
  globale. La ripetizione con lo stesso bit inverte
  ancora gli array. Manca una semantica Lua su quattro siti.
- CMD `07` e `2C` riclassificati come presentazione.
  Totale 583 siti, 88 completi, 436 parziali, 4
  mancanti, 26 sconosciuti e 29 esclusi. Catalogo Lua 113.
- Evidenza REA e regressioni in `build/evidence/5g10_780/`.
  PPSSPP escluso.

## 5G10.781 — Inversione dei Deck in Lua

- Nuovo `EVENT.DECKS_REVERSED` via broker G1 dopo
  entrambe le inversioni. Espone conteggi e flag.
- Totale 583 siti, 89 completi, 439 parziali, 0
  mancanti accertati, 26 sconosciuti e 29 esclusi.
  Catalogo Lua a 114 simboli.
- Evidenza REA e regressioni in `build/evidence/5g10_781/`.
  PPSSPP escluso.

## 5G10.782 — Cambio di ID della stessa istanza

- CMD `44` può sostituire l'ID nel descrittore
  esistente e nella tabella per chiave, preservando
  seriale e coordinate. Otto replay nuovi con copie
  omonime, entrambi i lati e assegnazione invariata.
- Totale 584 siti, 89 completi, 440 parziali, 1
  mancante, 25 sconosciuti e 29 esclusi. Catalogo Lua 114.
- Evidenza REA e regressioni in `build/evidence/5g10_782/`.
  PPSSPP escluso.

## 5G10.783 — Producer di ricostruzione CMD 44

- Quattro replay collegano il producer dello scenario al
  ramo che ricostruisce il descrittore. Il producer azzera
  l'ID prima di accodare il valore salvato e viene escluso
  dalla semantica di cambio ID della stessa istanza.
- Totale 585 siti, 89 completi, 440 parziali, 1
  mancante, 25 sconosciuti e 30 esclusi. Catalogo Lua 114.
- Evidenza REA e regressioni in `build/evidence/5g10_783/`.
  PPSSPP escluso.

## 5G10.784 — Risultati nativi di moneta e dado

- Individuati i due frame RNG, i producer CMD `5C/5D`
  e i consumer di presentazione. Sedici replay controllano
  esiti singoli e multipli, seed, lato e attese.
- Due semantiche mancanti su sei siti. Totale 589 siti,
  89 completi, 440 parziali, 7 mancanti, 23 sconosciuti
  e 30 esclusi. Catalogo Lua 114.
- Evidenza REA e regressioni in `build/evidence/5g10_784/`.
  PPSSPP escluso.

## 5G10.785 — Risultati di moneta e dado in Lua

- Nuovi `EVENT.COINS_TOSSED` e `EVENT.DIE_ROLLED`
  con esiti nativi per entrambi i lati. Il lotto moneta
  conserva fino a 16 esiti in ordine.
- Totale 589 siti, 90 completi, 445 parziali, 1
  mancante, 23 sconosciuti e 30 esclusi. Catalogo Lua 116.
- Evidenza REA e regressioni in `build/evidence/5g10_785/`.
  PPSSPP escluso.

## 5G10.786 — Reveal individuale in Mano

- CMD `51` risolve una chiave in Mano, inoltra UI
  `11` e imposta il bit considerato dal cleanup di
  mescolamento. Sei replay distinguono due copie
  omonime dalla chiave assente.
- Una semantica mancante su tre siti aggiunta.
  Totale 591 siti, 90 completi, 445 parziali, 4
  mancanti, 22 sconosciuti e 30 esclusi. Catalogo Lua 116.
- Evidenza e regressioni in `build/evidence/5g10_786/`.
  PPSSPP escluso.

## 5G10.787–788 — Reveal in Mano e ricerca del producer CMD 44

- Lua supporta `EVENT.HAND_CARD_REVEAL_REQUESTED` (`0x75`),
  sul wire G1 `0x3F` con tag `0xD9000000 | lato`.
  L'hook opzionale a `0xD6D04` verifica il JAL e il delay slot,
  conserva la chiamata originale e pubblica dopo lookup riuscito.
  Lua riceve lato e zona Mano. Chiave, indice e ID restano privati.
- Aggiornati installer, broker, binding Lua, test host,
  suite sequenziale, catalogo e matrice rigenerabile.
  `python3 tests/test_multi_effect_runtime.py` verifica due
  osservatori, esclusione dei casi con lato/stadio/UI errati e
  compilazione esatta di tutti i 117 simboli.
  `python3 tests/test_native_hand_card_reveal_mips.py` passa
  sei contrasti sul PRX EU. `make all` produce il PRX e
  prepara la release con i cinque Eroi. Nessun test PPSSPP.
- Il censimento conta 591 siti, di cui 91 completi, 447 parziali,
  1 mancante, 22 sconosciuti e 30 esclusi. La tabella locale
  conta 103 consumer, 23 completi, 34 parziali, 0 mancanti,
  22 sconosciuti e 24 esclusi. Il catalogo conta 117 iscrizioni
  e la riconciliazione di ciascuna con tutti i produttori resta
  parziale. Il numero totale di eventi distinti del gioco è aperto.
- `python3 tests/test_native_cmd44_rebuild_mips.py` passa quattro
  replay e controlla i 222 siti diretti FIFO. Di due candidati
  statici, REA attribuisce `0x46E20` al CMD `0x3A` e
  `0x46DEC` al CMD `0x44` di costruzione scenario.
  Il ramo di riscrittura a `0xD49B8` resta mancante.
  Proseguire con i comandi composti dinamicamente e la ricezione
  remota, quindi con i percorsi alternativi G1.
- Evidenze REA, indirizzi e limiti in
  [NATIVE_EVENT_CENSUS.md](NATIVE_EVENT_CENSUS.md).
  Rigenerazione CSV con `python3 scripts/codex/inventory_event_coverage.py --original originals/gmodule/libduel_eng.prx`.
- La suite sequenziale ha raggiunto il PASS dell'ultimo audit,
  poi la shell ha restituito 127 dopo che il runner è stato
  modificato durante la sua esecuzione. I due replay aggiunti,
  il test Lua finale, l'audit terminale e la sintassi del runner
  aggiornato sono stati verificati separatamente con esito PASS.

## 5G10.789 — Ricezione, FIFO e commit del CMD 44

Esteso `tests/test_native_cmd44_rebuild_mips.py`. Quattro replay
con frame controllato passano dalla ricezione originale `0x48178`
alla FIFO `0xCD7D8`, alla pompa `0xCE07C` e al commit della
riscrittura in `0xD49D8/0xD4A40`, con confronto per lato, ID uguale
o diverso, ricezione vuota e ramo di ricostruzione escluso.
REA conferma anche la normalizzazione delle coordinate prima della
biforcazione campo/fuori campo. Il ramo resta da esporre in Lua.
Il censimento resta a 91 completi, 447 parziali, 1 mancante,
22 sconosciuti e 30 esclusi su 591 siti. I simboli Lua restano 117.

## 5G10.790 — Trigger Lua di riscrittura sul terreno

Nuovo `EVENT.FIELD_CARD_ID_CHANGED` in installer opzionale,
observer, snapshot G1 e binding Lua. Il payload espone
il lato e la posizione, preservando la riservatezza dell'ID.
I test host passano per due osservatori e per i controesempi
di costruzione, assegnazione idempotente e mappa incoerente.
I replay CMD 44 e i test di posa nativa passano.
`bash scripts/codex/run_checks.sh` e `make all` passano,
con cinque Eroi in staging. PPSSPP non eseguito.

Matrice su 591 siti: 91 completi, 448 parziali, 0 mancanti,
22 sconosciuti e 30 esclusi. La tabella locale resta a
23 completi, 34 parziali, 0 mancanti, 22 sconosciuti e 24
esclusi su 103. Il catalogo conta 118 sottoscrizioni e il
denominatore degli eventi distinti del gioco resta aperto.
Il prossimo ampliamento del CMD 44 richiede replay delle
coordinate fuori campo e verifica della riservatezza.

## 5G10.791 — Trigger Lua di riscrittura fuori campo

Aggiunto `EVENT.OFF_FIELD_CARD_ID_CHANGED` per Mano,
Fusion Deck, Deck, Cimitero e bandite. L'hook CMD 44
condivide il controllo di delta e mappa fisica del
terreno e può essere installato anche con soli iscritti
all'evento fuori campo. Il payload dà lato e zona
senza ID, seriale o indice privato.

Passano 20 replay nativi delle zone, quattro replay
dei due buffer virtuali, test host su tutte le zone
con due osservatori e rifiuto di indici fuori conteggio,
oltre a `make all` e allo staging. PPSSPP non eseguito.
La matrice resta a 91 completi, 448 parziali, 0 mancanti,
22 sconosciuti e 30 esclusi su 591 siti. Il catalogo
sale a 119. Il CMD 44 resta parziale per i record virtuali
di battaglia, la cui riscrittura è ora riprodotta.

## 5G10.792 — Trigger Lua nei record virtuali di battaglia

Implementato `EVENT.BATTLE_BUFFER_CARD_ID_CHANGED` con
selezione nativa del record virtuale, stesso hook opzionale
del CMD `0x44` e payload privato di identità e seriale.
L'iscrizione autonoma al trigger rende installabile l'hook
anche senza iscritti ai cambi ID di campo o fuori campo.
Il test host controlla entrambi i buffer, la condizione
di fallback per lato e slot e l'assegnazione idempotente.
Sei replay MIPS attraversano il commit dei buffer ed altri
due verificano il caso ID zero senza rimozione standard.

Il catalogo sale a 120. La matrice resta a 91 siti completi,
448 parziali, 0 mancanti, 22 sconosciuti e 30 esclusi su 591.
La classificazione del CMD `0x44` resta parziale per le
scritture ID zero e la provenienza naturale dei frame.
Passano make all, staging, replay e test host mirati.
PPSSPP non eseguito.

## 5G10.793 — Azzeramento dell'ID in Lua

Aggiunto `EVENT.CARD_DESCRIPTOR_ID_CLEARED` attraverso
l'hook esistente del CMD `0x44`. Controlla l'azzeramento
sia nel descrittore sia nella mappa fisica e distingue
posizione di terreno, zona contata e buffer virtuale.
Nessuna identità privata nel payload. Il test host
verifica le tre forme del payload, due osservatori,
mappa precedente incoerente e chiamata ripetuta.

Il catalogo sale a 121 e il sito di riscrittura
`0xD49B8` passa a completo nel perimetro statico e host.
Su 591 siti, 92 completi, 447 parziali, 0 mancanti,
22 sconosciuti e 30 esclusi. La tabella locale resta
a 23 completi, 34 parziali, 0 mancanti, 22 sconosciuti
e 24 esclusi su 103. Evidenze e riproduzione nel censimento.
Verificati `make all`, staging, test Lua e replay CMD 44
e CMD 51. PPSSPP non eseguito. Avviata la riconciliazione
del CMD locale `0x09`, che scrive i bit della word
`0x110444` e consegna UI `0x24`. Il sito resta
sconosciuto finché manca il mapping dei bit ai producer.

## 5G10.794 — Trigger per i flag di battaglia CMD 09

Verificati quattro caller, commit prima della FIFO e replica
nel consumer. Aggiunto `EVENT.BATTLE_STATE_FLAG_CHANGED`
per i bit 0/1 con due hook opzionali. Lua riceve bit e
valore booleano. Il test host controlla due osservatori,
assenza di doppia consegna al replay e bit non ammesso.
Il replay MIPS attraversa la FIFO reale, il caso di coda
piena, set/clear e otto contrasti del dispatcher.

La matrice aggiunge cinque siti diretti e riclassifica un
consumer sconosciuto. Su 596 siti risultano 93 completi,
452 parziali, 0 mancanti, 21 sconosciuti e 30 esclusi.
Su 103 consumer locali, 23 completi, 35 parziali,
0 mancanti, 21 sconosciuti e 24 esclusi.
Il catalogo sale a 122 sottoscrizioni. Restano i setter
diretti esterni al CMD 09 e altri indici della word.
Passano make all, staging, replay e test host mirati.
PPSSPP non eseguito.

## 5G10.795 — Setter diretti del bit di battaglia

Collegati al trigger Lua esistente i setter diretti
di CMD 19 e 1A a `0xCE628` e `0xCE7D4`.
Passano i replay dei quattro blocchi originali,
il test con due osservatori e assegnazione idempotente,
make all e staging. PPSSPP non eseguito.

La matrice sale a 598 siti, di cui 95 completi,
452 parziali, 0 mancanti, 21 sconosciuti e 30 esclusi.
I 103 consumer locali e le 122 sottoscrizioni Lua
conservano i conteggi della 5G10.794. Verificata anche
la cattura del turno di riferimento nel consumer CMD 0B.
Il significato della richiesta e il producer restano aperti.

## 5G10.796 — Ciclo UI Mano escluso dal catalogo degli eventi

Verificati quattro producer CMD 53 e il consumer originale.
Otto replay distinguono chiusura immediata, ripetizione
UI e termine del ciclo, preservando tutti i record di Mano.
La matrice conta 602 siti, 95 completi, 452 parziali,
0 mancanti, 20 sconosciuti e 35 esclusi. La tabella locale
conta 23 completi, 35 parziali, 0 mancanti, 20 sconosciuti
e 25 esclusi su 103. Il catalogo resta a 122 sottoscrizioni.
Passano replay e staging. PPSSPP non eseguito.

## 5G10.797 — Riconciliazione del CMD 66

REA e replay confermano tre forme di messaggio UI
e la conservazione del turno durante l'attesa.
Esclusi dal censimento degli eventi di stato il
consumer CMD 66 e il producer di apertura verificato.
La matrice conta 603 siti, 95 completi, 452 parziali,
0 mancanti, 19 sconosciuti e 37 esclusi. La tabella
locale conta 23 completi, 35 parziali, 0 mancanti,
19 sconosciuti e 26 esclusi. Il catalogo resta a 122.
Passano replay e staging. PPSSPP non eseguito.

## 5G10.798 — Tre ingressi aggiuntivi per i flag di battaglia

Collegati i consumer CMD 1C, 1D e 1E all'evento Lua
esistente dei flag di battaglia. I test coprono
set, clear, idempotenza e cancellazione simultanea.
Il CMD 1B è stato ricontrollato e resta aperto per
l'associazione tra coordinate e istanza fisica.

Su 603 siti, 95 completi, 455 parziali, 0 mancanti,
16 sconosciuti e 37 esclusi. La tabella locale conta
23 completi, 38 parziali, 0 mancanti, 16 sconosciuti
e 26 esclusi. Il catalogo resta a 122 sottoscrizioni.

## 5G10.799 — Due percorsi nativi verificati

CMD 1F esegue il wrapper `0x42BCC → 0x41910` prima
del cambio di stato a 9. CMD 5E aggiorna la chiave 64
dopo il rilascio UI solo con argomento nonzero. Due
replay del primo e sei del secondo documentano i confini.
I due producer CMD 5E sono aggiunti alla matrice.
Restano aperti la semantica del callee CMD 1F e il
significato del risultato del lettore della chiave 64.

Su 605 siti, 95 completi, 455 parziali, 0 mancanti,
18 sconosciuti e 37 esclusi. I consumer locali
sconosciuti restano 16. Il catalogo resta a 122.
Passano replay e staging. PPSSPP non eseguito.

## 5G10.800 — Writer del CMD 38 e due produttori

Tracciati con REA il lookup, il formato del pacchetto,
il writer del tipo e il caso clear. Dieci replay
verificano producer e consumer, conversione di
coordinate in ID e conservazione del collegamento.
La matrice aggiunge i due produttori al perimetro.
Su 607 siti, 95 completi, 455 parziali, 0 mancanti,
20 sconosciuti e 37 esclusi. I consumer locali
sconosciuti restano 16 e il catalogo resta a 122.
Passano i replay e lo staging. PPSSPP non eseguito.

## 5G10.801 — Riconciliazione del CMD 43

Attribuito il CMD 43 alla richiesta a monte del buffering
già osservato in Lua. Quattro replay aggiungono il ramo
Cimitero con flag specifico per ID 5489 e controllo.
La pubblicazione non autentica da sola un cambio fisico.
Resta aperta la semantica del bit nel ramo Cimitero.

Su 608 siti, 95 completi, 457 parziali, 0 mancanti,
19 sconosciuti e 37 esclusi. La tabella locale conta
23 completi, 39 parziali, 0 mancanti, 15 sconosciuti
e 26 esclusi. Il catalogo resta a 122 sottoscrizioni.
Passano replay e staging. PPSSPP non eseguito.

## 5G10.802 — Riconciliazione post-posa CMD 45

Collegati consumer CMD 45 e producer di Token
al percorso a monte del risultato Special già
presente in Lua. Sei replay distinguono modalità 5
e due forme della modalità zero, con conservazione
dell'identità. Passano replay e staging.

Su 609 siti, 95 completi, 459 parziali, 0 mancanti,
18 sconosciuti e 37 esclusi. La tabella locale
conta 23 completi, 40 parziali, 0 mancanti, 14
sconosciuti e 26 esclusi. Il catalogo resta a 122.
PPSSPP non eseguito.

## 5G10.803 — Record tipo 3 CMD 47

REA identifica tre producer e il writer a `0xCCD60`.
Sei replay confermano cap, chiave 4400, valore,
scrittura unica e inattività del ramo bonus 6550 su
questo record. La semantica del lettore resta aperta.
Su 612 siti, 95 completi, 459 parziali, 0 mancanti,
21 sconosciuti e 37 esclusi. La tabella locale
mantiene 14 consumer sconosciuti. Il catalogo resta
a 122 iscrizioni. Passano replay e staging.
PPSSPP non eseguito.

## 5G10.804 — Lettura e decremento del record 4400

Dieci replay eseguono il getter e il walker originali:
chiave 4400, valore minimo, zero in assenza. REA
identifica il caller di fine turno che riaccoda un
valore decrementato. La matrice annota l'evidenza
e mantiene 612 siti, 95 completi, 459 parziali,
0 mancanti, 21 sconosciuti e 37 esclusi. Il catalogo
resta a 122 sottoscrizioni. PPSSPP non eseguito.

## 5G10.805 — Richiesta al Cimitero alla scadenza 4400

Sedici replay End Phase confermano il decremento,
la guardia sul valore zero, il passaggio 1→0 e il
contesto inoltrato dal wrapper nativo alla richiesta
mascherata con destinazione 14 e flag 2. Il sito
è parziale perché il mover successivo è controllato.

Su 613 siti, 95 completi, 460 parziali, 0 mancanti,
21 sconosciuti e 37 esclusi. I consumer locali
sconosciuti restano 14 e il catalogo resta a 122.
Passano replay e staging. PPSSPP non eseguito.

## 5G10.806 — Movimento di scadenza CMD 47 riconciliato

Quattro replay dal wrapper di scadenza alla FIFO e al
Cimitero verificano raw 0x1B, bit 15, CMD 31 e continuità
della chiave. Il sito `0x3DE48` passa a completo nel
perimetro statico e host documentato. Restano 613 siti,
96 completi, 459 parziali, 0 mancanti, 21 sconosciuti
e 37 esclusi. I simboli Lua restano 122.

## 5G10.807 — Presentazione carta CMD 30

Verificati due producer e il consumer; sedici replay
confermano il percorso UI, il fallback e la conservazione
dei descrittori. La matrice conta 615 siti, 96 completi,
459 parziali, 0 mancanti, 20 sconosciuti e 40 esclusi.
I consumer locali sconosciuti scendono a 13. Il catalogo
resta a 122. Passano replay e staging. PPSSPP non eseguito.

## 5G10.808 — Preparazione Battle Phase CMD 18 riconciliata

Due replay del producer verificano la coppia ordinata
CMD 18/0F, quattro replay del consumer verificano
pulizia, isolamento lato e ripristino fase. Il producer
e il consumer sono parziali nel censimento del trigger
esistente BATTLE_PHASE_STARTED.

Su 616 siti, 96 completi, 461 parziali, 0 mancanti,
19 sconosciuti e 40 esclusi. La tabella locale
conta 23 completi, 41 parziali, 0 mancanti, 12
sconosciuti e 27 esclusi. Il catalogo resta a 122.
Passano replay e staging. PPSSPP non eseguito.

## 5G10.809 — Presentazione della catena CMD 12

REA e sei replay verificano producer, UI, massimo
storico della chiave 37 e rilascio del comando.
Esclusi il producer e il consumer dagli eventi di
catena. Su 617 siti, 96 completi, 461 parziali,
0 mancanti, 18 sconosciuti e 42 esclusi.
I consumer locali sconosciuti scendono a 11.
Restano 122 sottoscrizioni. Replay e staging passano.
PPSSPP non eseguito.

## 5G10.810 — Ambiente di terreno osservabile in Lua

Aggiunto `EVENT.FIELD_ENVIRONMENT_CHANGED` in installer,
observer, G1 e binding Lua. Il payload espone il valore
effettivo del registro globale, con zero per il clear.
Il replay MIPS verifica Umi, Un Oceano Leggendario e
l'alias del predicato nativo. Il test host verifica
il dispatch per due osservatori e l'idempotenza.

Su 618 siti, 97 completi, 462 parziali, 0 mancanti,
17 sconosciuti e 42 esclusi. La tabella locale
conta 24 completi, 41 parziali, 0 mancanti, 10
sconosciuti e 28 esclusi. Il catalogo sale a 123.
Passano replay, test host, make all e staging.
PPSSPP non eseguito.

## 5G10.811 — Contatore locale CMD 3B

Due producer verificati e sei replay del consumer
distinguono incremento, clear e presentazione
off-field. Il getter legge la stessa word a offset
12 dello slot, con guardia specifica per Viser Des.
Il legame tra valore, effetto e soggetto fisico resta
da accertare per il contratto Lua.

Su 620 siti, 97 completi, 462 parziali, 0 mancanti,
19 sconosciuti e 42 esclusi. Restano 10 consumer
locali sconosciuti e 123 sottoscrizioni. Replay e
staging passano. PPSSPP non eseguito.

## 5G10.812 — Soglie del contatore e controprova d'identità

Dodici replay verificano soglie 2/3, richieste di
scadenza e applicazione dell'incremento alla copia
nello slot al commit. La matrice aggiunge i due
ingressi parziali del percorso di scadenza.
Su 622 siti, 97 completi, 464 parziali, 0 mancanti,
19 sconosciuti e 42 esclusi. Restano 10 consumer
locali sconosciuti e 123 sottoscrizioni Lua.
Passano replay e staging. PPSSPP non eseguito.

## 5G10.813 — Distruzione a soglia CMD 3B fino al Cimitero

Otto replay collegano i producer End Phase e il
mover originale alla FIFO e al commit. Le due
richieste a soglia sono ora complete nel perimetro
statico e host documentato. Su 622 siti, 99 completi,
462 parziali, 0 mancanti, 19 sconosciuti e 42 esclusi.
Restano 123 sottoscrizioni. Replay e staging passano.
PPSSPP non eseguito.
