"""The page of cards: a card of the game is opened, changed and saved, and the deck builder shows it. A part of duel/release/browser-solo/cards_check.py.
The names of the cards are in the repository; their texts, values and pictures come from the web, which the test replaces."""
import json

import cdp_check

WEB = """(() => {
  const head = (...h) => [...h, 0, 0, 0, 0, 0, 0, 0, 0].slice(0, 8), one = (number, name, h, atk, def, ability = "") => [number, { number, name, description: "Words of " + name, head: head(...h), atk, def, ability, password: number, token: false, scripts: [] }];
  const facts = { cards: new Map([one(4007, "Card A", [1, 0, 5, 1, 8, 0], 3000, 2500), one(4041, "Card B", [1, 0, 18, 2, 7, 1], 2500, 2100), one(4049, "Card F", [1, 0, 12, 4, 7, 2], 2100, 1800), one(4343, "Card S", [2, 0], 0, 0)]), byPassword: new Map() };
  TFFacts.load = async () => facts;
  const draw = (w, h) => { const c = Object.assign(document.createElement("canvas"), { width: w, height: h }), g = c.getContext("2d"); g.fillStyle = "#2468ac"; g.fillRect(0, 0, w, h); g.fillStyle = "#fc4"; g.fillRect(w / 4, h / 4, w / 2, h / 2); return c; };
  TFArt.image = async () => null;
  TFArt.illustration = async () => draw(192, 192);
})()"""


