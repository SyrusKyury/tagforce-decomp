#!/usr/bin/env python3
"""Builds the game's own duel engine as a wasm module for the card editor's page (platform/lab): no disc, no C library, no emscripten runtime.

usage: lab_build.py OUTPUT.wasm      needs clang and wasm-ld with wasm32: those of $EMSDK, or else on the PATH. Exit 2 when they are missing.

It is the program of tests/game-duel/build.py on another machine: the same sources, and a block of zeros where the original module has its data.
What wasm asks for besides:
- a call has to have the arguments of the function. For direct calls tools/wasm_link.py makes wrappers. For calls through a pointer, `cast_pointers`
  gives every function in the table one signature, with sixteen i64, as emscripten does with EMULATE_FUNCTION_POINTER_CASTS;
- the game takes a number from 0x8000000 on for a pointer: the data begin there."""
import os
import re
import shutil
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path[:0] = [str(ROOT / "tools"), str(ROOT / "tests/game-duel")]
import build as native  # noqa: E402
import wasm_link  # noqa: E402
from wasm_obj import WasmObj, enc, uleb  # noqa: E402

LAB = ROOT / "platform/lab"
FLAGS = ["--target=wasm32-unknown-unknown", "-O1", "-w", "-ffreestanding", "-fno-builtin", "-fno-common", "-fno-strict-aliasing", "-Wno-error=incompatible-function-pointer-types",
         "-Wno-error=int-conversion", "-Wno-error=incompatible-pointer-types", "-Wno-error=implicit-function-declaration", "-Wno-error=implicit-int", "-Wno-error=return-type"]
BASE, PARAMS = 0x8000000, 16
VALUE = {"i32": 0x7F, "i64": 0x7E, "f32": 0x7D, "f64": 0x7C}


def tool(name):
    there = Path(os.environ.get("EMSDK", Path.home() / "opt/emsdk")) / "upstream/bin" / name
    return str(there) if there.exists() else shutil.which(name)


def run(*args):
    done = subprocess.run([str(a) for a in args], capture_output=True, text=True)
    if done.returncode:
        raise SystemExit(" ".join(map(str, args))[:400] + "\n" + done.stderr[:4000])
    return done.stdout


def section(sid, payload):
    return bytes([sid]) + enc(len(payload)) + payload


