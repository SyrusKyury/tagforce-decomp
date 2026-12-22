#!/usr/bin/env python3
import struct, hashlib, json, sys
from pathlib import Path

BIAS=0x60
R_MIPS_32=2
R_MIPS_26=4
GROUP0_BASE=0x112910
GROUP0_COUNT=765
DIAN_KETO_ID=4348
SELECT_ONE=0xA4330
DF3F0=0xDF3F0
A3174=0xA3174
REVALIDATE=0x48F78
REGISTER_RUNTIME_EFFECT=0xC14E4
DADC0=0xDADC0

# Central vanilla legality functions. We hook only their ABI entrypoints.
CAN_CHANGE_POSITION=0xE4418
CAN_CHANGE_POSITION_CONT=0xE4420
CAN_ATTACK=0xE4994
CAN_ATTACK_CONT=0xE499C
CAN_TRIBUTE_SUMMON=0xE2D74
CAN_TRIBUTE_SUMMON_CONT=0xE2D7C
COST_COUNT_DISPATCH=0x5BAB8
COST_COUNT_CONT=0x5BAC0
DISCARD_COST_SLOT2=0x67844
DISCARD_COST_SLOT3=0x5C440

# Non-stat EffectKey namespace. 0x6000 with stat opcode bits 12..10 = 0,
# so it is also transparent to the already-proven stat EffectKey dispatcher.
KEY_CANNOT_ATTACK=0x6001
KEY_CANNOT_CHANGE_POSITION=0x6002
KEY_CANNOT_TRIBUTE_SUMMON=0x6003
LIFETIME_CLASS=2  # runtime-proven: current turn / vanilla cleanup
VALUE=0

def align(v,a=16): return (v+a-1)&~(a-1)
def sha256(b): return hashlib.sha256(b).hexdigest()
def op_i(op,rs,rt,imm): return (op<<26)|(rs<<21)|(rt<<16)|(imm&0xffff)
def op_r(rs,rt,rd,sh,fn): return (rs<<21)|(rt<<16)|(rd<<11)|(sh<<6)|fn
def addiu(rt,rs,imm): return op_i(0x09,rs,rt,imm)
def andi(rt,rs,imm): return op_i(0x0c,rs,rt,imm)
def lbu(rt,off,base): return op_i(0x24,base,rt,off)
def lw(rt,off,base): return op_i(0x23,base,rt,off)
def sw(rt,off,base): return op_i(0x2b,base,rt,off)
def sltiu(rt,rs,imm): return op_i(0x0b,rs,rt,imm)
def beq(rs,rt,off): return op_i(0x04,rs,rt,off)
def bne(rs,rt,off): return op_i(0x05,rs,rt,off)
def addu(rd,rs,rt=0): return op_r(rs,rt,rd,0,0x21)
def srl(rd,rt,shamt): return op_r(0,rt,rd,shamt,0x02)
def jr(rs): return op_r(rs,0,0,0,0x08)
def jal(t): return (0x03<<26)|((t>>2)&0x03ffffff)
def j(t): return (0x02<<26)|((t>>2)&0x03ffffff)
def emit(ws): return b''.join(struct.pack('<I',x) for x in ws)

def section_headers(raw):
    shoff=struct.unpack_from('<I',raw,0x20)[0]
    es,n,si=struct.unpack_from('<HHH',raw,0x2e)
    hs=[]
    for i in range(n):
        v=struct.unpack_from('<10I',raw,shoff+i*es)
        hs.append(dict(index=i,nameoff=v[0],type=v[1],flags=v[2],addr=v[3],offset=v[4],size=v[5],link=v[6],info=v[7],align=v[8],entsize=v[9]))
    st=hs[si]; names=raw[st['offset']:st['offset']+st['size']]
    for h in hs:
        e=names.find(b'\0',h['nameoff']); h['name']=names[h['nameoff']:e].decode() if e>=0 else ''
    return shoff,es,hs

def write_header(raw,shoff,es,h):
    struct.pack_into('<10I',raw,shoff+h['index']*es,h['nameoff'],h['type'],h['flags'],h['addr'],h['offset'],h['size'],h['link'],h['info'],h['align'],h['entsize'])

