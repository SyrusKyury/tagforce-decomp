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
E80AC=0xE80AC
E7FD8=0xE7FD8
A3174=0xA3174
REVALIDATE=0x48F78
REGISTER_RUNTIME_EFFECT=0xC14E4
STATS_UNKNOWN_FALLBACK=0xED250
STATS_NEXT_RECORD=0xEE264

# Private EffectKey namespace for self/instance-bound custom runtime effects.
# bit15 MUST remain clear because CMD36 uses it for attachment-domain selection.
EFFECTKEY_NAMESPACE_MASK=0x6000
EFFECTKEY_NAMESPACE_VALUE=0x6000
# bits 12..10 encode the backend stat operation; bits 9..0 are linker uid.
OP_ATK_ADD=1
OP_ATK_SUB=2
OP_DEF_ADD=3
OP_DEF_SUB=4
OP_BOTH_ADD=5
OP_BOTH_SUB=6
TEST_OP=OP_BOTH_ADD
TEST_UID=1
TEST_EFFECT_KEY=EFFECTKEY_NAMESPACE_VALUE | (TEST_OP<<10) | TEST_UID
TEST_CLASS=2  # vanilla ONLYFACETURN; Graceful Dice/Energy Drain family uses class 2
TEST_VALUE=500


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
def subu(rd,rs,rt): return op_r(rs,rt,rd,0,0x23)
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

def build_slot1():
    # Runtime-proven safe opponent-monster predicate from previous checkpoint.
    w=[
      addiu(29,29,-32), sw(31,28,29), sw(16,24,29), sw(17,20,29), sw(18,16,29),
      addu(16,4), addu(17,5), addu(18,6),
      lbu(8,2,16), andi(8,8,1), 0, 0,
      sltiu(8,18,5), 0, 0,
      addu(4,17), addu(5,18), jal(DF3F0), 0, 0, 0,
      addu(4,16), addu(5,17), addu(6,18), jal(E80AC), 0, 0, 0,
      addu(4,16), addu(5,17), addu(6,18), jal(E7FD8), 0, 0, 0,
      addiu(2,0,1), 0, 0,
      addiu(2,0,0),
      lw(31,28,29), lw(16,24,29), lw(17,20,29), lw(18,16,29), addiu(29,29,32), jr(31), 0
    ]
    FAIL=38; EP=39
    w[10]=beq(8,17,FAIL-(10+1)); w[13]=beq(8,0,FAIL-(13+1)); w[19]=beq(2,0,FAIL-(19+1))
    w[26]=beq(2,0,FAIL-(26+1)); w[33]=bne(2,0,FAIL-(33+1)); w[36]=beq(0,0,EP-(36+1))
    return emit(w), [17*4,24*4,31*4]

def build_slot0():
    # Fully native producer path: target persistence/revalidation are proven;
    # C14E4 emits vanilla CMD36. No pool write and no CMD36 hook.
    w=[
      addiu(29,29,-32), sw(31,28,29), sw(16,24,29), sw(17,20,29), sw(18,16,29),
      addu(16,4), addiu(5,0,0), addiu(6,29,12), jal(A3174), 0, 0, 0,
      lw(8,12,29), andi(17,8,0xff), srl(18,8,8), andi(18,18,0xff),
      addu(4,16), addu(5,17), addu(6,18), jal(REVALIDATE), 0, 0, 0,
      addu(4,16), addu(5,17), addu(6,18), addiu(7,0,TEST_EFFECT_KEY),
      addiu(8,0,TEST_CLASS), addiu(9,0,TEST_VALUE), jal(REGISTER_RUNTIME_EFFECT), 0,
      addiu(2,0,0), lw(31,28,29), lw(16,24,29), lw(17,20,29), lw(18,16,29), addiu(29,29,32), jr(31), 0
    ]
    DONE=31
    w[10]=beq(2,0,DONE-(10+1)); w[21]=beq(2,0,DONE-(21+1))
    return emit(w), [8*4,19*4,29*4]

