#!/usr/bin/env python3
"""Original post-move admission, array sources and action FIFO; private EU only."""
import native_pending_cases as n
f=n.f;q=n.q;enable=n.enable;call=n.call;ACTION=n.ACTION
NEW_RANGES=((0x1F938,0x200D0),(0xE0B38,0xE0BA4),(0x68FB8,0x6900C),
 (0xE9078,0xE91C0),(0xE96C0,0xE9810),(0xDF9F4,0xDFAD0),(0xDFB10,0xDFBEC),
 (0xD90E4,0xD9390),(0xD7BA0,0xD7E64),(0xDAAC8,0xDAB1C),(0xDAB78,0xDAC0C),(0xDADC0,0xDAE10),(0xCBE20,0xCBED0),(0xD8E90,0xD8ED4),
 (0xE0620,0xE0650),(0xD8C38,0xD8D2C),(0xDE84C,0xDEA14),(0xCB5D4,0xCB8F0),
 (0x486CC,0x486FC),(0xCD700,0xCD7D8),(0xCE07C,0xCE2D4))
f.EXTRA_CODE_RANGES=NEW_RANGES
for pc in (0x66700,0xE0B38,0x49E40,0xD8914,0xB8C28,0xC14B4,0xC4E64,0xEEA24,0xEEA04,
           0xD90E4,0xD8AE0,0xD8E90,0xD8C38,0xDAAC8,0xDAB78,0xDAF0C,0xF7468,0xEA4DC,0x22D68):
 f.EXTRA_ENDPOINTS[pc]=1 if pc in (0x49E40,0xD8914,0xB8C28) else 0

def setup():
 n.setup()
 for p in (0,1):f.put(f.BASE+p*0xFAC,8000)
 for addr in (0x10CE60,0x10CE70,0x10CF80,0x10CF78,0x111C7C,0x111CF4,0x10D8C8):f.put(addr,0)
 f.COPY_SIZES={8,24,28}
 f.u.mem_write(0x10C2AC,b'\0'*0xD8)
 f.EXTRA_WRITE_RANGES+=((0x111CF4,0x111CF8),(0x10D0C0,0x10D8DC),(0x111CF4,0x111CF8),(0x110C58,0x111C58))

def actor(p=0,slot=2,key=258,cid=6550,origin=6092,flags=4,phase=9,active=1,status=0):
 n.action(p,slot,key,1,1,phase,origin,flags)
 f.put(ACTION,(f.word(ACTION)&~(8191<<8))|(cid<<8))
 q.field(p,slot,cid,active,status)
 f.put(f.BASE+p*0xFAC+0x30+20*slot,(f.descriptor(key)&~8191)|cid)

def field_admission():
 enable(0xE0B38);ncase=0
 for p in (0,1):
  for slot in range(11):
   for active in (0,1,2):
    for flags in (0,2,32,34):
     setup();q.field(p,slot,6092,active,flags)
     assert call(0xE0B38,(p,slot))==int(active!=0 and not flags&2)
     ncase+=1
 return ncase

def phase9_gate():
 enable(0x1F324,0xE0B38);ncase=0
 for p in (0,1):
  for busy in (0,1):
   for active in (0,1):
    for status in (0,2):
     setup();actor(p,active=active,status=status);f.snapshot_queries[0x66700]=busy
     assert call(0x1F324,())==0
     assert f.u.mem_read(ACTION+24,1)[0]==(9 if busy else 10)
     requests=[a for pc,a in f.calls if pc==0x49E40]
     assert bool(requests)==bool(not busy and active and not status&2)
     ncase+=1
 return ncase

def special_predicates():
 enable(0x1F324,0xE0B38);ncase=0
 for cid,origin,flags,accepted in [(6550,6092,4,1),(6092,6092,4,0),(5879,6092,4,0),(5879,6092,0x24,1),
  (6802,6092,4,0),(6802,6802,4,1),(6410,6410,4,1),(6410,6410,0x24,0),
  (6734,6092,4,0),(6734,6092,5,1),(6661,6668,4,1),(6661,6092,4,0)]:
  for p in (0,1):
   for key in (258,511):
    setup();actor(p,key=key,cid=cid,origin=origin,flags=flags)
    call(0x1F324,())
    requests=[a for pc,a in f.calls if pc==0x49E40]
    assert bool(requests)==bool(accepted),(cid,origin,flags,requests)
    if accepted:
     assert requests[0][0]==0x10200000|(p<<31)|(2<<16)|cid
     assert requests[0][1]==key
     assert requests[0][2]&511==key
    ncase+=1
 return ncase

