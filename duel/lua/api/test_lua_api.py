"""lua_api.json says what the engine does: the names in it are compared with the engine's source, in both directions, and every example is a
card that loads and plays. So a function added to the engine without its description, or the reverse, is a failure here."""
import re
import shutil
import sys
import tempfile
import unittest
from pathlib import Path

HERE = Path(__file__).resolve().parent
DUEL = HERE.parents[1]
sys.path[:0] = [str(HERE), str(DUEL / "catalog" / "check")]
import check_cards  # noqa: E402
import lua_api  # noqa: E402

PRELUDE = "\n".join(re.findall(r'^    "(.*)\\n",', (DUEL / "lua/effects/lua_effects_prelude.h").read_text(encoding="utf-8"), re.M)).replace('\\"', '"')
GAME = "\n".join(re.findall(r'^    "(.*)\\n",', (DUEL / "lua/effects/lua_game_effect.inc").read_text(encoding="utf-8"), re.M)).replace('\\"', '"')
ENGINE = (DUEL / "lua/effects/lua_effects.c").read_text(encoding="utf-8")
API = lua_api.load()
ENTRIES = {e["name"]: e for e in API["entries"]}
# the tables of names in lua_effects.c and the values here
TABLES = {"KINDS": "kind", "RACES": "race", "ATTRIBUTES": "attribute", "FACES": "face", "POSITIONS": "position", "SIDES": "side", "PLACES": "place", "SCOPES": "scope",
          "PHASES": "phase", "TURNS": "turn", "WHENS": "when", "CAUSES": "cause", "SUMMONS": "effect_summon", "PILES": "pile", "COUNT_ZONES": "count_zone",
          "MATERIAL_ZONES": "material_zone", "CONSUMES": "consume", "WAY_WHENS": "way_when", "PASSIVES": "rule"}


def keys(text):
    return set(re.findall(r"(\w+)=1", text))


def allowed(expression):
    """The keys of the second argument of check_keys."""
    out = keys(expression)
    for name in ("BASE", "FILTER", "SELECT", "COUNT"):
        if re.search(rf"\b{name}\b", expression):
            out |= allowed(re.search(rf"local {name} = (.*(?:\n .*)*)", PRELUDE)[1])
    return out


def between(start, end):
    at = PRELUDE.index(start)
    return PRELUDE[at:PRELUDE.index(end, at)]


CONSTRUCTORS = {name: between(f"local {name} = readonly({{", f"'{name}')") for name in ("Target", "Cost", "Limit", "Duration", "Status", "Effect", "Summon")}


