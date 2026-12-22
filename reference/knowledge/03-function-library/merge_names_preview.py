#!/usr/bin/env python3
"""Compare proposed TF1 names with existing upstream names; never overwrite existing entries."""
import argparse, json, pathlib
root=pathlib.Path(__file__).resolve().parent
p=argparse.ArgumentParser(description=__doc__)
p.add_argument("existing_names_json",type=pathlib.Path)
p.add_argument("--out",type=pathlib.Path,help="New merged output path. Omit for read-only report.")
a=p.parse_args()
existing=json.loads(a.existing_names_json.read_text(encoding="utf-8-sig"))
proposed=json.loads((root/"proposed_names_by_id.json").read_text(encoding="utf-8"))
conflicts={k:{"existing":existing[k],"proposed":v} for k,v in proposed.items() if k in existing and existing[k]!=v}
new={k:v for k,v in proposed.items() if k not in existing}
print(json.dumps({"new":len(new),"existing_unchanged":len(proposed)-len(new),"conflicts_for_manual_review":conflicts},indent=2,ensure_ascii=False))
if a.out:
    if a.out.resolve()==a.existing_names_json.resolve():p.error("Use a new output file, not the existing names file.")
    with a.out.open("x",encoding="utf-8") as f:
        json.dump({**existing,**new},f,ensure_ascii=False,indent=2)
        f.write("\n")