def native_condition():
 enable(0x68FB8);ncase=0
 for p in (0,1):
  for left in (0,1):
   for right in (0,1,3):
    setup();ctx=bytearray(24);f.struct.pack_into('<H',ctx,0,6550);ctx[2]=p
    f.u.mem_write(0x201400,bytes(ctx));f.snapshot_queries[0xD8914]=left;f.snapshot_queries[0xB8C28]=right
    assert call(0x68FB8,(0x201400,))==int(bool(left and right))
    assert [a[:2] for pc,a in f.calls if pc==0xD8914]==[(p,1-p)]
    assert bool([1 for pc,a in f.calls if pc==0xB8C28])==bool(left)
    ncase+=1
 return ncase

def actual_g1():
 enable(0x1F324,0xE0B38,0x49E40,0x68FB8);ncase=0
 for p in (0,1):
  for key in (258,511):
   for condition in (0,1):
    setup();actor(p,key=key,status=0x80);f.snapshot_queries[0xD8914]=condition
    call(0x1F324,())
    assert f.word(0x10CE70)==condition,(p,key,condition,f.calls)
    if condition:
     entry=bytes(f.u.mem_read(0x10C9E0,24))
     assert f.struct.unpack_from('<H',entry)[0]==6550
     assert (f.struct.unpack_from('<H',entry,4)[0]>>6)&511==key
    ncase+=1
 for p in (0,1):
  setup();actor(p,status=0x80);f.put(f.BASE+p*0xFAC,0)
  call(0x1F324,())
  assert f.word(0x10CE70)==0 and not any(pc==0xD8914 for pc,a in f.calls)
  ncase+=1
 setup();actor(key=258,status=0x80);call(0x1F324,())
 actor(slot=3,key=511,status=0x80);call(0x1F324,())
 assert f.word(0x10CE70)==2
 assert [(f.struct.unpack('<H',f.u.mem_read(0x10C9E0+24*i+4,2))[0]>>6)&511 for i in range(2)]==[258,511]
 ncase+=1
 return ncase

ZONES={14:(0x14,0x710,0xE9118),15:(0x1C,0xA80,0xE9770),12:(0x18,0x620,0xDFB10),13:(0x10,0x3A0,0xDF9F4)}
def array_delete(zone):
 enable(0xDE644,0xDE664);countoff,offset,pc=ZONES[zone];cases=0
 for p in (0,1):
  for count in (0,1,2,5):
   for index in range(count+1):
    setup();values=[f.descriptor(258+i) for i in range(count)]
    f.put(f.BASE+p*0xFAC+countoff,count)
    if values:f.u.mem_write(f.BASE+p*0xFAC+offset,f.struct.pack('<'+'I'*count,*values))
    for i in range(count):f.u.mem_write(f.BASE+p*0xFAC+0xDF0+2*i,f.struct.pack('<H',100+i))
    target=values[index] if index<count else f.descriptor(511)
    f.put(0x201400,target)
    result=call(pc,(p,0x201400))
    assert bool(result)==bool(index<count)
    expected=values[:index]+values[index+1:] if index<count else values
    assert f.word(f.BASE+p*0xFAC+countoff)==len(expected)
    for i,v in enumerate(expected):assert f.word(f.BASE+p*0xFAC+offset+4*i)==v
    # Unlike Hand, these primitives leave the uncounted tail stale.
    if values:assert f.word(f.BASE+p*0xFAC+offset+4*(count-1))==values[-1]
    if zone==15:
     aux=list(range(100,100+count));aux=aux[:index]+aux[index+1:] if index<count else aux
     for i,v in enumerate(aux):assert f.u.mem_read(f.BASE+p*0xFAC+0xDF0+2*i,2)==f.struct.pack('<H',v)
    cases+=1
 return cases

