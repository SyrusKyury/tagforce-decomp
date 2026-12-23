#!/usr/bin/env python3
"""The description of the card scripts (lua_api.json) and what is made from it.

usage: lua_api.py md              writes docs/duel-engine/LUA-REFERENCE.md
       lua_api.py site OUTDIR     writes OUTDIR/index.html: the guide (docs/duel-engine/LUA-GUIDE.md) and the reference as one page
The card editor gets the JSON itself (duel/release/browser-solo/build_demo.py). Stdlib only.
"""
import html
import json
import re
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
DOCS = HERE.parents[2] / "docs" / "duel-engine"
REFERENCE, GUIDE = DOCS / "LUA-REFERENCE.md", DOCS / "LUA-GUIDE.md"
REPO = "https://github.com/SyrusKyury/tagforce-decomp/blob/main/"


def load():
    return json.loads((HERE / "lua_api.json").read_text(encoding="utf-8"))


def fields_of(api, entry):
    """The fields of the table an entry takes, its own first."""
    own = list(entry.get("fields", []))
    more = [f for group in entry.get("include", []) for f in api["fields"][group]]
    return own + [f for f in more if f["name"] not in {x["name"] for x in own} | set(entry.get("without", []))]


def signature(entry):
    if entry["kind"] == "library":
        return entry["signature"]
    if entry["kind"] in ("property", "constant"):
        return entry["name"]
    if entry.get("takes") == "table":
        return entry["name"] + " { ... }"
    if entry.get("takes") == "list":
        return entry["name"] + " { a, b, ... }"
    inside = ""
    for i, p in enumerate(entry.get("params", [])):
        text = (", " if i else "") + p["name"]
        inside += f"[{text}]" if p.get("optional") or p.get("default") else text
    return f"{entry['name']}({inside})"


def files_of(example):
    """The Lua files of an example: [(name, text)]."""
    prefix = "summon-this" if re.search(r"^return Summon\.", example["lua"], re.M) else "effect-this"
    return [(prefix + ".lua", example["lua"] + "\n"), *example.get("also", {}).items()]


# ---- markdown
def type_text(field):
    kind = field["type"]
    if kind == "integer" and "min" in field:
        return f"integer, {field['min']} to {field['max']}"
    if field.get("table"):
        return "table" if kind == "table" else "table, or one of the values"
    if kind == "function":
        return f"function({', '.join(field['args'])})"
    return "one of the values" if kind == "choice" else kind


def values_text(api, field):
    if "values" not in field:
        return ""
    plain = [f'`"{name}"`' for name, text in api["values"][field["values"]]["items"].items() if not text]
    return " " + ", ".join(plain) + "." if plain else ""


def values_notes(api, field):
    """The other values, each with its words."""
    return "".join(f'<br>`"{n}"`: {t[0].lower() + t[1:] if t[:2] != "LP" else t}.' for n, t in api["values"].get(field.get("values"), {"items": {}})["items"].items() if t)


def table(api, rows, head):
    out = [f"| {head} | Type | Default | |", "|---|---|---|---|"]
    for f in rows:
        default = "**required**" if f.get("required") else f"`{f['default']}`" if "default" in f else ""
        out.append(f"| `{f['name']}` | {type_text(f)} | {default} | {f['text']}{values_text(api, f)}{values_notes(api, f)} |")
    return out


def entry_text(api, entry):
    out = [f"### `{entry['name']}`", "", entry["summary"], ""]
    if entry["kind"] not in ("property", "constant"):
        out += ["```text", signature(entry) + (f" -> {entry['returns']}" if entry.get("returns") else ""), "```", ""]
    fields = [f for f in fields_of(api, entry) if "filter" not in entry.get("include", []) or f not in api["fields"]["filter"]]
    if entry.get("params"):
        out += table(api, [{**p, "required": not (p.get("optional") or p.get("default"))} for p in entry["params"]], "Argument") + [""]
    if fields:
        out += table(api, fields, "Field") + [""]
    if "filter" in entry.get("include", []):
        without = entry.get("without")
        out += ["Also the [filters](#filters)" + (", without " + ", ".join(f"`{w}`" for w in without) if without else "") + ".", ""]
    if entry["name"] == "Event":
        out += [", ".join(f"`Event.{n}`" for n in api["values"]["event"]["items"]) + ".", ""]
    out += [f"- {r}" for r in entry.get("rules", [])] + ([""] if entry.get("rules") else [])
    for e in entry.get("examples", []):
        for name, text in files_of(e)[1:]:
            out += [f"```lua\n-- {name}\n{text}```", ""]
        out += [f"```lua\n{e['lua']}\n```", ""]
    return out


