/* TFLink: a direct connection between the pages of two players (WebRTC data channel, ordered, nothing lost).
 *
 * They meet in one of two ways:
 *   room(code)                 a public PeerJS server passes two short messages between the two pages; after that nothing goes through it.
 *                              TFLink.SERVER can be another one that speaks the same words (peerjs-server)
 *   offer() / answer(text) / accept(text)   the players send each other two texts by themselves
 *
 *   const link = TFLink.create({ hello, onstate(state, words), onmessage(bytes) })
 *     hello: what this page says of itself; TFLink.differ(mine, theirs) -> why they cannot play, or ""
 *     state: "waiting" for the other, "joining", "open", "closed"; words: why
 *   await link.host() -> the code of a new room      link.join(code)
 *   link.send(bytes), link.close(), link.me: 1 who made the room, 2 who joined it */
'use strict';
const TFLink = (() => {
  const SERVER = 'wss://0.peerjs.com/peerjs?key=peerjs', PREFIX = 'tagforce-gx-', LETTERS = 'ABCDEFGHJKMNPQRSTUVWXYZ23456789';     // none that looks like another
  const ICE = [{ urls: ['stun:stun.l.google.com:19302', 'stun:stun.cloudflare.com:3478'] }];
  const some = (n) => Array.from(crypto.getRandomValues(new Uint8Array(n)), (v) => LETTERS[v % LETTERS.length]).join('');
  const clean = (code) => String(code).toUpperCase().replace(/[^A-Z0-9]/g, '');

  /* A line to the server under a name. on(message) gets what others send; the promise fails with words for the player. */
  function line(name, on, lost) {
    return new Promise((resolve, reject) => {
      let ws, beat = 0, open = false;
      const close = () => { clearInterval(beat); clearTimeout(late); if (ws) { ws.onclose = null; ws.close(); } };
      const late = setTimeout(() => { close(); reject(new Error('The service that lets players meet does not answer.')); }, 12000);
      try { ws = new WebSocket(`${api.SERVER}&id=${encodeURIComponent(name)}&token=${some(12)}&version=1.5.4`); } catch (e) { clearTimeout(late); reject(new Error('The service that lets players meet cannot be reached.')); return; }
      ws.onmessage = (e) => {
        let m;
        try { m = JSON.parse(e.data); } catch (x) { return; }
        if (m.type === 'OPEN') {
          open = true; clearTimeout(late);
          beat = setInterval(() => { if (ws.readyState === 1) { ws.send('{"type":"HEARTBEAT"}'); } }, 5000);
          resolve({ send: (type, dst, payload) => ws.send(JSON.stringify({ type, dst, payload })), close });
        } else if (m.type === 'ID-TAKEN') { close(); reject(Object.assign(new Error('This room is taken.'), { taken: true })); }
        else if (m.type === 'ERROR' || m.type === 'INVALID-KEY') { close(); if (open) { lost(); } else { reject(new Error('The service that lets players meet refused.')); } }
        else if (open) { on(m); }
      };
      ws.onclose = () => { close(); if (open) { lost(); } else { reject(new Error('The service that lets players meet cannot be reached.')); } };
    });
  }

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
    let pc = null, channel = null, server = null, over = false, last = 0, watch = 0, limit = 0;
    const link = { me: 0, state: 'new' };
    const say = (state, words) => { if (over) { return; } link.state = state; onstate(state, words || ''); };
    function end(words) {
      if (over) { return; }
      say('closed', words); over = true;
      clearInterval(watch); clearTimeout(limit);
      if (server) { server.close(); server = null; }
      if (channel) { try { channel.close(); } catch (e) { /* it was */ } }
      if (pc) { pc.close(); }
    }
    const wait = (ms, words) => { clearTimeout(limit); limit = setTimeout(() => { if (link.state !== 'open') { end(words); } }, ms); };
    function use(c) {
      channel = c;
      c.binaryType = 'arraybuffer';
      c.onopen = () => { c.send(JSON.stringify({ hello })); last = Date.now(); };
      c.onclose = () => end('The other player is gone.');
      c.onmessage = (e) => {
        last = Date.now();
        if (typeof e.data !== 'string') { if (link.state === 'open') { onmessage(new Uint8Array(e.data)); } return; }
        let m;
        try { m = JSON.parse(e.data); } catch (x) { return; }
        if (m.bye) { end(m.bye); return; }
        if (m.hello && link.state !== 'open') {
          const why = api.differ(hello, m.hello);
          if (why) { end(why); return; }                  // the other page finds the same
          clearTimeout(limit);
          if (server) { server.close(); server = null; }
          link.theirs = m.hello;
          say('open');
          // a page that is hidden is slow but not gone: half a minute without a word is
          watch = setInterval(() => { if (channel.readyState === 'open') { channel.send('{}'); } if (Date.now() - last > 30000) { end('The other player does not answer any more.'); } }, 2000);
        }
      };
    }
    function start(mine) {
      pc = new RTCPeerConnection({ iceServers: api.ICE });
      pc.onconnectionstatechange = () => { if (pc.connectionState === 'failed') { end(link.state === 'open' ? 'The connection was lost.' : 'The two networks do not let you connect directly. Try another network, for example not that of a phone.'); } };
      if (mine) { use(pc.createDataChannel('game', { ordered: true })); } else { pc.ondatachannel = (e) => use(e.channel); }
    }
    async function offer() { start(true); await pc.setLocalDescription(await pc.createOffer()); return whole(pc); }
    async function answer(d) { start(false); await pc.setRemoteDescription(d); await pc.setLocalDescription(await pc.createAnswer()); return whole(pc); }
    const guard = (work) => async (...a) => { try { return await work(...a); } catch (e) { end(e.message || String(e)); throw e; } };

    link.host = guard(async () => {
      link.me = 1;
      for (let tries = 0; ; tries++) {
        const code = some(5);
        try {
          server = await line(PREFIX + code, async (m) => {
            if (m.type !== 'OFFER' || pc) { return; }                    // the first who knocks
            say('joining');
            try { const d = await answer(m.payload.sdp); server.send('ANSWER', m.src, { sdp: d }); wait(25000, 'The two networks do not let you connect directly.'); } catch (e) { end('The other player could not be reached.'); }
          }, () => { if (link.state === 'waiting') { end('The service that lets players meet is gone. Make a new room.'); } });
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
      server = await line(PREFIX + 'P' + some(10), async (m) => {
        if (m.type === 'ANSWER') { try { await pc.setRemoteDescription(m.payload.sdp); } catch (e) { end('The other player could not be reached.'); } }
        if (m.type === 'EXPIRE') { end('There is no room with this code.'); }
      }, () => { if (link.state !== 'open' && !pc.remoteDescription) { end('The service that lets players meet is gone.'); } });
      const d = await offer();
      if (over) { return; }
      server.send('OFFER', PREFIX + code, { sdp: d });
      wait(25000, 'Nobody answers in this room, or the two networks do not let you connect directly.');
    });
    // by hand: the one who begins sends the first text, the other sends one back
    link.offer = guard(async () => { link.me = 1; const t = pack(await offer()); say('waiting'); return t; });
    link.answer = async (text) => { const d = unpack(text, 'offer'); link.me = 2; say('joining'); return guard(async () => pack(await answer(d)))(); };
    link.accept = async (text) => { const d = unpack(text, 'answer'); say('joining'); wait(25000, 'The two networks do not let you connect directly.'); return guard(async () => pc.setRemoteDescription(d))(); };
    link.send = (bytes) => { if (link.state === 'open' && channel.readyState === 'open') { channel.send(bytes); } };
    link.close = (words) => { if (channel && channel.readyState === 'open') { channel.send(JSON.stringify({ bye: words || 'The other player left.' })); } end('You left.'); };
    return link;
  }

  function differ(mine, theirs) {
    if (mine.v !== theirs.v || mine.build !== theirs.build) { return 'You have different versions of the game. Both reload the page, then try again.'; }
    if (mine.cards !== theirs.cards) { return !mine.cards ? 'The other player has custom cards installed and you have none. Install the same .zip.' : !theirs.cards ? 'You have custom cards installed and the other player has none. Install the same .zip.' : 'You do not have the same custom cards. Install the same .zip.'; }
    return '';
  }
  const api = { SERVER, ICE, create, differ, clean };
  return api;
})();
if (typeof module !== 'undefined' && module.exports) { module.exports = TFLink; }
