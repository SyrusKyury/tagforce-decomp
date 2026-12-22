# Host-side PSPDEV/Docker frontend.
# Default `make all`: 5G10.54 integrated Vanilla HERO test profile.
# No feature flags are required on the command line: one command builds the
# PRX and deployable release tree. Internal switches remain for rollback/tests.

DOCKER ?= docker
DOCKER_IMAGE ?= pspdev/pspdev:latest
DOCKER_PLATFORM ?= linux/amd64
PADDING_SIZE ?= 0x400000

# Lua-only card registry: individual effects live in cards/<id>/effect.lua.
# In LUA_NATIVE_V2 mode no legacy card_<id>.c may be selected.
ACTIVE_CARD_IDS ?=
ACTIVE_NEW_CARD_IDS ?=
CARD_DIR ?= src/cards
BUILD_PROFILE ?= additive_stats_class2_probe

# Integrated features; dynamic cost uses the existing runtime and cost flags.
CARD_DB_ENABLE ?= 1
DYNAMIC_CARDS ?= 1
NATIVE_RECIPES ?= 1
RENTAL_PERSIST ?= 1
NATIVE_ARCHETYPES ?= 1
IMAGE_NEW_CARD_DONOR ?= 1
IMAGE_PROBE ?= 1
GRAPHICS_RAM_ALIAS ?= 1
GRAPHICS_IO ?= 1
THUMBNAIL_DONOR ?= 1
THUMB_DIRECT_GIM ?= 1
EXTERNAL_GIM_PREFLIGHT ?= 1
GRAPHICS_DIRECT_GIM ?= 1
LUA_ENGINE ?= 1
LUA_MINIMAL_TEST ?= 1
LUA_NATIVE_V2 ?= 1
LUA_RUNTIME_CTX ?= 1
LUA_FIELD_QUERY ?= 1
LUA_NATIVE_SELECTION ?= 1
# 5G8.5: PPSSPP-proven R5 slot1/slot4 bridge, extended with slot2/3 conditions/costs on 4348.
LUA_R5_LUA_BRIDGE ?= 1
# Retained only as a switchable diagnostic. Cannot be active alongside 5G8.4.
LUA_LEGACY_SELECTOR_PROBE ?= 0

# Debug/legacy probes are intentionally NOT part of the default build.
# Native single-cost adapters enabled for opt-in Lua effect scripts; debug tracing disabled.
IMAGE_SWAP_TEST ?= 0
PASSWORD_PROBE ?= 0
PASSWORD_DONOR_TEST ?= 0
LUA_COST_V1 ?= 1
DB_DIAG_HIDE_ID ?= 0
GRAPHICS_DECODE_TRACE ?= 0
# Call-flow diagnostics disabled by default: leave native trigger path clear.
# 5G10.10 diagnostic: four verified callsites (not an event delivery engine).
# SUMMON_ROUTE_PROBE=0 and FUSION_OBSERVER=0 restore 5G10.9 hooks.
FUSION_OBSERVER ?= 0
SUMMON_ROUTE_PROBE ?= 0
# Group-1 Lua bridge used by the native trigger broker.
FUSION_TRIGGER_PROBE ?= 1
# 5G10.8 diagnostic trace disabled in the ordinary `make all` profile.
SUMMON_EVENT_TRACE ?= 0
# 5G10.20: 0 native Electrum predicate; 1 native always-positive predicate (custom ID ONLY).
FUSION_AB_VARIANT ?= 1
# 5G10.27 native Normal-Summon producer, reused by dynamic subscriptions.
NATIVE_NORMAL_TRIGGER_PROBE ?= 1
NORMAL_PROBE_CARD_ID ?= 0
# Experimental same-ID, two-native-event G1 broker (5G10.50). Default OFF.
NATIVE_MULTI_TRIGGER_PROBE ?= 0
MULTI_PROBE_CARD_ID ?= 0
# 5G10.51 native trigger subscriptions: now enabled in the default build.
NATIVE_TRIGGER_SUBSCRIPTIONS ?= 1
# 5G10.54: both adapters and TOML-only vanilla-effect manifests are
# included in the normal build (Flip remains unvalidated in PPSSPP).
NATIVE_FLIP_TRIGGER_PROBE ?= 1
VANILLA_HERO_BATCH ?= 1
# 5G10.57: native own-Standby candidate probe; experimental and removable.
NATIVE_STANDBY_TRIGGER ?= 1
# 5G10.63: experimental native End Phase G1 window, opt-in within current batch.
NATIVE_END_PHASE_TRIGGER ?= 1
# 5G10.64: experimental event IDs already queued to native 0x49E40.
NATIVE_BATTLE_SUBSCRIPTIONS ?= 1
# 5G10.65 Native on-field Normal Summon observer, self/other/any identity.
NATIVE_NORMAL_OTHER ?= 1
# Previous level-4 mixed-family fixture remains available for regression tests.
HERO_MULTI_EVENT_BATCH ?= 0
# 5G10.59: five vanilla HERO (levels 3-4), exact EVENT.* subscriptions.
HERO_SYMBOLIC_EVENT_BATCH ?= 0
HERO_END_PHASE_BATCH ?= 0
HERO_BATTLE_BATCH ?= 0
HERO_IDENTITY_BATCH ?= 0
# 5G10.67 scope per Normal / Flip / Special (host-tested, PPSSPP pending).
HERO_SCOPED_OBSERVE_BATCH ?= 1

