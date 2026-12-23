#!/usr/bin/env python3
"""Read and edit the symbol table of a wasm32 relocatable object (llvm-objcopy only copies sections in wasm).

Used by tools/wasm_link.py in place of binutils nm/objcopy: list symbols, weaken, globalize, rename. Renaming rewrites
the `linking` SYMTAB names and the import entries (an undefined function or global takes its name from the import).
Relocations refer to symbol indices, so they stay valid; the `name` debug section is dropped.

usage: wasm_obj.py nm FILE.o
       wasm_obj.py --selftest        (round trip, weaken, globalize, rename on a compiled object; needs emsdk)
"""
import os
import subprocess
import sys
import tempfile

FUNCTION, DATA, GLOBAL, SECTION, TAG, TABLE = 0, 1, 2, 3, 4, 5
BIND_MASK = 3                      # 0 global, 1 weak, 2 local
WEAK, LOCAL = 1, 2
UNDEFINED, EXPLICIT_NAME = 0x10, 0x40
KIND_NAME = {FUNCTION: "func", DATA: "data", GLOBAL: "global", SECTION: "section", TAG: "tag", TABLE: "table"}


def uleb(b, i):
    r = sh = 0
    while True:
        c = b[i]
        i += 1
        r |= (c & 0x7F) << sh
        sh += 7
        if not c & 0x80:
            return r, i


def enc(n):
    out = bytearray()
    while True:
        c = n & 0x7F
        n >>= 7
        if n:
            out.append(c | 0x80)
        else:
            out.append(c)
            return bytes(out)


def string(b, i):
    n, i = uleb(b, i)
    return b[i:i + n].decode(), i + n


def estr(s):
    d = s.encode()
    return enc(len(d)) + d


class Sym:
    __slots__ = ("kind", "flags", "name", "index", "seg", "off", "size", "imp")

    @property
    def undefined(self):
        return bool(self.flags & UNDEFINED)

    @property
    def binding(self):
        return self.flags & BIND_MASK


