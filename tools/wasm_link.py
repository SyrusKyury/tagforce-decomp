#!/usr/bin/env python3
"""Link every module into one wasm32 program (docs/wasm.md); the counterpart of tools/host_link.py.

  1. compile each src/<m>/*.c with emcc (NON_MATCHING drafts)                -> build/wasmhost/obj/<m>/*.o
  2. per module: weaken the symbols several of its objects define (gnu89 `inline` in headers), data from the ELF
     (tools/host_data.py, wasm=True) assembled with emcc, globalize the statics other files or the data reference,
     and the `--defsym` aliases of the ELF link as alias symbols (tools/wasm_obj.py)
  3. names defined by more than one module: kept in BOOT, renamed <m>_name in each gmodule (references from other
     gmodules follow their `import:<lib>` line); the table goes to platform/pc/modules.c
  4. link; prints the undefined/duplicate counts (0/0 is the gate)

usage: wasm_link.py [-j N] [--node]
  --node   headless build for node (tagforce_node.js), used by the test runs
"""
import json
import concurrent.futures as cf
import glob
import os
import re
import subprocess
import sys

sys.path.insert(0, os.path.dirname(__file__))
import host_data  # noqa: E402
from wasm_obj import WasmObj  # noqa: E402

EMSDK = os.environ.get("EMSDK", os.path.expanduser("~/opt/emsdk"))
EMCC = os.path.join(EMSDK, "upstream/emscripten/emcc")
OUT = os.environ.get("WASM_OUT", "build/wasmhost")
CFLAGS = ["-pthread", "-std=gnu89", "-w", *os.environ.get("WASM_OPT", "-O1").split(), "-DNON_MATCHING", "-Wno-error", "-Wno-incompatible-function-pointer-types",
          "-Wno-int-conversion", "-Wno-incompatible-pointer-types", "-Iinclude"]
WASM_INTERNAL = {"__stack_pointer", "__memory_base", "__table_base", "__indirect_function_table", "__heap_base",
                 "__data_end", "__tls_base", "__wasm_call_ctors"}
GLOBAL_DEF = "TDGW"
LOCAL_DEF = "tdg"


def run(cmd, **kw):
    r = subprocess.run(cmd, capture_output=True, text=True, **kw)
    if r.returncode:
        raise SystemExit(f"{' '.join(cmd)[:300]}\n{r.stdout}{r.stderr[:3000]}")
    return r.stdout


def compile_one(src, obj):
    deps = [src] + glob.glob("include/*.h") + glob.glob(os.path.dirname(src) + "/*.h")
    if os.path.exists(obj) and os.path.getmtime(obj) >= max(os.path.getmtime(d) for d in deps):
        return
    os.makedirs(os.path.dirname(obj), exist_ok=True)
    run([EMCC] + CFLAGS + ["-I" + os.path.dirname(src), "-c", src, "-o", obj])


def prepare_module(m, objs, pdefs):
    """Step 2 for one module; returns (objects of the module incl. its data, log)."""
    log = []
    wo = {o: WasmObj(o) for o in objs}
    syms = {o: [(n, t, sz) for n, t, sz, _k in w.nm() if n not in WASM_INTERNAL] for o, w in wo.items()}
    gdef, ldef, undef = {}, {}, set()
    for o, l in syms.items():
        for n, t, sz in l:
            if t == "U":
                undef.add(n)
            elif t in GLOBAL_DEF:
                gdef.setdefault(n, []).append((o, sz))
            elif t in LOCAL_DEF:
                ldef.setdefault(n, []).append((o, t, sz))
    for n, l in gdef.items():
        if len(l) > 1:
            for o, _sz in l:
                wo[o].weaken(n)
            log.append(f"weak {n} ({len(l)} objects)")
    funcs = set(gdef) | pdefs | {n for n, l in ldef.items() if len(l) == 1 and l[0][1] == "t"}
    cdefs = {n: l[0][1] for n, l in gdef.items()}
    cdefs.update({n: l[0][2] for n, l in ldef.items() if len(l) == 1 and l[0][1] in "dg" and n not in cdefs})
    asm, defsyms, st = host_data.generate(m, cdefs, funcs, undef - set(gdef), wasm=True)
    os.makedirs(f"{OUT}/data", exist_ok=True)
    open(f"{OUT}/data/{m}.s", "w").write(asm)
    dobj = f"{OUT}/data/{m}.o"
    run([EMCC, "-pthread", "-c", f"{OUT}/data/{m}.s", "-o", dobj])
    wd = WasmObj(dobj)
    dnm = [(n, t) for n, t, _sz, _k in wd.nm() if n not in WASM_INTERNAL]
    dundef = {n for n, t in dnm if t == "U"}
    dlabels = {n for n, t in dnm if t in "DT"}
    for n in sorted((undef | dundef) - set(gdef) - dlabels - set(defsyms)):
        l = ldef.get(n, [])
        if len(l) == 1:
            wo[l[0][0]].globalize(n)
            log.append(f"global {n} ({os.path.basename(l[0][0])})")
    # the ld --defsym aliases: a symbol at csym+off, defined in the object that defines csym
    for k, v in sorted(defsyms.items()):
        tgt, _, off = v.partition("+")
        if not any(w.alias(k, tgt, int(off or 0)) for w in wo.values()):
            log.append(f"alias {k} -> {v}: target not defined by a module object")
    for w in wo.values():
        w.save()
    log.append(f"data {st}")
    return objs + [dobj], log