CARD_IMAGE_ID ?= 4661
CARDS_ASSET_DIR ?= cards
EBOOT_ORIGINAL ?=

CONTAINER_WORKDIR := /project
HOST_UID := $(shell id -u 2>/dev/null || printf '1000')
HOST_GID := $(shell id -g 2>/dev/null || printf '1000')

DOCKER_RUN = $(DOCKER) run --rm \
	--platform $(DOCKER_PLATFORM) \
	--user $(HOST_UID):$(HOST_GID) \
	--env HOME=/tmp \
	--volume "$(CURDIR):$(CONTAINER_WORKDIR)" \
	--workdir $(CONTAINER_WORKDIR) \
	$(DOCKER_IMAGE)

# Single source of truth for the PSP sub-make, shared by all/probe/clean.
# This prevents accidentally dropping LUA_RUNTIME_CTX or LUA_FIELD_QUERY.
PSP_FLAGS = \
	PADDING_SIZE=$(PADDING_SIZE) \
	ACTIVE_CARD_IDS="$(ACTIVE_CARD_IDS)" \
	ACTIVE_NEW_CARD_IDS="$(ACTIVE_NEW_CARD_IDS)" \
	CARD_DIR="$(CARD_DIR)" \
	BUILD_PROFILE="$(BUILD_PROFILE)" \
	IMAGE_PROBE=$(IMAGE_PROBE) \
	IMAGE_SWAP_TEST=$(IMAGE_SWAP_TEST) \
	PASSWORD_PROBE=$(PASSWORD_PROBE) \
	PASSWORD_DONOR_TEST=$(PASSWORD_DONOR_TEST) \
	CARD_DB_ENABLE=$(CARD_DB_ENABLE) \
	DYNAMIC_CARDS=$(DYNAMIC_CARDS) \
	NATIVE_RECIPES=$(NATIVE_RECIPES) \
	LUA_ENGINE=$(LUA_ENGINE) \
	LUA_MINIMAL_TEST=$(LUA_MINIMAL_TEST) \
	LUA_NATIVE_V2=$(LUA_NATIVE_V2) \
	LUA_COST_V1=$(LUA_COST_V1) \
	LUA_RUNTIME_CTX=$(LUA_RUNTIME_CTX) \
	LUA_FIELD_QUERY=$(LUA_FIELD_QUERY) \
	LUA_NATIVE_SELECTION=$(LUA_NATIVE_SELECTION) \
	LUA_LEGACY_SELECTOR_PROBE=$(LUA_LEGACY_SELECTOR_PROBE) \
	LUA_R5_LUA_BRIDGE=$(LUA_R5_LUA_BRIDGE) \
	RENTAL_PERSIST=$(RENTAL_PERSIST) \
	NATIVE_ARCHETYPES=$(NATIVE_ARCHETYPES) \
	IMAGE_NEW_CARD_DONOR=$(IMAGE_NEW_CARD_DONOR) \
	DB_DIAG_HIDE_ID=$(DB_DIAG_HIDE_ID) \
	GRAPHICS_IO=$(GRAPHICS_IO) \
	GRAPHICS_RAM_ALIAS=$(GRAPHICS_RAM_ALIAS) \
	THUMBNAIL_DONOR=$(THUMBNAIL_DONOR) \
	THUMB_DIRECT_GIM=$(THUMB_DIRECT_GIM) \
	EXTERNAL_GIM_PREFLIGHT=$(EXTERNAL_GIM_PREFLIGHT) \
	GRAPHICS_DECODE_TRACE=$(GRAPHICS_DECODE_TRACE) \
	FUSION_OBSERVER=$(FUSION_OBSERVER) \
	SUMMON_ROUTE_PROBE=$(SUMMON_ROUTE_PROBE) \
	FUSION_TRIGGER_PROBE=$(FUSION_TRIGGER_PROBE) \
	SUMMON_EVENT_TRACE=$(SUMMON_EVENT_TRACE) \
	FUSION_AB_VARIANT=$(FUSION_AB_VARIANT) \
	NATIVE_NORMAL_TRIGGER_PROBE=$(NATIVE_NORMAL_TRIGGER_PROBE) \
	NORMAL_PROBE_CARD_ID=$(NORMAL_PROBE_CARD_ID) \
	NATIVE_MULTI_TRIGGER_PROBE=$(NATIVE_MULTI_TRIGGER_PROBE) \
	MULTI_PROBE_CARD_ID=$(MULTI_PROBE_CARD_ID) \
	NATIVE_TRIGGER_SUBSCRIPTIONS=$(NATIVE_TRIGGER_SUBSCRIPTIONS) \
	NATIVE_FLIP_TRIGGER_PROBE=$(NATIVE_FLIP_TRIGGER_PROBE) \
	VANILLA_HERO_BATCH=$(VANILLA_HERO_BATCH) \
	NATIVE_STANDBY_TRIGGER=$(NATIVE_STANDBY_TRIGGER) \
    NATIVE_END_PHASE_TRIGGER=$(NATIVE_END_PHASE_TRIGGER) \
    NATIVE_BATTLE_SUBSCRIPTIONS=$(NATIVE_BATTLE_SUBSCRIPTIONS) \
    NATIVE_NORMAL_OTHER=$(NATIVE_NORMAL_OTHER) \
	GRAPHICS_DIRECT_GIM=$(GRAPHICS_DIRECT_GIM) \
	PREGENERATED_METADATA=1

