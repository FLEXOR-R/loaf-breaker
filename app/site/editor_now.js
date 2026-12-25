/* SPDX-License-Identifier: MPL-2.0 */
/* LOAF BREAKER Studio, the FM-1 with the eight pages (25 Dec 2026; inlined after editor.js, which says NOW). What is this
 * firmware's own: which view a page of the FM-1 wants, its parts by the numbers ED_INFO gives (the KICK's tabs 64 on, MORE's settings
 * 96 on, a drum's two 11 and 12), and the settings no page of the FM-1 turns any more, which the Studio does: an effect's MORE and
 * MOD, COMP's three bands, its place along the chain; COMP's ratio and times on MASTER, DUCK's ATTACK, the drums through the effects or
 * around them, SWING, the filters' KICK SWITCH; SPLIT's B LEVEL, a drum's DROP TIME LIFT ROOM. Those come and go as numbers (ED_X 14): their
 * names, their units and their steps are here, as the FM-1's old pages had them; a save's value off the steps is shown as it is. */
const FROMHERE = "ONLY FROM THE STUDIO";
const KEYLAY = ["PLAIN", "SEL +", "REC +"];
const CHAOS_PARTS = [["HOW MUCH", 13, 1, "HOW FAR FROM THE LOOP AS WRITTEN"], ["WHERE", 13, 2, "WHICH HITS, HOW IT MOVES ON"], ["FILL", 13, 3, "WHAT IT PLAYS AT THE END"],
  ["GENERATOR", 1, 0, "THE LOOP WRITTEN BY THE FM-1"]];
const DROP_PARTS = [["BUILD", 4, "BEFORE THE DROP", "#ffb438"], ["AFTER", 2, "WHAT THE DROP BRINGS", "#ff5848"], ["SOUND", 6, "WHAT THE BUILD SOUNDS LIKE", "#50ccec"]];
const PAGE_SUB = { LEVELS: "HOW LOUD EACH ONE IS", "BRK MIX": "THE BREAK'S OWN KICKS, SNARES, HATS", DUCK: "THE KICK PUSHES THE REST DOWN", CROSS: "THE KICK'S ATTACK, THEN THE SNARE",
  MASTER: "THE WHOLE MIX", SYNC: "CLOCKS AND NOTES", SETUP: "THE MACHINE", SCREEN: "HOW IT LOOKS", SPACE: "ONE ECHO, ONE ROOM FOR ALL", BREAK: "HOW A BREAK FOLLOWS THE TEMPO",
  KICKS: "THE WHITE KEYS PLAY THE KICKS", ROLLS: "A ROLL ON EACH WHITE KEY", "KICK KEYS": "A RHYTHM A WHITE KEY", CHAIN: "PATTERNS ONE AFTER ANOTHER", KNOBS: "WHAT K1-K4 TURN WITH A KEY HELD" };
/* a setting's list by the address it is read at (OPTN, tools/studio_opts.py) */
const nowKey = (name, i, p) => { const a = p.addr; return a.t === "p" ? `#p${a.pg}.${a.a || 0}|${name}` : a.t === "k" ? `#${a.snd ? `d${a.snd}.` : "k"}${a.part}|${name}` : ""; };
for (const [k, v] of Object.entries(OPTN.K)) {   /* (EQ and COMP: turned by hand, their name is no longer the preset's) */
  if (k.startsWith("fMAGIC EQ|")) OPTN.K["fEQ|" + k.slice(10)] = v;
  if (k.startsWith("fMAGIC MBC|")) OPTN.K["fCOMP|" + k.slice(11)] = v;
}

