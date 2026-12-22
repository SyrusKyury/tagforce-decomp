'use strict';
// Reads data.json (written by tools/progress_site.py) and draws it. No dependencies, no network except that one file.
const $ = (id) => document.getElementById(id);
const STATES = ['accepted', 'in review', 'in progress', 'ready', 'blocked'];
const h = (tag, props, ...kids) => {
  const { dataset, ...rest } = props || {}, e = Object.assign(document.createElement(tag), rest);
  Object.assign(e.dataset, dataset); kids.forEach((k) => e.append(k)); return e;
};
const link = (text, href) => h('a', { textContent: text, href, rel: 'noopener' });
const ago = (iso) => { const d = Math.floor((Date.now() - Date.parse(iso)) / 864e5); return d < 1 ? 'today' : d === 1 ? 'yesterday' : d + ' days ago'; };
let data, filter = 'all', featureFilter = 'all';

function draw() {
  const { counts, total, items } = data;
  $('bar').replaceChildren(...STATES.filter((s) => counts[s]).map((s) => h('span', { title: `${counts[s]} ${s}` , style: `flex:${counts[s]}` , dataset: { s } })));
  $('legend').replaceChildren(...STATES.map((s) => h('li', { dataset: { s } }, h('span', { className: 'dot' }), `${counts[s] || 0} ${s}`)));
  $('filters').replaceChildren(...['all', ...STATES].map((s) => {
    const b = h('button', { textContent: s === 'all' ? `all (${total})` : s, type: 'button' });
    b.setAttribute('aria-pressed', String(filter === s)); b.onclick = () => { filter = s; draw(); }; return b;
  }));
  const shown = items.filter((i) => filter === 'all' || i.state === filter || (i.parts || []).some((x) => x.state === filter));
  $('items').replaceChildren(...(shown.length ? shown.map(item) : [h('p', { className: 'empty', textContent: 'Nothing in this state.' })]));
  $('lease').textContent = data.lease_days;
  map();
  $('prompt').textContent = genericPrompt();
  $('copy-prompt').onclick = () => copy(genericPrompt(), $('copy-prompt'));
  $('win-link').href = 'https://github.com/' + data.repo + '/blob/main/docs/COLLABORATION.md#quick-start-install-docker-then-paste-a-prompt';
  const claims = data.claims.filter((c) => c.state === 'open');
  $('claims').replaceChildren(...(claims.length ? claims.map(claimRow) : [h('li', { className: 'empty', textContent: 'No open claims. Pick a ready item and open a claim issue.' })]));
  const prs = data.pulls.filter((p) => p.state !== 'closed' || Date.now() - Date.parse(p.updated) < 30 * 864e5);
  $('prs').replaceChildren(...(prs.length ? prs.map(prRow) : [h('li', { className: 'empty', textContent: 'No pull requests yet.' })]));
  $('stamp').textContent = 'Updated ' + ago(data.generated) + ' (' + data.generated.replace('T', ' ').replace(/\+.*/, ' UTC') + ')';
  $('note').textContent = data.note || '';
  const base = 'https://github.com/' + data.repo;
  $('repo-link').href = base; $('how-link').href = base + '/blob/main/docs/COLLABORATION.md';
  drawFeatures();
}

// Feature tasks are independent of the legacy W-items. GitHub remains the
// authority for approvals and claims; the site never writes to the repository.
const FEATURE_STATES = ['proposed', 'design', 'implementation', 'final review', 'accepted', 'closed'];
const FEATURE_FILTERS = ['all', ...FEATURE_STATES, 'ready jobs'];