def import_libs(m):
    """name -> lib of the import lines of symbols/<m>.txt."""
    r = {}
    for line in open(f"symbols/{m}.txt"):
        g = re.match(r"^(\w+) = 0x\w+; // type:\w+ import:(\w+)", line)
        if g:
            r[g.group(1)] = g.group(2)
    return r


def fresh(objs):
    out = []
    for o in objs:
        w = o.replace(f"{OUT}/obj/", f"{OUT}/work/")
        os.makedirs(os.path.dirname(w), exist_ok=True)
        with open(o, "rb") as a, open(w, "wb") as b:
            b.write(a.read())
        out.append(w)
    return out


def module_syms(objs):
    out = []
    for o in objs:
        out += [(n, t) for n, t, _sz, _k in WasmObj(o).nm() if n not in WASM_INTERNAL]
    return out


CT = {"i32": "int", "i64": "long long", "f32": "float", "f64": "double"}


def make_wrappers(objs):
    """wasm calls are typed: a caller that declares `int f()` for a `void f()` definition (or another argument list)
    links to a wasm-ld stub that traps. For every reference whose signature differs from the definition's, the
    reference is renamed f__w_<sig> in that object and a wrapper with the caller's signature calls the definition
    (missing arguments are 0, a missing result is 0). Returns (C source, list of references it cannot adapt)."""
    wo = {o: WasmObj(o) for o in objs}
    defsig = {}
    for o, w in wo.items():      # the strong definitions are the ones calls link to
        for sym in w.syms:
            if sym.kind == 0 and sym.name and not sym.undefined and sym.binding == 0 and sym.name not in defsig:
                defsig[sym.name] = w.sig(sym)
    for o, w in wo.items():      # a weak copy (gnu89 `inline` in a header) with another signature stays private to its object
        ren = {}
        for sym in w.syms:
            if sym.kind == 0 and sym.name in defsig and not sym.undefined and sym.binding == 1 \
                    and w.sig(sym) != defsig[sym.name]:
                ren[sym.name] = f"{sym.name}__own_{os.path.basename(o)[:-2]}"
        if ren:
            w.rename(ren)
            w.save()
    for o, w in wo.items():
        for sym in w.syms:
            if sym.kind == 0 and sym.name and not sym.undefined and sym.binding != 2 and sym.name not in defsig:
                defsig[sym.name] = w.sig(sym)
    need, skipped = {}, []
    retyped_void = make_wrappers.retyped_void = []
    for o, w in wo.items():
        ren = {}
        if f"{OUT}/data/" in o:   # function pointers in the data (.functype is a placeholder): not calls
            continue
        rk = w.ref_kinds()
        for si, sym in enumerate(w.syms):
            if sym.kind != 0 or not sym.undefined or sym.name not in defsig:
                continue
            want, have = defsig[sym.name], w.sig(sym)
            if want == have:
                continue
            if rk.get(si) == {"table"} and sym.imp is not None:
                # only the address is taken (a callback declared `void f()` for `void f(int *)`): the indirect caller's
                # arguments must reach the definition, so the reference takes its signature; a wrapper with the
                # caller's own would drop them. -sEMULATE_FUNCTION_POINTER_CASTS adapts the call site.
                w.retype(sym, want)
                w.dirty = True
                if have[1] and not want[1]:   # an indirect caller expects a result the definition (void) never returns
                    retyped_void.append((sym.name, have, want, os.path.basename(o)))
                continue
            k = min(len(want[0]), len(have[0]))
            if have[0][:1] == ("f64",) and want[0][:2] == ("i32", "i32"):   # soft-float double passed as (lo, hi)
                key = "d__" + "_".join(have[1])
                new = f"{sym.name}__w_{key}"
                ren[sym.name] = new
                need[new] = (sym.name, have, want)
                continue
            if want[0][:k] != have[0][:k]:
                skipped.append((sym.name, have, want, os.path.basename(o)))
                continue
            key = "_".join(have[0]) + "__" + "_".join(have[1])
            new = f"{sym.name}__w_{key}"
            ren[sym.name] = new
            need[new] = (sym.name, have, want)
        if ren:
            w.rename(ren)
            w.save()
        elif w.dirty:
            w.save()
    with open(f"{OUT}/retyped_void.txt", "w") as f:
        f.write("".join(f"{n} {h} -> {w} ({o})\n" for n, h, w, o in retyped_void))
    out = []
    for new, (name, have, want) in sorted(need.items()):
        ret = CT[have[1][0]] if have[1] else "void"
        wret = CT[want[1][0]] if want[1] else "void"
        params = ", ".join(f"{CT[t]} a{i}" for i, t in enumerate(have[0])) or "void"
        args = [f"a{i}" if i < len(have[0]) else "0" for i in range(len(want[0]))]
        pre = ""
        if have[0][:1] == ("f64",) and want[0][:2] == ("i32", "i32"):
            pre = "union { double d; int i[2]; } u; u.d = a0; "
            args = ["u.i[0]", "u.i[1]"] + ["0"] * (len(want[0]) - 2)
        call = f"{name}({', '.join(args)})"
        wparams = ", ".join(CT[t] for t in want[0]) or "void"
        body = (f"return ({ret}){call};" if have[1] and want[1] else
                f"{call}; return 0;" if have[1] else f"{call};")
        out.append(f"extern {wret} {name}({wparams});\n{ret} {new}({params}) {{ {pre}{body} }}\n")
    return "".join(out), skipped