/* ================================================================== where the FM-1 is -> the view */
function viewNow(m) {
  const t = m.on >= 0 ? m.tabs[m.on] || "" : "";
  switch (m.dom) {
    case "LIVE": return { SPLIT: "split", "BRK SEQ": "bseq", CHAOS: "chaos", KICKS: "page", ROLLS: "page" }[t] || "live";
    case "SOUNDS": return { KICK: "kick", DRUMS: "drums" }[m.label] || "brk";
    case "PATTERN": return t === "KICK KEYS" ? "page" : "seq";
    case "SONG": return t === "DROP" ? "drop" : "page";
    case "EFFECTS": return m.on === 4 ? "page" : "fx";
    case "MIX": return "mix";
    case "ARP": return { EFFECTS: "arpfx", KEYS: "bkeys", MOTION: "motion" }[t] || "page";
  }
  return "sys";
}
/* the Studio's own pages beside the FM-1's tabs: [view, name, what it is] */
function ownPages(m) {
  if (m.dom === "PATTERN") return [["pat", "64 PATTERNS", "Every pattern at a glance (the FM-1 has no page for it)"]];
  if (m.dom === "ARP" && !cuOff("motion") && !m.tabs.includes("MOTION")) return [["motion", "MOTION", "Knob moves written into the pattern (the FM-1 shows this tab once a pattern has one)"]];
  return [];
}
/* a page's four knobs by their address; the others by the FM-1's own foot */
function pageNow(m) {
  const t = tabNow();
  if (m.page === PG.MIX) return { t: "p", pg: PG.MIX, a: m.mpage };
  if (m.page === PG.GLOBAL) return m.gpage === 5 ? null : { t: "p", pg: PG.GLOBAL, a: m.gpage };
  if (m.page === PG.FX && m.on === 4) return { t: "p", pg: PG.FX, a: 6 };
  if (m.page === PG.HOME && t === "PERFORM") return { t: "p", pg: PG.HOME };
  return { t: "m" };
}
async function footReq(a, knob, d) {         /* (K1-K4 as the FM-1 has them on this page) */
  if (d && knob < 4) { await hand(3, EN.K1 + knob, d); await sleep(20); }
  await pollModel(true);
  return { code: M ? 0 : 1, ks: M ? M.cards.map((c) => ({ name: c.name, text: c.text, bar: c.bar, bip: c.bip })) : [] };
}

/* ================================================================== what no page of the FM-1 turns (ED_X 14) */
const FULL = 4800;                           /* (0..1 as it travels) */
const xHz = (z) => (z >= 1000 ? (Math.round(z / 100) / 10).toFixed(1) + "KHZ" : Math.round(z) + "HZ");
const xDb = (v) => (Math.abs(v) < 0.05 ? "0 DB" : (v > 0 ? "+" : "") + v.toFixed(1) + "DB");
const xMs = (t) => (t < 9.95 ? t.toFixed(1) : Math.round(t)) + "MS";
const xPct = (v) => Math.round(v * 100) + "%";
const xLog = (lo, hi, off) => (v) => ((off === 1 && v < 0.005) || (off === 2 && v > 0.99) ? "OFF" : xHz(lo * Math.pow(hi / lo, v)));
const xLin = (lo, hi, f) => (v) => f(lo + (hi - lo) * v);
/* an item: {n its name, i its place in the answer, N its steps from lo to hi, f(raw) its text} */
const it01 = (n, f, N = 51) => ({ n, N, lo: 0, hi: FULL, f: (r) => f(r / FULL) });
const itOne = (n, c) => ({ n, N: c.length, lo: 0, hi: FULL, f: (r) => c[Math.min(c.length - 1, Math.round(r / FULL * (c.length - 1)))] });
const itNum = (n, i, lo, hi, N, f) => ({ n, i, lo, hi, N, f });
const FXMORE = {
  FILTER: [it01("DRIVE", xPct), itOne("SLOPE", ["12 DB", "24 DB"]), it01("SPREAD", xPct)],
  CRUNCH: [it01("TONE", xLog(1000, 20000, 2)), it01("DITHER", xPct)],
  DRIVE: [itOne("SHAPE", ["SOFT", "TUBE", "HARD", "FOLD"]), it01("BIAS", xPct), it01("LOW CUT", xLog(20, 800, 1))],
  PUNCH: [itOne("RATIO", ["1.5:1", "2:1", "3:1", "4:1", "6:1", "8:1", "12:1", "20:1"]), it01("MAKE-UP", xLin(0, 12, xDb)), it01("SC HPF", xLog(20, 300, 1))],
  FLANGER: [it01("DELAY", xLin(0.2, 2.7, xMs)), it01("SPREAD", (v) => Math.round(v * 180) + " DEG"), itOne("SYNC", ["OFF", "4 BARS", "2 BARS", "1 BAR", "1/2", "1/4"])],
  "RING MOD": [itOne("WAVE", ["SINE", "TRI", "SQUARE"]), itOne("MODE", ["RING", "AM"])],
  TREMOLO: [itOne("SHAPE", ["SINE", "TRI", "SQUARE", "SAW"]), it01("SMOOTH", xPct)],
  REVERB: [it01("WIDTH", xPct), it01("LOW CUT", xLog(20, 600, 1)), it01("MOD", xPct), it01("DIFFUSE", xPct)],
  DELAY: [it01("WIDTH", xPct), it01("LOW CUT", xLog(20, 1000, 1)), it01("DUCK", xPct)],
  EQ: [it01("LOW F", xLog(40, 400)), it01("MID Q", (v) => "Q " + (0.3 * Math.pow(4 / 0.3, v)).toFixed(2)), it01("HIGH F", xLog(2000, 16000)), it01("LEVEL", xLin(-12, 12, xDb))],
  TAPE: [it01("FLUTTER", xPct), it01("WOW RATE", (v) => (0.1 * Math.pow(30, v)).toFixed(2) + "HZ"), it01("HISS", xPct)],
  CLIP: [it01("BIAS", xPct), it01("OUTPUT", xLin(-12, 0, xDb))],
};
const MODIT = (names) => [itOne("RATE", ["4 BARS", "2 BARS", "1 BAR", "1/2", "1/4", "1/8", "1/16", "1/4T", "1/8T"]),
  it01("DEPTH", (v) => (Math.abs(v - 0.5) < 0.01 ? "OFF" : (v > 0.5 ? "+" : "") + Math.round((v - 0.5) * 200) + "%")),
  itOne("SHAPE", ["SINE", "TRIANGLE", "SAW", "RAMP", "SQUARE", "S&H", "ENV"]),
  { n: "TARGET", N: 4, lo: 0, hi: FULL, dyn: true, f: (r) => names()[Math.min(3, Math.round(r / FULL * 3))] }].map((x, j) => ({ ...x, i: 4 + j }));
