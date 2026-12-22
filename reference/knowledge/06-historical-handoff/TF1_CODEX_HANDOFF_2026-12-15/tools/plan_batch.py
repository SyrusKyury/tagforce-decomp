#!/usr/bin/env python3
"""Read-only private/upstream set reconciliation and candidate ranking; no claims."""
import argparse
import csv
import datetime as dt
import json
from pathlib import Path
import re
import urllib.request
from collections import Counter

ROOT = Path(__file__).resolve().parents[1]
BASE_URL = 'https://raw.githubusercontent.com/SLADJANDROO/tagforce-decomp/live/api/v1/'
ACCOUNT = 'SyrusKyury'


def load(name, local):
    if local:
        return json.loads(Path(local).read_text(encoding='utf-8-sig'))
    with urllib.request.urlopen(BASE_URL + name, timeout=30) as response:
        return json.load(response)


def num(value):
    return int(value or 0)


def held_by_claim(fid, claims):
    """Handle specific ids, wildcard and inclusive ranges; upstream claim is final authority."""
    module, address = fid.split(':')
    addr = int(address, 16)
    for claim in claims:
        spec = str(claim.get('what', claim.get('id', '')))
        for match in re.finditer(r'([\w]+):(\*|[0-9a-fA-F]{8}(?:-[0-9a-fA-F]{8})?)', spec):
            mod, target = match.groups()
            if mod.lower() != module.lower():
                continue
            if target == '*':
                return True
            bounds = [int(x, 16) for x in target.split('-')]
            if bounds[0] <= addr <= bounds[-1]:
                return True
    return False


def rank(row, upstream):
    evidence = {'source_contract_reviewed': 0, 'structural_association_only': 1,
                'reference_requires_review': 2}.get(row.get('semantic_status'), 3)
    # Within evidence tiers, prefer small and evidence-rich non-exact EU cases.
    return (evidence, 0 if row.get('us_eu_match_class') != 'EXACT_LAYOUT' else 1,
            int(upstream.get('size') or 10**9),
            -num(row.get('evidence_links')), -num(row.get('registry_rows')),
            row['function_id'])


def reconcile(kb, all_data, status_data, module='libduel_eng', limit=50):
    required = {'id', 'size', 'status', 'user', 'pr'}
    fields = all_data['fields']
    if not required.issubset(fields):
        raise ValueError(f'Unexpected upstream schema: {fields!r}')
    if len(set(fields)) != len(fields):
        raise ValueError('Duplicate upstream field names')
    public = {}
    for raw in all_data['functions']:
        if len(raw) != len(fields):
            raise ValueError('Malformed upstream function row')
        f = dict(zip(fields, raw))
        if f['id'] in public:
            raise ValueError(f'Duplicate upstream id: {f["id"]}')
        public[f['id']] = f
    private = {r['function_id']: r for r in kb}
    if len(private) != len(kb):
        raise ValueError('Duplicate private function id')
    statuses = Counter()
    credited = Counter()
    candidates = []
    blocked_by_claim = []
    claims = list(status_data.get('active_claims', [])) + list(status_data.get('module_claims', []))
    unknown_statuses = set()
    for fid, row in private.items():
        f = public.get(fid)
        if f is None:
            statuses['not_in_upstream_catalog'] += 1
            continue
        state = f['status']
        statuses[state] += 1
        if state in ('done', 'review'):
            owner = 'ours' if f.get('user') == ACCOUNT else ('others' if f.get('user') else 'unattributed')
            credited[f'{state}_{owner}'] += 1
        if state not in ('done', 'review', 'todo', 'claimed', 'working'):
            unknown_statuses.add(state)
        if state != 'todo' or row['module'] != module:
            continue
        if held_by_claim(fid, claims):
            blocked_by_claim.append(fid)
            continue
        candidates.append((rank(row, f), {
            'id': fid, 'offset': row.get('offset'), 'size': f.get('size'),
            'semantic_status': row.get('semantic_status'), 'proposed_name': row.get('proposed_name'),
            'evidence_links': num(row.get('evidence_links')), 'registry_rows': num(row.get('registry_rows')),
            'enumerator_rows': num(row.get('enumerator_rows')), 'us_eu_match_class': row.get('us_eu_match_class'),
            'status': state, 'next': 'Review whole EU function, secondary entries and fresh claims before implementation.'
        }))
    candidates.sort(key=lambda t: t[0])
    n = len(private)
    done, review = statuses['done'], statuses['review']
    own = Counter(f['status'] for f in public.values() if f.get('user') == ACCOUNT)
    return {
        'private_count': n, 'catalog_timestamp': all_data.get('updated'), 'status_timestamp': status_data.get('updated'),
        'scope': module, 'private_intersection_by_upstream_status': dict(statuses),
        'private_intersection_by_credit': dict(credited), 'global_account_counts': dict(own),
        'private_done_pct': round(100 * done / n, 4) if n else 0,
        'private_done_or_review_pct': round(100 * (done + review) / n, 4) if n else 0,
        'private_not_done_or_review': n - done - review,
        'todo_blocked_by_snapshot_claim': blocked_by_claim,
        'unknown_statuses': sorted(unknown_statuses), 'candidate_count': len(candidates),
        'candidates': [v for _, v in candidates[:limit]],
        'warning': 'Read-only shortlist. Live claims and PRs can change; official client must recheck before each group of at most 10. Ranking is heuristic, not semantic or secondary-entry validation.'
    }


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--all-json', help='Local all.json (offline)')
    p.add_argument('--status-json', help='Local status.json (offline)')
    p.add_argument('--module', default='libduel_eng')
    p.add_argument('--limit', type=int, default=50)
    p.add_argument('--out', type=Path)
    args = p.parse_args()
    if args.limit < 1:
        p.error('--limit must be positive')
    if bool(args.all_json) != bool(args.status_json):
        p.error('Pass both local inputs or neither; do not mix snapshots')
    with (ROOT / 'knowledge/kb/function_index.csv').open(encoding='utf-8-sig', newline='') as f:
        kb = list(csv.DictReader(f))
    a, s = load('all.json', args.all_json), load('status.json', args.status_json)
    result = reconcile(kb, a, s, args.module, args.limit)
    result['input_mode'] = 'offline snapshot' if args.all_json else 'live URL'
    result['generated_at'] = dt.datetime.now(dt.timezone.utc).isoformat()
    if a.get('updated') != s.get('updated'):
        result['warning'] += ' Index timestamps differ; refetch before acting.'
    try:
        age = dt.datetime.now(dt.timezone.utc) - dt.datetime.fromisoformat(str(a['updated']).replace('Z', '+00:00'))
        if age.total_seconds() > 900:
            result['warning'] += ' Index is older than 15 minutes; refresh before claiming.'
    except (ValueError, KeyError, TypeError):
        result['warning'] += ' Index timestamp could not be verified.'
    encoded = json.dumps(result, indent=2, ensure_ascii=False) + '\n'
    if args.out:
        args.out.parent.mkdir(parents=True, exist_ok=True)
        args.out.write_text(encoded, encoding='utf-8')
    print(encoded, end='')


if __name__ == '__main__':
    main()