def cast_pointers(b):
    """The linked module `b`, made with --emit-relocs: they say where each call_indirect is."""
    sections, i = [], 8
    while i < len(b):
        n, j = uleb(b, i + 1)
        sections.append([b[i], b[j:j + n]])
        i = j + n
    of = {sid: k for k, (sid, _p) in enumerate(sections) if sid}
    vector = lambda sid: uleb(sections[of[sid]][1], 0) if sid in of else (0, 0)    # noqa: E731
    names = {v: k for k, v in VALUE.items()}
    # types and functions
    p, (n, i) = sections[of[1]][1], vector(1)
    types = []
    for _ in range(n):
        n_params, i = uleb(p, i + 1)
        params, i = [names[x] for x in p[i:i + n_params]], i + n_params
        n_results, i = uleb(p, i)
        types.append((params, [names[x] for x in p[i:i + n_results]]))
        i += n_results
    extra_types = [bytes([0x60]) + enc(PARAMS) + bytes([0x7E] * PARAMS) + bytes([1, 0x7E])]
    same = len(types)
    p, (n, i) = sections[of[2]][1], vector(2)
    functions = []
    for _ in range(n):
        for _part in range(2):
            size, i = uleb(p, i)
            i += size
        assert p[i] == 0, "only functions are imported"
        t, i = uleb(p, i + 1)
        functions.append(t)
    p, (n, i) = sections[of[3]][1], vector(3)
    for _ in range(n):
        t, i = uleb(p, i)
        functions.append(t)
    new_functions, new_code, thunk_of, call_of = [], [], {}, {}

    def add(t, body):
        body = bytes([0]) + body + b"\x0b"
        new_functions.append(enc(t))
        new_code.append(enc(len(body)) + body)
        return len(functions) + len(new_functions) - 1
    widen = {"i32": b"\xad", "i64": b"", "f32": b"\xbc\xad", "f64": b"\xbd"}       # i64.extend_i32_u; i32.reinterpret_f32; i64.reinterpret_f64
    narrow = {"i32": b"\xa7", "i64": b"", "f32": b"\xa7\xbe", "f64": b"\xbf"}      # i32.wrap_i64; f32.reinterpret_i32; f64.reinterpret_i64

    def thunk(f):
        if f not in thunk_of:
            params, results = types[functions[f]]
            assert len(params) <= PARAMS
            body = b"".join(b"\x20" + enc(k) + narrow[t] for k, t in enumerate(params)) + b"\x10" + enc(f)
            thunk_of[f] = add(same, body + (widen[results[0]] if results else b"\x42\x00"))
        return thunk_of[f]

    def caller(t):
        if t not in call_of:
            params, results = types[t]
            assert len(params) <= PARAMS
            body = b"".join(b"\x20" + enc(k) + widen[x] for k, x in enumerate(params)) + b"\x42\x00" * (PARAMS - len(params))
            body += b"\x20" + enc(len(params)) + b"\x11" + enc(same) + b"\x00" + (narrow[results[0]] if results else b"\x1a")
            extra_types.append(bytes([0x60]) + enc(len(params) + 1) + bytes(VALUE[x] for x in [*params, "i32"]) + enc(len(results)) + bytes(VALUE[x] for x in results))
            call_of[t] = add(same + len(extra_types) - 1, body)
        return call_of[t]
    # each call_indirect: a call of the caller of its type, in the same bytes
    code, calls = bytearray(sections[of[10]][1]), 0
    for sid, p in sections:
        if sid != 0:
            continue
        size, i = uleb(p, 0)
        if p[i:i + size] != b"reloc.CODE":
            continue
        _target, i = uleb(p, i + size)
        n, i = uleb(p, i)
        for _ in range(n):
            kind = p[i]
            at, i = uleb(p, i + 1)
            index, i = uleb(p, i)
            if kind in (3, 4, 5, 8, 9, 11, 14, 15, 16, 17, 21, 22, 23, 24, 25, 26):
                while p[i] & 0x80:
                    i += 1
                i += 1
            if kind == 6:                                    # R_WASM_TYPE_INDEX_LEB
                assert code[at - 1] == 0x11
                t, end = uleb(code, at)
                assert end - at == 5
                _table, after = uleb(code, end)
                f = caller(t)
                code[at - 1:end] = bytes([0x10]) + bytes((f >> 7 * k & 0x7F) | (0x80 if k < 4 else 0) for k in range(5))
                code[end:after] = b"\x01" * (after - end)      # nop
                calls += 1
    # the table
    p, (n, i) = sections[of[9]][1], vector(9)
    elements = bytearray(enc(n))
    for _ in range(n):
        assert p[i] == 0 and p[i + 1] == 0x41
        _offset, end = uleb(p, i + 2)
        assert p[end] == 0x0B
        elements += p[i:end + 1]
        n_elements, i = uleb(p, end + 1)
        elements += enc(n_elements)
        for _k in range(n_elements):
            f, i = uleb(p, i)
            elements += enc(thunk(f))
    n_data, data = drop_zeros(sections[of[11]][1])
    out = bytearray(b[:8])
    for sid, p in sections:
        if sid == 0:
            continue
        if sid in (1, 3):
            n, i = uleb(p, 0)
            more = extra_types if sid == 1 else new_functions
            p = enc(n + len(more)) + p[i:] + b"".join(more)
        elif sid == 9:
            p = bytes(elements)
        elif sid == 10:
            n, i = uleb(p, 0)
            p = enc(n + len(new_code)) + bytes(code[i:]) + b"".join(new_code)
        elif sid == 11:
            p = data
        elif sid == 12:
            p = enc(n_data)
        out += section(sid, p)
    return bytes(out), calls, len(thunk_of)


def drop_zeros(p):
    """The data without its long runs of zeros, which --emit-relocs makes the linker write: memory begins as zeros."""
    n, i = uleb(p, 0)
    out = []
    for _ in range(n):
        assert p[i] == 0 and p[i + 1] == 0x41
        address, shift, i = 0, 0, i + 2
        while True:
            address |= (p[i] & 0x7F) << shift
            shift, i = shift + 7, i + 1
            if p[i - 1] < 0x80:
                break
        assert p[i] == 0x0B
        size, i = uleb(p, i + 1)
        for part in re.finditer(rb"[^\0](?:\0{0,31}[^\0])*", p[i:i + size], re.S):
            at, code = address + part.start(), bytearray()
            for k in range(5):                               # i32.const, five signed groups
                code.append((at >> 7 * k & 0x7F) | (0x80 if k < 4 else 0))
            out.append(b"\0\x41" + bytes(code) + b"\x0b" + enc(len(part[0])) + part[0])
        i += size
    return len(out), enc(len(out)) + b"".join(out)