def edited(page):
    ev = page.cdp.eval

    def true(test):
        try:
            return bool(cdp_check.wait_for(page.cdp, test, 10))
        except RuntimeError:
            return False

    ev(WEB)
    toml = lambda: ev("document.getElementById('e-toml').textContent")
    saved = lambda n: json.loads(ev(f"JSON.stringify((({{ c, why }}) => [c.id, c.name, c.replaces, Boolean(c.keeps), why])(TFCards.get().cards.find((x) => x.c.replaces === {n}) || {{ c: {{}} }}))"))
    wait = lambda what, test: page.expect(what, true(test), ev("document.body.innerText.slice(0, 300)"))
    ev("TFCreator.go('cards')")
    wait("the button for a card of the game", "!document.getElementById('edit-game').disabled")
    ev("document.getElementById('edit-game').click()")
    wait("its list is open", "Boolean(document.querySelector('.g-pick[open] .g-card'))")
    first = ev("document.querySelector('.g-name').textContent")
    ev("""(() => { const i = document.querySelector('.g-pick input'); Object.getOwnPropertyDescriptor(HTMLInputElement.prototype, 'value').set.call(i, '4007'); i.dispatchEvent(new Event('input', { bubbles: true })); })()""")
    wait("a number finds its card", "document.querySelectorAll('.g-card').length === 1")
    page.expect("the list began with all of them", bool(first), first)
    ev("document.querySelector('.g-card').click()")
    wait("the form opens with what the card has", "!document.getElementById('editor').hidden && !document.querySelector('.g-pick')")
    page.expect("its values", 'name = "Card A"' in toml() and "atk = 3000" in toml() and "replaces = 4007" in toml() and "level = 8" in toml() and "password" not in toml(), toml())
    page.expect("its picture", true("document.querySelector('#e-preview .face').dataset.picture === 'shown'"))
    hidden = ev("['e-copies', 'e-obtain', 'e-password'].every((id) => document.getElementById(id).getClientRects().length === 0) && document.getElementById('e-edited').getClientRects().length > 0")
    page.expect("what stays the game's is not asked", hidden)
    page.shot("edit-game.png")
    ev("""(() => { const set = (id, v) => { const e = document.getElementById(id); e.value = v; e.dispatchEvent(new Event('input', { bubbles: true })); }; set('e-name', 'Card A, new'); set('e-atk', '3300'); document.querySelector('#e-form [type=submit]').click(); })()""")
    wait("it is saved", "document.getElementById('editor').hidden")
    page.expect("as the card of the game, with the effect it has", saved(4007) == ["edit.4007", "Card A, new", 4007, True, None], str(saved(4007)))

    # a Spell, as it is: only its look
    ev("TFCards.editGame(4343)")
    wait("a Spell opens", "!document.getElementById('editor').hidden")
    wait("with its own effect it is ready", "document.getElementById('e-preview').innerText.includes('Ready')")
    ev("document.getElementById('e-keep').click()")
    wait("without an effect it is not ready", "document.getElementById('e-preview').innerText.includes('Cannot be played')")
    ev("(() => { const s = document.getElementById('e-rarity'); s.value = 'secret'; s.dispatchEvent(new Event('input', { bubbles: true })); s.dispatchEvent(new Event('change', { bubbles: true })); })()")
    wait("its rarity is seen all the same", "document.querySelector('#e-preview .light.r-secret') !== null")
    ev("document.getElementById('e-keep').click()")
    wait("with its own it is", "document.getElementById('e-preview').innerText.includes('Ready')")
    ev("document.querySelector('#e-form [type=submit]').click()")
    wait("it is saved too", "document.getElementById('editor').hidden")
    page.expect("and keeps its effect", saved(4343)[2:] == [4343, True, None], str(saved(4343)))

    # a Fusion Monster stays one; the same card is opened again
    ev("TFCards.editGame(4049)")
    wait("a Fusion Monster opens", "!document.getElementById('editor').hidden")
    page.expect("its kind is fixed", ev("document.getElementById('e-category').value === 'fusion' && document.getElementById('e-category').disabled"))
    page.expect("with its effect it needs no materials of mine", ev("document.querySelectorAll('#e-summons li').length") == 0)
    ev("document.getElementById('e-cancel').click(); document.getElementById('e-cancel').click()")
    wait("closed", "document.getElementById('editor').hidden")
    ev("TFCards.editGame(4007)")
    wait("the edited one opens again", "document.getElementById('e-name').value === 'Card A, new'")
    ev("document.getElementById('e-cancel').click()")

    # the other screens show it as it is now: the list of the cards of the game, and the fields that ask for a card
    ev("TFCreator.go('cards')")
    wait("the list again", "!document.getElementById('edit-game').disabled")
    ev("document.getElementById('edit-game').click()")
    wait("the edited ones come first, with their new look", "document.querySelectorAll('.g-pick .g-card canvas.face').length === 2 && [...document.querySelectorAll('.g-name')].slice(0, 2).some((e) => e.textContent === 'Card A, new')")
    page.shot("edited-list.png")
    ev("""(() => { const i = document.querySelector('.g-pick input'); Object.getOwnPropertyDescriptor(HTMLInputElement.prototype, 'value').set.call(i, %s); i.dispatchEvent(new Event('input', { bubbles: true })); })()""" % json.dumps("a, new"))
    wait("it is found by its new name", "document.querySelectorAll('.g-card').length === 1")
    ev("document.querySelector('.g-pick header button').click()")
    page.expect("the name everywhere", ev("TF_GAME_CARDS.live.get(4007)") == "Card A, new", ev("TF_GAME_CARDS.live.get(4007)"))

    # the frame and the type of the Egyptian Gods
    ev("TFCards.edit(null)")
    wait("a new card", "!document.getElementById('editor').hidden")
    for frame in ("yellow", "blue", "red"):
        ev("(() => { const put = (id, v) => { const e = document.getElementById(id); e.value = v; e.dispatchEvent(new Event('input', { bubbles: true })); e.dispatchEvent(new Event('change', { bubbles: true })); }; put('e-name', 'The ' + '%s' + ' one'); put('e-race', 'divine-beast'); put('e-attribute', 'divine'); put('e-level', '10'); put('e-atk', '4000'); put('e-def', '4000'); put('e-text', 'Words of a god.'); put('e-frame', '%s'); })()" % (frame, frame))
        wait("it is drawn again", "document.getElementById('e-toml').textContent.includes('frame = \"%s\"')" % frame)
        page.expect("a frame: " + frame, 'frame = "%s"' % frame in toml() and 'race = "divine-beast"' in toml() and true("document.getElementById('e-preview').innerText.includes('Ready')"), toml())
        page.shot("frame-%s.png" % frame)
    ev("(() => { const e = document.getElementById('e-type'); e.value = 'spell'; e.dispatchEvent(new Event('change', { bubbles: true })); })()")
    wait("it is a Spell", "!document.getElementById('e-toml').textContent.includes('frame')")
    page.expect("a Spell has none", "frame" not in toml() and ev("document.getElementById('e-frame').getClientRects().length") == 0, toml())
    ev("document.getElementById('e-cancel').click(); document.getElementById('e-cancel').click()")
    wait("closed once more", "document.getElementById('editor').hidden")

    # the builders have it once, with its new name
    ev("TFCards.newDeck()")
    wait("the deck builder", "document.querySelectorAll('#d-hits li').length > 10")
    ev("(() => { const i = document.getElementById('d-search'); i.value = 'card a, new'; i.dispatchEvent(new Event('input', { bubbles: true })); })()")
    page.expect("the edited card is in its list", true("document.querySelectorAll('#d-hits li').length === 1 && document.querySelector('#d-hits li').dataset.key === 'game:4007'"), ev("document.getElementById('d-hits').innerText"))
    ev("document.getElementById('d-cancel').click()")