def multi_remove():
 enable(0xE0650,0xD761C,0xDE644,0xDE664,0xD90E4);cases=0
 for zone,(countoff,offset,pc) in ZONES.items():
  for p in (0,1):
   for index in (0,1,2):
    setup();values=[f.descriptor(k) for k in (258,511,17)]
    f.put(f.BASE+p*0xFAC+countoff,3);f.u.mem_write(f.BASE+p*0xFAC+offset,f.struct.pack('<3I',*values))
    call(0xE0650,(p,zone,index))
    assert f.word(f.BASE+p*0xFAC+countoff)==2
    assert f.u.mem_read(f.BASE+p*0xFAC+offset,8)==f.struct.pack('<2I',*(values[:index]+values[index+1:]))
    cases+=1
 # The wrapper retains an array pointer across compaction before cleanup.
 # Observe which key drives reference selection,without asserting gameplay reachability.
 for p in (0,1):
  for zone in (14,15):
   countoff,offset,_=ZONES[zone]
   for index in (0,1):
    setup();values=[f.descriptor(258),f.descriptor(511)]
    f.put(f.BASE+p*0xFAC+countoff,2)
    f.u.mem_write(f.BASE+p*0xFAC+offset,f.struct.pack('<2I',*values))
    q.record(1,6815,1,value=258);q.record(2,6815,1,value=511)
    f.u.mem_write(f.BASE+0x116,f.struct.pack('<H',1))
    f.u.mem_write(f.BASE+0xFAC+0x116,f.struct.pack('<H',2))
    call(0xE0650,(p,zone,index))
    assert [args[0] for pc,args in f.calls if pc==0xD8AE0]==[2]
    assert f.word(f.BASE+p*0xFAC+countoff)==1
    cases+=1
 return cases

def reference_cleanup():
 enable(0xD90E4);cases=0
 for key in (258,511):
  for matching in (0,1):
   for tag in (1,3,6):
    setup();f.put(0x201400,f.descriptor(key));p=key&1
    q.record(1,6815,tag,value=key if matching else key^2)
    f.u.mem_write(f.BASE+p*0xFAC+0x116,f.struct.pack('<H',1))
    call(0xD90E4,(0x201400,))
    assert [a[0] for pc,a in f.calls if pc==0xD8AE0]==([1] if matching and tag<6 else [])
    cases+=1
  for active in (0,1):
   setup();f.put(0x201400,f.descriptor(key));q.field(0,5,4968,active)
   q.record(1,4968,3,value=key);f.u.mem_write(f.BASE+0x3A+5*20,f.struct.pack('<H',1))
   call(0xD90E4,(0x201400,))
   assert [a[0] for pc,a in f.calls if pc==0xD8AE0]==([1] if active else [])
   cases+=1
 return cases

def source_flags():
 enable(0xD7BA0,0xD7C70);cases=0
 for p in (0,1):
  for slot in (0,4,10):
   for policy in (0,1,0x1234):
    for face in (0,1):
     setup();f.u.mem_write(f.BASE+p*0xFAC+0x36+20*slot,f.struct.pack('<HH',policy,face))
     assert call(0xD7BA0,(p,slot,0))==policy
     assert call(0xD7C70,(p,slot,0))==face
     cases+=1
  for zone,expected in [(12,0),(14,1)]:
   setup();assert call(0xD7BA0,(p,zone,0))==0;assert call(0xD7C70,(p,zone,0))==expected;cases+=1
  for current in (0,1):
   for visible in (0,1):
    setup();f.put(0x10C084,current);f.snapshot_queries[0xEA4DC]=visible
    assert call(0xD7C70,(p,11,0))==int(p==current or visible)
    cases+=1
  for raw,expected in [(0,1),(0x80,0),(0x40,0),(0x240,1)]:
   setup();f.u.mem_write(f.BASE+p*0xFAC+0xDF0,f.struct.pack('<H',raw))
   assert call(0xD7C70,(p,15,0))==expected;cases+=1
 return cases

def record_exists():
 enable(0xDADC0,0xDAAC8);cases=0
 for p in (0,1):
  for slot in (0,5,11):
   for high in (0,0xf0):
    for tag in range(8):
     setup();q.record(1,6683,tag|high)
     f.u.mem_write(f.BASE+p*0xFAC+0x3A+20*slot,f.struct.pack('<H',1))
     assert call(0xDADC0,(p,slot,6683))==int(tag<6)
     assert call(0xDADC0,(p,slot,6684))==0
     cases+=2
 return cases

