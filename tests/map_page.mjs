// SPDX-License-Identifier: MPL-2.0
// The site's control map (app/site/controlmap.html, PAGES) held to the FM-1: every page, tab and part of the simulator walked with the hand's own
// gestures (a page's button, SELECT, ALGORITHM, PRESETS), what its four cards are called written down, their other names too (a PUNCH that isn't
// the 909's, a TAIL's MODE, an ARP key ...), then compared both ways: a page or a name the map lacks, one it has and the FM-1 hasn't.
//   node tests/map_page.mjs [HOST]      SEEN=1: prints what the FM-1 says, page by page
import { simulator, places } from "./sim_model.mjs";
const fm1 = await simulator({ host: process.argv[2] || undefined });
const seen = new Map(), more = new Map();            // address -> [Set x 4]; MORE's settings -> their three names
let bad = 0;
const fall = (t) => { console.log("FAIL " + t); bad++; };
const go = async (l) => { await fm1.run(l + "\nwait 140\n"); return fm1.page(); };
const GROUP = (m) => (m.btn === "EDIT" && m.page === 4 ? "KICK" : "");
const ROWS = { 0: "BRK", 1: "BRK", 2: "KICK", 3: "KICK", 4: "KICK", 5: "KICK" };     // SEQ › PATTERN's row in hand (words[0], [1])
function at(m) {
  let part = m.part === "WT" ? "WAVE" : m.part;       // (its chip where ENV stands beside it)
  if (m.btn === "SEQ" && m.tab === "PATTERN") part = m.words[1] === 5 ? "P" : ROWS[m.words[0]] || "SNARE · HAT · CLAP";
  return [m.btn, GROUP(m), m.tab, part].filter(Boolean).join(" › ");
}
function note(m, as) {
  const a = as || at(m), s = seen.get(a) || [0, 1, 2, 3].map(() => new Set());
  m.cards.forEach(([n], i) => s[i].add(n));
  seen.set(a, s);
  return m;
}
const tab1 = (m, d) => go(m.btn === "HOME" ? `press HOME\nwait 20\nturn SELECT ${d}\nrelease HOME` : `turn SELECT ${d}`);   // (HOME's SELECT is the tempo: HOME held, its tabs)
async function tabTo(btn, tab, part) {               // as a hand gets there: the button, then SELECT, then ALGORITHM
  let m = await go(`tap ${btn}`);
  for (let i = 0; i < 3 && !m.tabs.includes(tab); i++) m = await go(`tap ${btn}`);
  for (let i = 0; i < 12 && m.tab !== tab; i++) m = await tab1(m, m.tabs.indexOf(tab) < m.on ? -1 : 1);
  for (let i = 0; part && i < 14 && m.part !== part; i++) m = await go("turn ALGO 1");
  if (m.tab !== tab || (part && m.part !== part)) fall(`${btn} › ${tab}${part ? " › " + part : ""}: not reached (${at(m)})`);
  return m;
}
async function wheel(line, n, as) { let m; for (let i = 0; i < n; i++) m = note(await go(line), as); return m; }