def build_slot1_own_monster():
    # bool slot1(ctx, candidate_player, candidate_pos)
    # candidate must be controller's occupied Monster Zone. No targetability approximation.
    w=[
      addiu(29,29,-24), sw(31,20,29), sw(16,16,29), sw(17,12,29), sw(18,8,29),
      addu(16,4), addu(17,5), addu(18,6),
      lbu(8,2,16), andi(8,8,1),
      0, 0,
      sltiu(8,18,5), 0, 0,
      addu(4,17), addu(5,18), jal(DF3F0), 0,
      0,0,
      addiu(2,0,1), 0,0,
      addiu(2,0,0),
      lw(31,20,29), lw(16,16,29), lw(17,12,29), lw(18,8,29), addiu(29,29,24), jr(31), 0
    ]
    FAIL=24; EP=25
    # candidate_player must equal effect controller
    w[10]=bne(8,17,FAIL-(10+1))
    w[13]=beq(8,0,FAIL-(13+1))
    w[19]=beq(2,0,FAIL-(19+1))
    w[22]=beq(0,0,EP-(22+1))
    return emit(w), [17*4]

def build_slot0_three_restrictions():
    # slot0(ctx): resolve selected target, revalidate, then install 3 native class-2 records.
    # s0=ctx, s1=player, s2=pos
    w=[]; reloc=[]; fixes=[]; labels={}
    def label(n): labels[n]=len(w)
    def jalr(t): reloc.append(len(w)*4); w.append(jal(t)); w.append(0)
    def brz(rs,labelname): fixes.append((len(w),rs,labelname)); w.append(0); w.append(0)
    w += [addiu(29,29,-32), sw(31,28,29), sw(16,24,29), sw(17,20,29), sw(18,16,29)]
    w += [addu(16,4), addiu(5,0,0), addiu(6,29,12)]
    jalr(A3174); brz(2,'done')
    w += [lw(8,12,29), andi(17,8,0xff), srl(18,8,8), andi(18,18,0xff)]
    w += [addu(4,16),addu(5,17),addu(6,18)]
    jalr(REVALIDATE); brz(2,'done')
    for key in (KEY_CANNOT_ATTACK,KEY_CANNOT_CHANGE_POSITION,KEY_CANNOT_TRIBUTE_SUMMON):
        w += [addu(4,16),addu(5,17),addu(6,18),addiu(7,0,key),addiu(8,0,LIFETIME_CLASS),addiu(9,0,VALUE)]
        jalr(REGISTER_RUNTIME_EFFECT)
    label('done')
    w += [addiu(2,0,0),lw(31,28,29),lw(16,24,29),lw(17,20,29),lw(18,16,29),addiu(29,29,32),jr(31),0]
    for idx,rs,name in fixes:
        w[idx]=beq(rs,0,labels[name]-(idx+1))
    return emit(w),reloc

def build_bool_gate_wrapper(key, orig_sp_delta, orig_ra_off, continuation, arg_mode='same', deny_value=0):
    # Entry hook. If custom self-bound key is present, return false immediately.
    # Otherwise reconstruct exactly the two overwritten vanilla prologue instructions
    # and tail-jump to the original continuation.
    # arg_mode same: DADC0(orig a0, orig a1, key)
    # arg_mode tribute: DADC0(orig a1, orig a2, key)
    w=[]; reloc=[]; fixes=[]; labels={}
    def jalr(t): reloc.append(len(w)*4); w.append(jal(t)); w.append(0)
    def jrel(t): reloc.append(len(w)*4); w.append(j(t)); w.append(0)
    def label(n): labels[n]=len(w)
    def brnz(rs,n): fixes.append((len(w),rs,n)); w.append(0); w.append(0)
    # private wrapper frame; save original ABI args + caller RA
    w += [addiu(29,29,-24), sw(31,20,29), sw(4,16,29), sw(5,12,29), sw(6,8,29)]
    if arg_mode=='same':
        w += [lw(4,16,29), lw(5,12,29), addiu(6,0,key)]
    else:
        w += [lw(4,12,29), lw(5,8,29), addiu(6,0,key)]
    jalr(DADC0); brnz(2,'deny')
    # no custom restriction: restore exact original incoming state we care about
    w += [lw(4,16,29), lw(5,12,29), lw(6,8,29), lw(31,20,29), addiu(29,29,24)]
    # reproduce overwritten prologue
    w += [addiu(29,29,orig_sp_delta), sw(31,orig_ra_off,29)]
    jrel(continuation)
    label('deny')
    w += [addiu(2,0,deny_value), lw(31,20,29), addiu(29,29,24), jr(31), 0]
    for idx,rs,n in fixes:
        w[idx]=bne(rs,0,labels[n]-(idx+1))
    return emit(w),reloc