const cRATIO = ["OFF", "1.2:1", "1.5:1", "2:1", "2.5:1", "3:1", "4:1", "5:1", "6:1", "8:1", "10:1", "12:1", "16:1", "20:1", "LIMIT"];
const cBand = (b) => [{ ...it01("THRESH", (v) => xDb(v * 48 - 48), 49), i: b }, { ...itOne("RATIO", cRATIO), i: 3 + b },
  { ...it01("ATTACK", (v) => xMs(0.1 * Math.pow(2, 9.9658 * v))), i: 6 + b }, { ...it01("RELEASE", (v) => xMs(10 * Math.pow(2, 6.6439 * v))), i: 9 + b }];
const cGain = (n, i) => ({ ...it01(n, (v) => xDb((v - 0.5) * 24), 49), i });
const COMPREST = [["LOW", "ITS LOWS", cBand(0)], ["MID", "ITS MIDS", cBand(1)], ["HIGH", "ITS HIGHS", cBand(2)],
  ["GAIN", "EACH BAND BACK UP, OR ALONE", [cGain("LOW", 12), cGain("MID", 13), cGain("HIGH", 14), itNum("SOLO", 19, 0, 3, 4, (r) => ["OFF", "LOW", "MID", "HIGH"][Math.min(3, r)])]],
  ["X-OVER", "WHERE THE BANDS MEET", [{ ...it01("LOW X", (v) => xHz(40 * Math.pow(2, 4.3219 * v))), i: 15 }, { ...it01("HIGH X", (v) => xHz(1000 * Math.pow(2, 3.585 * v))), i: 16 },
    { ...it01("KNEE", (v) => (v < 0.01 ? "HARD" : xDb(v * 12).replace("+", "")), 25), i: 17 }, cGain("OUTPUT", 18)]]];
const msT = (lo, k) => (r) => xMs(lo * Math.pow(2, k * r));
const MIXREST = { RATIO: itNum("RATIO", 0, 0, 7, 8, (r) => ["1.5:1", "2:1", "3:1", "4:1", "6:1", "8:1", "12:1", "20:1"][r & 7]),
  ATTACK: itNum("ATTACK", 1, 0, 100, 51, msT(0.1, 0.0825)), RELEASE: itNum("RELEASE", 2, 0, 100, 51, msT(20, 0.0532)),
  "DUCK ATTACK": itNum("ATTACK", 3, 0, 100, 51, msT(0.1, 0.0825)), DRUMS: itNum("DRUMS", 5, 0, 1, 2, (r) => (r ? "THRU THE FX" : "AROUND THEM")),
  SWING: itNum("SWING", 6, 50, 75, 26, (r) => (r <= 50 ? "STRAIGHT" : r + "%")), SWITCH: itNum("KICK SWITCH", 7, 0, 2, 3, (r) => ["SMART", "FLT OFF", "FLT KEEP"][Math.min(2, r)]) };
