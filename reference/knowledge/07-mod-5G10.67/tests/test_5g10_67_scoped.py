#!/usr/bin/env python3
"""5G10.67 Normal/Flip/Special observer/owner via real Lua5.4 host callbacks.
No PPSSPP or PSPDEV build claimed. Binary-sourced queue ABI proof checks.
"""
import hashlib,struct,shutil,tempfile,sys, argparse
from pathlib import Path
from test_5g10_63_end_phase import ROOT,FLAGS,SRC,run,lua_link_args
from test_5g10_50_multi import HASH
sys.path.insert(0,str(ROOT/'tools'))
from stage_cards import stage_cards

def original(path):
    blob=Path(path).read_bytes();assert hashlib.sha256(blob).hexdigest()==HASH
    sig={0x1E45C:0x0C02E5FD,0x1E460:0x00022F02,0x1ED68:0x0C02E5FD,0x1ED6C:0x00022F02,
         0x200A0:0x0C012790,0x200A4:0x304501FF,
         0xB9878:0x02402821,
         0xB9880:0x2406104C,0xB98D4:0x0C012790,
         0x49DB0:0xAE120014,0x49E8C:0x0C0196B8}
    for addr,word in sig.items():
        got=struct.unpack_from('<I',blob,addr+0x60)[0];assert got==word,(hex(addr),hex(got),hex(word))
    # Verify original Normal and Flip share B97F4; new adapters patch independent callsites.
    for off in [0x1E45C,0x1ED68]:
        assert (struct.unpack_from('<I',blob,off+0x60)[0]&0x03ffffff)<<2==0xB97F4
    # Direct queue's a2 is stored as the 0x18-byte context payload at +0x14.
    assert (sig[0xB98D4]&0x03ffffff)<<2==0x49E40
    print('PASS original PRX: independent Normal/Flip/Special hook sites, 49E40 payload copy')

def host():
    run(['make','LUA_NATIVE_V2=1','ACTIVE_CARD_IDS=','prepare-metadata'])
    folder=ROOT/'examples/5G10_67_scoped_observers/cards'
    dest=ROOT/'build/5g10_67_heroes/cards'
    if dest.exists():shutil.rmtree(dest)
    dest.mkdir(parents=True)
    for child in folder.iterdir():
        if child.is_dir():shutil.copytree(child,dest/child.name)
    inc,libs=lua_link_args()
    flags=FLAGS+['-DTF1_VANILLA_HERO_BATCH','-DTF1_NATIVE_STANDBY_TRIGGER',
                 '-DTF1_NATIVE_END_PHASE_TRIGGER','-DTF1_NATIVE_BATTLE_SUBSCRIPTIONS',
                 '-DTF1_NATIVE_NORMAL_OTHER']
    with tempfile.TemporaryDirectory(prefix='tf1-5g1065-') as td:
        run(['cc',*flags,'-DTF1_LUA_FIELD_QUERY','-DTF1_LUA_NATIVE_SELECTION',
             '-DTF1_LUA_R5_LUA_BRIDGE',*inc,
             'src/tf1_card_manifest.c','src/tf1_lua_engine.c','src/tf1_lua_native.c',
             'src/tf1_normal_observe.c',*SRC,
             'src/tf1_standby_trigger_probe.c','src/tf1_end_phase_trigger_probe.c',
             'tests/test_5g10_67_scoped_lua.c',*libs,'-lm','-no-pie','-o',td+'/lua'])
        run([td+'/lua'])
    with tempfile.TemporaryDirectory(prefix='tf1-5g1065-stage-') as td:
        staged=stage_cards(ROOT,Path(td)/'cards',True,True,True,False,False,False,False,False,True)
        assert len(staged)==7
        assert {6310,6311,6312,6313,6478}.issubset(x[0] for x in staged)
        assert 6653 not in [x[0] for x in staged]
    print('PASS 5G10.67 scoped: host C/Lua callbacks, different serial same ID, native queue simulation, 5 HERO staging')

if __name__=='__main__':
    ap=argparse.ArgumentParser();ap.add_argument('--original');args=ap.parse_args()
    if args.original:original(args.original)
    host()