PCFLAGS = ["-pthread", "-std=gnu99", "-w", "-O2", "--use-port=sdl3", "--use-port=freetype", "--use-port=libpng",
           "-DHOST_SDL_VIDEO", "-DHOST_SDL_MEDIA", "-DHOST_SDL_SAVES", "-iquote", "include", "-Iplatform/pc",
           "-Ithird_party/lua/src", "-Iduel/lua/vm-native"]
# platform/pc files the browser replaces: X11/GLX window, glibc allocator entry points, the ELF-generated module table
WRAPPED = ("open", "close", "read", "lseek", "stat", "access", "opendir", "readdir", "closedir")
FONTS = ["/usr/share/fonts/liberation-sans-fonts/LiberationSans-Regular.ttf", "/usr/share/fonts/liberation-sans/LiberationSans-Regular.ttf", "/usr/share/fonts/liberation/LiberationSans-Regular.ttf",
         "/usr/share/fonts/dejavu-sans-fonts/DejaVuSans.ttf", "/usr/share/fonts/dejavu/DejaVuSans.ttf",
         "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf", "/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf"]
# glyphs the main font lacks (stars, kana, CJK): DejaVu Sans, then Droid Sans Fallback (platform/pc/font.c fallbacks)
FALLBACK_FONTS = [["/usr/share/fonts/dejavu-sans-fonts/DejaVuSans.ttf", "/usr/share/fonts/dejavu/DejaVuSans.ttf",
                   "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"],
                  ["/usr/share/fonts/google-droid-sans-fonts/DroidSansFallbackFull.ttf",
                   "/usr/share/fonts/truetype/droid/DroidSansFallbackFull.ttf"]]
