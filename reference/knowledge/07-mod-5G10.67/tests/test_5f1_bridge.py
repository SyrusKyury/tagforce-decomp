#!/usr/bin/env python3
"""Compile the real 5F1 bridge, against vendored official Lua where available."""
from pathlib import Path
import shutil
import subprocess
ROOT=Path(__file__).resolve().parents[1]
VENDOR=ROOT/'vendor/lua54'
LIB=Path('/usr/lib/x86_64-linux-gnu/liblua5.4.so.0')
if not shutil.which('cc'):
    raise SystemExit('Missing host C compiler')
(ROOT/'build').mkdir(exist_ok=True)
exe=ROOT/'build/5f1_bridge_host_test'
cmd=['cc','-std=gnu99','-O1','-g','-Wall','-Wextra','-Werror',
     '-DTF1_HOST_TEST','-Iinclude',
     'src/tf1_lua_engine.c','tests/test_5f1_bridge.c']
if (VENDOR/'lua.h').is_file():
    # Same files as the PSP build, exercising the actual pinned 5.4.9 source.
    core='lapi lcode lctype ldebug ldo ldump lfunc lgc llex lmem lobject lopcodes lparser lstate lstring ltable ltm lundump lvm lzio'.split()
    libs='lauxlib lbaselib ltablib lstrlib lmathlib lutf8lib'.split()
    cmd.extend(['-Ivendor/lua54'])
    cmd.extend(str(VENDOR/(name+'.c')) for name in core+libs)
    print('Host integration: using vendored official Lua 5.4.9 sources')
else:
    if not LIB.exists():
        raise SystemExit('Lua not vendored and host runtime liblua5.4.so.0 unavailable; run make lua-setup')
    cmd.extend(['-Itests/host_lua_headers',str(LIB)])
    print('Host integration: using system Lua 5.4 shared runtime (not final vendored source)')
cmd.extend(['-lm','-o',str(exe)])
subprocess.run(cmd,cwd=ROOT,check=True)
subprocess.run([str(exe)],cwd=ROOT,check=True,timeout=15)
print('Host binary:',exe)
