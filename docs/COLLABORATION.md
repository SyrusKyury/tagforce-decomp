# Collaborating with other contributors and their LLM agents

For new product capabilities, use the [feature engineering workflow](engineering/CONTRIBUTION-FRAMEWORK.md). The existing claim system continues to govern duel work items and decompilation ranges.

Everyone works from their own fork or clone, with their own agent, and meets in GitHub issues and pull requests. Nothing
here needs a shared machine or a shared chat. An agent starts from the repository alone: `AGENTS.md`, this file and the
documents they link.

## Quick start: install Docker, then paste a prompt

The only thing to install is **Docker** (Docker Desktop on Windows and macOS, Docker Engine on Linux) and `git`. The
container has every tool the project needs (Python, the emsdk, 32-bit GCC, FFmpeg, Node.js, `gh`, Claude Code), so the
operating system you work on does not matter, and nothing from the game is inside it.

```sh
# 1. fork the repository on GitHub, then clone your fork
git clone https://github.com/<you>/tagforce-decomp.git && cd tagforce-decomp

# 2. open the container (the first run builds the image, a few minutes)
docker compose run --rm dev

# 3. inside it, once: log in. Your logins and git identity are kept between runs.
gh auth login
git config --global user.name "Your Name" && git config --global user.email you@example.com
claude                       # log in to Claude Code

# 4. paste the prompt from the progress page (or the one of a part) into Claude
```