# libavcodec's Atrac3+ decoder (build/ffmpeg, tools/wasm_ffmpeg.sh): the game's music; without it the clips stay silent
FFMPEG_DIR = "build/ffmpeg/install"
FFMPEG_LIBS = [f"{FFMPEG_DIR}/lib/{n}.a" for n in ("libavformat", "libavcodec", "libavutil")]
HAVE_FFMPEG = all(os.path.exists(l) for l in FFMPEG_LIBS)
FFMPEG_CFLAGS = ["-DHAVE_FFMPEG_AT3", f"-I{FFMPEG_DIR}/include"] if HAVE_FFMPEG else []
PC_SKIP = {"window.c", "libc.c", "modules.c", "stubs.c"}


CRANGES = f"{OUT}/cranges.json"


def load_cranges():
    """{module: [data_lo, data_hi, bss_lo, bss_hi]}: the C-defined writable data of each gmodule, from the last link's map."""
    try:
        return json.load(open(CRANGES))
    except (OSError, ValueError):
        return {}


def ranges_from_map(path):
    """The .data/.bss that the compiled src/<m>/*.c contribute (build/wasmhost/work/<m>/*.o), per module: wasm-ld lays the
    objects out module by module, so each is one contiguous run (a PSP load maps a fresh copy of it)."""
    runs = {}
    for l in open(path):
        m = re.match(r"\s*([0-9a-f]+)\s+[0-9a-f]+\s+([0-9a-f]+)\s+\S*/work/(\w+)/[^/\s]+\.o:\(\.(data|bss)[^)]*\)", l)
        if not m or int(m.group(2), 16) == 0:
            continue
        a, sz, mod, kind = int(m.group(1), 16), int(m.group(2), 16), m.group(3), m.group(4)
        r = runs.setdefault(mod, {}).setdefault(kind, [a, a + sz])
        r[0], r[1] = min(r[0], a), max(r[1], a + sz)
    return {m: (v.get("data", [0, 0]) + v.get("bss", [0, 0])) for m, v in runs.items()}


def gen_modules_c(mods, renames, kinds):
    """build/wasmhost/modules.c: the counterpart of host_link.gen_modules_c with the hmd_/hmb_ labels host_data emits
    in place of the linker's __start_/__stop_ section symbols."""
    lines = ["/* generated by tools/wasm_link.py: gmodule symbols renamed <module>_<name>, and the bounds of each gmodule's",
             "   writable data (labels from tools/host_data.py). */",
             "typedef struct { const char *module, *name; void *addr; } HostModSym;", ""]
    ent = [(m, a, b) for m in mods for a, b in sorted(renames[m].items()) if b == f"{m}_{a}"]
    lines += [f"extern void {b}(void);" if kinds.get(b) == 0 else f"extern char {b}[];" for _m, _a, b in ent]
    lines += ["", "const HostModSym host_mod_syms[] = {"]
    lines += [f'    {{"{m}", "{a}", (void *){b}}},' for m, a, b in ent]
    lines += ["    {0, 0, 0}", "};", ""]
    gm = [m for m in mods if m != "BOOT"]
    lines += ["typedef struct { const char *module; char *data, *data_end, *bss, *bss_end; char *cdata, *cdata_end, *cbss, *cbss_end; } HostModData;"]
    lines += [f"extern char hmd_start_{m}[], hmd_end_{m}[], hmb_start_{m}[], hmb_end_{m}[];" for m in gm]
    lines += ["", "const HostModData host_mod_data[] = {"]
    cr = load_cranges()
    lines += [f'    {{"{m}", hmd_start_{m}, hmd_end_{m}, hmb_start_{m}, hmb_end_{m}, '
              + ", ".join(f"(char *){v}u" for v in cr.get(m, [0, 0, 0, 0])) + "},"
              for m in gm]
    lines += ["    {0, 0, 0, 0, 0, 0, 0, 0, 0}", "};", ""]
    open(f"{OUT}/modules.c", "w").write("\n".join(lines))


def build_platform(jobs):
    """Compile platform/pc (minus PC_SKIP) and platform/web; returns the object list."""
    run([sys.executable, "tools/host_stubs.py", f"{OUT}/stubs.c"])
    srcs = [p for p in sorted(glob.glob("platform/pc/*.c")) if os.path.basename(p) not in PC_SKIP]
    srcs += [p for p in sorted(glob.glob("platform/web/*.c")) if not os.path.basename(p).startswith("probe")]
    srcs.append(f"{OUT}/stubs.c")
    objs = []
    jobs_l = []
    for p in srcs:
        o = f"{OUT}/plat/{os.path.basename(p)[:-2]}.o"
        os.makedirs(os.path.dirname(o), exist_ok=True)
        objs.append(o)
        jobs_l.append((p, o))
    return objs, jobs_l