// 1. every tab and every part, once
for (const b of ["HOME", "EDIT", "EDIT", "EDIT", "SEQ", "ENV", "FX", "LFO", "ARP", "GLO"]) {
  let m = await go(`tap ${b}`);
  for (let i = 0; i < 12 && m.on; i++) m = await tab1(m, -1);
  for (let t = 0; t < m.tabs.length; t++) {
    if (t) m = await tab1(m, 1);
    const first = m.part, rows = m.btn === "SEQ" && m.tab === "PATTERN" ? 14 : m.tab === "BRK SEQ" ? 11 : 0;
    note(m);
    if (rows) await wheel("turn ALGO 1", rows);
    else if (first) for (let i = 0; i < 12; i++) { m = await go("turn ALGO 1"); if (m.part === first) break; note(m); }
  }
}
// 2. their other names
note(await go("tap SEQ\ngo PATTERN\nkey w0 down\nwait 400"), "SEQ › PATTERN › STEPS HELD"); await go("key w0 up");                 // (the lane it is on: the drums', or the kick)
for (let i = 0, had = new Set(); i < 14; i++) {
  const m = await go("turn ALGO 1"), r = at(m); if (/ › (P|BRK)$/.test(r) || had.has(m.words[0])) continue;
  had.add(m.words[0]); note(await go("key w1 down\nwait 300"), "SEQ › PATTERN › STEPS HELD"); await go("key w1 up");
}
async function survey() {                            // (MORE: SETTING's list from one end to the other)
  await tabTo2("PRESET", "MORE");
  let m = await go("turn K1 -40");
  for (let i = 0, last = ""; i < 24; i++) {
    const [[, name], ...k] = m.cards; if (name === last) break; last = name;
    more.set(name, k.map((c) => c[0]));
    m = await go("turn K1 1");
  }
}
await tabTo("EDIT", "PRESET", "SOUND"); await survey(); await tabTo2("PRESET", "SOUND");
for (let i = 0; i < 6; i++) { await go("turn K3 1"); note(await tabTo2("ATTACK", "PUNCH")); await tabTo2("PRESET", "SOUND"); }
for (let i = 0; i < 4; i++) { await go("turn K4 1"); note(await tabTo2("ATTACK", "HIT")); await tabTo2("PRESET", "SOUND"); }
for (let i = 0; i < 11; i++) { await go("turn K2 1"); note(await tabTo2("BODY", "SUB")); await tabTo2("PRESET", "SOUND"); }
async function tabTo2(tab, part) { let m = await fm1.page(); for (let i = 0; i < 8 && m.tab !== tab; i++) m = await tab1(m, m.tabs.indexOf(tab) < m.on ? -1 : 1); for (let i = 0; i < 10 && m.part !== part; i++) m = await go("turn ALGO 1"); return m; }
await tabTo2("TAIL", "TAIL"); await wheel("turn K1 1", 4);
await tabTo2("EQ", "KICK EQ"); await wheel("turn K4 1", 3);
{                                                    // MORE: its settings, and the pages they have while the kick uses them
  await survey();
  let m = await tabTo2("DIST", "DRIVE"); await go("turn K4 5"); await tabTo2("PRESET", "MORE");   // (WAVE waits for DISTO)
  for (const w of ["TOK", "STACK", "WAVE", "DRIVE ENV", "GRIT"]) {
    m = await go("turn K1 -40"); for (let i = 0; i < 24 && m.cards[0][1] !== w; i++) m = await go("turn K1 1");
    if (m.cards[0][1] !== w) { fall(`MORE: no ${w}`); continue; }
    await go(w === "STACK" || w === "DRIVE ENV" ? "turn K2 1" : "turn K2 12");
  }
  for (const t of ["ATTACK", "BODY", "TAIL", "DIST"]) { m = await tabTo2(t, { ATTACK: "HIT", BODY: "SUB", TAIL: "TAIL", DIST: "DRIVE" }[t]); const f = m.part; for (let i = 0; i < 12; i++) { m = await go("turn ALGO 1"); if (m.part === f) break; note(m); } }
}
await tabTo2("PRESET", "MAKE"); await go("turn K1 3 10\nturn K2 4 10\nwait 300"); note(await tabTo2("PRESET", "LEVEL"));   // (MAKE leaves the kick a TRIM)
await tabTo2("FX", "FX1"); await wheel("turn PRESET 1", 5); await tabTo2("FX", "FX2"); await wheel("turn PRESET 1", 5);
for (const d of ["SNARE", "HAT", "CLAP"]) { await tabTo("EDIT", d, "SOUND"); await go("turn K1 -40\nturn K1 1"); const n = d === "CLAP" ? 1 : 2; await wheel("turn ALGO 1", n); await go(`turn ALGO -${n}\nturn K1 -40`); }   // (a hit of the break: SHAPE's other names)
{ let m = await go("tap FX"); for (let i = 0; i < 6 && m.on; i++) m = await go("turn SELECT -1"); await go("turn PRESET -30"); for (let i = 0; i < 14; i++) { m = await go(i ? "turn PRESET 1" : "wait 1"); note(m, `FX › ${m.tab === "FX1" ? "EMPTY" : m.tab}`); } }
await tabTo("ARP", "EFFECTS"); await wheel("turn ALGO 1", 16);
for (const l of ["PLAIN", "SEL +", "REC +"]) { await tabTo("ARP", "KEYS", l); await go("turn K3 -60"); await wheel("turn K3 1", 46); }
{                                                    // MY KEYS, there once GLO › SETUP's PRESETS says so: a key of each kind, both parts, then PERFORM
  await tabTo("GLO", "SETUP"); await go("turn PRESET 1");
  for (const part of ["ASSIGN", "SETTINGS"]) for (const k of [0, 4, 8, 12, 9]) { await tabTo("HOME", "MY KEYS", part); note(await go(`tapkey w${k}`)); }
  await tabTo("HOME", "MY KEYS", "ASSIGN"); await go("turn K1 -9"); note(await fm1.page()); note(await go("turn ALGO 1")); note(await go("turn ALGO 1"));
  await go("tap HOME"); await tabTo("GLO", "SETUP"); await go("turn PRESET -1");
}
await go("motab 1"); { let m = await tabTo("ARP", "MOTION"); note(m); const f = m.part; for (let i = 0; i < 4; i++) { m = await go("turn ALGO 1"); if (m.part === f) break; note(m); } }
fm1.close();

const show = (s) => s.map((x) => [...x].map((n) => n || "-").join(" · ")).join(" | ");
if (process.env.SEEN) { for (const [a, s] of seen) console.log(`${a}: ${show(s)}`); for (const [n, k] of more) console.log(`  MORE ${n}: ${k.map((x) => x || "-").join(" | ")}`); }
// 3. the map's own
const map = places();
for (const [a, s] of seen) {
  const e = map.get(a);
  if (!e) { fall(`${a}: on the FM-1, not on the map (${show(s)})`); continue; }
  e.met = 1;
  if (e.s.own) continue;                             // (an effect's own knobs, MORE's setting's)
  s.forEach((set, i) => {
    const want = [].concat(e.s.k[i] || "");   // (a name of "": a card that isn't there, now and then)
    for (const n of set) if (!want.includes(n)) fall(`${a} K${i + 1}: "${n}" on the FM-1, "${want.join(" / ")}" on the map`);
    for (const n of want) if (n && !set.has(n)) fall(`${a} K${i + 1}: "${n}" on the map, never on the FM-1 (${[...set].join(" / ")})`);
  });
}
for (const [a, e] of map) if (!e.met) fall(`${a}: on the map, not on the FM-1`);
const M = [...map.values()].find((e) => e.s.list)?.s.list || [];
for (const [n, k] of more) { const e = M.find((x) => x[0] === n); if (!e) fall(`MORE: ${n} (${k.join(", ")}) isn't in the map's list`); else if (e.slice(1).join() !== k.filter(Boolean).join()) fall(`MORE: ${n} is ${k.join(", ")}, the map says ${e.slice(1).join(", ")}`); }
for (const e of M) if (!more.has(e[0]) && !/^(SYSTEM|METER|2ND CORE)$/.test(e[0])) fall(`MORE: ${e[0]} on the map, not on the FM-1`);
console.log(`map_page: ${seen.size} pages and parts walked, ${map.size} on the map${bad ? `, ${bad} FAILED` : ": the same, each card's name"}`);
process.exit(bad ? 1 : 0);