def build_stats_fallback():
    # Entered ONLY after every vanilla class1-4 key comparison has failed at ED250.
    # Known vanilla keys never execute this extension.
    w=[]; labels={}; fixes=[]; reloc=[]
    def label(n): labels[n]=len(w)
    def br(kind,rs,rt,n): fixes.append((len(w),kind,rs,rt,n)); w.append(0); w.append(0)
    def jnext():
        reloc.append(len(w)*4); w.append(j(STATS_NEXT_RECORD)); w.append(0)

    # Namespace gate. Unknown non-custom vanilla key -> exact original no-op behavior.
    w += [andi(2,3,EFFECTKEY_NAMESPACE_MASK), addiu(4,0,EFFECTKEY_NAMESPACE_VALUE)]
    br('ne',2,4,'vanilla')
    # op = (key >> 10) & 7
    w += [srl(2,3,10), andi(2,2,7)]
    for op,name in [(OP_ATK_ADD,'atk_add'),(OP_ATK_SUB,'atk_sub'),(OP_DEF_ADD,'def_add'),(OP_DEF_SUB,'def_sub'),(OP_BOTH_ADD,'both_add'),(OP_BOTH_SUB,'both_sub')]:
        w += [addiu(4,0,op)]
        br('eq',2,4,name)
    label('vanilla'); jnext()
    label('atk_add'); w += [addu(17,17,16)]; jnext()
    label('atk_sub'); w += [subu(17,17,16)]; jnext()
    label('def_add'); w += [addu(21,21,16)]; jnext()
    label('def_sub'); w += [subu(21,21,16)]; jnext()
    label('both_add'); w += [addu(17,17,16), addu(21,21,16)]; jnext()
    label('both_sub'); w += [subu(17,17,16), subu(21,21,16)]; jnext()
    for idx,kind,rs,rt,n in fixes:
        off=labels[n]-(idx+1)
        w[idx]=beq(rs,rt,off) if kind=='eq' else bne(rs,rt,off)
    return emit(w), reloc

