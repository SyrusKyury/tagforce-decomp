/* TFLink: a direct connection between the pages of two players (WebRTC data channel, ordered, nothing lost).
 *
 * They meet in one of two ways:
 *   room(code)                 a public PeerJS server passes two short messages between the two pages; after that nothing goes through it.
 *                              TFLink.SERVER can be another one that speaks the same words (peerjs-server)
 *   offer() / answer(text) / accept(text)   the players send each other two texts by themselves
 *
 *   const link = TFLink.create({ hello, onstate(state, words), onmessage(bytes) })
 *     hello: what this page says of itself; TFLink.differ(mine, theirs) -> why they cannot play, or ""
 *     state: "waiting" for the other, "joining", "open", "lost" (the line is gone, the pages look for each other again), "closed"; words: why
 *   A line that comes back goes on where it stopped: every message has a number, and is kept until the other page says that it has it.
 *   await link.host() -> the code of a new room      link.join(code)
 *   link.onlog(words): what the service did, for the console
 *   link.tell(news): said to the other page every second, as link.news there      link.send(bytes), link.close(), link.me: 1 who made the room, 2 who joined it */
'use strict';
const TFLink = (() => {
  const SERVER = 'wss://0.peerjs.com/peerjs?key=peerjs', PREFIX = 'tagforce-gx-', LETTERS = 'ABCDEFGHJKMNPQRSTUVWXYZ23456789';     // none that looks like another
  const ICE = [{ urls: ['stun:stun.l.google.com:19302', 'stun:stun.cloudflare.com:3478'] }];
  const some = (n) => Array.from(crypto.getRandomValues(new Uint8Array(n)), (v) => LETTERS[v % LETTERS.length]).join('');
  const clean = (code) => String(code).toUpperCase().replace(/[^A-Z0-9]/g, '');

  /* A line to the server under a name. on(message) gets what others send; the promise fails with words for the player. lost(why): it was open and is closed. */
  function line(name, on, lost, token = some(12)) {
    return new Promise((resolve, reject) => {
      let ws, beat = 0, open = false;
      const close = () => { clearInterval(beat); clearTimeout(late); if (ws) { ws.onclose = null; ws.close(); } };
      const late = setTimeout(() => { close(); reject(new Error('The service that lets players meet does not answer.')); }, 12000);
      try { ws = new WebSocket(`${api.SERVER}&id=${encodeURIComponent(name)}&token=${token}&version=1.5.4`); } catch (e) { clearTimeout(late); reject(new Error('The service that lets players meet cannot be reached.')); return; }
      ws.onmessage = (e) => {
        let m;
        try { m = JSON.parse(e.data); } catch (x) { return; }
        if (m.type === 'OPEN') {
          open = true; clearTimeout(late);
          beat = setInterval(() => { if (ws.readyState === 1) { ws.send('{"type":"HEARTBEAT"}'); } }, 5000);
          resolve({ send: (type, dst, payload) => ws.send(JSON.stringify({ type, dst, payload })), close });
        } else if (m.type === 'ID-TAKEN') { close(); reject(Object.assign(new Error('This room is taken.'), { taken: true })); }
        else if (m.type === 'ERROR' || m.type === 'INVALID-KEY') { const said = String((m.payload && m.payload.msg) || m.type).slice(0, 100); close(); if (open) { lost(said); } else { reject(new Error(`The service that lets players meet refused: ${said}.`)); } }
        else if (open) { on(m); }
      };
      ws.onclose = (e) => { close(); if (open) { lost(`code ${e.code}${e.reason ? ', ' + String(e.reason).slice(0, 100) : ''}`); } else { reject(new Error('The service that lets players meet cannot be reached.')); } };
    });
  }

  /* A line that is taken up again when the service drops it, under the same name and token: the service keeps for some seconds what came for the name meanwhile.
     again(): it is back, what was not answered has to be said once more. gone(words): it does not come back. */
  async function steady(name, { on, again, gone, log }) {
    const token = some(12);
    let now = null, over = false, falls = 0, timer = 0;
    const open = () => line(name, on, (why) => { now = null; log(`the service closed the line (${why}), trying again`); back(); }, token);
    function back() {
      if (over) { return; }
      if (++falls > api.TRIES) { over = true; gone('The service that lets players meet closes the line again and again. Try later, or use "Without a code".'); return; }
      timer = setTimeout(async () => {
        try { const l = await open(); if (over) { l.close(); return; } now = l; again(); } catch (e) { back(); }
      }, Math.min(5000, api.PAUSE * falls));
    }
    now = await open();
    return { send: (...m) => { if (now) { now.send(...m); } }, close: () => { over = true; clearTimeout(timer); if (now) { now.close(); } } };
  }
  /* ---- both pages come from the same server, and that one passes the messages on (tools/meet.py): nobody else is needed, and no direct way between the two computers. */
  async function house() {
    try {
      const stop = new AbortController(), late = setTimeout(() => stop.abort(), 3000), r = await fetch(api.HOUSE, { cache: 'no-store', signal: stop.signal });
      clearTimeout(late);
      return r.ok && (await r.json()).meet === 1;
    } catch (e) { return false; }
  }
  /* A room there. ready(channel): the other one is in; it looks like the channel of a direct connection. gone(code): before that. -> what closes it */
  function room(code, side, key, ready, gone) {
    const at = new URL(api.HOUSE, location.href);
    at.protocol = at.protocol === 'https:' ? 'wss:' : 'ws:';
    at.search = `?room=${code}&side=${side}&key=${key}`;
    const ws = new WebSocket(at), c = { get readyState() { return ws.readyState === 1 ? 'open' : 'closed'; }, send: (m) => ws.send(m), close: () => ws.close() };
    let there = false;
    ws.binaryType = 'arraybuffer';
    ws.onmessage = (e) => { if (there) { c.onmessage(e); } else if (e.data === '!') { there = true; ready(c); c.onopen(); } };
    ws.onclose = (e) => { if (there) { c.onclose(); } else { gone(e.code); } };
    return () => ws.close();
  }

  /* What the messages of PeerJS's own page have around the description. */
  const wrap = (sdp, connectionId) => ({ sdp, type: 'data', connectionId, label: connectionId, serialization: 'raw', reliable: true });

  /* A description with all its addresses in it, so that one message each way is enough. */
  async function whole(pc) {
    if (pc.iceGatheringState !== 'complete') {
      await new Promise((resolve) => { const t = setTimeout(resolve, 3000); pc.addEventListener('icegatheringstatechange', () => { if (pc.iceGatheringState === 'complete') { clearTimeout(t); resolve(); } }); });
    }
    return { type: pc.localDescription.type, sdp: pc.localDescription.sdp };
  }
  const pack = (d) => 'TF1' + btoa(JSON.stringify(d));
  function unpack(text, type) {
    let d = null;
    try { d = JSON.parse(atob(String(text).replace(/\s+/g, '').replace(/^TF1/, ''))); } catch (e) { /* below */ }
    if (!d || d.type !== type || typeof d.sdp !== 'string') { throw new Error(d && d.type ? 'This is the text of the other step.' : 'This text is not complete. Copy all of it.'); }
    return d;
  }

  function create({ hello, onstate, onmessage }) {
    let pc = null, channel = null, server = null, over = false, last = 0, watch = 0, limit = 0, again = '', back = 0, news = {};
    let sent = [], number = 0, heard = 0;                 // [number, bytes] that the other page may not have; the last number of each side
    let home = '', leave = null, looking = false;         // the room on the page's own server; what leaves it; one try at a time
    const homeKey = some(12);
    const link = { me: 0, state: 'new', news: {} };
    const say = (state, words) => { if (over) { return; } link.state = state; onstate(state, words || ''); };
    function end(words) {
      if (over) { return; }
      say('closed', words); over = true;
      clearInterval(watch); clearTimeout(limit); clearInterval(back);
      if (server) { server.close(); server = null; }
      if (leave) { leave(); leave = null; }
      if (channel) { try { channel.close(); } catch (e) { /* it was */ } }
      if (pc) { pc.close(); }
    }
    const wait = (ms, words) => { clearTimeout(limit); limit = setTimeout(() => { if (link.state !== 'open') { end(words); } }, ms); };
    const put = (c, n, bytes) => { const m = new Uint8Array(4 + bytes.length); new DataView(m.buffer).setUint32(0, n); m.set(bytes, 4); c.send(m); };
    const drop = (got) => { while (sent.length && sent[0][0] <= got) { sent.shift(); } };
    function use(c) {
      channel = c;
      let known = false;
      c.binaryType = 'arraybuffer';
      const greet = () => { last = Date.now(); c.send(JSON.stringify({ hello, again: again || (again = link.me === 1 ? some(12) : ''), got: heard })); };
      c.onopen = () => { if (c === channel) { greet(); } };
      c.onclose = () => { if (c === channel) { gone('The other player is gone.'); } };
      c.onmessage = (e) => {
        if (c !== channel) { return; }
        last = Date.now();
        if (typeof e.data !== 'string') {
          const n = new DataView(e.data).getUint32(0);
          if (known && n === heard + 1) { heard = n; onmessage(new Uint8Array(e.data, 4)); }       // one that came twice is not passed on
          return;
        }
        let m;
        try { m = JSON.parse(e.data); } catch (x) { return; }
        if (m.bye) { end(m.bye); return; }
        if (m.hello && !known) {
          const why = api.differ(hello, m.hello);
          if (why) { end(why); return; }                  // the other page finds the same
          if (link.me === 2) { if (again && m.again !== again) { end('This is another game now.'); return; } again = m.again; }
          clearTimeout(limit); clearInterval(back); back = 0;
          if (server) { server.close(); server = null; }
          known = true;
          drop(m.got || 0);
          sent.forEach(([n, bytes]) => put(c, n, bytes));
          if (home) { log('the server of this page passes the messages on'); }
          say('open');
          if (!watch) { watch = setInterval(beat, 1000); }
        }
        if (m.got !== undefined) { drop(m.got); }
        if (m.news) { link.news = m.news; if (link.onnews) { link.onnews(m.news); } }
      };
    }
    function beat() {
      if (link.state !== 'open') { return; }
      if (channel.readyState === 'open') { channel.send(JSON.stringify({ got: heard, news })); }
      if (Date.now() - last > api.SILENCE) { gone('The other player does not answer any more.'); }
    }
    /* The line is gone. If they were connected both look for each other again: who made the room waits under a name that only the two know. */
    function gone(words) {
      if (over || link.state === 'lost') { return; }
      if (link.state !== 'open') { end(words); return; }
      if (sent.length > 3000) { end(words); return; }
      const old = pc;
      channel = null; pc = null;
      if (old) { old.close(); }
      say('lost', words);
      wait(api.PATIENCE, words);
      const look = home ? enter : link.me === 1 ? keep : knock;
      look();
      back = setInterval(look, home ? 1000 : 5000);
    }
    function enter() {                                    // again, on the page's own server
      if (looking || link.state !== 'lost') { return; }
      looking = true;
      if (leave) { leave(); }
      leave = room(home, link.me, homeKey, (c) => { looking = false; use(c); }, () => { looking = false; });
    }
    let busy = false;
    async function keep() {                               // the one who made the room
      if (busy || server || link.state !== 'lost') { return; }
      busy = true;
      try {
        server = await line(PREFIX + 'A' + again, async (m) => {
          if (m.type !== 'OFFER' || link.state !== 'lost') { return; }
          if (pc) { const old = pc; channel = null; pc = null; old.close(); }        // the last try led nowhere
          try { const d = await answer(m.payload.sdp); if (server) { server.send('ANSWER', m.src, { sdp: d }); } } catch (e) { /* the other knocks again */ }
        }, () => { server = null; });
        if (over || link.state === 'open') { server.close(); server = null; }
      } catch (e) { server = null; }
      busy = false;
    }
    let since = 0;
    async function knock() {                              // the one who joined
      if (busy || link.state !== 'lost' || (pc && Date.now() - since < 12000)) { return; }
      busy = true;
      try {
        if (server) { server.close(); server = null; }
        if (pc) { const old = pc; channel = null; pc = null; old.close(); }
        since = Date.now();
        server = await line(PREFIX + 'P' + some(10), async (m) => {
          if (m.type === 'ANSWER' && pc) { try { await pc.setRemoteDescription(m.payload.sdp); } catch (e) { since = 0; } }
          if (m.type === 'EXPIRE') { since = 0; }
        }, () => { server = null; });
        const d = await offer();
        if (server && link.state === 'lost') { server.send('OFFER', PREFIX + 'A' + again, { sdp: d }); }
      } catch (e) { server = null; since = 0; }
      busy = false;
    }
    function start(mine) {
      const made = pc = new RTCPeerConnection({ iceServers: api.ICE });
      made.onconnectionstatechange = () => { if (made === pc && made.connectionState === 'failed') { if (link.state === 'open') { gone('The connection was lost.'); } else if (link.state !== 'lost') { end('The two networks do not let you connect directly. Try another network, for example not that of a phone.'); } } };
      if (mine) { use(made.createDataChannel('game', { ordered: true })); } else { made.ondatachannel = (e) => { if (made === pc) { use(e.channel); } }; }
    }
    async function offer() { start(true); await pc.setLocalDescription(await pc.createOffer()); return whole(pc); }
    async function answer(d) { start(false); await pc.setRemoteDescription(d); await pc.setLocalDescription(await pc.createAnswer()); return whole(pc); }
    const log = (words) => { if (!over && link.onlog) { link.onlog(words); } };
    const guard = (work) => async (...a) => { try { return await work(...a); } catch (e) { end(e.message || String(e)); throw e; } };

    link.host = guard(async () => {
      link.me = 1;
      let guest = '', reply = null;                       // the first who knocks, and what was said to him
      const tell = () => { if (reply && server) { server.send('ANSWER', guest, reply); } };
      for (let tries = 0; ; tries++) {
        const code = some(5);
        try {
          const own = await house();
          if (over) { throw new Error('Closed.'); }
          if (own) {
            await new Promise((resolve, reject) => {
              const sure = setTimeout(resolve, 1000);      // the server closes a line at once when the room is not free
              leave = room(code, 1, homeKey, (c) => { if (guest || over) { c.onopen = c.onclose = c.onmessage = () => {}; c.close(); return; } guest = 'here'; home = code; use(c); resolve(); },
                (why) => { clearTimeout(sure); reject(Object.assign(new Error('This room is taken.'), { taken: why === 4409 })); if (!guest && link.state === 'waiting') { log('the room on the server of this page is closed'); } });
            });
          }
          const service = steady(PREFIX + code, { log, gone: own ? log : end, again: tell, on: async (m) => {
            if (m.type !== 'OFFER') { return; }
            if (guest) { if (m.src === guest) { tell(); } return; }      // he has not heard the answer
            guest = m.src;
            say('joining');
            try { const d = await answer(m.payload.sdp); reply = wrap(d, m.payload.connectionId); tell(); wait(25000, 'The two networks do not let you connect directly.'); } catch (e) { end('The other player could not be reached.'); }
          } });
          if (own) {                                       // a friend elsewhere needs the service, one on this server does not
            service.then((s) => { if (over || home || link.state === 'open') { s.close(); } else { server = s; } }, (e) => log(`${e.message} Only a page of the same server can come in.`));
            if (!home) { say('waiting'); }
            return code;
          }
          server = await service;
          if (over) { server.close(); throw new Error('Closed.'); }
          say('waiting');
          return code;
        } catch (e) { if (!e.taken || tries > 3) { throw e; } }
      }
    });
    link.join = guard(async (typed) => {
      const code = clean(typed);
      if (code.length !== 5) { throw new Error('The code of a room has 5 letters or numbers.'); }
      link.me = 2;
      say('joining');
      if (await house()) {
        const here = await new Promise((resolve) => {
          const late = setTimeout(() => resolve(false), 4000);
          leave = room(code, 2, homeKey, (c) => { clearTimeout(late); if (over) { c.onopen = c.onclose = c.onmessage = () => {}; c.close(); return; } home = code; use(c); wait(25000, 'The other player does not answer.'); resolve(true); }, () => { clearTimeout(late); resolve(false); });
        });
        if (over || here) { return; }
        leave();
      }
      let plea = null, answered = false, missed = 0;
      const ask = () => { if (plea && !answered && server) { server.send('OFFER', PREFIX + code, plea); } };
      server = await steady(PREFIX + 'P' + some(10), { log, again: ask, gone: (words) => { if (!answered) { end(words); } }, on: async (m) => {
        if (m.type === 'ANSWER' && !answered && pc) { answered = true; try { await pc.setRemoteDescription(m.payload.sdp); } catch (e) { end('The other player could not be reached.'); } }
        if (m.type === 'EXPIRE' && !answered) { if (++missed > 1) { end('There is no room with this code.'); } else { setTimeout(ask, api.PAUSE); } }      // once more: the line of the other one may just come back
      } });
      const d = await offer();
      if (over) { return; }
      plea = wrap(d, 'dc_' + some(12).toLowerCase());
      ask();
      wait(25000, 'Nobody answers in this room, or the two networks do not let you connect directly.');
    });
    // by hand: the one who begins sends the first text, the other sends one back
    link.offer = guard(async () => { link.me = 1; const t = pack(await offer()); say('waiting'); return t; });
    link.answer = async (text) => { const d = unpack(text, 'offer'); link.me = 2; say('joining'); return guard(async () => pack(await answer(d)))(); };
    link.accept = async (text) => { const d = unpack(text, 'answer'); say('joining'); wait(25000, 'The two networks do not let you connect directly.'); return guard(async () => pc.setRemoteDescription(d))(); };
    link.send = (bytes) => {
      if (link.state !== 'open' && link.state !== 'lost') { return; }
      sent.push([++number, bytes]);
      if (link.state === 'open' && channel && channel.readyState === 'open') { put(channel, number, bytes); }
    };
    link.tell = (what) => { news = what; };
    link.close = (words) => { if (channel && channel.readyState === 'open') { channel.send(JSON.stringify({ bye: words || 'The other player left.' })); } end('You left.'); };
    return link;
  }

  /* Which cards are the reason: [[id, name, sum]] of both. Theirs comes from another computer: anything can be in it. */
  function which(mine, theirs) {
    const read = (list) => new Map((Array.isArray(list) ? list : []).slice(0, 200).filter((x) => Array.isArray(x) && x.length === 3).map(([id, name, sum]) => [String(id), [String(name).slice(0, 40), String(sum)]]));
    const a = read(mine), b = read(theirs), names = (list) => list.slice(0, 5).map(([, [name]]) => name).join(', ') + (list.length > 5 ? ` and ${list.length - 5} more` : '');
    const parts = [['Only you have', [...a].filter(([id]) => !b.has(id))], ['Only the other player has', [...b].filter(([id]) => !a.has(id))], ['Not the same version of', [...a].filter(([id, x]) => b.has(id) && b.get(id)[1] !== x[1])]];
    return parts.filter(([, list]) => list.length).map(([words, list]) => `${words}: ${names(list)}. `).join('');
  }
  function differ(mine, theirs) {
    if (mine.v !== theirs.v) { return `${(theirs.v || 0) < mine.v ? 'The other player has' : 'You have'} an older version of this page. Update and build it there again, then reload it.`; }
    if (mine.build !== theirs.build) { return 'You have different versions of the game. Both reload the page, then try again.'; }
    if (mine.cards === '?' || theirs.cards === '?') { return `The custom cards of ${mine.cards === '?' ? 'this page' : 'the other player'} cannot be read. Reload the page, then try again.`; }
    if (mine.cards !== theirs.cards) { return !mine.cards ? 'The other player has custom cards installed and you have none. Install the same .zip.' : !theirs.cards ? 'You have custom cards installed and the other player has none. Install the same .zip.' : 'You do not have the same custom cards. ' + which(mine.list, theirs.list) + 'Switch on the same .zip files on both, and no others, then reload the page.'; }
    if ((mine.numbers || '') !== (theirs.numbers || '')) { return 'You have the same custom cards, but the two games number them differently. One of you uses Tools, Download my saves, the other one Tools, Restore saves with that file: it takes over the numbers, and the saves.'; }
    return '';
  }
  const api = { SERVER, HOUSE: 'meet', ICE, SILENCE: 12000, PATIENCE: 90000, TRIES: 6, PAUSE: 1000, create, differ, clean };
  return api;
})();
if (typeof module !== 'undefined' && module.exports) { module.exports = TFLink; }
