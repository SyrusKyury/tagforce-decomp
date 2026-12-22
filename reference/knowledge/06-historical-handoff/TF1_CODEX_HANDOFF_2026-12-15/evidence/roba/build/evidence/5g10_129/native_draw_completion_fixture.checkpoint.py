#!/usr/bin/env python3
"""Shared original-MIPS fixture for incremental draw-frame completion tests."""
from pathlib import Path
import hashlib, struct, sys
from unicorn import Uc, UC_ARCH_MIPS, UC_MODE_MIPS32, UC_MODE_LITTLE_ENDIAN, UC_HOOK_CODE, UC_HOOK_MEM_WRITE
from unicorn.mips_const import *
ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'scripts/codex'))
from inventory_native_queue import EU_SHA256
binary = (ROOT / 'originals/gmodule/libduel_eng.prx').read_bytes()
assert hashlib.sha256(binary).hexdigest() == EU_SHA256
sh = struct.unpack_from('<I', binary, 32)[0]
sections = [struct.unpack_from('<10I', binary, sh + 40*i) for i in range(struct.unpack_from('<H', binary, 48)[0])]
u = Uc(UC_ARCH_MIPS, UC_MODE_MIPS32 | UC_MODE_LITTLE_ENDIAN)
u.ctl_set_cpu_model(UC_CPU_MIPS32_24KF)
u.mem_map(0, 0x120000)
u.mem_map(0x200000, 0x10000)
for s in sections:
    if s[2] & 2 and s[1] != 8:
        u.mem_write(s[3], binary[s[4]:s[4]+s[5]])
def word(addr): return struct.unpack('<I', u.mem_read(addr, 4))[0]
def put(addr, value): u.mem_write(addr, struct.pack('<I', value))
STOP, STACK = 0x203000, 0x208000
USE_OUTER_PUMP=False
DEPENDENCY_LEVEL=0
executed=set()
kind=0
category=0
snapshot_queries={}
calls=[];summons=[];dispatches=[];capacity=1;permission=1;blocked=0;cost=0;barrier=0
ROW=0x1082F4
BASE=0x10E4EC
assert struct.unpack('<6I',u.mem_read(ROW,24))==(6092,0x9A8BC,0,0x678B8,0x5C4D8,0xA8C30)
def hook(uc,pc,size,data):
 executed.add(pc)
 regs=(UC_MIPS_REG_A0,UC_MIPS_REG_A1,UC_MIPS_REG_A2,UC_MIPS_REG_A3)
 endpoints=(0x64C28,0x5B564,0xFC150,0xE2BB0,0xD8574,0xF7644,0xF7650,0x47BB0,0xB9924,0xAA018,0x4A42C,0x65EE4,0x45960,0xFC1E8,0xBD268,0xBCCF4,0xCD700,0x3B24,0xDF3F0,0xDF584,0xAA7FC,0xC08B0,0x66ED0,0x486FC,0x65BF0,0x21BE4,0xFC108)
 endpoints += (0xFC0F0,0xFC158,0xEA298,0xE0C90,0xE0988,0xDAF9C,0xE2354,0xE0F04,0xDDB88)
 native_at={0x65BF0:1,0x486FC:2,0x47BB0:3,0x66ED0:4}
 if pc in endpoints and DEPENDENCY_LEVEL<native_at.get(pc,99):
  args=tuple(uc.reg_read(r) for r in regs);calls.append((pc,args))
  if pc==0xFC0F0:value=kind
  elif pc in (0xFC158,0xEA298,0xE0C90,0xE0988,0xDAF9C,0xE2354,0xE0F04,0xDDB88):value=snapshot_queries.get((pc,args[:3]),snapshot_queries.get((pc,args[0]),snapshot_queries.get(pc,0)))
  elif pc==0x64C28:value=blocked
  elif pc==0x5B564:value=cost
  elif pc==0xFC150:value=1
  elif pc==0xE2BB0:value=capacity
  elif pc==0xD8574:value=permission
  elif pc==0xB9924:value=0
  elif pc==0xBCCF4:value=barrier
  elif pc==0x47BB0:value=0
  elif pc==0xFC108:value=category
  elif pc==0x65BF0:value=1
  elif pc==0x21BE4:
   summons.append((args,word(args[1])));value=0
  elif pc in (0xAA018,0x4A42C,0x65EE4,0x45960,0xFC1E8,0xBD268,0xCD700,0x3B24,0xDF3F0,0xDF584,0xAA7FC,0xC08B0,0x66ED0,0x486FC):value=0
  elif pc==0xF7650:
   assert args[2]==24
   uc.mem_write(args[0],bytes(uc.mem_read(args[1],24)));value=args[0]
  elif pc==0xF7644:
   assert args[1]==24
   uc.mem_write(args[0],b'\0'*args[1]);value=args[0]
  else:value=0
  uc.reg_write(UC_MIPS_REG_V0,value);uc.reg_write(UC_MIPS_REG_PC,uc.reg_read(UC_MIPS_REG_RA));return
 if pc==0x49744:dispatches.append((uc.reg_read(UC_MIPS_REG_A0),uc.reg_read(UC_MIPS_REG_A1),word(0x10CF88)))
 if not any(lo<=pc<hi for lo,hi in ((0x65BF0,0x65EE4),(0x49808,0x4983C),(0x486FC,0x488E4),(0x48508,0x48640),(0x48688,0x486C4),(0x47A90,0x47D40),(0x66ED0,0x67424),(0x65AE0,0x65BF0),(0x654B0,0x65804),(0x49520,0x49808),(0x678B8,0x67910),(0x6779C,0x677A4),(0x48D74,0x48E78),(0x49BB0,0x49ECC),(0x4DE54,0x4DF78),(0x49B6C,0x49BB0),(0x5C4D8,0x5C6D4),(0x4AC60,0x4AE24),(0x4B028,0x4BA48),(0xA8C30,0xA8C58),(0x4A524,0x4A618),(0x4A800,0x4A920),(0x4AC4C,0x4AC60),(0x4BA48,0x4BDC8),(0x4D088,0x4DE54),(0x47D40,0x47E70),(0x4E0A0,0x4E140),(0x4DE24,0x4DE54),(0x9A8BC,0x9A980),(0xDF088,0xDF0FC))):raise AssertionError(hex(pc))