.DEFAULT_GOAL := all
.PHONY: all clean rebuild probe package shell docker-check host-test audit-native prepare-metadata stage-cards
.PHONY: audit-stat-bridge
audit-stat-bridge: all
	python3 tests/test_stat_bridge.py src/tf1_stat_bridge.o
	python3 tests/test_stat_transforms_bridge.py src/tf1_stat_bridge.o

.PHONY: audit-stat-formula-bridge
audit-stat-formula-bridge: all
	python3 tests/test_stat_continuous_bridge.py src/tf1_stat_continuous_bridge.o

# `make all` produces both build/TF1Effects.prx and release/PSP/... .
# `make package` remains an alias, rather than a second command recipe.
all: docker-check prepare-metadata $(if $(filter 1,$(LUA_ENGINE)),lua-setup)
	@if [ "$(LUA_R5_LUA_BRIDGE)" = "1" ] && [ "$(LUA_LEGACY_SELECTOR_PROBE)" = "1" ]; then echo 'R5 Lua bridge and legacy no-op probe are mutually exclusive' >&2; exit 1; fi
	@echo '[TF1] Building PRX and release tree (effective configured features)'
	@$(DOCKER_RUN) make -f Makefile.psp $(PSP_FLAGS) package
	@$(MAKE) --no-print-directory stage-cards
	@echo '[TF1] Ready: build/TF1Effects.prx and release/PSP/PLUGINS/TF1Effects/'

package: all