function drawFeatures() {
  const box = $('feature-list'), filters = $('feature-filters');
  const features = data.features;
  const base = 'https://github.com/' + data.repo;
  $('feature-framework').href = base + '/blob/main/docs/engineering/CONTRIBUTION-FRAMEWORK.md';
  $('feature-issues').href = base + '/issues?q=is%3Aissue+label%3Afeature-request';
  if (!Array.isArray(features)) {
    filters.replaceChildren();
    box.replaceChildren(h('p', {className: 'empty', textContent: data.feature_note || 'Feature data unavailable. See GitHub for current requests.'}));
    return;
  }
  const matches = (feature, state) => state === 'all' || feature.state === state ||
    (state === 'ready jobs' && feature.tasks.some((task) => task.state === 'ready'));
  filters.replaceChildren(...FEATURE_FILTERS.map((state) => {
    const count = features.filter((feature) => matches(feature, state)).length;
    const label = state === 'ready jobs' ? features.reduce((n, f) => n + f.tasks.filter((t) => t.state === 'ready').length, 0) : count;
    const button = h('button', {type: 'button', textContent: `${state} (${label})`});
    button.setAttribute('aria-pressed', String(featureFilter === state));
    button.onclick = () => { featureFilter = state; drawFeatures(); };
    return button;
  }));
  const shown = features.filter((feature) => matches(feature, featureFilter));
  box.replaceChildren(...(shown.length ? shown.map((feature) => featureCard(feature, base)) :
    [h('p', {className: 'empty', textContent: features.length ? 'No features in this state.' : 'No feature requests yet. Use Request a feature to propose the first one.'})]));
}

function featureCard(feature, base) {
  const issue = (number) => base + '/issues/' + number;
  const meta = h('div', {className: 'meta'}, link('Request #' + feature.number, issue(feature.number)));
  if (feature.plan) meta.append(link('Approved plan', base + '/tree/main/docs/features/' + feature.id));
  if (feature.design) {
    meta.append(link('Design issue #' + feature.design.number, issue(feature.design.number)));
    if (feature.design.owners.length) meta.append(h('span', {textContent: 'Design lead: ' + feature.design.owners.join(', ')}));
    if (feature.state === 'design') {
      const button = h('button', {type: 'button', className: 'copy small', textContent: 'Copy design prompt'});
      button.onclick = () => copy(`Read AGENTS.md and docs/engineering/CONTRIBUTION-FRAMEWORK.md in ${base}. Read ${issue(feature.number)} and ${issue(feature.design.number)}. Verify I am assigned the design issue; if not, stop and ask the maintainer. Prepare the complete engineering design and WORKPACKAGES.csv for ${feature.id}; validate and open design/${feature.id} with Feature request: #${feature.number}. Do not implement or merge.`, button);
      meta.append(button);
    }
  }
  const accepted = feature.tasks.filter((task) => task.state === 'accepted').length;
  const ready = feature.tasks.filter((task) => task.state === 'ready').length;
  const details = feature.tasks.length ? h('details', {open: featureFilter === 'ready jobs'},
    h('summary', {textContent: `${accepted}/${feature.tasks.length} jobs accepted · ${ready} ready`}),
    h('ul', {className: 'rows parts'}, ...feature.tasks.map((task) => featureTask(task, base)))) : '';
  return h('article', {className: 'item feature-item', dataset: {s: feature.state}},
    h('header', {}, h('span', {className: 'id', textContent: feature.id}),
      h('strong', {textContent: feature.title}), h('span', {className: 'state', textContent: feature.state})),
    meta, feature.plan && feature.tasks.length ? featureMap(feature, details) : '', details);
}

const FEATURE_TASK_STATES = ['accepted', 'claimed', 'ready', 'blocked', 'pending publication'];

// Use the approved task IDs to group work packages; no second manifest or
// independently maintained progress counters are needed.
function featureGroups(tasks) {
  const groups = new Map();
  for (const task of tasks) {
    const workPackage = task.id.split('-').slice(0, 2).join('-');
    if (!groups.has(workPackage)) groups.set(workPackage, []);
    groups.get(workPackage).push(task);
  }
  return groups;
}