def clear_record():
 enable(0xD8E90);cases=0
 for count in (0,1,2,5):
  setup();ptr=0x201400;raw=bytearray(b'\xa5'*20)
  f.struct.pack_into('<H',raw,10,1 if count else 0);f.u.mem_write(ptr,bytes(raw))
  for i in range(1,count+1):q.record(i,6092,6,following=i+1 if i<count else 0)
  call(0xE0620,(ptr,))
  assert [a[0] for pc,a in f.calls if pc==0xD8AE0]==list(range(1,count+1))
  assert bytes(f.u.mem_read(ptr,20))==b'\0'*20
  assert f.calls[-1][0]==0xF7644
  cases+=1
 return cases

def location_cleanup():
 enable(0xD8C38);cases=0
 for p in (0,1):
  for slot in (0,4):
   for holder in (0,1):
    for tag in (5,6,7):
     for matching in (0,1):
      setup();q.record(1,(slot<<8)|(p if matching else 1-p),tag)
      f.u.mem_write(f.BASE+holder*0xFAC+0x3A+11*20,f.struct.pack('<H',1))
      call(0xD8C38,(p,slot))
      assert [a[0] for pc,a in f.calls if pc==0xD8AE0]==([1] if matching and tag>=6 else [])
      cases+=1
 return cases

def st_place():
 enable(0xE07F8,0xDE644,0xD8044);cases=0
 for p in (0,1):
  for slot in range(5,11):
   for key in (258,511):
    for face in (0,1):
     setup();f.put(0x201400,f.descriptor(key));dst=f.BASE+p*0xFAC+0x30+20*slot
     call(0xE07F8,(p,slot,face,0x201400))
     assert f.word(dst)==f.descriptor(key)
     assert f.u.mem_read(dst+4,6)==f.struct.pack('<3H',1,0,face)
     assert f.word(dst+16)==int(p!=(key&1))|((1-face)<<20)|(face<<7)
     cases+=1
 return cases

def filtered_record():
 enable(0xDAB78);cases=0
 for tag in range(8):
  for high in (0,0x10,0xf0):
   for wanted in (5406,5407):
    for value in (-1,7,8):
     setup();q.record(1,5406,tag|high,value=7)
     expected=q.RECORD_BASE+8 if tag in (1,2) and high==0 and wanted==5406 and value in (-1,7) else 0
     assert call(0xDAB78,(1,wanted,value&0xffffffff))==expected
     cases+=1
 return cases

def arrival_consumer():
 enable(0xD8044);cases=0
 assert f.word(0x10A21C+0x45*4)==0xCDD4C
 for p in (0,1):
  for current in (0,1):
   for flags in (0,1,4,5):
    for active in (0,1):
     setup();q.field(p,2,6092,active,2);f.put(f.BASE+p*0xFAC+0x30+40,f.descriptor(258))
     f.put(0x10C084,current)
     n.deliver((0x45|(p<<15),2,flags,0))
     field=f.BASE+p*0xFAC+0x30+40
     assert not f.word(field+16)&2
     assert f.word(0x10D8CC)==0
     if flags&4:assert f.word(field+16)&0x40008==0x40008
     counter=25 if flags&4 else 21
     assert f.word(0x10C2AC+4*counter)==int(current==p)
     if flags&1:
      assert f.word(field)&0x4000
      assert bool(f.u.mem_read(f.BASE+0x1F6D+4*258,1)[0]&0x80)==bool(current==p)
     assert [a for pc,a in f.calls if pc==0xF7588]==[(0x24,0,0,0)]
     cases+=1
 return cases

MOVE_HELPERS=(0xDEA14,0xD761C,0xDE644,0xDE664,0xE0650,0xE9ED8,0xE07F8,0xD8044,
              0xD90E4,0xD7BA0,0xD7C70,0xDADC0,0xDAAC8)
PACKETS=[]
def observe_packet(uc,args):
 PACKETS.append(bytes(uc.mem_read(args[0],8)))
 return args[0]

def drain():
 for i in range(100):
  result=call(0xCE07C,())
  if result==0 and f.word(0x10D8C8)==0 and f.word(0x111CF4)==0:return i+1
 raise AssertionError('native action pump failed to drain')