# Card staging uses Python on the Fedora HOST, not inside the bare PSPDEV image.
# This target can also complete an interrupted package without recompiling PRX.
stage-cards:
	python3 tools/stage_cards.py --project . \
		--output release/PSP/PLUGINS/TF1Effects/cards \
		--include-heroes $(VANILLA_HERO_BATCH) --include-standby $(NATIVE_STANDBY_TRIGGER) \
        --include-event-batch $(HERO_MULTI_EVENT_BATCH) \
        --include-symbolic-batch $(HERO_SYMBOLIC_EVENT_BATCH) \
        --include-end-phase-batch $(HERO_END_PHASE_BATCH) \
        --include-battle-batch $(HERO_BATTLE_BATCH) --include-identity-batch $(HERO_IDENTITY_BATCH) \
        --include-scoped-observers $(HERO_SCOPED_OBSERVE_BATCH) --lua-engine $(LUA_ENGINE)

clean: docker-check
	@$(DOCKER_RUN) make -f Makefile.psp $(PSP_FLAGS) clean

rebuild: probe

# 5G10.50 experimental same-card Normal + Special G1 broker, host-only.
.PHONY: test-multi-trigger
test-multi-trigger:
	python3 tests/test_5g10_50_multi.py $(if $(ORIGINAL_DUEL_PRX),--original "$(ORIGINAL_DUEL_PRX)",)

# 5G10.51 opt-in auto-discovery, two independent Lua effect scripts and shared native registry.
.PHONY: test-trigger-subscriptions
test-trigger-subscriptions:
	python3 tests/test_5g10_51_subscriptions.py $(if $(ORIGINAL_DUEL_PRX),--original "$(ORIGINAL_DUEL_PRX)",)

# 5G10.27 test uses the original PRX, host fixture and checks both native branch paths.
.PHONY: test-normal-trigger
test-normal-trigger:
	@set -eu; tmp=$$(mktemp /tmp/tf1-normal-host.XXXXXX); trap 'rm -f "$$tmp"' EXIT; \
	cc -std=c99 -DTF1_HOST_TEST=1 -DTF1_FUSION_TRIGGER_PROBE=1 -DTF1_NORMAL_PROBE_CARD_ID=6834 \
	   -DTF1_LUA_COST_V1=1 -Iinclude -Wall -Wextra -Werror \
	   src/tf1_normal_trigger_probe.c tests/test_tf1_normal_trigger_probe.c -o "$$tmp"; \
	"$$tmp"
	@if [ -n "$(ORIGINAL_DUEL_PRX)" ]; then python3 tests/test_5g10_27_native_normal.py --original "$(ORIGINAL_DUEL_PRX)"; \
	else echo '[TF1NORMAL] Original PRX not provided: static binary check skipped'; fi

# Force a clean build with the same effective flags as `make all`.
probe: docker-check prepare-metadata $(if $(filter 1,$(LUA_ENGINE)),lua-setup)
	@$(DOCKER_RUN) make -f Makefile.psp $(PSP_FLAGS) clean
	@$(DOCKER_RUN) make -f Makefile.psp $(PSP_FLAGS) package
	@$(MAKE) --no-print-directory stage-cards
	cp build/TF1Effects.prx build/TF1Effects_UNIFIED_PROBE.prx
	@echo '[TF1] Probe ready: build/TF1Effects_UNIFIED_PROBE.prx'