function featureMap(feature, details) {
  const counts = Object.fromEntries(FEATURE_TASK_STATES.map((state) =>
    [state, feature.tasks.filter((task) => task.state === state).length]));
  const legend = h('ul', {className: 'legend'}, ...FEATURE_TASK_STATES.map((state) =>
    h('li', {dataset: {s: state}}, h('span', {className: 'dot'}), `${counts[state]} ${state}`)));
  const mapRows = [...featureGroups(feature.tasks)].map(([name, tasks]) =>
    h('div', {className: 'map-row feature-map-row'},
      h('span', {className: 'map-id', textContent: name.replace(feature.id + '-', '')}),
      h('div', {className: 'squares'}, ...tasks.map((task) => h('a', {
        className: 'sq', href: '#task-' + task.id, dataset: {s: task.state},
        title: `${task.id} · ${task.state}\n${task.title}`,
        ariaLabel: `${task.id}: ${task.state} — ${task.title}`,
        onclick: () => { details.open = true; }
      }))),
      h('span', {className: 'map-n', textContent: `${tasks.filter((task) => task.state === 'accepted').length}/${tasks.length}`})
    ));
  return h('div', {className: 'feature-map', role: 'group', ariaLabel: feature.id + ' work package progress'},
    h('div', {className: 'bar feature-bar', role: 'img', ariaLabel: FEATURE_TASK_STATES.map((s) => `${counts[s]} ${s}`).join(', ')},
      ...FEATURE_TASK_STATES.filter((s) => counts[s]).map((s) => h('span', {title: `${counts[s]} ${s}`, style: `flex:${counts[s]}`, dataset: {s}}))),
    legend, h('div', {className: 'map'}, ...mapRows));
}

function featureTask(task, base) {
  const url = task.number ? base + '/issues/' + task.number : null;
  const meta = h('div', {className: 'meta'});
  if (task.requires.length) meta.append(h('span', {textContent: 'Depends on ' + task.requires.join(', ')}));
  if (task.owners.length) meta.append(h('span', {textContent: 'Assigned to ' + task.owners.join(', ')}));
  if (task.state === 'ready' && url) {
    const button = h('button', {className: 'copy small', type: 'button', textContent: 'Copy task prompt'});
    button.onclick = () => copy(`Read AGENTS.md and docs/engineering/CONTRIBUTION-FRAMEWORK.md in ${base}. Read ${url}. Confirm the task is ready, comment /claim on this issue and wait for assignment before work. Implement ${task.id} from its approved plan, stay within scope, test every function and write the handoff. Open feature/${task.id} with Feature task: ${task.id} and Task issue: #${task.number}. Do not merge.`, button);
    meta.append(link('Open issue to claim', url), button);
  }
  return h('li', {id: 'task-' + task.id, dataset: {s: task.state}}, h('div', {className: 'line'},
    url ? link(task.id, url) : h('strong', {textContent: task.id}), h('span', {textContent: task.title}),
    h('span', {className: 'chip', textContent: task.state})), meta);
}

function refs(i, meta) {
  i.claims.forEach((n) => { const c = data.claims.find((x) => x.number === n); if (c) meta.append(link(`claim #${n} · ${c.owners.join(', ')}`, c.url)); });
  i.prs.forEach((n) => { const p = data.pulls.find((x) => x.number === n); if (p) meta.append(link(`PR #${n} · ${p.state}`, p.url)); });
}