def fifo_move():
 enable(*MOVE_HELPERS,0xCD700);f.EXTRA_ENDPOINTS[0xF7468]=observe_packet;cases=0
 for p in (0,1):
  setup();PACKETS.clear();f.put(0x10C084,p)
  f.put(f.BASE+p*0xFAC+12,2);start=f.BASE+p*0xFAC+0x120
  f.u.mem_write(start,f.struct.pack('<2I',f.descriptor(258),f.descriptor(511)))
  packets=[(0x2d,p|(2<<8),258,1),(0x2d,p|(3<<8),511,1)]
  for packet in packets:call(0xCD700,packet)
  assert PACKETS==[f.struct.pack('<4H',*a) for a in packets] and f.word(0x10D8C8)==2
  f.u.mem_write(start,f.struct.pack('<2I',f.descriptor(511),f.descriptor(258)))
  f.snapshot_queries[0xF75D0]=1
  assert call(0xCE07C,())==1 and f.word(0x10D8C8)==2 and f.word(f.BASE+p*0xFAC+12)==2
  f.snapshot_queries[0xF75D0]=0
  drain()
  assert f.word(f.BASE+p*0xFAC+12)==0
  assert f.word(f.BASE+p*0xFAC+0x30+40)==f.descriptor(258)
  assert f.word(f.BASE+p*0xFAC+0x30+60)==f.descriptor(511)
  assert f.word(0x111C5C)==2
  before=bytes(f.u.mem_read(f.BASE+p*0xFAC,0x200))
  for i in range(3):assert call(0xCE07C,())==0
  assert bytes(f.u.mem_read(f.BASE+p*0xFAC,0x200))==before
  cases+=1
 return cases

def integrated_sources():
 enable(*q.ALL_HELPERS,*MOVE_HELPERS,0xCD700,0x21BE4,0xE2D00,0xE2778,0x213DC,0x1D54C,
        0xC0AF4,0xD7FD0,0x1F324,0xD82B4,0xE0B38,0x49E40,0x68FB8)
 f.DEPENDENCY_LEVEL=4;f.EXTRA_ENDPOINTS[0xF7468]=observe_packet;cases=0
 zones={11:(12,0x120),**{z:(a,b) for z,(a,b,_) in ZONES.items()}}
 for p in (0,1):
  for zone,(countoff,offset) in zones.items():
   for key in (258,511):
    setup();PACKETS.clear();f.put(0x10C084,p);f.put(0x10C088+4*p,1)
    values=[(f.descriptor(k)&~8191)|6550 for k in (258,511)]
    start=f.BASE+p*0xFAC+offset;f.put(f.BASE+p*0xFAC+countoff,2)
    f.u.mem_write(start,f.struct.pack('<2I',*values));f.snapshot_queries[0xB030]=1
    call(0x21BE4,(p,start+4*(key==511),1,6092<<16))
    drain() # native constructor's flag22 request
    for phase in (0,1,2):
     assert f.u.mem_read(ACTION+24,1)[0]==phase
     call(0x20530,())
     if phase==2:
      # Reindex AFTER request enqueue, before native FIFO consumes it.
      f.u.mem_write(start,f.struct.pack('<2I',*reversed(values)))
     drain()
    assert f.word(f.BASE+p*0xFAC+countoff)==1
    dst=f.BASE+p*0xFAC+0x30+40
    assert f.word(dst)&~0x4000==(f.descriptor(key)&~8191)|6550
    assert f.word(start)==values[int(key==258)]
    assert f.u.mem_read(ACTION+24,1)==b'\x08'
    call(0x20530,());drain() # emits and actually consumes45
    assert f.u.mem_read(ACTION+24,1)==b'\x09'
    assert not f.word(dst+16)&2
    call(0x1F324,()) # phase9, real admission; leaves G1 pending, no resolve
    assert f.u.mem_read(ACTION+24,1)==b'\x0a'
    assert f.word(0x10CE70)==1
    assert f.word(0x10D8C8)==0 and f.word(0x10D8CC)==0
    codes=[f.struct.unpack('<H',a[:2])[0]&0xFFF for a in PACKETS]
    assert codes==[0x22,0x60,0x2d,0x45],codes
    cases+=1
 return cases