# PSPDEV supplies the PSP toolchain; Python metadata tools run on the host.
prepare-metadata:
	@if [ "$(LUA_NATIVE_SELECTION)" = "1" ] && { [ "$(LUA_FIELD_QUERY)" != "1" ] || [ "$(LUA_RUNTIME_CTX)" != "1" ] || [ "$(LUA_COST_V1)" != "1" ]; }; then echo "LUA_NATIVE_SELECTION requires LUA_FIELD_QUERY, LUA_RUNTIME_CTX and LUA_COST_V1" >&2; exit 1; fi
	@if [ "$(LUA_FIELD_QUERY)" = "1" ] && [ "$(LUA_RUNTIME_CTX)" != "1" ]; then echo 'LUA_FIELD_QUERY=1 requires LUA_RUNTIME_CTX=1' >&2; exit 1; fi
	python3 tools/embed_lua_collections.py
	@if [ "$(LUA_NATIVE_V2)" = "1" ]; then \
      test -z "$(strip $(ACTIVE_CARD_IDS))" || { echo 'LUA_NATIVE_V2 requires ACTIVE_CARD_IDS empty' >&2; exit 1; }; \
      echo '5G3: no card-specific C sources'; \
    else python3 tools/validate_existing_card_ids.py $(foreach id,$(ACTIVE_CARD_IDS),$(CARD_DIR)/card_$(id).c); fi
	python3 tools/prepare_new_card_list.py $(ACTIVE_NEW_CARD_IDS)
	python3 tools/generate_spell_group_map.py
	python3 tools/generate_card_group_map.py
	python3 tools/generate_lua_original_groups.py
	python3 tools/generate_original_g1_ids.py
	python3 tools/generate_secondary_map.py
	@mkdir -p build
	@set -eu; \
	tmp=build/tf1_cards.inc.tmp; \
	: > "$$tmp"; \
	for id in $(ACTIVE_CARD_IDS); do \
		case "$$id" in *[!0-9]*|'') echo "Invalid card ID: $$id" >&2; exit 1 ;; esac; \
		test -f "$(CARD_DIR)/card_$$id.c" || { echo "Missing card source: $$id" >&2; exit 1; }; \
		printf 'TF1_CARD(%s)\n' "$$id" >> "$$tmp"; \
	done; \
	if [ "$(LUA_NATIVE_V2)" != "1" ]; then test -s "$$tmp" || { echo "No active cards selected" >&2; exit 1; }; fi; \
	mv "$$tmp" build/tf1_cards.inc

# Legacy/manual embedding remains available for compatibility, but is NOT
# used by the external-artwork architecture chosen for new cards.
.PHONY: embed-card-images
embed-card-images:
	python3 tools/embed_new_card_gim.py --id $(CARD_IMAGE_ID) --assets-root "$(CARDS_ASSET_DIR)"

.PHONY: graphics-test
graphics-test:
	@set -eu; tmp=$$(mktemp /tmp/tf1-graphics.XXXXXX); trap 'rm -f "$$tmp"' EXIT; \
	cc -std=c99 -Wall -Wextra -Werror -Iinclude src/tf1_graphics.c tests/test_tf1_graphics.c -o "$$tmp"; \
	"$$tmp"
	@set -eu; tmp=$$(mktemp /tmp/tf1-ram.XXXXXX); trap 'rm -f "$$tmp"' EXIT; \
	cc -std=c99 -Wall -Wextra -Werror -Iinclude src/tf1_graphics.c src/tf1_graphics_ram.c tests/test_tf1_graphics_ram.c -o "$$tmp"; \
	"$$tmp"
	python3 tests/test_ram_getter_signature.py "$(EBOOT_ORIGINAL)"
	@if [ -n "$(CIP_ORIGINAL_ZIP)" ]; then python3 tests/test_original_cip_alias.py "$(CIP_ORIGINAL_ZIP)"; fi

shell: docker-check
	$(DOCKER) run --rm -it \
		--platform $(DOCKER_PLATFORM) \
		--user $(HOST_UID):$(HOST_GID) \
		--env HOME=/tmp \
		--volume "$(CURDIR):$(CONTAINER_WORKDIR)" \
		--workdir $(CONTAINER_WORKDIR) \
		$(DOCKER_IMAGE) /bin/bash

docker-check:
	@$(DOCKER) version >/dev/null 2>&1 || { \
		echo "Docker non disponibile o daemon non avviato." >&2; \
		exit 1; \
	}

.PHONY: direct-gim-test
direct-gim-test:
	@set -eu; tmp=$$(mktemp /tmp/tf1-direct.XXXXXX); trap 'rm -f "$$tmp"' EXIT; \
	cc -std=gnu99 -O0 -Wall -Wextra -Werror -fno-pie -no-pie \
	  -Iinclude tests/test_tf1_direct_gim.c src/tf1_graphics.c src/tf1_graphics_ram.c \
	  -o "$$tmp"; "$$tmp"
	python3 tests/test_4q_inline_path.py "$(EBOOT_ORIGINAL)"
	@set -eu; tmp=$$(mktemp /tmp/tf1-direct-id.XXXXXX); trap 'rm -f "$$tmp"' EXIT; \
	cc -std=gnu99 -O0 -Wall -Wextra -Werror -fno-pie -no-pie \
	  -DTF1_IMAGE_NEW_CARD_DONOR -DTF1_GRAPHICS_DIRECT_GIM \
	  -Iinclude tests/test_tf1_direct_image_probe.c src/tf1_image_probe.c \
	  -o "$$tmp"; "$$tmp"