// The prompts. They only point at files of the repository, so they never go stale: the rules live in COLLABORATION.md.
function promptHead() {
  return `I want to contribute to the open-source project "YuGiOh Ultimate Force"
(https://github.com/${data.repo}). I will run what you propose, and I am responsible for what is sent in my name.

Hard rules:
- Never commit or paste anything from the game: no ISO, no extracted files, no assets, no binaries, no traces of my disc.
- Say what you observed in the repository, what you inferred and what you do not know. Never turn "not run" into a pass.
- Work only in an isolated git worktree for the part I claim. Do not edit AGENTS.md or docs/duel-engine/BACKLOG.csv or SUBTASKS.csv.
- Never merge, and never push to main. Open a pull request from my fork and stop there.
- My disc image (an *.iso) is in the repository folder; it is gitignored and must stay out of every commit and screenshot. To see the real game, use tools/prepare_disc.py and tools/wasm_drive.py as docs/COLLABORATION.md ("Looking at the running game") explains.
- I run you inside the project's Docker container (\`docker compose run --rm dev\`), where python3, git, gh and every build tool exist. If \`python3 tools/collab.py\` is not available, tell me to start the container and wait.`;
}

function genericPrompt() {
  return `${promptHead()}

Steps:
1. Make sure I have a fork and a clone (\`gh repo fork ${data.repo} --clone\` if I have none). Read README.md, docs/COLLABORATION.md and docs/duel-engine/AGENTS.md.
2. Run \`python3 tools/collab.py list\` and show me the parts that are ready, with one line each. Tell me which one you would take and why, then ask me to confirm. On Windows, if python3 or git are missing, tell me before going further.
3. After I confirm, open the claim as an issue titled \`claim: <part>\` (use the "Claim work" form fields) and wait for the bot's comment saying it was accepted. If it is refused, tell me the reason and choose again.
4. Run \`python3 tools/collab.py start <part> --issue <N>\`, work inside the worktree it creates, and follow the prompt it prints.
5. Fill docs/duel-engine/reports/<part>/HANDOFF.md (the "Next safe action:" line included), run \`python3 tools/collab.py check\`, then open a pull request whose description says \`Claims #<N>\`. Report what you ran and what you could not run.`;
}

function partPrompt(x) {
  return `${promptHead()}

The part I want: ${x.id} (${x.scope})
Deliverable: ${x.acceptance}
Tests it relates to: ${x.tests.join(' ')}${x.requires.length ? '\nAlready accepted before it: ' + x.requires.join(' ') : ''}

Steps:
1. Make sure I have a fork and a clone of https://github.com/${data.repo}. Read README.md, docs/COLLABORATION.md and docs/duel-engine/AGENTS.md, then the documents they link that concern ${x.id}.
2. Check with \`python3 tools/collab.py list\` that ${x.id} is still ready. If not, tell me and stop.
3. Open the claim as an issue titled \`claim: ${x.id}\` ("Claim work" form) and wait for the bot's acceptance comment.
4. Run \`python3 tools/collab.py start ${x.id} --issue <N>\`, work inside that worktree and follow the prompt it prints.
5. Fill the handoff, run \`python3 tools/collab.py check\`, open a pull request saying \`Claims #<N>\`, and report what you ran and what you could not run.`;
}

async function copy(text, btn) {
  try { await navigator.clipboard.writeText(text); } catch (e) {
    const t = h('textarea', { value: text }); document.body.append(t); t.select(); document.execCommand('copy'); t.remove();
  }
  const old = btn.textContent; btn.textContent = 'Copied'; setTimeout(() => { btn.textContent = old; }, 1800);
}

function part(x) {
  const meta = h('div', { className: 'meta' });
  if (x.waiting_on.length) meta.append(h('span', { textContent: 'waiting for ' + x.waiting_on.join(', ') }));
  refs(x, meta);
  if (x.state === 'ready') {
    const b = h('button', { type: 'button', className: 'copy small', textContent: 'Copy prompt for Claude' });
    b.onclick = () => copy(partPrompt(x), b); meta.append(b);
  }
  return h('li', { dataset: { s: x.state } }, h('div', { className: 'line' }, h('strong', { textContent: x.id }),
    h('span', { className: 'scope', textContent: x.scope }), h('span', { className: 'chip', textContent: x.state }), x.lane ? h('span', { className: 'meta', textContent: x.lane }) : ''),
    h('span', { textContent: x.acceptance }), meta);
}