def markdown(api):
    out = ["# Lua reference", "", "<!-- Made by duel/lua/api/lua_api.py from lua_api.json. Do not edit by hand. -->", "",
           "Every function a card script can use. New to it? Start with the [guide](LUA-GUIDE.md). Every example here is run by the tests.", ""]
    for group in api["groups"]:
        out += [f"## {group['name']}", "", group["text"], ""]
        entries = [e for e in api["entries"] if e["group"] == group["name"]]
        if group["name"] == "Choosing cards":
            out += ["### Filters", "", "`Target.select`, `Target.all`, `Material` and `ctx:count` take these fields. A card fits when all the written ones hold.", "",
                    *table(api, api["fields"]["filter"], "Field"), ""]
        if group["name"] == "Actions of the game":
            for name, title, text in (("game cards", "Cards", "What `cards` takes. Exactly one of `choose`, `random` and `all`. `per` takes the same without them."), ("game condition", "Condition", "What `condition` takes."),
                                      ("game cost", "Cost", "What `cost` takes. `which` has the fields of [cards](#cards) from `type` on."), ("game amount", "Amount from a card", "What `amount` and `set` take instead of a number."), ("game about", "Only if", "What `only_if` takes. Exactly one of `is` and `is_not`."),
                                      ("game luck", "Luck", "What `luck` takes, beside `\"coin\"`.")):
                out += [f"### {title}", "", text, "", *table(api, api["fields"][name], "Field"), ""]
        if group["name"] == "Lua itself":
            out += ["| Function | |", "|---|---|", *(f"| `{e['signature'].replace('|', chr(92) + '|')}` | {e['summary'].replace('|', chr(92) + '|')} |" for e in entries), ""]
            continue
        small = [e for e in entries if e["kind"] == "property" and not e.get("examples") and not e.get("rules")]
        for e in entries:
            if e not in small:
                out += entry_text(api, e)
        for owner in dict.fromkeys(e["of"] for e in small):
            name = {"Context": "ctx", "Event": "event", "Card": "card"}[owner]
            out += [f"### Properties of `{name}`", "", api["types"][owner]["text"], "", "| Property | Type | |", "|---|---|---|",
                    *(f"| `{e['name']}` | {e['returns']} | {e['summary']} |" for e in entries if e["kind"] == "property" and e["of"] == owner), ""]
    return "\n".join(out).rstrip() + "\n"


# ---- the page: a renderer for the part of markdown these two files use
def slug(text):
    return re.sub(r"[^a-z0-9_ -]", "", text.lower()).strip().replace(" ", "-")


def inline(text):
    codes = []

    def keep(m):
        codes.append(m[1])
        return f"\0{len(codes) - 1}\0"
    text = html.escape(re.sub(r"`([^`]+)`", keep, text), quote=False).replace("&lt;br&gt;", "<br>")
    text = re.sub(r"\*\*([^*]+)\*\*", r"<strong>\1</strong>", text)
    text = re.sub(r"(?<![\w*])\*([^*\n]+)\*(?![\w*])", r"<em>\1</em>", text)

    def link(m):
        to = m[2]
        if to.startswith(("LUA-REFERENCE.md", "LUA-GUIDE.md")):
            to = "#" + to.partition("#")[2] if "#" in to else "#lua-reference" if "REFERENCE" in to else "#lua-for-cards"
        elif not to.startswith(("http", "#")):
            to = REPO + re.sub(r"[^/]+/\.\./", "", "docs/duel-engine/" + to).replace("docs/../", "")
        return f'<a href="{html.escape(to)}">{m[1]}</a>'
    text = re.sub(r"\[([^\]]+)\]\(([^)]+)\)", link, text)
    return re.sub(r"\0(\d+)\0", lambda m: f"<code>{html.escape(codes[int(m[1])], quote=False)}</code>", text)


