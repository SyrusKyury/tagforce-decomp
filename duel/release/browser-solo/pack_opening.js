/* TFPackOpening: a booster pack that is torn open in three dimensions; its cards come out of it, go to their places and turn over, the best one last.
 * It only moves what is there already: without it, or for who wants no movement, the cards are simply seen.
 *
 *   TFPackOpening.play(box, { front: canvas or null, cover: without it a picture to be seen behind the name, or null, name, hue, figures: [{ e: element with the card, tone: color, best }] })      box: an element over which it is drawn
 *   TFPackOpening.stop(box)      everything is at its end at once; a click on the stage does the same */
"use strict";
const TFPackOpening = (() => {
  const make = (className, ...kids) => { const e = document.createElement("div"); e.className = className; e.append(...kids); return e; };
  const running = new WeakMap(), still = () => matchMedia("(prefers-reduced-motion: reduce)").matches;
  const copy = (canvas) => { const c = Object.assign(document.createElement("canvas"), { width: canvas.width, height: canvas.height }); c.getContext("2d").drawImage(canvas, 0, 0); return c; };

  function stop(box) {
    const now = running.get(box);
    if (!now) { return; }
    running.delete(box);
    now.all.forEach((a) => a.cancel());
    now.stage.remove();
    now.backs.forEach((e) => e.remove());
  }

  function play(box, { front, cover: behind, name, hue, figures }) {
    stop(box);
    if (still() || !box.animate) { return; }
    const face = (part) => { const f = make("pk-face " + part, front ? copy(front) : make("pk-plain", ...(behind ? [copy(behind)] : []), Object.assign(document.createElement("b"), { textContent: name }))); f.style.setProperty("--hue", hue); return f; };
    const top = face("pk-top"), body = face("pk-body"), back = make("pk-back"), light = make("pk-light"), pack = make("pk", back, light, body, top), stage = make("pk-stage", pack), all = [], backs = [];
    stage.setAttribute("aria-hidden", "true");
    box.append(stage);
    const run = (e, frames, at, lasts, easing = "ease-out") => { const a = e.animate(frames, { delay: at, duration: lasts, easing, fill: "both" }); all.push(a); return a; };
    const now = { all, stage, backs };
    running.set(box, now);

    // the pack turns towards the player, trembles, and its edge is torn from the left to the right
    run(pack, [{ transform: "translateY(-60px) rotateX(14deg) rotateY(-400deg) scale(.5)", opacity: 0 }, { opacity: 1, offset: 0.25 }, { transform: "rotateX(4deg) rotateY(-16deg)", opacity: 1 }], 0, 900, "cubic-bezier(.2,.8,.3,1)");
    run(pack, [0, 1, -1, 1, -1, 0].map((k) => ({ transform: `rotateX(4deg) rotateY(${-16 + 5 * Math.abs(k)}deg) rotateZ(${2.2 * k}deg) scale(${1 + 0.02 * Math.abs(k)})` })), 950, 420, "linear");
    run(top, [{ transform: "none", opacity: 1 }, { transform: "translate(18px,-22px) rotateZ(14deg) rotateX(-50deg)", opacity: 1, offset: 0.45 }, { transform: "translate(190px,-130px) rotateZ(95deg) rotateX(-160deg)", opacity: 0 }], 1370, 720, "ease-in");
    run(light, [{ opacity: 0, transform: "scaleY(.1)" }, { opacity: 1, transform: "scaleY(1)", offset: 0.3 }, { opacity: 0.85, transform: "scaleY(.9)", offset: 0.7 }, { opacity: 0, transform: "scaleY(.3)" }], 1450, 1500);

    // the cards come out with their backs and go to their places
    const from = pack.getBoundingClientRect(), n = figures.length, step = Math.min(170, 850 / n), out = 1700, settled = out + step * (n - 1) + 760;
    figures.forEach(({ e, tone, best }, i) => {
      const tile = e.firstElementChild, r = tile.getBoundingClientRect(), x = from.left + from.width / 2 - r.left - r.width / 2, y = from.top + 30 - r.top, cover = make("pk-cover");
      tile.append(cover);
      backs.push(cover);
      run(e, [{ transform: `translate(${x}px,${y + 40}px) scale(.8)`, opacity: 0 }, { transform: `translate(${x}px,${y - 46}px) rotateZ(${(i - n / 2) * 2}deg) scale(.95)`, opacity: 1, offset: 0.4 }, { transform: "none", opacity: 1 }], out + step * i, 760, "cubic-bezier(.3,.7,.3,1)");
      const turn = settled + (best ? 190 * (n - 1) + 620 : 190 * i), lasts = best ? 720 : 460;
      run(tile, [{ transform: "perspective(700px) rotateY(0) scale(1)" }, { transform: `perspective(700px) rotateY(90deg) scale(${best ? 1.25 : 1.08})`, offset: 0.5 }, { transform: `perspective(700px) rotateY(0) scale(${best ? 1.12 : 1})`, offset: 0.9 }, { transform: "perspective(700px) rotateY(0) scale(1)" }], turn, lasts, "ease-in-out");
      run(cover, [{ opacity: 1 }, { opacity: 1, offset: 0.5 }, { opacity: 0, offset: 0.501 }, { opacity: 0 }], turn, lasts, "linear");
      const words = e.querySelector("figcaption");
      if (words) { run(words, [{ opacity: 0 }, { opacity: 1 }], turn + lasts / 2, 250); }
      if (!best) { return; }
      // around the best one a ring of its color and some sparks
      const ring = make("pk-ring"), b = stage.getBoundingClientRect(), cx = r.left + r.width / 2 - b.left, cy = r.top + r.height / 2 - b.top;
      ring.style.cssText = `left:${cx}px;top:${cy}px;--tone:${tone}`;
      stage.append(ring);
      run(tile, [{ filter: "none" }, { filter: "brightness(1.35) saturate(1.3)", offset: 0.55 }, { filter: "none" }], turn, lasts + 500);
      run(ring, [{ transform: "translate(-50%,-50%) scale(.2)", opacity: 0 }, { opacity: 0.95, offset: 0.25 }, { transform: "translate(-50%,-50%) scale(1.9)", opacity: 0 }], turn + lasts * 0.45, 1100);
      for (let k = 0; k < 18; k++) {
        const spark = make("pk-spark"), a = k / 18 * 2 * Math.PI, far = 90 + 47 * (k * 7 % 5);
        spark.style.cssText = `left:${cx}px;top:${cy}px;--tone:${tone}`;
        stage.append(spark);
        run(spark, [{ transform: "translate(-50%,-50%) scale(1.2)", opacity: 0 }, { opacity: 1, offset: 0.15 }, { transform: `translate(${Math.cos(a) * far}px,${Math.sin(a) * far}px) scale(.1)`, opacity: 0 }], turn + lasts * 0.45, 900 + 40 * (k % 5));
      }
    });
    run(pack, [{ transform: "rotateX(4deg) rotateY(-16deg)", opacity: 1 }, { transform: "translateY(190px) rotateX(-24deg) rotateY(-10deg) scale(.85)", opacity: 0 }], out + step * (n - 1) + 250, 620, "ease-in");

    Promise.all(all.map((a) => a.finished)).then(() => { if (running.get(box) === now) { stop(box); } }, () => {});
    stage.onclick = () => stop(box);
  }
  return { play, stop };
})();