class WasmObj:
    def __init__(self, path):
        self.path = path
        with open(path, "rb") as f:
            b = f.read()
        if b[:8] != b"\0asm\1\0\0\0":
            raise ValueError(f"{path}: not a wasm object")
        self.sections = []   # (id, name or None, payload)
        i = 8
        while i < len(b):
            sid = b[i]
            n, j = uleb(b, i + 1)
            payload = b[j:j + n]
            name = None
            if sid == 0:
                name, k = string(payload, 0)
                payload = payload[k:]
            self.sections.append([sid, name, payload])
            i = j + n
        self._parse_imports()
        self._parse_linking()
        self.dirty = False

    # ---- imports (id 2): [module, field, kind, desc bytes]
    def _parse_imports(self):
        self.imports = None
        for s in self.sections:
            if s[0] == 2:
                p = s[2]
                n, i = uleb(p, 0)
                out = []
                for _ in range(n):
                    mod, i = string(p, i)
                    field, i = string(p, i)
                    kind = p[i]
                    i += 1
                    j = i
                    if kind == 0:                      # function: type index
                        _t, j = uleb(p, j)
                    elif kind == 1:                    # table: reftype, limits
                        j += 1
                        fl, j = uleb(p, j)
                        _a, j = uleb(p, j)
                        if fl & 1:
                            _b, j = uleb(p, j)
                    elif kind == 2:                    # memory: limits
                        fl, j = uleb(p, j)
                        _a, j = uleb(p, j)
                        if fl & 1:
                            _b, j = uleb(p, j)
                    elif kind == 3:                    # global: valtype, mutability
                        j += 2
                    elif kind == 4:                    # tag: attribute, type index
                        j += 1
                        _t, j = uleb(p, j)
                    else:
                        raise ValueError(f"import kind {kind}")
                    out.append([mod, field, kind, p[i:j]])
                    i = j
                self.imports = out
                self.imp_section = s

    def _parse_linking(self):
        self.syms = []
        self.link = None
        for s in self.sections:
            if s[0] == 0 and s[1] == "linking":
                self.link = s
        p = self.link[2]
        ver, i = uleb(p, 0)
        if ver != 2:
            raise ValueError(f"linking version {ver}")
        self.subs = []     # [id, payload], SYMTAB replaced on save
        while i < len(p):
            sid = p[i]
            n, j = uleb(p, i + 1)
            self.subs.append([sid, p[j:j + n]])
            i = j + n
        # per kind, the index spaces of imports (functions, globals, tables, tags)
        kinds = {}
        for mod, field, kind, desc in (self.imports or []):
            kinds.setdefault(kind, []).append(field)
        for sid, q in self.subs:
            if sid != 8:
                continue
            n, i = uleb(q, 0)
            for _ in range(n):
                s = Sym()
                s.kind = q[i]
                s.flags, i = uleb(q, i + 1)
                s.name = None
                s.index = s.seg = s.off = s.size = None
                s.imp = None
                if s.kind == DATA:
                    s.name, i = string(q, i)
                    if not s.flags & UNDEFINED:
                        s.seg, i = uleb(q, i)
                        s.off, i = uleb(q, i)
                        s.size, i = uleb(q, i)
                elif s.kind == SECTION:
                    s.index, i = uleb(q, i)
                else:
                    s.index, i = uleb(q, i)
                    if not s.flags & UNDEFINED or s.flags & EXPLICIT_NAME:
                        s.name, i = string(q, i)
                    else:
                        wk = {FUNCTION: 0, TABLE: 1, GLOBAL: 3, TAG: 4}[s.kind]
                        k = 0
                        for e in self.imports:
                            if e[2] == wk:
                                if k == s.index:
                                    s.imp = e
                                    s.name = e[1]
                                    break
                                k += 1
                self.syms.append(s)

    def save(self, path=None):
        symtab = bytearray(enc(len(self.syms)))
        for s in self.syms:
            symtab += bytes([s.kind]) + enc(s.flags)
            if s.kind == DATA:
                symtab += estr(s.name)
                if not s.flags & UNDEFINED:
                    symtab += enc(s.seg) + enc(s.off) + enc(s.size)
            elif s.kind == SECTION:
                symtab += enc(s.index)
            else:
                symtab += enc(s.index)
                if not s.flags & UNDEFINED or s.flags & EXPLICIT_NAME:
                    symtab += estr(s.name)
        link = bytearray(enc(2))
        for sid, payload in self.subs:
            if sid == 8:
                payload = bytes(symtab)
            link += bytes([sid]) + enc(len(payload)) + payload
        self.link[2] = bytes(link)
        if self.imports is not None:
            p = bytearray(enc(len(self.imports)))
            for mod, field, kind, desc in self.imports:
                p += estr(mod) + estr(field) + bytes([kind]) + desc
            self.imp_section[2] = bytes(p)
        out = bytearray(b"\0asm\1\0\0\0")
        for sid, name, payload in self.sections:
            if sid == 0 and name == "name":
                continue
            body = (estr(name) if sid == 0 else b"") + payload
            out += bytes([sid]) + enc(len(body)) + body
        with open(path or self.path, "wb") as f:
            f.write(out)

    # ---- function signatures
    def _types(self):
        if getattr(self, "_t", None) is None:
            self._t = []
            vt = {0x7F: "i32", 0x7E: "i64", 0x7D: "f32", 0x7C: "f64"}
            for sid, _n, p in self.sections:
                if sid == 1:
                    n, i = uleb(p, 0)
                    for _ in range(n):
                        assert p[i] == 0x60
                        np_, i = uleb(p, i + 1)
                        params = [vt.get(x, f"v{x:x}") for x in p[i:i + np_]]
                        i += np_
                        nr, i = uleb(p, i)
                        res = [vt.get(x, f"v{x:x}") for x in p[i:i + nr]]
                        i += nr
                        self._t.append((tuple(params), tuple(res)))
                elif sid == 3:
                    n, i = uleb(p, 0)
                    self._fn = []
                    for _ in range(n):
                        t, i = uleb(p, i)
                        self._fn.append(t)
        return self._t

    def sig(self, sym):
        """((param types), (result types)) of a function symbol, or None."""
        types = self._types()
        if sym.kind != FUNCTION:
            return None
        if sym.imp is not None:
            t, _ = uleb(sym.imp[3], 0)
            return types[t]
        nimp = sum(1 for e in (self.imports or []) if e[2] == 0)
        if sym.index < nimp:
            k = 0
            for e in self.imports:
                if e[2] == 0:
                    if k == sym.index:
                        return types[uleb(e[3], 0)[0]]
                    k += 1
        return types[getattr(self, "_fn", [])[sym.index - nimp]]

    def retype(self, sym, sig):
        """Gives the undefined function `sym` the signature `sig` (only valid when the object never calls it)."""
        types = self._types()
        if sig not in types:
            vt = {"i32": 0x7F, "i64": 0x7E, "f32": 0x7D, "f64": 0x7C}
            for sec in self.sections:
                if sec[0] == 1:
                    n, i = uleb(sec[2], 0)
                    body = sec[2][i:] + bytes([0x60]) + enc(len(sig[0])) + bytes(vt[t] for t in sig[0]) \
                        + enc(len(sig[1])) + bytes(vt[t] for t in sig[1])
                    sec[2] = enc(n + 1) + body
                    break
            types.append(sig)
        sym.imp[3] = enc(types.index(sig))

    # ---- queries and edits
    def ref_kinds(self):
        """symbol index -> set of "call" (FUNCTION_INDEX_LEB) / "table" (TABLE_INDEX_*: the address is taken)."""
        addend = {3, 4, 5, 8, 9, 11, 14, 15, 16, 17, 21, 22, 23, 24, 25, 26}   # relocs that carry an addend
        table = {1, 2, 12, 18, 19, 20}
        out = {}
        for sid, name, p in self.sections:
            if sid != 0 or not name or not name.startswith("reloc."):
                continue
            _sec, i = uleb(p, 0)
            n, i = uleb(p, i)
            for _ in range(n):
                t = p[i]
                i += 1
                _off, i = uleb(p, i)
                idx, i = uleb(p, i)
                if t in addend:
                    while p[i] & 0x80:
                        i += 1
                    i += 1
                if t == 0:
                    out.setdefault(idx, set()).add("call")
                elif t in table:
                    out.setdefault(idx, set()).add("table")
        return out

    def nm(self):
        """[(name, letter, size)] like binutils: T/D defined global, t/d local, W weak, U undefined; kind picks T/D."""
        out = []
        for s in self.syms:
            if s.kind == SECTION or s.name is None:
                continue
            code = "T" if s.kind == FUNCTION else "D" if s.kind == DATA else "G"
            if s.undefined:
                letter = "U"
            elif s.binding == WEAK:
                letter = "W"
            elif s.binding == LOCAL:
                letter = code.lower()
            else:
                letter = code
            out.append((s.name, letter, s.size or 0, s.kind))
        return out

    def find(self, name, defined=None):
        return [s for s in self.syms if s.name == name and s.kind != SECTION
                and (defined is None or s.undefined != defined)]

    def weaken(self, name):
        for s in self.find(name, defined=True):
            s.flags = s.flags & ~BIND_MASK | WEAK

    def globalize(self, name):
        for s in self.find(name, defined=True):
            if s.binding == LOCAL:
                s.flags &= ~BIND_MASK

    def alias(self, name, target, off=0):
        """Define data symbol `name` at target+off, in this object (the ld --defsym of the ELF link: wasm-ld has
        none and the assembler has no .set on data). True when `target` is defined here."""
        t = next((x for x in self.find(target, defined=True) if x.kind in (DATA, FUNCTION)), None)
        if t is None:
            return False
        s = Sym()
        s.kind, s.flags, s.name, s.imp = t.kind, EXPLICIT_NAME if t.kind == FUNCTION else 0, name, None
        s.index, s.seg, s.off, s.size = t.index, t.seg, None, None
        if t.kind == DATA:
            s.off, s.size = t.off + off, max(1, t.size - off)
        self.syms.append(s)
        return True

    def rename(self, mapping):
        for s in self.syms:
            if s.kind != SECTION and s.name in mapping:
                new = mapping[s.name]
                s.name = new
                if s.imp is not None:
                    s.imp[1] = new


