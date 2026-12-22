#!/usr/bin/env python3
"""Read-only, offline TF1 reverse engineering knowledge base."""
import argparse, csv, json, pathlib, sys
from collections import Counter

ROOT=pathlib.Path(__file__).resolve().parent
BASE=0x09E6B800

def load():
    with (ROOT/"functions.jsonl").open(encoding="utf-8") as f:
        return [json.loads(x) for x in f if x.strip()]

def lookup(rows, query, module):
    q=query.strip().lower()
    if ":" in q:
        m,a=q.split(":",1)
        try:a=f"{int(a,16):08x}"
        except ValueError:return []
        return [r for r in rows if r["function_id"].lower()==f"{m}:{a}"]
    try:
        v=int(q,16)
    except ValueError:
        return [r for r in rows if r.get("contract") and r["contract"]["proposed_name"].lower()==q]
    return [r for r in rows if r["module"].lower()==module.lower() and (int(r["offset"],16)==v or int(r["address"],16)==v)]

def compact(r):
    c=r.get("contract")
    return {"function_id":r["function_id"],"offset":r["offset"],"semantic_status":r["semantic_status"],
            "name":c["proposed_name"] if c else None,
            "registrations":len(r["native_slot_registrations"]),
            "enumerators":len(r["candidate_enumerator_registrations"]),
            "events":len(r["event_site_associations"]),
            "source_evidence_links":len(r["source_evidence_links"])}

def emit(obj):
    print(json.dumps(obj,ensure_ascii=False,indent=2))

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    sub=parser.add_subparsers(dest="cmd",required=True)
    s=sub.add_parser("function",help="Look up module-relative offset, absolute address, upstream ID or proposed name.")
    s.add_argument("query");s.add_argument("--module",default="libduel_eng");s.add_argument("--compact",action="store_true")
    s=sub.add_parser("card",help="Find original registration references for a decimal card ID.")
    s.add_argument("card_id",type=int)
    s=sub.add_parser("event",help="Search native event associations by adapter label, numeric code or site.")
    s.add_argument("query")
    s=sub.add_parser("search",help="Search names, reviewed contracts, and source evidence references.")
    s.add_argument("query");s.add_argument("--limit",type=int,default=30);s.add_argument("--reviewed",action="store_true")
    s=sub.add_parser("reviewed",help="List reviewed source contracts.")
    s.add_argument("--topic")
    s=sub.add_parser("region",help="Filter duel-engine entries by US–EU classification; use --reviewed for reviewed EU contracts.")
    s.add_argument("match_class",choices=["UNPAIRED","RELATED_ONLY","PROBABLE","STRONG_EQUIVALENT","EXACT_LAYOUT","NON_EXACT"])
    s.add_argument("--reviewed",action="store_true");s.add_argument("--limit",type=int,default=50)
    s=sub.add_parser("command",help="Look up an opcode in distinct native command namespaces.")
    s.add_argument("opcode")
    sub.add_parser("stats")
    args=parser.parse_args()
    rows=load()
    if args.cmd=="function":
        results=lookup(rows,args.query,args.module)
        emit([compact(r) if args.compact else r for r in results])
        return 0 if results else 1
    if args.cmd=="card":
        ident=str(args.card_id)
        res=[]
        for r in rows:
            a=[x for x in r["native_slot_registrations"] if x["card_id"]==ident]
            b=[x for x in r["candidate_enumerator_registrations"] if x["card_id"]==ident]
            if a or b:res.append(dict(compact(r),matches=a,enumerator_matches=b))
        emit(res);return 0 if res else 1
    if args.cmd=="event":
        q=args.query.casefold()
        res=[]
        for r in rows:
            hits=[x for x in r["event_site_associations"] if any(q in str(x[k]).casefold() for k in ("lua_event","numeric_code","site","boundary"))]
            if hits:res.append(dict(compact(r),matches=hits))
        emit(res);return 0 if res else 1
    if args.cmd=="search":
        q=args.query.casefold()
        res=[compact(r) for r in rows if (not args.reviewed or r["contract"]) and q in json.dumps(r,ensure_ascii=False).casefold()]
        emit({"total_matches":len(res),"results":res[:max(0,args.limit)]});return 0 if res else 1
    if args.cmd=="reviewed":
        emit([compact(r) for r in rows if r["contract"] and (not args.topic or args.topic==r["contract"]["topic"])]);return 0
    if args.cmd=="region":
        with (ROOT/"regional_function_crosswalk.csv").open(encoding="utf-8") as f: q=list(csv.DictReader(f))
        q=[r for r in q if (r["match_class"]==args.match_class or (args.match_class=="NON_EXACT" and r["match_class"]!="EXACT_LAYOUT")) and (not args.reviewed or r["semantic_status"]=="source_contract_reviewed")]
        emit({"total_matches":len(q),"results":q[:max(0,args.limit)]});return 0
    if args.cmd=="command":
        try: target=int(args.opcode,16)
        except ValueError: return 1
        with (ROOT/"command_namespace_crosswalk.csv").open(encoding="utf-8") as f: q=[r for r in csv.DictReader(f) if int(r["opcode"],16)==target]
        emit(q);return 0 if q else 1
    if args.cmd=="stats":
        emit({"functions":len(rows),"semantic_status":dict(Counter(r["semantic_status"] for r in rows)),
              "modules":dict(Counter(r["module"] for r in rows)),
              "native_slot_registrations":sum(len(r["native_slot_registrations"]) for r in rows),
              "candidate_enumerator_registrations":sum(len(r["candidate_enumerator_registrations"]) for r in rows),
              "source_evidence_links":sum(len(r["source_evidence_links"]) for r in rows)})
        return 0

if __name__=="__main__":
    sys.exit(main())