def write(uc,access,addr,size,value,data):
 assert 0x10C2AC<=addr<0x10C384 or 0x200000<=addr<0x210000 or 0x10C9E0<=addr<0x10CE60 or addr in (0x110454,0x10CE6C,0x10CFA0,0x10CF94,0x111CB4,0x111CEC,0x10CE70,0x10CE60,0x10CF78,0x10CF7C,0x10CF80,0x10CF84,0x10CF88,0x10CF8C,0x10CF90,0x10CFB4,0x10CFB0,0x10CE64,0x10CE68,0x10C9D1,0x10CF98,0x10CF9C,0x10D064,0x10D058,0x10D068,0x111D1C,0x10CFB4,0x10CF80),hex(addr)
u.hook_add(UC_HOOK_CODE,hook);u.hook_add(UC_HOOK_MEM_WRITE,write)
u.reg_write(UC_MIPS_REG_CP0_STATUS,u.reg_read(UC_MIPS_REG_CP0_STATUS)|(1<<29))
def invoke(pc,args):
 if USE_OUTER_PUMP and pc in (0x4AC60,0x4BA48):pc=0x4E0A0
 for r,v in zip((UC_MIPS_REG_A0,UC_MIPS_REG_A1,UC_MIPS_REG_A2,UC_MIPS_REG_A3),args):u.reg_write(r,v)
 saved=((UC_MIPS_REG_S0,0x1234),(UC_MIPS_REG_S1,0x5678),(UC_MIPS_REG_S2,0x9ABC),(UC_MIPS_REG_S3,0xDEF0),(UC_MIPS_REG_S4,0x9876),(UC_MIPS_REG_S5,0x2468),(UC_MIPS_REG_S6,0x1357),(UC_MIPS_REG_S7,0x8642),(UC_MIPS_REG_FP,0xACE0))
 for r,v in saved:u.reg_write(r,v)
 u.reg_write(UC_MIPS_REG_SP,STACK);u.reg_write(UC_MIPS_REG_RA,STOP)
 calls.clear();summons.clear();dispatches.clear();u.emu_start(pc,STOP,count=40000)
 assert u.reg_read(UC_MIPS_REG_PC)==STOP and u.reg_read(UC_MIPS_REG_SP)==STACK
 assert all(u.reg_read(r)==v for r,v in saved)
 return u.reg_read(UC_MIPS_REG_V0)