def _selftest():
    emcc = os.path.join(os.environ.get("EMSDK", os.path.expanduser("~/opt/emsdk")), "upstream/emscripten/emcc")
    with tempfile.TemporaryDirectory() as d:
        c = os.path.join(d, "a.c")
        open(c, "w").write("static int hid = 3; int g = 1; extern int ext; int ef(void); "
                           "int f(void) { return g + hid + ext + ef(); }\n"
                           "int main(void) { return f(); }\n")
        o, o2 = os.path.join(d, "a.o"), os.path.join(d, "b.o")
        subprocess.run([emcc, "-O0", "-c", c, "-o", o], check=True)
        w = WasmObj(o)
        names = {n: t for n, t, _s, _k in w.nm()}
        assert names["f"] == "T" and names["g"] == "D" and names["hid"] == "d" and names["ext"] == "U", names
        w.save(o2)
        assert {n: t for n, t, _s, _k in WasmObj(o2).nm()} == names
        w.weaken("f")
        w.globalize("hid")
        w.rename({"g": "g_renamed", "ef": "ef2", "ext": "ext2"})
        assert w.alias("g_alias", "g_renamed", 0)
        w.save(o2)
        names = {n: t for n, t, _s, _k in WasmObj(o2).nm()}
        assert names["g_alias"] == "D"
        assert names["f"] == "W" and names["hid"] == "D" and names["g_renamed"] == "D" and names["ef2"] == "U" \
            and names["ext2"] == "U", names
        # the edited object must still link: define what it now needs
        e = os.path.join(d, "e.c")
        open(e, "w").write("int ext2 = 5; int ef2(void) { return 1; }\n")
        subprocess.run([emcc, "-c", e, "-o", os.path.join(d, "e.o")], check=True)
        subprocess.run([emcc, o2, os.path.join(d, "e.o"), "-o", os.path.join(d, "a.js")], check=True)
        r = subprocess.run(["node", os.path.join(d, "a.js")], capture_output=True)
        assert r.returncode == 1 + 3 + 5 + 1, r.returncode
    print("wasm_obj selftest: ok")


if __name__ == "__main__":
    if sys.argv[1:2] == ["--selftest"]:
        _selftest()
    elif sys.argv[1:2] == ["nm"]:
        for n, t, sz, _k in WasmObj(sys.argv[2]).nm():
            print(f"{sz:08x} {t} {n}")
    else:
        sys.exit(__doc__)