const rawAt = (it, j) => Math.round(it.lo + j * (it.hi - it.lo) / (it.N - 1));
const restList = (it) => (it.dyn || !it.v ? (it.v = Array.from({ length: it.N }, (_, j) => it.f(rawAt(it, j)))) : it.v);
function restRead(d, a) {                    /* its answer: {14, what, the slot's effect, how many, each on two bytes} */
  if (!d || d[0] !== 14 || d[1] !== a.what || !d[3] || (a.type !== undefined && d[2] !== a.type)) return null;
  return { type: d[2], v: Array.from({ length: d[3] }, (_, i) => d[4 + 2 * i] | d[5 + 2 * i] << 8) };
}
async function restReq(a, knob, d) {
  let r = await ask(13, [14, a.what, 255, 0, 0]), q = r.code ? null : restRead(r.data, a);
  const it = a.items[knob];
  if (q && d && it) {                        /* (from where it is now; off the steps: to the nearest that way) */
    const u = (q.v[it.i] - it.lo) / (it.hi - it.lo) * (it.N - 1), on = rawAt(it, Math.round(u)) === q.v[it.i];
    const v = rawAt(it, clamp(on ? Math.round(u) + d : d > 0 ? Math.ceil(u) + d - 1 : Math.floor(u) + d + 1, 0, it.N - 1));
    r = await ask(13, [14, a.what, it.i, v & 255, v >> 8]);
    q = r.code ? null : restRead(r.data, a);
  }
  if (!q) return { code: 1, ks: [] };
  return { code: 0, ks: [0, 1, 2, 3].map((k) => {
    const x = a.items[k];
    if (!x) return { name: "", text: "", bar: null };
    const v = q.v[x.i], j = Math.round((v - x.lo) / (x.hi - x.lo) * (x.N - 1));
    return { name: x.n, text: x.f(v), bar: clamp((v - x.lo) / (x.hi - x.lo), 0, 1), idx: rawAt(x, j) === v ? j : -1 };
  }) };
}
const restVals = (its) => (i) => (its[i] ? { v: restList(its[i]), wrap: false } : null);
function restCard(what, items, title, opt = {}) {
  const its = items.map((x, j) => ({ ...x, i: x.i === undefined ? j : x.i }));
  const p = new Panel({ t: "r", what, items: its, type: opt.type }, title, { sub: FROMHERE, vals: restVals(its), ...opt });
  p.el.classList.add("fromhere");
  return p;
}
const restPanel = (kind, names, title, opt) => restCard(16, names.map((n) => MIXREST[n]), title, opt);
/* the page's own card, then what goes with it */
function pageRest(row, t) {
  if (!M) return;
  if (M.dom === "MIX") {
    if (t === "LEVELS" && !(CU & 1)) addPanel(row, restPanel("mix", ["DRUMS"], "DRUMS"));
    if (t === "DUCK") addPanel(row, restPanel("mix", ["DUCK ATTACK"], "DUCK"));
    if (t === "MASTER") { addPanel(row, restPanel("mix", ["RATIO", "ATTACK", "RELEASE"], "COMP")); addPanel(row, restPanel("mix", ["SWITCH"], "FILTERS")); }
  }
  if (M.page === PG.GLOBAL && M.gpage === 5) row.appendChild(h("p", "hint", "RESET is done on the FM-1 itself: K1 picks what, K4 turned five times does it."));
}

/* ================================================================== an effect of the chain or of the KICK */
const fxNow = (n) => ({ "MAGIC EQ": "EQ", "MAGIC MBC": "COMP", "MB COMP": "COMP" })[n] || n;
/* PRESETS' wheel, two ends: EMPTY (OFF on its screen) DRIVE CRUNCH EQ COMP; a slot with another effect of a save keeps it, last */
const fxNowList = (g, list) => list.map(fxNow).concat(g.own ? [g.own] : []);
const fxNowPick = (g, base, list, name) => { const L = fxNowList(g, list); return fxSteps(g, base, L.indexOf(name) - L.indexOf(fxNow(g.name))); };
function fxNowHead(g, lc, base, ctx) {       /* (REC + SELECT on the FM-1's FX page moves it too) */
  const n = base.t === "k" ? 2 : 4, at = base.t === "k" ? base.part - 13 : base.a;
  const r = h("div", "fxmv", `<button aria-label="One place earlier"${at ? "" : " disabled"}>◀</button><span class="lab">ITS PLACE: ${at + 1} OF ${n}</span><button aria-label="One place later"${at < n - 1 ? "" : " disabled"}>▶</button>`);
  lc.appendChild(r);
  r.querySelectorAll("button").forEach((b, j) => { b.onclick = async () => {
    const d = j ? 1 : -1;
    try { await knobReq(base, 6, d); } catch (e) { return; }
    if (base.t === "k") { if (ctx.moved) ctx.moved(); } else { await turnEnc(EN.SELECT, d); }
  }; });
}
function fxNowRest(parts, base, name, off, onTurn) {
  const what = base.t === "k" ? 4 + base.part - 13 : base.a, ps = [];
  if (name === "EMPTY") return ps;
  const put = (w, items, title, sub) => { const p = restCard(w, items, title, { sub, onTurn }); p.el.classList.toggle("off", off); parts.appendChild(p.el); view.panels.push(p); ps.push(p); p.read(); };
  if (name === "COMP") { COMPREST.forEach(([t, sub, items]) => put(8 + what, items, "COMP " + t, sub)); return ps; }
  const main = view.panels.find((p) => p.title === name && p.addr.t !== "r");
  if (FXMORE[name]) put(what, FXMORE[name], name + " MORE", FROMHERE);
  put(what, MODIT(() => [0, 1, 2, 3].map((i) => (main && main.ks && main.ks[i] && main.ks[i].name) || "K" + (i + 1))), name + " MOD", "ONE SETTING MOVED IN TIME");
  return ps;
}