def render(text):
    """Returns (html, [(level, id, title)])."""
    out, toc, lines, i = [], [], re.sub(r"<!--.*?-->\n?", "", text, flags=re.S).split("\n"), 0
    while i < len(lines):
        line = lines[i]
        if line.startswith("```"):
            lang, body = line[3:].strip(), []
            i += 1
            while not lines[i].startswith("```"):
                body.append(lines[i])
                i += 1
            out.append(f'<pre class="{lang}"><code>{html.escape(chr(10).join(body), quote=False)}</code></pre>')
        elif m := re.match(r"(#{1,4}) (.*)", line):
            level, title = len(m[1]), m[2]
            toc.append((level, slug(title), title.replace("`", "")))
            out.append(f'<h{level} id="{slug(title)}">{inline(title)}</h{level}>')
        elif line.startswith("|"):
            rows = []
            while i < len(lines) and lines[i].startswith("|"):
                rows.append([c.strip().replace("\\|", "|") for c in re.split(r"(?<!\\)\|", lines[i])[1:-1]])
                i += 1
            i -= 1
            cells = lambda row, tag: "<tr>" + "".join(f"<{tag}>{inline(c)}</{tag}>" for c in row) + "</tr>"
            out.append(f'<div class="scroll"><table><thead>{cells(rows[0], "th")}</thead><tbody>{"".join(cells(r, "td") for r in rows[2:])}</tbody></table></div>')
        elif m := re.match(r"(- |\d+\. )", line):
            tag, items = ("ul" if m[1] == "- " else "ol"), []
            while i < len(lines) and (re.match(r"- |\d+\. ", lines[i]) or (lines[i].startswith("  ") and items)):
                if lines[i].startswith("  "):
                    items[-1] += " " + lines[i].strip()
                else:
                    items.append(re.sub(r"^(- |\d+\. )", "", lines[i]))
                i += 1
            i -= 1
            out.append(f"<{tag}>" + "".join(f"<li>{inline(x)}</li>" for x in items) + f"</{tag}>")
        elif line.startswith("> "):
            body = []
            while i < len(lines) and lines[i].startswith(">"):
                body.append(lines[i][1:].strip())
                i += 1
            i -= 1
            out.append(f"<blockquote>{inline(' '.join(body))}</blockquote>")
        elif line.strip():
            body = []
            while i < len(lines) and lines[i].strip() and not re.match(r"#|\||```|- |\d+\. |> ", lines[i]):
                body.append(lines[i])
                i += 1
            i -= 1
            out.append(f"<p>{inline(' '.join(body))}</p>")
        i += 1
    return "\n".join(out), toc


def page(api):
    guide, guide_toc = render(GUIDE.read_text(encoding="utf-8"))
    reference, reference_toc = render(markdown(api))
    items = "".join(f'<a class="l{level}" href="#{at}">{html.escape(title)}</a>' for level, at, title in guide_toc + reference_toc)
    return (HERE / "page.html").read_text(encoding="utf-8").replace("<!--TOC-->", items).replace("<!--BODY-->", guide + "\n" + reference) \
        .replace("/*ASSIST*/", (HERE / "lua_assist.js").read_text(encoding="utf-8")).replace("/*API*/", json.dumps(api, ensure_ascii=False).replace("</", "<\\/"))


def main(argv):
    if argv[1:] == ["md"]:
        REFERENCE.write_text(markdown(load()), encoding="utf-8")
        print(REFERENCE)
    elif len(argv) == 3 and argv[1] == "site":
        out = Path(argv[2])
        out.mkdir(parents=True, exist_ok=True)
        (out / "index.html").write_text(page(load()), encoding="utf-8")
        print(out / "index.html")
    else:
        print(__doc__)
        return 2
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