def main():
    jobs = int(sys.argv[sys.argv.index("-j") + 1]) if "-j" in sys.argv else os.cpu_count()
    mods = sorted(os.path.basename(p)[:-4] for p in glob.glob("build/elf/*.elf"))
    if "BOOT" not in mods:
        raise SystemExit("Missing build/elf/BOOT.elf. Prepare the local US disc modules as described in README.md.")
    srcs = {m: sorted(glob.glob(f"src/{m}/*.c")) for m in mods}
    objs = {m: [f"{OUT}/obj/{m}/{os.path.basename(s)[:-2]}.o" for s in srcs[m]] for m in mods}
    stamp = f"{OUT}/obj/cflags"
    if not os.path.exists(stamp) or open(stamp).read() != " ".join(CFLAGS):
        subprocess.run(["rm", "-rf", f"{OUT}/obj"])
        os.makedirs(f"{OUT}/obj")
        open(stamp, "w").write(" ".join(CFLAGS))
    pobjs, pjobs = build_platform(jobs)
    with cf.ThreadPoolExecutor(jobs) as ex:
        list(ex.map(lambda a: run([EMCC] + PCFLAGS + ["-Iplatform/web"] + FFMPEG_CFLAGS + ["-c", a[0], "-o", a[1]]), pjobs))
    pdefs = {n for o in pobjs for n, t, _sz, _k in WasmObj(o).nm() if t in "TDGW"}
    with cf.ThreadPoolExecutor(jobs) as ex:
        list(ex.map(lambda a: compile_one(*a), [(s, o) for m in mods for s, o in zip(srcs[m], objs[m])]))
        res = dict(zip(mods, ex.map(lambda m: prepare_module(m, fresh(objs[m]), pdefs), mods)))
    with open(f"{OUT}/wasm_link.log", "w") as f:
        for m in mods:
            f.write("".join(f"{m}: {x}\n" for x in res[m][1]))

    # step 3: cross-module duplicates
    defs, refs = {}, {}
    for m in mods:
        for n, t in module_syms(res[m][0]):
            if t in "TDGW":
                defs.setdefault(n, []).append(m)
            elif t == "U":
                refs.setdefault(n, []).append(m)
    renames = {m: {} for m in mods}
    for n, ms in defs.items():
        if len(ms) > 1:
            for m in ms:
                if m != "BOOT":
                    renames[m][n] = f"{m}_{n}"
    for m in mods:
        imp = import_libs(m)
        for n in [n for n in defs if any(n in renames[x] for x in mods)]:
            if m in refs.get(n, []) and imp.get(n) in renames and n in renames[imp[n]]:
                renames[m][n] = renames[imp[n]][n]
    for m in mods:
        if renames[m]:
            for o in res[m][0]:
                w = WasmObj(o)
                w.rename(renames[m])
                w.save()
    kinds = {}
    for m in mods:
        for o in res[m][0]:
            for n, t, _sz, k in WasmObj(o).nm():
                if t in "TDGW":
                    kinds[n] = k
    gen_modules_c(mods, renames, kinds)
    run([EMCC] + PCFLAGS + ["-c", f"{OUT}/modules.c", "-o", f"{OUT}/plat/modules.o"])
    pobjs.append(f"{OUT}/plat/modules.o")
    allo = [o for m in mods for o in res[m][0]] + pobjs
    wsrc, skipped = make_wrappers(allo)
    open(f"{OUT}/wrappers.c", "w").write(wsrc)
    run([EMCC, "-pthread", "-w", "-c", f"{OUT}/wrappers.c", "-o", f"{OUT}/wrappers.o"])
    allo.append(f"{OUT}/wrappers.o")
    with open(f"{OUT}/wasm_link.log", "a") as f:
        f.write("".join(f"unadapted {n}: {h} vs definition {w} ({o})\n" for n, h, w, o in skipped))
    print(f"wrappers: {wsrc.count(chr(10)) // 2}, unadapted: {len(skipped)}")
    node = "--node" in sys.argv
    target = "tagforce_node" if node else "tagforce"
    link = [EMCC, "-pthread", "--use-port=sdl3", "--use-port=freetype", "--use-port=libpng",
            "-sERROR_ON_UNDEFINED_SYMBOLS=1", "-Wl,--error-limit=0", "-Wl,--wrap=main", "-Wl,--allow-multiple-definition",
            "-sPROXY_TO_PTHREAD",
            "-sPTHREAD_POOL_SIZE=24", "-sINITIAL_MEMORY=1GB",
            # the game tells pointers from ids by "value >= 0x8000000" (78 places, the PSP user memory base): keep every
            # address above it (data from 128 MB; stack and heap come after the data)
            "-sGLOBAL_BASE=134217728",
            "-sSTACK_SIZE=4MB", "-sDEFAULT_PTHREAD_STACK_SIZE=2MB", "-sMIN_WEBGL_VERSION=2", "-sMAX_WEBGL_VERSION=2",
            "-sEXPORTED_FUNCTIONS=_main,_web_set_pad,_web_set_text_instant,_web_set_speed,_web_set_show_hands,_web_set_computer_tries,_web_set_voices,_web_set_foils,_web_unlock_all,_web_unlocked,_web_link_ready,_web_link_wanted,_web_link_cancel,_web_link_put,_web_link_set,_web_link_next,_web_link_duel,_web_here,_web_duel_log,_web_duel_log_size,_web_duel_log_state,_web_set_skip_loading,_web_frames,_web_pad_polls,_web_card_name,_web_pointer_move,_web_pointer_button,_web_pointer_wheel,_web_pointer_leave,_web_pointer_enable,_web_pointer_hint,_host_dump_threads", "-sEXPORTED_RUNTIME_METHODS=ccall,cwrap,FS,ENV,HEAPU8,UTF8ToString",
            "-sASSERTIONS=1", "-sEMULATE_FUNCTION_POINTER_CASTS=1", "-sFORCE_FILESYSTEM=1", "--profiling-funcs", "-lidbfs.js", "--pre-js", "platform/web/pre.js", "-lnodefs.js",
            f"-Wl,-Map,{OUT}/{target}.map", "-o", f"{OUT}/{target}.js"] + allo
    # the virtual disc (platform/web/web_disc.c); fixed memory size: the I/O worker keeps one view of the shared memory
    link += [f"-Wl,--wrap={fn}" for fn in WRAPPED]
    if HAVE_FFMPEG:
        link += FFMPEG_LIBS
    ttf = next((t for t in FONTS if os.path.exists(t)), None)
    if ttf:
        link += ["--preload-file", f"{ttf}@/font.ttf"]
    for i, cands in enumerate(FALLBACK_FONTS):
        fb = next((t for t in cands if os.path.exists(t)), None)
        if fb:
            link += ["--preload-file", f"{fb}@/font_fb{i}.ttf"]
    if node:   # headless test build (no canvas; run with node build/wasmhost/tagforce_node.js)
        link += ["-sENVIRONMENT=node,worker"]
    else:
        link += ["-sOFFSCREENCANVAS_SUPPORT", "-sOFFSCREENCANVASES_TO_PTHREAD=#canvas", "-sENVIRONMENT=web,worker"]
    r = subprocess.run(link, capture_output=True, text=True)
    if r.returncode == 0:
        new = ranges_from_map(f"{OUT}/{target}.map")
        if {m: v for m, v in new.items() if m != "BOOT"} != {m: v for m, v in load_cranges().items() if m != "BOOT"}:
            json.dump(new, open(CRANGES, "w"))   # first link (or the layout moved): modules.c needs the real bounds
            gen_modules_c(mods, renames, kinds)
            run([EMCC] + PCFLAGS + ["-c", f"{OUT}/modules.c", "-o", f"{OUT}/plat/modules.o"])
            r = subprocess.run(link, capture_output=True, text=True)
    open(f"{OUT}/link.log", "w").write(r.stderr)
    und = sorted(set(re.findall(r"undefined symbol: (\S+)", r.stderr)))
    dup = sorted(set(re.findall(r"duplicate symbol: (\S+)", r.stderr)))
    open(f"{OUT}/undef.txt", "w").write("".join(n + "\n" for n in und))
    print(f"wasm-link: {len(und)} undefined, {len(dup)} duplicate"
          + (f" -> {OUT}/{target}.js" if r.returncode == 0 else f" (see {OUT}/link.log)"))
    return 0 if r.returncode == 0 else 1


if __name__ == "__main__":
    sys.exit(main())
