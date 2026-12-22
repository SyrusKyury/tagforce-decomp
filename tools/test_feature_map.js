'use strict';
// Test the actual dashboard renderer with a minimal DOM and synthetic plan.
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const vm = require('node:vm');

function element(tag) {
  return {tag, dataset: {}, children: [], append(...children) { this.children.push(...children); }};
}
const context = vm.createContext({
  document: {createElement: element},
  // The data loader is exercised by the Python progress-site selftest.
  fetch: () => new Promise(() => {})
});
vm.runInContext(fs.readFileSync(path.join(__dirname, '../site/app.js'), 'utf8'), context);
const task = (id, state, number) => ({id, title: id, state, number, owners: [], requires: []});
const tasks = [
  task('F9-W01-A', 'accepted', 10), task('F9-W01-B', 'claimed', 11),
  task('F9-W02-A', 'ready', 12), task('F9-W02-B', 'blocked', 13),
  task('F9-W03-A', 'pending publication', null)
];
const card = context.featureCard({id: 'F9', title: 'Test', number: 9, state: 'implementation',
  plan: true, tasks}, 'https://github.com/example/repo');
function descendants(node, match) {
  if (typeof node !== 'object') return [];
  return [...(match(node) ? [node] : []), ...node.children.flatMap(n => descendants(n, match))];
}
const squares = descendants(card, n => n.className === 'sq');
assert.equal(squares.length, tasks.length);
assert.deepEqual(squares.map(n => n.dataset.s), tasks.map(t => t.state));
assert.deepEqual(squares.map(n => n.href), tasks.map(t => '#task-' + t.id));
assert.deepEqual(descendants(card, n => n.className === 'map-n').map(n => n.textContent), ['1/2', '0/2', '0/1']);
for (const square of squares) {
  const target = descendants(card, n => '#' + n.id === square.href);
  assert.equal(target.length, 1);
}
const details = descendants(card, n => n.tag === 'details')[0];
assert.equal(details.open, false);
squares[0].onclick();
assert.equal(details.open, true);
const proposed = context.featureCard({id: 'F8', title: 'Idea', number: 8, state: 'proposed',
  plan: false, tasks: []}, 'https://github.com/example/repo');
assert.equal(descendants(proposed, n => n.className === 'sq').length, 0);
console.log('Feature map tests passed');