/* ================================================================== EDIT: the kick's tab, every part of it a card */
const MOREHAS = ["GRIT", "STACK", "DRIVE ENV", "TOK", "WAVE"];   /* (on a tab of their own already) */
const LAYERFX = { "SUB FX": 2, "PUNCH FX": 4, "GRIT FX": 6, "HIT FX": 8 };   /* (their four knobs under the old numbers; the FM-1's part has two) */
function kickNow(v, tab, onTurn) {
  const sect = info && info.sects.find((s) => s.name === tab), more = info && info.sects.find((s) => s.name === "MORE");
  if (!sect) { v.box.appendChild(h("p", "hint", "—")); return; }
  const card = (part, title, o = {}) => addPanel(v.box, new Panel({ t: "k", snd: 0, part }, title, { onTurn, okey: nowKey, live: liveFor(title), ...o }));
  if (tab === "FX") {
    v.box.className = "";
    sect.parts.forEach((p) => {
      const w = h("div", "cards fxrow");
      v.box.appendChild(w);
      fxGroup(w, { t: "k", snd: 0, part: p.p, fxp: 0 }, OPTN.FXK, { title: p.name, live: () => !!M && M.part === p.name, onTurn, moved: () => { v.cards(); refreshView(false); onTurn(); } });
    });
    return;
  }
  if (tab === "EQ") {
    const band = (eq, j) => (p) => !!M && M.part === eq && M.cards[3].text === ["LOW", "MID", "HIGH"][j] && !!p.ks;
    const three = (pre, nums) => EQN(pre).forEach((t, j) => card(nums[j], t, { graph: !j, cls: j ? "" : "wide tall", draw: j ? null : (q) => eqView(q, pre), onShow: () => v.eqs(), live: band(pre ? "PRE EQ" : "KICK EQ", j),
      sub: pre ? "BEFORE THE DISTORTION" : "AFTER THE DISTORTION", hide: (k, i) => i === 3 && (pre || j > 0) }));
    three(true, [35, 36, 38]);   /* (each EQ's LOW on two rows: MID EQ under the first one's MID) */
    sect.parts.filter((p) => p.name === "MID EQ").forEach((p) => card(p.p, p.name));
    three(false, [40, 41, 42]);
    return;
  }
  const lay = { SOUND: "four", MAKE: "wide duo" };
  for (const p of sect.parts)
    card(p.p, p.name, { cls: lay[p.name], listed: !!lay[p.name], all: tab === "PRESET", onShow: tab === "DIST" && (p.name === "DRIVE" || p.name === "DISTO") ? () => v.dtNow() : null });
  if (tab === "PRESET" && more) {
    v.box.appendChild(h("h2", "morehd", "MORE <small>what has no part of its own on the tabs</small>"));
    more.parts.filter((p) => !MOREHAS.includes(p.name)).forEach((p) => {
      if (LAYERFX[p.name]) card(LAYERFX[p.name], p.name);
      else card(p.p, p.name, { hide: (k, i) => i === 0 });   /* (its first card: which setting) */
    });
  }
  v.uses();
}
/* ---------------------------------------------------------------- the drums: SOUND, SHAPE, and what those two leave out */
function drumsNow(v, d) {
  const c = { chip: LANEHEX[d + 1], okey: nowKey, onTurn: () => v.pic.later() }, a = (part) => ({ t: "k", snd: d + 1, part });
  addPanel(v.box, new Panel(a(11), "SOUND", { ...c, sub: "WHICH ONE, HOW LOUD", cls: "wide", listed: true, live: liveFor("SOUND"), all: true }));
  addPanel(v.box, new Panel(a(12), "SHAPE", { ...c, sub: "ITS NOTE, ITS EDGE", live: liveFor("SHAPE") }));
  addPanel(v.box, new Panel(a(2), "SPACE", { ...c, sub: FROMHERE, live: () => false }));
}