def build(out):
    clang, ld = tool("clang"), tool("wasm-ld")
    if not clang or not ld or "wasm32" not in run(clang, "--print-targets"):
        return None
    include = ["-iquote", ROOT / "include"]
    shim = f"-I{ROOT / 'tests/game-cards/shim'}"
    game = [*sorted((ROOT / "src/libduel_eng").glob("*.c")), *(ROOT / "src/BOOT" / n for n in ("card_db.c", "card_groups.c", "inv.c"))]
    jobs = [(s, ["-std=gnu89", "-DNON_MATCHING", f"-I{ROOT / 'include'}"]) for s in game]
    jobs += [(ROOT / "platform/pc/cards.c", ["-std=gnu11", shim, *include]), *((LAB / n, ["-std=gnu11", shim, f"-I{LAB}", *include]) for n in ("lab.c", "lab_web.c"))]
    headers = ["-U_FORTIFY_SOURCE", f"-I{LAB / 'libc32'}", "-isystem", "/usr/include", "-isystem", f"/usr/include/{run('gcc', '-print-multiarch').strip()}"]
    jobs.append((ROOT / "platform/pc/card_script.c", ["-std=gnu11", *headers, "-include", LAB / "lua_wasm.h", *include, f"-I{ROOT / 'third_party/lua/src'}", f"-I{ROOT / 'duel/lua/vm-native'}"]))
    jobs.append((LAB / "libc32/libc.c", ["-std=gnu11"]))
    with tempfile.TemporaryDirectory() as tmp:
        wasm_link.OUT = tmp                                  # where make_wrappers writes its list
        with ThreadPoolExecutor() as pool:
            objects = [f"{tmp}/{i}_{Path(j[0]).stem}.o" for i, j in enumerate(jobs)]
            list(pool.map(lambda j: run(clang, *FLAGS, *j[0][1], "-c", j[0][0], "-o", j[1]), zip(jobs, objects)))
        known, defined, asked = native.symbols(), set(), {}
        for o in objects:
            for name, letter, _size, kind in WasmObj(o).nm():
                if letter in "TDGW":
                    defined.add(name)
                elif letter == "U":
                    asked.setdefault(name, kind)
        imports = {"lab_say", "lab_stop", "lab_protect", "lab_throw", "__stack_pointer", "__indirect_function_table", "__memory_base", "__table_base"}
        missing = sorted(set(asked) - defined - imports)
        stubs = [n for n in missing if asked[n] == 0]
        data = {n: known[n][0] for n in missing if asked[n] != 0}
        low, high = min(data.values()) & ~15, max(data.values()) + 0x4000
        Path(f"{tmp}/zeros.c").write_text(f"_Alignas(16) char lab_zeros[{high - low}];\nvoid unexpected(const char *);\n" + "".join(f'int {n}(void) {{ unexpected("{n}"); return 0; }}\n' for n in stubs))
        run(clang, *FLAGS, "-c", f"{tmp}/zeros.c", "-o", f"{tmp}/zeros.o")
        zeros = WasmObj(f"{tmp}/zeros.o")
        for name, address in data.items():
            assert zeros.alias(name, "lab_zeros", address - low)
        zeros.save()
        objects.append(f"{tmp}/zeros.o")
        wrappers, skipped = wasm_link.make_wrappers(objects)
        Path(f"{tmp}/wrappers.c").write_text(wrappers)
        run(clang, *FLAGS, "-c", f"{tmp}/wrappers.c", "-o", f"{tmp}/wrappers.o")
        run(ld, "--no-entry", "--emit-relocs", "--gc-sections", f"--global-base={BASE}", "-z", "stack-size=1048576", "--export=__stack_pointer", *objects, f"{tmp}/wrappers.o", "-o", f"{tmp}/lab.wasm")
        module, calls, thunks = cast_pointers(Path(f"{tmp}/lab.wasm").read_bytes())
        Path(out).write_bytes(module)
        print("not here: " + " ".join(stubs))
        print(f"{out}: {len(module)} bytes; {len(stubs)} functions of the rest of the game stop it; {calls} calls through pointers, {thunks} functions; {len(skipped)} calls not adapted")
        for name, have, want, where in skipped:
            print(f"  {name}: {have} for {want} in {where}")
    return out


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    if build(sys.argv[1]) is None:
        print("NOT BUILT: no clang and wasm-ld for wasm32")
        sys.exit(2)