def reset():
 for p in (0,1):
  put(0x10E4EC+p*0xFAC,8000);put(0x10C088+p*4,0)
 put(0x10CE6C,0xABCDEF01);put(0x10CF94,0);put(0x111CB4,0)
 put(0x111C7C,0);put(0x10CE70,0);put(0x10CE60,0)
 u.mem_write(0x10C9E0,b'\xA5'*0x300)




def fixture(p,flip):
 reset();put(0x10CE68,0)
 if USE_OUTER_PUMP:
  put(0x10CF78,0);put(0x10CF80,0);put(0x10D064,0)
 for key,payload in ((258,0x11112222),(511,0x33334444)):
  assert invoke(0x49E40,(0x325017CC|(p<<31)|(flip<<24),key,payload))==1
 assert invoke(0x4E0A0 if USE_OUTER_PUMP else 0x4DE54,())==1
 u.mem_write(0x10C9D1,b'\0');put(0x111CB4,0)


def descriptor(k):return 6092|((k&1)<<13)|((k>>1)<<22)

def release_barrier():
 global barrier
 depth=word(0x10CE60);phase=word(0x10CF88)
 before=bytes(u.mem_read(0x10CCE0,24*depth))
 assert word(0x10CF84)==100
 barrier=1
 for _ in range(2):
  assert invoke(0x4BA48,())==1
  assert word(0x10CF84)==100 and word(0x10CE60)==depth and word(0x10CF88)==phase
  assert not summons and not dispatches
  assert bytes(u.mem_read(0x10CCE0,24*depth))==before
 barrier=0
 assert invoke(0x4BA48,())==1
 assert word(0x10CF84)==101 and word(0x10CE60)==depth and word(0x10CF88)==phase
 assert not summons and not dispatches
 assert bytes(u.mem_read(0x10CCE0,24*depth))==before

def finish_frames(p,kept,keys,requests,actual_dispatch):
 global barrier
 expected=list(reversed(kept));original_order=keys[:];pops=0;last_waited=False
 for step in range(120):
  if word(0x10CF80)==0:break
  phase=word(0x10CF84);depth=word(0x10CE60)
  if phase==100:
   release_barrier();continue
  if phase==103 and not last_waited:
   barrier=1
   for _ in range(2):
    assert invoke(0x4BA48,())==1
    assert word(0x10CF84)==103 and word(0x10CFB4)==1 and not summons and not dispatches
   barrier=0;last_waited=True
  result=invoke(0x4BA48,())
  if phase!=104:assert result==1
  requests.extend(summons);actual_dispatch.extend(dispatches)
  if phase==101:
   pops+=1
   assert word(0x10CE60)==depth-1 and word(0x10CF88)==0
   assert word(0x10CF84)==(1 if depth>1 else 103)
   if depth>1:
    # Controlled Hand reindex after nativepop,not a constructor-arrival model.
    keys.reverse()
    u.mem_write(BASE+p*0xFAC+0x120,struct.pack('<2I',*(descriptor(k) for k in keys)))
 else:raise AssertionError('natural frame cycle failed to finish')
 assert pops==len(kept) and word(0x10CE60)==0 and word(0x10CE70)==0
 assert word(0x10CFB4)==0 and word(0x10CF84)==104 and word(0x10CF88)==0
 assert len(requests)==len(expected) and len(actual_dispatch)==len(expected)
 for i,key in enumerate(expected):
  args,value=requests[i]
  assert args[0]==p and args[2:]==(1,6092<<16) and value==descriptor(key)
  order=original_order if i==0 else list(reversed(original_order))
  assert args[1]==BASE+p*0xFAC+0x120+4*order.index(key)
  depth=len(kept)-i;entry=0x10CCE0+24*(depth-1)
  assert actual_dispatch[i]==(entry,entry-24 if depth>1 else 0,128)
  assert word(entry+20)==(0x11112222 if key==258 else 0x33334444)