# Fast, Docker-free preflight for generic Lua helpers and monster snapshots.
.PHONY: batch-check
batch-check:
	@env -u MAKEFLAGS -u MFLAGS -u MAKELEVEL make LUA_NATIVE_V2=1 ACTIVE_CARD_IDS= prepare-metadata
	@TF1_BATCH_METADATA_READY=1 env -u MAKEFLAGS -u MFLAGS -u MAKELEVEL python3 tests/test_5g6_collections.py
	@TF1_BATCH_METADATA_READY=1 env -u MAKEFLAGS -u MFLAGS -u MAKELEVEL python3 tests/test_5g6_4_api.py
	@TF1_BATCH_METADATA_READY=1 env -u MAKEFLAGS -u MFLAGS -u MAKELEVEL python3 tests/test_5g5_runtime_context.py
	@TF1_BATCH_METADATA_READY=1 env -u MAKEFLAGS -u MFLAGS -u MAKELEVEL python3 tests/test_5g7_native_costs.py
	@TF1_BATCH_METADATA_READY=1 env -u MAKEFLAGS -u MFLAGS -u MAKELEVEL python3 tests/test_5g7_1_dynamic_costs.py
	@TF1_BATCH_METADATA_READY=1 env -u MAKEFLAGS -u MFLAGS -u MAKELEVEL python3 tests/test_5g8_0_conditions.py
	@TF1_BATCH_METADATA_READY=1 env -u MAKEFLAGS -u MFLAGS -u MAKELEVEL python3 tests/test_5g8_1_selection.py
	@TF1_BATCH_METADATA_READY=1 env -u MAKEFLAGS -u MFLAGS -u MAKELEVEL python3 tests/test_5g8_3_legacy_probe.py
	@TF1_BATCH_METADATA_READY=1 env -u MAKEFLAGS -u MFLAGS -u MAKELEVEL python3 tests/test_5g8_4_r5_lua_bridge.py
	# Includes 5G8.6 negative-path, stale-CardRef and empty-target-cache regressions.
	@TF1_BATCH_METADATA_READY=1 env -u MAKEFLAGS -u MFLAGS -u MAKELEVEL python3 tests/test_5g8_5_combined_pipeline.py
	@python3 tests/test_5h0_startup_console.py
	@TF1_BATCH_METADATA_READY=1 env -u MAKEFLAGS -u MFLAGS -u MAKELEVEL python3 tests/test_5g9_generic_engine.py
	@python3 tests/test_5g9_1_prelua_cardinfo.py
	@python3 tests/test_5g10_1_compiler_warnings.py
	@$(MAKE) test-fusion-observer
	@$(MAKE) test-fusion-trigger-probe
	@$(MAKE) test-summon-ab
	@python3 tests/test_5g10_5_group1_wiring.py
	@TF1_BATCH_METADATA_READY=1 env -u MAKEFLAGS -u MFLAGS -u MAKELEVEL python3 tests/test_5g10_6_explicit_on.py
	@$(MAKE) test-native-summon-trace
	@$(MAKE) test-native-summon-origin
	@$(MAKE) test-summon-route

# Host-only structural checks; does not require PSPDEV or Docker.
host-test: coverage-check
	./tests/run_host_tests.sh

# Audit the exact EU libduel_eng image used to derive the off-field registry.
# Usage: make audit-native LIBDUEL_PRX=/path/to/libduel_eng.prx
audit-native:
	@test -n "$(LIBDUEL_PRX)" || { echo "Set LIBDUEL_PRX=/path/to/libduel_eng.prx" >&2; exit 1; }
	python3 tools/audit_offfield_probe.py "$(LIBDUEL_PRX)"