def build_custom_cost_count_dispatch():
    # Single engine seam for custom discard-cost metadata.
    # ABI matches vanilla 0x5BAB8: a0=EffectContext*, v0=discard count.
    # Current checkpoint has one generated entry; the final linker emits the same
    # dispatcher from an arbitrary sorted custom metadata set.
    # If no custom entry matches, reproduce the two overwritten vanilla instructions
    # and tail-jump to 0x5BAC0.
    w=[]; reloc=[]
    # v0 = ctx->card_id
    w += [op_i(0x25,4,2,0)]  # lhu v0,0(a0)
    w += [addiu(8,0,DIAN_KETO_ID)]
    # if v0 != t0 -> fallback (target idx 7)
    w += [bne(2,8,4), 0]
    w += [addiu(2,0,1), jr(31), 0]
    # fallback: original entry instructions
    w += [op_i(0x25,4,2,0), addiu(3,0,0x1A60)]
    reloc.append(len(w)*4); w += [j(COST_COUNT_CONT),0]
    return emit(w),reloc

def main(inp,out):
    raw=bytearray(Path(inp).read_bytes()); original=bytes(raw); input_sha=sha256(raw)
    shoff,es,hs=section_headers(raw); by={h['name']:h for h in hs}
    data,reltext,reldata=by['.data'],by['.rel.text'],by['.rel.data']
    phoff=struct.unpack_from('<I',raw,0x1c)[0]; ph=list(struct.unpack_from('<8I',raw,phoff))
    assert ph[0]==1 and ph[1]==BIAS and ph[3]==0xFC9B0

    # Validate central function prologues before patching.
    expected={
      CAN_CHANGE_POSITION:(addiu(29,29,-0x20),sw(31,0x1c,29)),
      CAN_ATTACK:(addiu(29,29,-0x20),sw(31,0x1c,29)),
      CAN_TRIBUTE_SUMMON:(addiu(29,29,-0x10),sw(31,0x0c,29)),
    }
    for va,(x,y) in expected.items():
        assert struct.unpack_from('<II',raw,BIAS+va)==(x,y),(hex(va),[hex(z) for z in struct.unpack_from('<II',raw,BIAS+va)])

    slot1,slot1_r=build_slot1_own_monster()
    slot0,slot0_r=build_slot0_three_restrictions()
    wp,wp_r=build_bool_gate_wrapper(KEY_CANNOT_CHANGE_POSITION,-0x20,0x1c,CAN_CHANGE_POSITION_CONT,'same')
    wa,wa_r=build_bool_gate_wrapper(KEY_CANNOT_ATTACK,-0x20,0x1c,CAN_ATTACK_CONT,'same',deny_value=1)
    wt,wt_r=build_bool_gate_wrapper(KEY_CANNOT_TRIBUTE_SUMMON,-0x10,0x0c,CAN_TRIBUTE_SUMMON_CONT,'tribute')
    wc,wc_r=build_custom_cost_count_dispatch()

    cur=align(ph[5]); layout=[]
    for name,b in [('wrap_position',wp),('wrap_attack',wa),('wrap_tribute',wt),('wrap_cost_count',wc),('slot1',slot1),('slot0',slot0)]:
        va=cur; layout.append((name,va,b)); cur=align(va+len(b))
    new_end=cur
    addrs={n:v for n,v,b in layout}
    blob=bytearray(new_end-ph[5])
    for n,v,b in layout: blob[v-ph[5]:v-ph[5]+len(b)]=b

    # Append code to end of alloc segment, before shstrtab.
    insert=BIAS+ph[4]; assert insert==by['.shstrtab']['offset']
    raw[insert:insert]=blob; amount=len(blob)
    if insert <= shoff:
        shoff += amount; struct.pack_into('<I',raw,0x20,shoff)
    for h in hs:
        if h['offset']>=insert and h['offset']!=0: h['offset']+=amount
    data['size']+=amount
    struct.pack_into('<8I',raw,phoff,ph[0],ph[1],ph[2],ph[3],new_end,new_end,ph[6],ph[7])

    # Find and replace Dian Keto package.
    entry_va=None
    for i in range(GROUP0_COUNT):
        va=GROUP0_BASE+i*24
        if struct.unpack_from('<I',raw,BIAS+va)[0]==DIAN_KETO_ID:
            entry_va=va; break
    assert entry_va is not None
    old_pkg=struct.unpack_from('<6I',raw,BIAS+entry_va)
    struct.pack_into('<6I',raw,BIAS+entry_va,DIAN_KETO_ID,addrs['slot0'],addrs['slot1'],DISCARD_COST_SLOT2,DISCARD_COST_SLOT3,SELECT_ONE)

    # Three fixed engine seams at clean function ABI entries.
    for src,name in [(CAN_CHANGE_POSITION,'wrap_position'),(CAN_ATTACK,'wrap_attack'),(CAN_TRIBUTE_SUMMON,'wrap_tribute')]:
        struct.pack_into('<II',raw,BIAS+src,j(addrs[name]),0)
    # Custom discard-count metadata seam.
    assert struct.unpack_from('<II',raw,BIAS+COST_COUNT_DISPATCH)==(op_i(0x25,4,2,0),addiu(3,0,0x1A60))
    struct.pack_into('<II',raw,BIAS+COST_COUNT_DISPATCH,j(addrs['wrap_cost_count']),0)

    def sec_reloc_set(sec):
        return set(struct.unpack_from('<II',raw,sec['offset']+i) for i in range(0,sec['size'],8))
    existing_text=sec_reloc_set(reltext); existing_data=sec_reloc_set(reldata)

    wanted_text=[(CAN_CHANGE_POSITION,R_MIPS_26),(CAN_ATTACK,R_MIPS_26),(CAN_TRIBUTE_SUMMON,R_MIPS_26),(COST_COUNT_DISPATCH,R_MIPS_26)]
    wanted_data=[(entry_va+4,R_MIPS_32),(entry_va+8,R_MIPS_32),(entry_va+12,R_MIPS_32),(entry_va+16,R_MIPS_32)]
    for (name,va,b), rels in zip(layout,[wp_r,wa_r,wt_r,wc_r,slot1_r,slot0_r]):
        wanted_data += [(va+o,R_MIPS_26) for o in rels]
    text_new=[r for r in wanted_text if r not in existing_text]
    data_new=[r for r in wanted_data if r not in existing_data]

    # Preserve original relocation byte prefixes for audit.
    reltext_prefix=bytes(raw[reltext['offset']:reltext['offset']+reltext['size']])
    reldata_prefix=bytes(raw[reldata['offset']:reldata['offset']+reldata['size']])

    def insert_tail(sec,payload):
        nonlocal raw,shoff
        if not payload:return
        pos=sec['offset']+sec['size']; m=len(payload)
        raw[pos:pos]=payload
        if pos <= shoff:
            shoff += m; struct.pack_into('<I',raw,0x20,shoff)
        for h in hs:
            if h is not sec and h['offset']>=pos and h['offset']!=0: h['offset']+=m
        sec['size']+=m

    insert_tail(reltext,b''.join(struct.pack('<II',*r) for r in text_new))
    insert_tail(reldata,b''.join(struct.pack('<II',*r) for r in data_new))
    for h in hs: write_header(raw,shoff,es,h)
    Path(out).write_bytes(raw); final=Path(out).read_bytes()

    # Reparse + aggressive audit.
    sh2,es2,hs2=section_headers(final); by2={h['name']:h for h in hs2}
    rt2,rd2=by2['.rel.text'],by2['.rel.data']
    assert final[rt2['offset']:rt2['offset']+len(reltext_prefix)]==reltext_prefix
    assert final[rd2['offset']:rd2['offset']+len(reldata_prefix)]==reldata_prefix
    assert struct.unpack_from('<6I',final,BIAS+entry_va)==(DIAN_KETO_ID,addrs['slot0'],addrs['slot1'],DISCARD_COST_SLOT2,DISCARD_COST_SLOT3,SELECT_ONE)
    for src,name in [(CAN_CHANGE_POSITION,'wrap_position'),(CAN_ATTACK,'wrap_attack'),(CAN_TRIBUTE_SUMMON,'wrap_tribute')]:
        assert struct.unpack_from('<II',final,BIAS+src)==(j(addrs[name]),0)
    assert struct.unpack_from('<II',final,BIAS+COST_COUNT_DISPATCH)==(j(addrs['wrap_cost_count']),0)
    for n,v,b in layout: assert final[BIAS+v:BIAS+v+len(b)]==b
    # geometry: sh headers must not overlap any section payload
    sh_end=sh2+es2*len(hs2)
    overlaps=[]
    for h in hs2:
        if h['offset'] and h['size'] and h['type']!=8:
            a,b=h['offset'],h['offset']+h['size']
            if max(a,sh2)<min(b,sh_end): overlaps.append((h['name'],hex(a),hex(b)))
    assert not overlaps,overlaps
    # relocation uniqueness and presence
    def rels(sec): return [struct.unpack_from('<II',final,sec['offset']+i) for i in range(0,sec['size'],8)]
    rtl=rels(rt2); rdl=rels(rd2)
    assert len(rtl)==len(set(rtl)); assert len(rdl)==len(set(rdl))
    for r in wanted_text: assert r in rtl,r
    for r in wanted_data: assert r in rdl,r

    # Callsite audit counts from the supplied pristine disassembly (documented externally):
    # E4418=8 direct callers; E4994=2; E2D74=7. Entry interception covers all, including future indirect callers.
    report={
      'input':str(inp),'output':str(out),'input_sha256':input_sha,'output_sha256':sha256(final),
      'new_memsz':hex(new_end),'entry_va':hex(entry_va),
      'old_package':[hex(x) for x in old_pkg],
      'new_package':[hex(DIAN_KETO_ID),hex(addrs['slot0']),hex(addrs['slot1']),hex(DISCARD_COST_SLOT2),hex(DISCARD_COST_SLOT3),hex(SELECT_ONE)],
      'effectkeys':{
        'cannot_attack':hex(KEY_CANNOT_ATTACK),'cannot_change_position':hex(KEY_CANNOT_CHANGE_POSITION),'cannot_tribute_summon':hex(KEY_CANNOT_TRIBUTE_SUMMON),
        'class':LIFETIME_CLASS,'value':VALUE},
      'engine_seams':{
        'E4418':hex(addrs['wrap_position']),'E4994':hex(addrs['wrap_attack']),'E2D74':hex(addrs['wrap_tribute']),
        '5BAB8_cost_count':hex(addrs['wrap_cost_count'])},
      'discard_cost':{'count':1,'slot2':hex(DISCARD_COST_SLOT2),'slot3':hex(DISCARD_COST_SLOT3)},
      'layout':{n:hex(v) for n,v,b in layout},
      'relocations_added':{'text':len(text_new),'data':len(data_new)},
      'audit':{'section_overlap':False,'relocation_duplicates':False,'original_relocation_prefixes_preserved':True}
    }
    Path(out+'.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
    print(json.dumps(report,indent=2))

if __name__=='__main__':
    if len(sys.argv)!=3: raise SystemExit('usage: build.py INPUT OUTPUT')
    main(sys.argv[1],sys.argv[2])