def main(inp,out):
    raw=bytearray(Path(inp).read_bytes()); input_sha=sha256(raw)
    shoff,es,hs=section_headers(raw); by={h['name']:h for h in hs}
    data,reltext,reldata=by['.data'],by['.rel.text'],by['.rel.data']
    phoff=struct.unpack_from('<I',raw,0x1c)[0]; ph=list(struct.unpack_from('<8I',raw,phoff))
    assert ph[0]==1 and ph[1]==BIAS and ph[3]==0xFC9B0
    assert (TEST_EFFECT_KEY & 0x8000)==0 and (TEST_EFFECT_KEY & 0x6000)==0x6000

    fallback_va=align(ph[5]); fallback,fallback_r26=build_stats_fallback()
    slot1_va=align(fallback_va+len(fallback)); slot1,slot1_r26=build_slot1()
    slot0_va=align(slot1_va+len(slot1)); slot0,slot0_r26=build_slot0()
    new_end=align(slot0_va+len(slot0))
    blob=bytearray(new_end-ph[5])
    for va,b in [(fallback_va,fallback),(slot1_va,slot1),(slot0_va,slot0)]: blob[va-ph[5]:va-ph[5]+len(b)]=b

    insert=BIAS+ph[4]; assert insert==by['.shstrtab']['offset']
    raw[insert:insert]=blob; n=len(blob); shoff+=n; struct.pack_into('<I',raw,0x20,shoff)
    for h in hs:
        if h['offset']>=insert and h['offset']!=0: h['offset']+=n
    data['size']+=n
    struct.pack_into('<8I',raw,phoff,ph[0],ph[1],ph[2],ph[3],new_end,new_end,ph[6],ph[7])

    # Find Dian Keto in relocated group0.
    entry_va=entry_idx=None
    for i in range(GROUP0_COUNT):
        va=GROUP0_BASE+i*24
        if struct.unpack_from('<I',raw,BIAS+va)[0]==DIAN_KETO_ID: entry_va,entry_idx=va,i; break
    assert entry_va is not None
    old_pkg=struct.unpack_from('<6I',raw,BIAS+entry_va)
    struct.pack_into('<6I',raw,BIAS+entry_va,DIAN_KETO_ID,slot0_va,slot1_va,0,0,SELECT_ONE)

    # Single engine extension seam: vanilla unknown-key no-op branch -> custom EffectKey fallback.
    orig0,orig1=struct.unpack_from('<II',raw,BIAS+STATS_UNKNOWN_FALLBACK)
    # ED250: b EE264; ED254: nop
    expected_b=op_i(0x04,0,0,(STATS_NEXT_RECORD-(STATS_UNKNOWN_FALLBACK+4))//4)
    assert orig0==expected_b,(hex(orig0),hex(expected_b)); assert orig1==0
    struct.pack_into('<I',raw,BIAS+STATS_UNKNOWN_FALLBACK,j(fallback_va))
    # keep original NOP delay slot

    def insert_tail(sec,payload):
        # Insert at the end of a non-alloc relocation section.  Crucially,
        # e_shoff moves ONLY when bytes are inserted before the section-header
        # table.  The old V2 builder incremented e_shoff unconditionally,
        # making section headers overlap .rel.text/.rel.data.
        nonlocal raw,shoff
        if not payload:
            return
        pos=sec['offset']+sec['size']
        m=len(payload)
        raw[pos:pos]=payload
        if pos <= shoff:
            shoff += m
            struct.pack_into('<I',raw,0x20,shoff)
        for h in hs:
            if h is not sec and h['offset']>=pos and h['offset']!=0:
                h['offset']+=m
        sec['size']+=m

    # Reuse any relocation that already exists at a patched word.  In particular,
    # the relocated Dian Keto slot0 already has one R_MIPS_32 in the runtime-proven
    # base.  Duplicating it would ask the loader to relocate the same word twice.
    existing_text_relocs=set(struct.unpack_from('<II',raw,reltext['offset']+i) for i in range(0,reltext['size'],8))
    existing_data_relocs=set(struct.unpack_from('<II',raw,reldata['offset']+i) for i in range(0,reldata['size'],8))

    wanted_text=[(STATS_UNKNOWN_FALLBACK,R_MIPS_26)]
    wanted_data=[(entry_va+4,R_MIPS_32),(entry_va+8,R_MIPS_32)]
    wanted_data += [(fallback_va+o,R_MIPS_26) for o in fallback_r26]
    wanted_data += [(slot1_va+o,R_MIPS_26) for o in slot1_r26]
    wanted_data += [(slot0_va+o,R_MIPS_26) for o in slot0_r26]
    text_relocs=[r for r in wanted_text if r not in existing_text_relocs]
    data_relocs=[r for r in wanted_data if r not in existing_data_relocs]
    insert_tail(reltext,b''.join(struct.pack('<II',o,t) for o,t in text_relocs))
    insert_tail(reldata,b''.join(struct.pack('<II',o,t) for o,t in data_relocs))
    for h in hs: write_header(raw,shoff,es,h)
    Path(out).write_bytes(raw); final=Path(out).read_bytes()

    # Static invariants.
    sh2,es2,hs2=section_headers(final); by2={h['name']:h for h in hs2}
    assert struct.unpack_from('<6I',final,BIAS+entry_va)==(DIAN_KETO_ID,slot0_va,slot1_va,0,0,SELECT_ONE)
    assert struct.unpack_from('<I',final,BIAS+STATS_UNKNOWN_FALLBACK)[0]==j(fallback_va)
    assert struct.unpack_from('<I',final,BIAS+STATS_UNKNOWN_FALLBACK+4)[0]==0
    for va,b in [(fallback_va,fallback),(slot1_va,slot1),(slot0_va,slot0)]: assert final[BIAS+va:BIAS+va+len(b)]==b
    rt,rd=by2['.rel.text'],by2['.rel.data']
    rts=set(struct.unpack_from('<II',final,rt['offset']+i) for i in range(0,rt['size'],8))
    rds=set(struct.unpack_from('<II',final,rd['offset']+i) for i in range(0,rd['size'],8))
    for r in text_relocs: assert r in rts
    for r in data_relocs: assert r in rds
    ph2=struct.unpack_from('<8I',final,struct.unpack_from('<I',final,0x1c)[0]); assert ph2[4]==new_end and ph2[5]==new_end and ph2[3]==0xFC9B0

    # Strong ELF/relocation-layout audit.  In the known-good TF1 layout, the
    # section header table ends exactly where .rel.text begins.  All original
    # relocation records must remain byte-for-byte intact, with only our new
    # entries appended.
    final_sh_end = sh2 + len(hs2)*es2
    assert final_sh_end == by2['.rel.text']['offset'], (hex(final_sh_end), hex(by2['.rel.text']['offset']))

    # Original relocation arrays from the input, before any mutation.
    input_raw = Path(inp).read_bytes()
    ish, ies, ihs = section_headers(bytearray(input_raw))
    iby = {h['name']:h for h in ihs}
    irt, ird = iby['.rel.text'], iby['.rel.data']
    old_rt = [struct.unpack_from('<II',input_raw,irt['offset']+i) for i in range(0,irt['size'],8)]
    old_rd = [struct.unpack_from('<II',input_raw,ird['offset']+i) for i in range(0,ird['size'],8)]
    new_rt = [struct.unpack_from('<II',final,rt['offset']+i) for i in range(0,rt['size'],8)]
    new_rd = [struct.unpack_from('<II',final,rd['offset']+i) for i in range(0,rd['size'],8)]
    assert new_rt[:len(old_rt)] == old_rt
    assert new_rt[len(old_rt):] == text_relocs
    assert new_rd[:len(old_rd)] == old_rd
    assert new_rd[len(old_rd):] == data_relocs
    assert max(o for o,t in new_rt) < ph2[5]
    assert max(o for o,t in new_rd) < ph2[5]

    report={
      'input':str(inp),'input_sha256':input_sha,'output':str(out),'output_sha256':sha256(final),
      'card_id':DIAN_KETO_ID,'entry_va':hex(entry_va),'group0_index':entry_idx,
      'old_package':[hex(x) for x in old_pkg[1:]],'new_package':[hex(slot0_va),hex(slot1_va),'0x0','0x0',hex(SELECT_ONE)],
      'architecture':{
        'effectkey_namespace':'0x6000-0x7fff (bit15 clear)',
        'effectkey_encoding':'0x6000 | (stat_op << 10) | uid10',
        'scope':'class 1-4 self/instance-bound runtime effects only in this checkpoint',
        'producer':'native C14E4 -> native CMD36 -> native d8d2c; no command hook, no custom record fields',
        'single_engine_patch':'ED250, the existing class1-4 unknown-key no-op fallback, redirected once to generic EffectKey dispatcher',
        'vanilla_transparency':'known vanilla keys branch to their original formulas before ED250 and never execute custom dispatcher; unknown non-0x6xxx/0x7xxx keys reproduce original no-op',
        'ops':{'1':'ATK += value','2':'ATK -= value','3':'DEF += value','4':'DEF -= value','5':'ATK += value; DEF += value','6':'ATK -= value; DEF -= value'}
      },
      'probe':{'effect_key':hex(TEST_EFFECT_KEY),'op':'BOTH_ADD','uid':TEST_UID,'class':TEST_CLASS,'value':TEST_VALUE},
      'expected_live_behavior':'select opponent monster; native runtime record is created; displayed ATK/DEF each +500; no LP gain; duel remains stable',
      'patch_site':hex(STATS_UNKNOWN_FALLBACK),'fallback_va':hex(fallback_va),'new_memsz':hex(new_end),
      'text_relocations_added':len(text_relocs),'data_relocations_added':len(data_relocs),'reused_existing_relocations':[hex(entry_va+4)+' R_MIPS_32' if (entry_va+4,R_MIPS_32) in existing_data_relocs else None],
      'static_verification':'PASS_ELF_LAYOUT_AND_RELOCATION_PREFIX_AUDIT_V3'
    }
    Path(str(out)+'.json').write_text(json.dumps(report,indent=2)+'\n')
    print(json.dumps(report,indent=2))

if __name__=='__main__':
    if len(sys.argv)!=3: raise SystemExit(f'usage: {sys.argv[0]} INPUT OUTPUT')
    main(sys.argv[1],sys.argv[2])