The [progress page](https://syruskyury.github.io/tagforce-decomp/#contribute) has two official copyable prompts:
[create a feature](../site/prompts/create-feature.md) or [contribute to existing work](../site/prompts/contribute.md).
It also offers a task-specific prompt for each ready part. The agent then proposes a part, opens the claim, works in its own worktree and opens the pull
request. Your disc is not needed unless the part asks for runtime evidence. Then **put your ISO in the repository folder**
(`*.iso` is gitignored and `.dockerignore` keeps it out of the image), run `python3 tools/prepare_disc.py <file>.iso`
inside the container, and follow [Running the game from the container](#running-the-game-from-the-container).

Without Docker you can still work on parts that only read and write text and portable code (see below), with `git` and
Python 3.10+ (`py -3` or `python` where this guide says `python3`).

## How the work is split

The 14 items of [BACKLOG.csv](duel-engine/BACKLOG.csv) are cut into **parts** in [SUBTASKS.csv](duel-engine/SUBTASKS.csv)
(`W02-A`, `W02-B`, …). You claim a part, never a split item. Each part names the earlier parts it really needs, and
the first part of a lane is a small contract (a schema, a header) whose acceptance unlocks the others, so lanes advance at
the same time instead of one item after the other:

| Lane | What it builds |
|---|---|
| trace | baseline evidence, trace schema, first-difference tool |
| core | state, execution, summons, status, rules |
| content | card schema, discovery, fixtures |
| lua | sandbox, queries, operation validation |
| ai, media | legal-action selection and hints; presentation cues |
| bridge, import | capture and comparison against the C engine; original cards as data |
| release | platform matrix, recovery, acceptance report |

An item has **at most 20 parts** (`taskgraph.py validate` enforces it), so one reviewer can hold a whole item in mind; if it needs more, split the item instead. `python3 tools/collab.py list` shows what is ready now, by lane. An item is accepted by the maintainer when all its parts
are. `python3 tools/taskgraph.py validate` checks the graph (references, cycles, tests).

## Claim rules (enforced by the `Claims` workflow)

- The part exists, is not accepted, and **everything it requires is accepted**: no claiming ahead.
- No other open claim overlaps it (for decompilation ranges: the same module and addresses).
- At most **2 open claims per person**; the maintainer is exempt.
- A claim idle for 14 days gets a warning; 7 days after it with no comment, push or active PR it is closed and the part is free.

A refused claim is closed with the reason in a comment; open a new one when it is resolved.

## The loop

1. **Find work.** `python3 tools/collab.py list` shows the parts whose dependencies are accepted. Decompilation ranges come
   from `tools/list_funcs.py --gaps` ([CONTRIBUTING](../CONTRIBUTING.md)).
2. **Claim it.** Open an issue with the *Claim work* form, titled `claim: <scope>` (for example `claim: W02-A`). One scope
   per issue. The `Claims` workflow accepts or refuses it within a minute (see the rules above).
3. **Start in isolation.** `python3 tools/collab.py start <scope> --issue <N>` makes a git worktree on branch
   `agent/<scope>` from the current `origin/main` and prints the prompt to give your agent. One claim, one branch, one
   worktree, one agent session: parallel agents never share a checkout.
4. **Work and verify.** Run the checks the scope asks for (`make MODULE=<m> verify` for decompilation;
   `verify_spec.py`, `verify_design.py` and the tests in `docs/duel-engine/TESTING-STANDARD.md` for duel items), then
   `python3 tools/collab.py check`.
5. **Open the PR** from your fork with `Claims #<N>` in the description. For duel items include
   `docs/duel-engine/reports/<scope>/HANDOFF.md`, with a filled `Next safe action:` line, so the next person (or model)
   starts without your chat history.
6. **Review.** CI (`PR guard`) enforces the mechanical rules below; a human or a second agent reproduces the evidence.
   Agents never merge; nobody accepts their own work.

## Windows and Docker

What a part needs decides whether the container is required:

| Part | Without Docker | Needs |
|---|---|---|
| Design, documents, trace schema, tests of portable C17 or Lua, content fixtures | yes: git and Python 3.10+ | nothing else |
| Observing the C source (the `W01-*` reports from reading `src/`) | yes | nothing else |
| Anything that builds or runs the game (runtime evidence, wasm build, the matching build, the Linux host build) | no | Linux tools: the container (or WSL2) |

### Running the game from the container

```sh
docker compose run --rm dev                 # inside it, with your disc extracted as in the README:
tools/setup_toolchain.sh                    # once: matching toolchain into tools/ext (kept on your disk)
tools/wasm_ffmpeg.sh                        # once: music and movies for the browser build
python3 tools/wasm_link.py && make wasm-web
exit
docker compose run --rm --service-ports dev make wasm-serve    # then open http://localhost:8000 on your machine
```

The page runs in the browser on your machine and reads the ISO with the file picker. The native Linux build opens an X11
window and is not meant for the container; use the browser build. A Windows `.exe` or a macOS `.dmg` is built on that
system (the desktop app builds per OS); the container covers the Linux tools. On Linux put your user ids in `.env`
(`UID=1000`, `GID=1000`) so the files keep your ownership. VS Code: "Reopen in Container" uses `.devcontainer/`.
The image is Linux x86_64; Apple Silicon runs it under emulation (slow, but it works).

## Looking at the running game (for agents)

An agent can start the browser build, load the disc, press keys, evaluate JavaScript and take screenshots, which is how
a behavior is checked against the real game instead of guessed. Two ways, the first is the default:

**Headless, inside the container** (nothing to open, no GPU needed):

```sh
python3 tools/prepare_disc.py game.iso                       # once: extracted/ and build/elf/ (the ISO is in the repo folder)
python3 tools/wasm_link.py && make wasm-web                  # once per change of the C code
python3 tools/wasm_drive.py --settle 40 --shot title.png --logs   # first *.iso of the folder, waits for "running", then 40 s to draw, screenshot
python3 tools/wasm_drive.py --keys KeyZ,KeyZ,Enter --eval "Module._web_frames()" --shot after.png
python3 tools/wasm_drive.py --keys Enter --mouse "240,136,left;400,60,wheel-2;300,200,right" --shot mouse.png
```

`tools/wasm_drive.py` starts the page server itself, hands the ISO to the page's file picker (as a person would),
waits until the status says *running* (the screen is still black then: `--settle` gives it time to draw, 40 s reaches the intro movie under software GL), presses the keys in order (`KeyZ` confirm, `KeyX` cancel, `Enter` start, arrows),
uses the mouse (`--mouse`: moves, clicks with `left`, `right` or `double`, and scrolls with `wheel+1` up or `wheel-1` down, in game pixels
of 480 x 272; `--keys` and `--mouse` can be repeated and run in the order you write them),
runs the JavaScript you give it in the page (the game's exports are on `Module`: `_web_frames()`, `_web_pad_polls()`,
`_web_set_speed(n)`, `_web_set_text_instant(0|1)`), and prints one line for each step. It renders with software GL, so
the game runs at a fraction of its speed: wait for states, not for seconds, and read the screenshot yourself. Look at the
PNG, do not describe it from memory. The menus of the page also give you *Tools → Save report* and *Dump memory*.

**Your own Chrome, driven from outside** (agent on the host, not in the container): `make wasm-browser` opens Chrome with
remote debugging on port 9222 and the page loaded; then `python3 tools/wasm_drive.py --cdp http://127.0.0.1:9222 ...`
attaches to it, or use any DevTools Protocol client. A person can play in that window while the agent watches, which is
the way to hand over a game state ("I am at the tutorial duel, take over"). The container cannot reach a Chrome on the
host's loopback without `--network host` (Linux only), so use the headless way there.

Rules: use your own disc only, keep screenshots, traces and dumps out of the repository (`/Heap-*`, `tagforce-*` are
ignored; do not attach images of the game to a pull request), and say in the handoff what you saw and what you only
inferred.

## Progress page

`site/` is a static page published with GitHub Pages (workflow `Progress site`). It shows each work item of the *custom card
engine* phase with its state (accepted, in review, in progress, ready, blocked), who holds each claim, idle claims, and the
pull requests. `tools/progress_site.py build` produces its `data.json` from `BACKLOG.csv` and the GitHub API; it refreshes on
issue changes, after PR checks and every three hours.

## What CI rejects

| Rule | Why |
|---|---|
| ISO, PRX, EHP, GIM, PMF, saves, `build/`, `extracted/`, `assets/` | Nothing from the game may enter the repository |
| A `feature/` branch that changes what the original compiler reads of `src/` (`tools/port_guard.py`) | Port code in the game's sources stays inside `#ifndef __MWERKS__`, so the matching build cannot change |
| A file over 2 MiB | Keeps the history small; large data does not belong here |
| `agent/` branch without `Claims #N` | Work without an owner is duplicated work |
| Claim issue that is not titled `claim:`, names another scope, or belongs to someone else | One owner per scope |
| Duel PR without a handoff, or with an empty `Next safe action:` | The next contributor must be able to continue |

Warnings (not failures) mark files only the maintainer changes: `AGENTS.md`, `.github/`, `BACKLOG.csv`, `CONTRACTS.md`.
Status in `BACKLOG.csv` is advanced by the maintainer when the work is accepted; contributors do not edit it.

## Rules that matter most for LLM-made work

- The contributor who runs the agent owns the result. Read the diff before opening the PR.
- Unreviewed generated output is the failure mode of other decompilation communities. Every claim about the game is marked
  *observed*, *inferred* or *unknown*; "not run" is written as such and is never turned into a pass.
- Prefer small PRs that one reviewer can reproduce from a clean checkout.
- Use only your own copy of the game for runtime evidence. Traces and captures stay local.
- Collisions are settled by the claim issue, not by whoever pushes first. If two diffs overlap, keep both and let the owners
  reconcile.