# Coverage ledger only: no Docker, source metadata regeneration or PRX changes.
.PHONY: coverage coverage-check
coverage:
	python3 tools/update_coverage.py

coverage-check:
	python3 tools/update_coverage.py --check
	python3 tests/test_coverage_registry.py

.PHONY: thumbnail-test
thumbnail-test:
	python3 tests/test_tf1_thumbnail_native.py --eboot "$(EBOOT_ORIGINAL)" --original-zip "$(CIP_ORIGINAL_ZIP)"
	@set -eu; tmp=$$(mktemp /tmp/tf1-thumb.XXXXXX); trap 'rm -f "$$tmp"' EXIT; \
	cc -std=c99 -Wall -Wextra -Werror -Iinclude src/tf1_thumbnail_alias.c tests/test_tf1_thumbnail_alias.c -o "$$tmp"; \
	"$$tmp"

.PHONY: external-gim-test
external-gim-test:
	python3 tests/test_tf1_external_gim.py "$(CIP_ORIGINAL_ZIP)"

.PHONY: decode-trace-test
decode-trace-test:
	@set -eu; tmp=$$(mktemp /tmp/tf1-decode.XXXXXX); trap 'rm -f "$$tmp"' EXIT; \
	cc -std=c99 -Wall -Wextra -Werror -Iinclude src/tf1_graphics_decode_trace.c tests/test_tf1_graphics_decode_trace.c -o "$$tmp"; \
	"$$tmp"
	python3 tests/test_4o_original_eboot.py "$(EBOOT_ORIGINAL)"

.PHONY: thumbnail-gim-test
thumbnail-gim-test:
	@set -eu; tmp=$$(mktemp /tmp/tf1-thumbgim.XXXXXX); trap 'rm -f "$$tmp"' EXIT; \
	cc -std=c99 -Wall -Wextra -Werror -Iinclude src/tf1_graphics_native.c tests/test_tf1_thumbnail_gim.c -o "$$tmp"; \
	"$$tmp" cards/4661/thumbnail.gim

.PHONY: thumb-direct-test
thumb-direct-test:
	python3 tests/test_4s_native_bindings.py "$(CIP_ORIGINAL_ZIP)" --eboot "$(EBOOT_ORIGINAL)"
	@set -eu; tmp=$$(mktemp /tmp/tf1-thumb-direct.XXXXXX); trap 'rm -f "$$tmp"' EXIT; \
	cc -std=c99 -O0 -Wall -Wextra -Werror -DTF1_THUMB_DIRECT_GIM -Iinclude \
	  src/tf1_graphics_native.c src/tf1_thumbnail_alias.c \
	  tests/test_tf1_thumb_direct.c -o "$$tmp"; \
	"$$tmp" cards/4661/thumbnail.gim

.PHONY: dynamic-test
dynamic-test:
	./tests/run_dynamic_5a1.sh

# Optional, host-only validation against the exact original EU CardInfo records.
# Required before publishing example IDs; does not modify the game archive.
# Example: make check-card-ids ORIGINAL_GAME_ZIP=/path/to/original_game_files.zip
.PHONY: check-card-ids
check-card-ids:
	@test -f "$(ORIGINAL_GAME_ZIP)" || { echo "Set ORIGINAL_GAME_ZIP to your original-game resources ZIP" >&2; exit 1; }
	python3 tools/check_vanilla_custom_ids.py "$(ORIGINAL_GAME_ZIP)" "$(CARDS_ASSET_DIR)"

.PHONY: rental-persist-test
rental-persist-test:
	./tests/run_rental_persist.sh

# Lua source is pinned and verified on the host before entering PSPDEV.
# Network access is needed only once. Can also pre-populate the tarball
# vendor/lua-5.4.9.tar.gz for offline/unreliable connections.
.PHONY: lua-setup lua-host-test
lua-setup:
	python3 tools/fetch_lua.py

lua-host-test: lua-setup
	python3 tests/test_5f0_lua.py

.PHONY: lua-bridge-host-test
lua-bridge-host-test:
	python3 tests/test_5f1_bridge.py

.PHONY: lua-minimal-host-test
lua-minimal-host-test:
	python3 tests/test_5g2_minimal.py