class LuaApiTests(unittest.TestCase):
    def test_every_value_of_the_engine_is_described(self):
        for table, name in TABLES.items():
            there = re.findall(r'\{"([\w-]+)", ', re.search(rf"Name {table}\[\] = \{{(.*?)\{{NULL", ENGINE, re.S)[1])
            self.assertEqual(sorted(there), sorted(API["values"][name]["items"]), table)
        events = re.search(r"\} EVENTS\[\] = \{(.*?)\};", ENGINE, re.S)[1]
        self.assertEqual(sorted(re.findall(r'\{"(\w+)"', events)), sorted(API["values"]["event"]["items"]))
        pools = re.search(r"\} POOLS\[\] = \{(.*?)\};", ENGINE, re.S)[1]
        self.assertEqual(sorted(re.findall(r'\{"(\w+)"', pools)), sorted(API["values"]["target_zone"]["items"]))

    def test_every_function_of_the_engine_is_described(self):
        there = {f"{group}.{name}" for group, text in CONSTRUCTORS.items() for name in re.findall(r"^(?:  |local \w+ = readonly\(\{)(\w+) = ", text, re.M)}
        there |= {"Status.def"} | {"ctx:" + n for n in re.findall(r"(?:^  |, )(\w+) = (?:on_\w+\(|function)", between("local METHODS = {", "local function context()"), re.M)}
        there |= {"ctx." + n for n in re.findall(r"(\w+) = ", re.search(r"local fields = (\{controller = side.*(?:\n .*)*?\})\n", PRELUDE)[1])}
        there |= {"event." + n for n in re.findall(r"(\w+) = ", re.search(r"local fields = (\{card = card\(id\).*)", PRELUDE)[1])}
        there |= {"card." + n for n in re.findall(r'strcmp\(key, "(\w+)"\) == 0', ENGINE[ENGINE.index("static int h_card("):ENGINE.index("static int h_call(")])}
        there |= {"cards." + n for n in re.findall(r"(\w+) = function", re.search(r"local methods = (.*)", PRELUDE)[1])}
        there |= {"Material.named"} | {n for n in re.findall(r"(\w+) = ", between("local API = {", "local function run_file"))
                                       if n not in CONSTRUCTORS and n not in ("API", "Action", "string", "table", "math")}
        refused = {n for n in there if n in ("Effect.restriction", "Effect.rule")}        # they only say that they are not there
        described = {n for n in ENTRIES if not re.match(r"(string|table|math)\.", n)}
        there |= {"Action." + n for n in self.actions()} | {"Action.move"}  # another way to write seven of them
        self.assertEqual(sorted(there - refused), sorted(described))

    def actions(self):
        """The actions of Effect.game and their fields, in lua_game_effect.inc."""
        lines = GAME[GAME.index("local ACTIONS = {"):GAME.index("local function action(")]
        return {m[1]: keys(m[2]) for m in re.finditer(r"^    (\w+) = \{\d+, \{([^}]*)\}", lines, re.M)}

    def test_every_field_of_the_games_effects_is_described(self):
        waits, linking = (set(re.findall(r"(\w+)=\d", re.search(rf"local {k} = (\{{.*?\}})", GAME)[1])) for k in ("WAITS", "LINKING"))
        for name, there in self.actions().items():
            self.compare("Action." + name, there | {"if_did", "if_possible", "only_if", "results", "text"} | ({"later"} if name in waits else set()) | ({"link"} if name in linking else set()))
        self.compare("Effect.game", keys(re.search(r"check_keys\(t, (\{when=.*?\}), what\)", GAME)[1]))
        shared = keys(re.search(r"local CARDS = (\{.*?\})", GAME, re.S)[1])
        wanted = {"game filter": shared, "game per": shared | {"controller", "zone"}, "game against": shared | {"controller"}, "game targets": shared | {"controller"}, "game cause": set(" ".join(re.findall(r"set '([a-z ]*)'", GAME)).split()), "game cards": shared | keys(re.search(r"local CHOSEN = (.*)", GAME)[1]),
                  "game cost": keys(re.search(r"check_keys\(t, (\{life_points=.*?this_card.*?\})", GAME, re.S)[1]), "game comparison": keys(re.search(r"check_keys\(c, (\{with=.*?\})", GAME)[1]),
                  "game condition": set().union(*(keys(m) for m in re.findall(r"check_keys\(t, (\{(?:cards=1, life_points|happened|phase|compare|battling)=.*?\})", GAME))) | {"card", "is", "is_not"}, "game luck": {"die", "coins", "each_result"}}
        for name, there in wanted.items():
            self.assertEqual({f["name"] for f in API["fields"][name]}, there, name)
        for name, table in (("moment", "MOMENTS"), ("game_zone", "GAME_ZONES"), ("player", "PLAYERS"), ("picked", "PICKED")):
            there = re.search(rf"{table}\b[^=]*= (?:\{{self=0, opponent=1, any=2\}}, )?\{{(.*?)\}}", GAME, re.S)[1]
            self.assertEqual(set(re.findall(r"(\w+)=\d", there)), set(API["values"][name]["items"]), name)
        deeds = " ".join(re.findall(r"'([^']*)'", GAME[GAME.index("local DEEDS = words("):GAME.index("DEEDS[k] = v end")]))
        self.assertEqual(set(deeds.split()), set(API["values"]["deed"]["items"]))
        for name, first in (("rule", "RULES = bits"), ("prohibition", "PROHIBITIONS = bits"), ("turn_phase", "PHASES = bits")):
            text = GAME[GAME.index(first):]
            later = set(re.findall(rf"^  {first.split()[0]}\.(\w+) = ", GAME, re.M))     # a list has room for 512 letters
            self.assertEqual(set(" ".join(re.findall(r"'([^']*)'", text[:text.index(")")])).split()) | later, set(API["values"][name]["items"]), name)

    def test_every_field_of_the_engine_is_described(self):
        for group, text in CONSTRUCTORS.items():
            for m in re.finditer(r"^  (\w+) = function\(t\)\n(.*?)^  end", text, re.M | re.S):
                check = re.search(r"check_keys\(t, (.*), [^,]+\)\n", m[2])
                if check:
                    self.compare(f"{group}.{m[1]}", allowed(check[1]))
        self.compare("Target.select", allowed("SELECT"))
        self.compare("ctx:count", allowed("COUNT"))
        self.compare("Material", keys(re.search(r"check_keys\(t, (.*), 'Material'\)", PRELUDE)[1]))

    def compare(self, name, there):
        fields = [f["name"] for f in lua_api.fields_of(API, ENTRIES[name])]
        self.assertEqual(sorted(fields), sorted(there), name)

    def test_the_description_is_complete_in_itself(self):
        groups = {g["name"] for g in API["groups"]}
        for e in API["entries"]:
            self.assertIn(e["group"], groups)
            self.assertTrue(e["summary"].endswith("."), e["name"])
            for f in lua_api.fields_of(API, e) + e.get("params", []):
                self.assertTrue(f["text"], (e["name"], f["name"]))
                self.assertTrue(f["type"] != "choice" or f["values"] in API["values"], (e["name"], f["name"]))
            if e["kind"] == "function" or e.get("where") == "resolve":
                self.assertTrue(e.get("examples"), e["name"] + " needs an example")

    def test_every_example_loads_and_plays(self):
        guide = [{"card": m[1], "lua": m[2].strip("\n")} for m in re.finditer(r"<!-- card: ([\w -]+) -->\n```lua\n(.*?)```", lua_api.GUIDE.read_text(encoding="utf-8"), re.S)]
        self.assertGreater(len(guide), 9)
        self.assertEqual(len(guide), lua_api.GUIDE.read_text(encoding="utf-8").count("```lua"), "every script of the guide says its card")
        library = "\n".join(f"assert({'type(' + n + ') == \"function\"'}, \"{n}\")" for n, e in ENTRIES.items() if e["kind"] == "library")
        examples = [x for e in API["entries"] for x in e.get("examples", [])] + guide
        examples.append({"card": "monster", "lua": library + "\nreturn Effect.continuous { apply = Status.atk(100) }"})
        with tempfile.TemporaryDirectory() as tmp:
            shutil.copytree(DUEL / "catalog/fixtures/cards", Path(tmp) / "cards")
            for i, e in enumerate(examples):
                kind, _, rest = e["card"].partition(" ")
                stats = 'race = "warrior"\nattribute = "earth"\nlevel = 4\natk = 1200\ndef = 1000\n'
                toml = f'id = "doc.e{i}"\nname = "Example {i}"\ntype = "{kind}"\n'
                toml += stats + f'abilities = ["{rest or "effect"}"]\n' if kind == "monster" else f'subtype = "{rest}"\n'
                folder = Path(tmp) / "cards" / f"e{i}"
                folder.mkdir()
                (folder / "card.toml").write_text(toml)
                for name, text in lua_api.files_of(e):
                    (folder / name).write_text(text, encoding="utf-8")
            status, text = check_cards.check(Path(tmp) / "cards", 150)
        self.assertEqual(status, 0, text[-3000:])

    def test_the_reference_is_up_to_date(self):
        self.assertEqual(lua_api.REFERENCE.read_text(encoding="utf-8"), lua_api.markdown(API), "run duel/lua/api/lua_api.py md")
        page = lua_api.page(API)
        ids = re.findall(r' id="([^"]+)"', page)
        self.assertEqual(len(ids), len(set(ids)), [i for i in ids if ids.count(i) > 1])
        self.assertEqual([a for a in re.findall(r'href="#([^"]+)"', page) if a not in ids], [])


if __name__ == "__main__":
    unittest.main()