def run_cases(through="stage7",outer_pump=False):
 global capacity,permission,blocked,cost,barrier,USE_OUTER_PUMP
 assert not outer_pump or through=="complete"
 USE_OUTER_PUMP=outer_pump
 assert through in ("stage7","barrier","complete")
 scenarios=0
 for p in (0,1):
  for flip in (0,1):
   for current in (0,1):
    for choices in ((1,1),(0,1),(1,0),(0,0)):
     for reverse in (0,1):
      capacity=1;permission=1;blocked=0;cost=0;barrier=0
      if DEPENDENCY_LEVEL>=2:put(0x10C380,0x80000000)
      executed.clear()
      fixture(p,flip)
      keys=[511,258] if reverse else [258,511]
      for side in (0,1):
       put(0x10C088+4*side,1);put(BASE+side*0xFAC+12,2)
       u.mem_write(BASE+side*0xFAC+0x30,b'\0'*(11*20))
       u.mem_write(BASE+side*0xFAC+0x120,struct.pack('<2I',*(descriptor(k) for k in keys)))
      put(0x10C5A0,0);put(0x10C5A4,1);put(0x10CF80,0);put(0x111C60,current)
      put(0x10C084,current);put(0x110454,0);put(0x110444,0)
      for step in range(120):
       if word(0x10CF78)==0:break
       if word(0x10CF7C)==3 and word(0x10CF94)==1:
        entry=0x10CCE0+24*word(0x10CE64)
        key=(word(entry+4)>>6)&511
        put(0x111CB4,choices[(258,511).index(key)])
       assert invoke(0x4AC60,())==1
      else:raise AssertionError('selector did not exit')
      kept=[k for k,ok in zip((258,511),choices) if ok]
      if not kept:
       assert word(0x10CF80)==0
      else:
       requests=[];actual_dispatch=[];stages=[];tail_calls=[]
       for step in range(16):
        phase=word(0x10CF84)
        if phase==100:break
        stages.append(phase)
        assert invoke(0x4BA48,())==1
        requests.extend(summons);actual_dispatch.extend(dispatches)
        if phase==7:tail_calls.extend(calls)
       else:raise AssertionError('stage7 failed to reach100')
       selected=kept[-1];entry=0x10CCE0+24*(len(kept)-1)
       assert stages[-1]==7 and word(0x10CF84)==100
       assert len(requests)==1
       assert requests[0][0]==(p,BASE+p*0xFAC+0x120+4*keys.index(selected),1,6092<<16)
       assert requests[0][1]==descriptor(selected)
       assert actual_dispatch==[(entry,entry-24 if len(kept)>1 else 0,128)]
       assert word(entry+20)==(0x11112222 if selected==258 else 0x33334444)
       assert [pc for pc,_ in tail_calls]==[0xFC108,0xFC108]
       assert word(0x10CE60)==len(kept) and word(0x10CF88)==0
       if through in ("barrier","complete"):release_barrier()
       if through=="complete":finish_frames(p,kept,keys,requests,actual_dispatch)
      if USE_OUTER_PUMP:
       assert invoke(0x4E0A0,())==0 and not summons and not dispatches
      if kept and DEPENDENCY_LEVEL:
       assert 0x65BFC in executed and 0x49808 in executed
       if DEPENDENCY_LEVEL>=2:
        assert 0x4870C in executed
        flag=(16 if kind==23 else 8 if kind==22 else 0) if current==(p^flip) else 0
        assert word(0x10C380)==0x80000000|flag
       if DEPENDENCY_LEVEL>=3:assert 0x47BB0 in executed and 0x47A90 in executed and 0x47B1C in executed
       if DEPENDENCY_LEVEL>=4:assert 0x66EF0 in executed
      scenarios+=1
 return scenarios
