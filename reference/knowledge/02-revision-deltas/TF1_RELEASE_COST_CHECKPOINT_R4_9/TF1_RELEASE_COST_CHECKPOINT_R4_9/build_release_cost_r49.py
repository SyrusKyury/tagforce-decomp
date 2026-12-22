#!/usr/bin/env python3
import struct, hashlib, json, sys
from pathlib import Path
BIAS=0x60
R_MIPS_32=2
GROUP0_BASE=0x112910
GROUP0_COUNT=765
DIAN_KETO_ID=4348
RELEASE_FEASIBILITY=0x67BD8
RELEASE_ONE_SLOT3=0x5CB30

def sha(b): return hashlib.sha256(b).hexdigest()

def section_headers(raw):
    shoff=struct.unpack_from('<I',raw,0x20)[0]
    es,n,si=struct.unpack_from('<HHH',raw,0x2e)
    hs=[]
    for i in range(n):
        v=struct.unpack_from('<10I',raw,shoff+i*es)
        hs.append(dict(index=i,nameoff=v[0],type=v[1],flags=v[2],addr=v[3],offset=v[4],size=v[5],link=v[6],info=v[7],align=v[8],entsize=v[9]))
    st=hs[si]; names=raw[st['offset']:st['offset']+st['size']]
    for h in hs:
        e=names.find(b'\0',h['nameoff'])
        h['name']=names[h['nameoff']:e].decode() if e>=0 else ''
    return shoff,es,hs

def write_header(raw,shoff,es,h):
    struct.pack_into('<10I',raw,shoff+h['index']*es,h['nameoff'],h['type'],h['flags'],h['addr'],h['offset'],h['size'],h['link'],h['info'],h['align'],h['entsize'])

def rels(raw,sec):
    return [struct.unpack_from('<II',raw,sec['offset']+i) for i in range(0,sec['size'],8)]

def main(inp,out):
    raw=bytearray(Path(inp).read_bytes()); orig=bytes(raw)
    shoff,es,hs=section_headers(raw); by={h['name']:h for h in hs}
    rd=by['.rel.data']; rt=by['.rel.text']
    # Locate Dian Keto relocated group0 entry.
    entry=None
    for i in range(GROUP0_COUNT):
        va=GROUP0_BASE+i*24
        if struct.unpack_from('<I',raw,BIAS+va)[0]==DIAN_KETO_ID:
            entry=va; break
    assert entry is not None
    old=struct.unpack_from('<6I',raw,BIAS+entry)
    # This builder is intentionally layered on the live-proven safe-banish checkpoint.
    assert old[0]==DIAN_KETO_ID and old[1] and old[2] and old[5]==0xA4330, [hex(x) for x in old]
    assert old[3]==0 and old[4]==0, [hex(x) for x in old]
    new=(old[0],old[1],old[2],RELEASE_FEASIBILITY,RELEASE_ONE_SLOT3,old[5])
    struct.pack_into('<6I',raw,BIAS+entry,*new)

    existing=set(rels(raw,rd))
    wanted=[(entry+12,R_MIPS_32),(entry+16,R_MIPS_32)]
    newrels=[r for r in wanted if r not in existing]
    assert len(newrels)==2,newrels
    rd_prefix=bytes(raw[rd['offset']:rd['offset']+rd['size']])
    rt_prefix=bytes(raw[rt['offset']:rt['offset']+rt['size']])

    # Append relocation records to .rel.data. Correct ELF rule: shift e_shoff only if insertion is at/before it.
    pos=rd['offset']+rd['size']; payload=b''.join(struct.pack('<II',*r) for r in newrels); m=len(payload)
    raw[pos:pos]=payload
    if pos <= shoff:
        shoff += m; struct.pack_into('<I',raw,0x20,shoff)
    for h in hs:
        if h is not rd and h['offset']>=pos and h['offset']!=0:
            h['offset']+=m
    rd['size']+=m
    for h in hs: write_header(raw,shoff,es,h)
    Path(out).write_bytes(raw)

    final=Path(out).read_bytes(); sh2,es2,hs2=section_headers(final); by2={h['name']:h for h in hs2}; rd2=by2['.rel.data'];rt2=by2['.rel.text']
    assert struct.unpack_from('<6I',final,BIAS+entry)==new
    assert final[rd2['offset']:rd2['offset']+len(rd_prefix)]==rd_prefix
    assert final[rt2['offset']:rt2['offset']+len(rt_prefix)]==rt_prefix
    rdl=rels(final,rd2); rtl=rels(final,rt2)
    assert len(rdl)==len(set(rdl)); assert len(rtl)==len(set(rtl))
    for r in wanted: assert r in rdl
    # geometry audit
    sh_end=sh2+es2*len(hs2); overlaps=[]
    for h in hs2:
        if h['offset'] and h['size'] and h['type']!=8:
            a,b=h['offset'],h['offset']+h['size']
            if max(a,sh2)<min(b,sh_end): overlaps.append((h['name'],hex(a),hex(b)))
    assert not overlaps,overlaps
    report={
      'input':str(inp),'output':str(out),'input_sha256':sha(orig),'output_sha256':sha(final),
      'entry_va':hex(entry),'old_package':[hex(x) for x in old],'new_package':[hex(x) for x in new],
      'release_cost':{
        'slot2':hex(RELEASE_FEASIBILITY),'slot2_semantics':'E345C(effect_controller, 0xFFFF) > 0; at least one legal Release candidate',
        'slot3':hex(RELEASE_ONE_SLOT3),'slot3_semantics':'2DF0C(effect_controller, 0xFFFF, 1); exact-one native Release selector/commit',
        'selector_mode':8,'excluded_coord':'0xFFFF (none)','count':1,
      },
      'effect_after_cost':'unchanged from runtime-proven safe-banish checkpoint: select opponent monster and banish it',
      'relocations_added':[{'offset':hex(a),'type':t} for a,t in newrels],
      'audit':{'section_header_overlap':False,'relocation_duplicates':False,'original_rel_text_preserved':True,'original_rel_data_prefix_preserved':True}
    }
    Path(out+'.json').write_text(json.dumps(report,indent=2)+'\n')
    print(json.dumps(report,indent=2))
if __name__=='__main__':
    if len(sys.argv)!=3: raise SystemExit('usage: build_release_cost_r49.py INPUT_SAFE_BANISH_PRX OUTPUT')
    main(sys.argv[1],sys.argv[2])
