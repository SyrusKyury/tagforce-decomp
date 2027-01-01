"""The page of cards: people on the map of an event, dragged and programmed. A part of duel/release/browser-solo/cards_check.py. Without a disc the room is a floor of cells."""
import json

import cdp_check


def stage(page):
    ev = page.cdp.eval
    wait = lambda condition: cdp_check.wait_for(page.cdp, condition)
    fill = lambda i, value: ev(f"(() => {{ const e = document.querySelector({json.dumps(i)}); e.value = {json.dumps(value)}; e.dispatchEvent(new Event('input', {{bubbles: true}})); e.dispatchEvent(new Event('change', {{bubbles: true}})); }})()")
    click = lambda selector: ev(f"document.querySelector({json.dumps(selector)}).click()")
    kinds = lambda: ev("[...document.querySelectorAll('#v-scene > div > ul > .v-step > .v-head b')].map((b) => b.textContent).join()")
    toml = lambda: ev("(() => { let t = ''; const keep = TFPatch.open; TFPatch.open = (f) => { t = f.filter((x) => /event\\.toml$/.test(x.path)).map((x) => new TextDecoder().decode(x.bytes)).join(); return keep(f); }; document.querySelector('#v-form button[type=submit]').click(); TFPatch.open = keep; return t; })()")

    def mouse(*points):                                     # down at the first, over the others, up at the last; in pixels of the canvas
        ev(f"""(() => {{ const c = document.getElementById('v-map-view'), b = c.getBoundingClientRect(), at = (t, [x, y]) => c.dispatchEvent(new PointerEvent(t, {{ bubbles: true, pointerId: 1, button: 0, clientX: b.left + x * b.width / 960, clientY: b.top + y * b.height / 544 }}));
          const p = {json.dumps(points)}; at('pointerdown', p[0]); p.slice(1).forEach((q) => at('pointermove', q)); at('pointerup', p[p.length - 1]); }})()""")

    def who(name):                                          # clicked in the list beside the map
        ev(f"[...document.querySelectorAll('#v-map-people button')].find((b) => b.textContent.endsWith({json.dumps(name)})).click()")

    ev("TFCreator.go('events')")
    click("#new-event")
    wait("!document.getElementById('event').hidden")
    page.expect("without a room there is no map", ev("document.getElementById('v-map-stage').hidden"))
    fill("#v-name", "On the map"); fill("#v-room", "9")
    wait("!document.getElementById('v-map-stage').hidden && /cells/.test(document.getElementById('v-map-note').textContent)")
    who("The player"); mouse((480, 272))
    page.expect("the player is put on the floor", kinds() == "Somebody stands on the map" and ev("document.querySelector('#v-scene .v-step select').value") == "0", kinds())
    fill("#v-map-find", "jaden"); who("Jaden Yuki"); mouse((661, 272)); fill("#v-map-find", "")
    page.expect("and somebody else", kinds().count("stands") == 2, kinds())
    place = lambda: ev("[...document.querySelectorAll('#v-scene > div > ul > .v-step')].at(-1).querySelectorAll('input[type=number]').length && [...[...document.querySelectorAll('#v-scene > div > ul > .v-step')].at(-1).querySelectorAll('input[type=number]')].map((i) => i.value).join()")
    first = place(); mouse((661, 212), (661, 230), (661, 212))
    page.expect("taken at his head and put back he is where he was", place() == first and kinds().count("stands") == 2, f"{first} {place()}")
    mouse((661, 212), (661, 230), (571, 212)); mouse((571, 212), (571, 230), (661, 212))
    page.expect("moved there and back too, without a new step", place() == first and kinds().count(",") == 1, f"{first} {place()} {kinds()}")
    ev("""(() => { const c = document.getElementById('v-map-view').getBoundingClientRect(), b = [...document.querySelectorAll('#v-map-people button')].at(-1), q = b.getBoundingClientRect(), go = (e, t, x, y) => e.dispatchEvent(new PointerEvent(t, { bubbles: true, pointerId: 1, button: 0, clientX: x, clientY: y }));
      go(b, 'pointerdown', q.left + 5, q.top + 5); go(window, 'pointermove', c.left + 200, c.top + 100); go(window, 'pointermove', c.left + 220, c.top + 110); go(window, 'pointerup', c.left + 220, c.top + 110); })()""")
    page.expect("somebody is dragged out of the list", kinds().count("stands") == 3 and not ev("document.querySelector('.v-carry') !== null"), kinds())
    ev("[...document.querySelectorAll('#v-scene > div > ul > .v-step')].at(-1).querySelector('.v-head button:last-of-type').click()")
    fill("#v-map-drag", "walk"); mouse((661, 252), (620, 252), (480, 460))
    page.expect("a drag on the map makes him walk", kinds().endswith("Somebody walks"), kinds())
    page.expect("somebody in the way is walked around, and no way is said", ev("""(() => { const r = { w: 5, h: 3, walkable: (x, z) => x >= 0 && z >= 0 && x < 5 && z < 3 && !(x === 2 && z !== 1) }, a = { x: 0, z: 1 }, b = { x: 4, z: 1 }, one = TFRoom.path(r, a, b), two = TFRoom.path(r, a, b, [{ x: 2, z: 1 }]);
      return [one.length, Boolean(one.blocked), two.length, two.blocked].join(); })()""") == "5,false,2,true")
    page.expect("the step is the one that is shown", "After step 3" in page.text("#v-map-at") and ev("document.querySelector('.v-step.now b').textContent") == "Somebody walks", page.text("#v-map-at"))
    ev("[...document.querySelectorAll('#v-map-who button')].find((b) => b.textContent === 'Speaks').click()")
    fill("#v-scene > div > ul > .v-step:nth-child(8) textarea", "Here I am")
    fill("#v-map-drag", "stand"); ev("document.querySelectorAll('#v-scene .v-step b')[0].click()"); mouse((480, 212), (500, 212), (480, 324))
    page.expect("or changes where he stands", kinds().count("stands") == 2, kinds())
    fill("#v-scene > div > .find > .v-add", "say")
    last = "#v-scene > div > ul > .v-step:last-child"
    first = lambda: ev(f"[...document.querySelector('{last} select').querySelectorAll('optgroup')].map((g) => g.label + ':' + g.children.length).slice(0, 1).join()")
    page.expect("those of the scene are the first of the list", first() == "In this scene:1", first())
    fill(last + " select", "3")
    page.expect("the last one before the others", ev(f"document.querySelector('{last} optgroup option').value") == "3" and ev(f"document.querySelectorAll('{last} .v-quick button').length") == 2, first())
    ev(f"[...document.querySelectorAll('{last} .v-quick button')].find((b) => b.textContent === 'Jaden Yuki').click()")
    page.expect("a button for who speaks", ev(f"document.querySelector('{last} select').value") == "2")
    fill(last + " textarea", "Bye")
    ev(f"[...document.querySelectorAll('{last} .v-head button')].find((b) => b.textContent === 'Copy').click()")
    page.expect("a step is copied", kinds().endswith("Somebody speaks,Somebody speaks"), kinds())
    ev(f"[...document.querySelectorAll('{last} .v-head button')].find((b) => b.textContent === 'Remove').click()")
    for kind in ("turn", "fade", "wait", "shake"):
        fill("#v-scene > div > .find > .v-add", kind)
    ev("""(() => { const all = [...document.querySelectorAll('#v-scene .v-step')], data = new DataTransfer(), from = all[all.length - 1].querySelector('.v-grip'), to = all[all.length - 2];
      from.dispatchEvent(new DragEvent('dragstart', { bubbles: true, dataTransfer: data })); to.dispatchEvent(new DragEvent('dragover', { bubbles: true, cancelable: true, dataTransfer: data })); to.dispatchEvent(new DragEvent('drop', { bubbles: true, cancelable: true, dataTransfer: data })); })()""")
    page.expect("a step is dragged to another place", kinds().endswith("The picture shakes,Wait"), kinds())
    click("#v-map-area"); mouse((480, 272), (520, 272), (620, 300))
    page.expect("the area where it begins", "steps into the cells" in page.text("#v-start-help") and not ev("document.getElementById('v-map-all').hidden"), page.text("#v-start-help"))
    page.expect("it is ready", page.text("#v-state") == "Ready", page.text("#v-why"))
    page.shot("event-map.png", 1366, 1000)
    click("#v-play")
    wait("document.getElementById('v-buttons').textContent.includes('Next')")
    page.expect("they walk by themselves until somebody speaks", page.text("#v-said") == "", page.text("#v-said"))
    text = toml()
    wait("document.getElementById('event').hidden")
    page.expect("the file has it all", all(w in text for w in ("area = [", 'kind = "walk"', 'kind = "place"\nwho = 0\nx = ', 'kind = "turn"', 'to = "dark"', "strength = 2")), text)
    click("#events [aria-label='Edit On the map']")
    wait("!document.getElementById('event').hidden && !document.getElementById('v-map-stage').hidden")
    page.expect("and it is there again", kinds().count(",") == 8 and not ev("document.getElementById('v-map-all').hidden"), kinds())
    fill("#v-room", "")
    page.expect("people need a room", "choose the room" in page.text("#v-why"), page.text("#v-why"))
    click("#v-cancel"); click("#v-cancel")