.PHONY: lua-native-v2-host-test
lua-native-v2-host-test:
	python3 tests/test_5g3_native.py

.PHONY: lua-cost-v1-host-test
lua-cost-v1-host-test:
	python3 tests/test_5g4_lp_cost.py

# 5G8.0: activation condition bridge; makes no changes to the PSP build profile.
.PHONY: condition-check
condition-check:
	@TF1_BATCH_METADATA_READY=1 env -u MAKEFLAGS -u MFLAGS -u MAKELEVEL python3 tests/test_5g8_0_conditions.py

.PHONY: test-summon-route
test-summon-route:
	@set -eu; tmp=$$(mktemp /tmp/tf1-route-host.XXXXXX); \
	trap 'rm -f "$$tmp"' EXIT; \
	cc -std=c99 -Wall -Wextra -Werror -DTF1_FOBS_SUMMON_ROUTE -Iinclude \
	    src/tf1_fusion_observer.c tests/test_tf1_summon_route.c -o "$$tmp"; \
	"$$tmp"
	python3 tests/test_5g10_10_route_wiring.py

.PHONY: test-fusion-observer
test-fusion-observer:
	@set -eu; tmp=$$(mktemp /tmp/tf1-fobs-host.XXXXXX); \
	trap 'rm -f "$$tmp"' EXIT; \
	cc -std=c99 -Wall -Wextra -Werror -Iinclude \
	    src/tf1_fusion_observer.c tests/test_tf1_fusion_observer.c -o "$$tmp"; \
	"$$tmp"

.PHONY: test-fusion-trigger-probe
test-fusion-trigger-probe:
	@set -eu; tmp=$$(mktemp); trap 'rm -f "$$tmp"' EXIT; \
	cc -std=c99 -DTF1_HOST_TEST=1 -DTF1_FUSION_TRIGGER_PROBE=1 \
	    -Iinclude -Wall -Wextra -Werror \
	    src/tf1_fusion_trigger_probe.c \
	    tests/test_tf1_fusion_trigger_probe.c -o "$$tmp"; \
	"$$tmp"
	@echo '5G10.5 native group1 Lua dispatcher safety PASS'

.PHONY: test-summon-ab
test-summon-ab:
	@set -eu; for v in 0 1; do \
	  tmp=$$(mktemp /tmp/tf1-ab-host.XXXXXX); \
	  trap 'rm -f "$$tmp"' EXIT; \
	  cc -std=c99 -DTF1_HOST_TEST=1 -DTF1_FUSION_TRIGGER_PROBE=1 -DTF1_FTP_AB_VARIANT=$$v \
	     -Iinclude -Wall -Wextra -Werror \
	     src/tf1_fusion_trigger_probe.c tests/test_tf1_fusion_trigger_probe.c -o "$$tmp"; \
	  "$$tmp"; rm -f "$$tmp"; \
	done
	@python3 tests/test_5g10_20_ab_binary.py $(if $(ORIGINAL_DUEL_PRX),--original "$(ORIGINAL_DUEL_PRX)",)

.PHONY: test-native-summon-trace
test-native-summon-trace:
	python3 tests/test_5g10_7_native_summon_trace.py

.PHONY: test-native-summon-origin
test-native-summon-origin:
	python3 tests/test_5g10_8_native_origin.py

.PHONY: test-explicit-on
test-explicit-on: prepare-metadata
	@TF1_BATCH_METADATA_READY=1 env -u MAKEFLAGS -u MFLAGS -u MAKELEVEL python3 tests/test_5g10_6_explicit_on.py

.PHONY: test-event-contract
test-event-contract:
	@$(MAKE) test-explicit-on
	@$(MAKE) test-native-summon-origin
	@echo '5G10.9 event contract scoped Group 1 host PASS'

# 5G10.52: extra native Flip self-window; includes previous 5G10.51 host coverage.
.PHONY: test-flip-trigger-subscriptions
test-flip-trigger-subscriptions:
	python3 tests/test_5g10_52_flip.py $(if $(ORIGINAL_DUEL_PRX),--original "$(ORIGINAL_DUEL_PRX)",)