// The map: a row per work item, a square per part (an item without parts is one square), coloured by state.
function map() {
  $('map').replaceChildren(...data.items.map((it) => {
    const units = it.parts || [it];
    return h('div', { className: 'map-row' }, h('a', { className: 'map-id', textContent: it.id, href: '#item-' + it.id }),
      h('div', { className: 'squares' }, ...units.map((u) => h('a', { className: 'sq', href: '#item-' + it.id, dataset: { s: u.state },
        title: `${u.id} · ${u.state}\n${u.acceptance}`, ariaLabel: `${u.id}: ${u.state}`,
        onclick: () => { const d = document.querySelector(`#item-${it.id} details`); if (d) d.open = true; } }))),
      h('span', { className: 'map-n', textContent: it.parts ? `${it.parts_accepted}/${it.parts.length}` : (it.state === 'accepted' ? '1/1' : '0/1') }));
  }));
}

function item(i) {
  const meta = h('div', { className: 'meta' });
  if (i.waiting_on.length) meta.append(h('span', { textContent: 'waiting for ' + i.waiting_on.join(', ') }));
  if (i.tests.length) meta.append(h('span', { textContent: 'tests ' + i.tests.join(' ') }));
  refs(i, meta);
  const parts = i.parts ? h('details', {}, h('summary', { textContent: `${i.parts_accepted}/${i.parts.length} parts accepted · ${i.parts.filter((x) => x.state === 'ready').length} ready to claim` }),
    h('ul', { className: 'rows parts' }, ...i.parts.map(part))) : '';
  return h('article', { className: 'item', id: 'item-' + i.id, dataset: { s: i.state } },
    h('header', {}, h('span', { className: 'id', textContent: i.id }), h('span', { className: 'scope', textContent: i.scope }), h('span', { className: 'state', textContent: i.state })),
    h('p', { textContent: i.acceptance }), meta, parts);
}

function claimRow(c) {
  return h('li', {}, h('div', { className: 'line' }, link('#' + c.number, c.url), h('strong', { textContent: c.scope }), h('span', { textContent: c.owners.join(', ') }),
    c.stale ? h('span', { className: 'chip stale', textContent: 'idle ' + c.idle_days + ' days' }) : ''),
    h('span', { className: 'meta', textContent: 'last activity ' + ago(c.updated) }));
}

function prRow(p) {
  return h('li', { dataset: { s: p.state } }, h('div', { className: 'line' }, link('#' + p.number, p.url), h('span', { textContent: p.title }), h('span', { className: 'chip', textContent: p.state })),
    h('span', { className: 'meta', textContent: p.author + (p.scope ? ' · ' + p.scope : '') + ' · ' + ago(p.updated) }));
}

function roadmap(r) {
  $('road-note').textContent = r.note;
  const by = Object.fromEntries(r.items.map((i) => [i.id, i]));
  $('road').replaceChildren(...r.items.map((i) => h('li', { dataset: { s: 'ready' } },
    h('div', { className: 'line' }, h('strong', { textContent: i.title }), h('span', { className: 'chip', textContent: i.state })),
    h('span', { textContent: i.text }),
    i.leads_to ? h('span', { className: 'meta', textContent: 'leads to: ' + by[i.leads_to].title }) : '',
    i.after ? h('span', { className: 'meta', textContent: 'after: ' + i.after.map((x) => by[x].title).join(', ') }) : '')));
}
fetch('roadmap.json', { cache: 'no-cache' }).then((r) => r.json()).then(roadmap).catch(() => {});

fetch('data.json', { cache: 'no-cache' }).then((r) => r.json()).then((d) => { data = d; draw(); })
  .catch((e) => { $('items').textContent = 'Could not load data.json: ' + e; $('feature-list').textContent = 'Feature data unavailable. See GitHub for current requests.'; });
