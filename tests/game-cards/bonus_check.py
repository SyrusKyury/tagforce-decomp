"""The page of cards: what the monster that an effect Summons gets. A part of duel/release/browser-solo/cards_check.py."""
import cdp_check


def bonuses(page):
    ev = page.cdp.eval
    text = lambda selector: ev(f"[...document.querySelectorAll({selector!r})].map((e) => e.textContent).join('\\n')")
    press = lambda selector: ev(f"document.querySelector({selector!r}).click()")
    choose = lambda part, value: ev(f"(() => {{ const e = [...document.querySelectorAll('#e-scripts li:not(.off) [data-part=\"{part}\"]')].pop(); e.value = {value!r}; e.dispatchEvent(new Event('change', {{ bubbles: true }})); }})()")
    sentence = lambda: text("#e-scripts li:not(.off) .sentence")
    ready = lambda: bool(cdp_check.wait_for(page.cdp, "document.getElementById('e-preview').innerText.includes('Ready')"))
    ev("TFCreator.go('cards'); TFCards.edit(null)")
    cdp_check.wait_for(page.cdp, "!document.getElementById('editor').hidden")
    ev("(() => { const e = document.getElementById('e-name'); e.value = 'The one who calls'; e.dispatchEvent(new Event('input', { bubbles: true })); document.getElementById('e-add').click(); })()")
    choose("timing", "summon")
    choose("do.0.verb", "summon")
    page.expect("a Summon asks what the monster gets", "What the summoned monster gets" in text("#e-scripts .gets h5") and "Nothing" in text("#e-scripts .gets p"), text("#e-scripts"))
    press("#e-scripts [data-gets=atk]")
    page.expect("ATK for it", "that monster gains 500 ATK for as long as it stays on the field" in sentence() and ev("document.querySelectorAll('#e-scripts .gets-one').length") == 1, sentence())
    press("#e-scripts [data-gets=rule]")
    page.expect("and a rule, in the same place", ev("document.querySelectorAll('#e-scripts .gets-one').length") == 2 and ev("document.querySelectorAll('#e-scripts .material-row').length") == 1, sentence())
    press("#e-scripts [data-gets=give]")
    page.expect("an effect opens its own page", ev("document.querySelector('#e-scripts li:not(.off) [data-part=given]').value") == "1" and "For the monster it gives this to" in sentence() and "Given by Effect 1" in text("#e-scripts li:not(.off) .help"), sentence())
    page.expect("under the one that gives it", ev("document.querySelectorAll('#e-tree li li li').length") == 1 and "Its effect 2" in text("#e-tree li li li"), text("#e-tree"))
    page.expect("the card is ready", ready(), ev("document.getElementById('e-preview').innerText"))
    ev("[...document.querySelectorAll('#e-scripts li:not(.off) .help button')].find((b) => b.textContent.startsWith('Given by')).click()")
    page.expect("and back", "gives" in sentence() or "has the effect" in sentence(), sentence())
    page.expect("the effect is there to open", ev("document.querySelectorAll('#e-scripts li:not(.off) .given-one').length") == 1)
    page.shot("bonus.png", 1280, 1500)
    page.shot("bonus-phone.png", 390, 1500)
    press("#e-scripts li:not(.off) .gets-one .remove")
    page.expect("one is taken away alone", ev("document.querySelectorAll('#e-scripts li:not(.off) .gets-one').length") == 2 and "500 ATK" not in sentence(), sentence())
    ev("document.getElementById('e-cancel').click(); document.getElementById('e-cancel').click()")
