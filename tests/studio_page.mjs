// SPDX-License-Identifier: MPL-2.0
// The Studio (app/site/editor.html, editor.js, editor_now.js, editor_x.js) end to end, on the host simulator run as an FM-1
// (tests/studio_sim.mjs). Before connecting: the Studio and the VST side by side. Then, on an FM-1 with the eight pages: every tab
// gone to by a click, its cards those of the FM-1; values turned, read back on the FM-1; the settings no page of the FM-1 turns (MORE, MOD,
// COMP's bands, the effects' order, the mix's); a save's value left as it is; the pads, PLAY, the Studio X and its windows. On an
// older FM-1 (STUDIO_HOST: 0.9.137's or 0.9.138's simulator): its own pages, as before. Last, an FM-1 whose names are markup: text, never
// anything else. Run by tests/studio_page.sh (it skips when there is no Playwright).
//   node tests/studio_page.mjs SITE_DIR OUT_DIR
import { join } from "node:path";
import { readFileSync } from "node:fs";
import { studio } from "./studio_sim.mjs";
const [site, out] = process.argv.slice(2);
let fails = 0;
const T0 = Date.now(), check = (ok, what) => { console.log((ok ? "  ok " : "FAIL ") + (process.env.STUDIO_TIME ? Math.round((Date.now() - T0) / 100) / 10 + " s " : "") + what); if (!ok) fails++; return ok; };

// (0.9.137's and 0.9.138's simulators keep the pages in one round unless told: the FM-1's own two pages, WHAT'S NEW let go of)
const older = process.env.STUDIO_HOST && readFileSync(process.env.STUDIO_HOST, "latin1").includes("home_pages");
const FM = await studio({ site, out, before: older ? "wait 4200\nhome_pages 1\nwait 200\ntap SEQ\nwait 300\ntap SEQ\nwait 300\ntap HOME\nwait 300\n" : undefined });
const { page, settle, expect, errors } = FM;
const shot = (name) => page.screenshot({ path: join(out, name) });
// until FN (run in the page, ARG its argument) says something, 6 s at most; what it said
const until = async (fn, arg, ms = 6000) => {
  const t0 = Date.now();
  let v;
  do { v = await page.evaluate(fn, arg).catch(() => null); if (v) return v; await settle(40); } while (Date.now() - t0 < ms);
  return v;
};
const quiet = () => until(() => !inflight && ![...pending.values()].some((p) => p.some((n) => n)) && performance.now() - (window.__q = window.__q && !inflight ? window.__q : performance.now()) > 90);
const text = (s) => page.$eval(s, (e) => e.textContent.trim()).catch(() => "");
const count = async (s) => (await page.$$(s)).length;
const tabs = () => page.$$eval("#nav button[data-i]", (b) => b.map((x) => x.textContent));
const cards = () => page.$$eval("#view .vc", (c) => c.map((x) => { const b = x.querySelector(".vch b"); return { t: b ? b.textContent : "", s: [...x.querySelectorAll(".vr")].map((r) => [r.className.replace(/^vr /, "").split(" ")[0],
  r.querySelector(".vn").textContent.replace(/^K\d /, ""), (r.querySelector(".vv, [aria-pressed='true']") || { textContent: "" }).textContent]) }; }));
// the cards all read (each has its settings) and still
const ready = async () => {
  const t0 = Date.now();
  if (!(await until(() => view && view.panels.filter((p) => !p.opt.headless).every((p) => p.ks)))) console.log("  (not read: " + await page.evaluate(() => view.panels.filter((p) => !p.opt.headless && !p.ks).map((p) => p.title + JSON.stringify(p.addr).slice(0, 80)).join(" / ")) + ")");
  await quiet();
  if (Date.now() - t0 > 3000) console.log(`  (${Date.now() - t0} ms: ${await page.evaluate("inflight + ' ' + JSON.stringify([...pending.values()])")})`);
};
// the cards of the view are LIST (each's name), read
const cardsAre = async (list, what) => {
  const now = () => view.panels.filter((p) => p.el.isConnected && !p.opt.headless).map((p) => p.title).join();
  await until(`(${now})() === ${JSON.stringify(list.join())}`); await ready();
  const got = (await page.evaluate(now)).split(",");
  return check(got.join() === list.join(), `${what} (${got.join(", ")})`);
};
const cat = async (name) => { await page.locator("#cats button", { hasText: new RegExp("^" + name + "$") }).click(); };
const tab = async (name) => { await page.locator("#nav button", { hasText: new RegExp("^" + name.replace(/[+?]/g, "\\$&") + "$") }).first().click(); };
// a card's setting: the row of NAME on the card TITLE
const row = (title, name) => (title ? page.locator("#view .vc", { has: page.locator(".vch b", { hasText: new RegExp("^" + title.replace(/[+?]/g, "\\$&") + "$") }) }).first() : page.locator("#view .vc")).locator(".vr", { has: page.locator(".vn", { hasText: new RegExp("(^|\\d )" + name + "$") }) }).first();
const val = async (title, name) => (await row(title, name).locator(".vv, [aria-pressed='true']").first().textContent({ timeout: 4000 }).catch(() => "?")).trim();
// a value turned three steps up by the keys: said by the page, and by the FM-1 asked afresh
const turned = async (title, name, key = "ArrowRight", n = 3) => {
  const r = row(title, name), a = await val(title, name);
  if (a === "?") return check(false, `${title} › ${name}: no such setting here (${(await cards()).map((c) => c.t).join(", ")})`);
  await r.focus();
  for (let i = 0; i < n; i++) await page.keyboard.press(key);
  await until(([t, m, x]) => { const p = view.panels.find((q) => q.title === t && q.ks && q.ks.some((k) => k.name === m)); return p && p.ks.find((k) => k.name === m).text !== x; }, [title, name, a]);
  await quiet();
  const b = await val(title, name);
  return check(a !== b, `${title} › ${name}: turned on the FM-1 (${a} -> ${b})`);
};

/* ------------------------------------------------------------------ before connecting, then connected */
check(/THE LOAF BREAKER VST/.test(await text("#vstbar")), "the VST's word at the top");
check((await page.getAttribute("#vstbar a", "href")) === "../vst/", "its link: the site's VST page");
check(/Recommended/.test(await text("#view")), "before connecting: the Studio and the VST side by side");
await shot("studio_welcome.png");
await page.click("#connect");
check(await until(() => document.getElementById("dot").className.includes("on") && M && view), "Connect finds the FM-1");
await ready();
const NOW = await page.evaluate("NOW"), CU = await page.evaluate("CU"), drums = !(CU & 1);
console.log(`  (an FM-1 ${NOW ? "with the eight pages" : "of before"}${NOW ? (CU & 128 ? "" : ", a CUSTOM") : CU ? ", a CUSTOM" : ""})`);
const cats = await page.$$eval("#cats button", (b) => b.map((x) => x.textContent));
check(cats.length === 8, `the eight categories (${cats.join(" ")})`);
const pads = await page.$$eval("#bkPads button", (b) => b.map((x) => x.textContent));
check(pads.length === 12 && pads.every((t) => t.length) && pads[11] === "REC", `the pads: the eleven black keys' functions and REC (${pads.join(" ")})`);

// what holds on every firmware, on the kick's cards: a value by the keys, the wheel, a click; the forms of the values
const kickCards = async () => {
  const bars = await count("#view .vc .vr .track");
  check(bars > 8, `the kick's cards, a slider a value (${bars})`);
  const k = page.locator("#view .vc .vr.slider .track").first(), v = () => k.locator(".vv").textContent();
  const v0 = await v();
  await k.focus();
  for (let i = 0; i < 3; i++) await page.keyboard.press("ArrowRight");
  await until((x) => document.querySelector("#view .vc .vr.slider .track .vv").textContent !== x, v0); await quiet();
  const v1 = await v();
  check(v1 !== v0, `a value turned on the FM-1 (${v0} -> ${v1})`);
  const tb = await k.boundingBox();                  // (5 Dec 2026: the wheel scrolls, never turns)
  await page.mouse.move(tb.x + tb.width / 2, tb.y + tb.height / 2);
  await page.mouse.wheel(0, -300);
  await settle(500); await quiet();
  check((await v()) === v1, "the mouse wheel on a setting changes nothing");
  await k.scrollIntoViewIfNeeded();
  const t2 = await k.boundingBox();
  await page.mouse.click(t2.x + t2.width * 0.9, t2.y + t2.height / 2);   // (a click: the value where it is clicked)
  await until((x) => document.querySelector("#view .vc .vr.slider .track .vv").textContent !== x, v1); await quiet();
  const v2 = await v();
  check(v2 !== v1, `a click on the slider puts the value there (${v1} -> ${v2})`);
  await page.evaluate(() => { view.panels.filter((p) => p.ks).forEach((p) => p.read()); }); await quiet();
  check((await v()) === v2, `and the FM-1, asked again, has it (${v2})`);
};
const seqOn = async () => {                          // SEQ: a kick's step put by a click
  const on0 = await count("#view .sqc.on, #view [data-r='0'].on");
  await quiet();
  return on0;
};

/* ------------------------------------------------------------------ the eight pages */
if (NOW) {
  check(cats.join(" ") === "HOME EDIT SEQ ENV FX LFO ARP GLO", "the categories are the FM-1's eight buttons");
  check(await text("#crumb") === "HOME / PERFORM", `where you are (${await text("#crumb")})`);
  await shot("studio_live.png");
  // every tab of every button, by a click: the FM-1 goes there, the page's cards are the FM-1's four knobs
  const WANT = {
    HOME: ["PERFORM", "KICKS", "SPLIT", "BRK SEQ", "CHAOS"], SEQ: ["PATTERN", "KICK", "SNARE", "HAT", "CLAP", "BREAK", "KICK KEYS"], ENV: ["DROP", "CHAIN"], LFO: ["LEVELS", "BRK MIX", "DUCK", "CROSS", "MASTER"],
    ARP: ["EFFECTS", "KEYS", "KNOBS"], GLO: ["SYNC", "SETUP", "SCREEN", "RESET"] };
  for (const [c, want] of Object.entries(WANT)) {
    await cat(c);
    await until((n) => M.dom && document.querySelector("#cats [aria-current='true']").textContent === n, c);
    const got = await tabs();
    check(want.every((t, i) => got[i] === t), `${c}: its tabs (${got.join(" ")})`);
    for (const t of want) {
      await tab(t);
      const at = await until(([a, b]) => { const x = document.getElementById("crumb").textContent; return x.startsWith(a + " / " + b) || (a === "SEQ" && b === "PATTERN" && x.startsWith("SEQ")) ? x : ""; }, [c, t]);
      await ready();
      // the page says the four knobs the FM-1's foot has, on one of its cards or in its bar
      const k = await page.evaluate(() => M.cards.map((x) => x.name).filter(Boolean));
      const bar = await page.$$eval("#kbar .kn2", (e) => e.map((x) => x.textContent).filter((x) => x && x !== "—"));
      const cs = await cards(), mine = cs.find((x) => x.s.length && k.length && k.every((n) => x.s.some((s) => s[1] === n)));
      const own = ["PATTERN", "BRK SEQ", "KEYS", "RESET"].includes(t) || (c === "SEQ" && t !== "KICK KEYS");   // (a grid of its own, or done on the FM-1 alone)
      check(at && bar.join() === k.join() && (mine || own), `${c} › ${t}: there, K1-K4 ${k.join(", ") || "none"}${mine ? `, on the card ${mine.t}` : ""}`);
      if (["CHAOS", "SPLIT", "DROP", "KEYS", "LEVELS", "SETUP"].includes(t)) await shot(`studio_${t.toLowerCase()}.png`);
    }
  }
  // HOME's tabs, clicked one after the other with nothing waited for between two: each one reached (26 Dec 2026: 15 of 40 went elsewhere)
  await cat("HOME"); await until(() => document.getElementById("crumb").textContent.startsWith("HOME"));
  const lost = [];
  for (const t of ["PERFORM", "CHAOS", "BRK SEQ", "SPLIT", "KICKS", "CHAOS", "SPLIT", "PERFORM", "BRK SEQ", "KICKS"]) {
    await tab(t);
    if (!(await until((x) => document.getElementById("crumb").textContent.startsWith("HOME / " + x), t, 3000))) lost.push(t);
  }
  check(!lost.length, `HOME: twelve tabs clicked in a row, each one there (${lost.join(", ")})`);
  // HOME's own
  await tab("BRK SEQ"); await until(() => document.querySelectorAll(".bqgrid .lane").length === 5); await quiet();
  check((await count(".bqgrid .lane")) === 5, "BRK SEQ: its five lanes");
  const on0 = await count(".bqgrid .bs.on");
  await page.click('.bqgrid .bs[data-l="1"][data-s="2"]');
  check(await until((n) => document.querySelectorAll(".bqgrid .bs.on").length !== n, on0), "BRK SEQ: a step clicked, on the FM-1");
  await page.click('.bqgrid .lname[data-l="2"][data-b="0"]');
  check(await until(() => document.querySelector('.bqgrid .lname[data-l="2"]').closest(".brow").classList.contains("fm1")), "BRK SEQ: the FM-1's row framed where clicked");
  check(await until(() => document.querySelector("#kbar .kc .kn2").textContent === "LENGTH"), `the K1-K4 bar: the FM-1's foot (${await text("#kbar .kc .kn2")})`);
  await shot("studio_bseq.png");
  await tab("CHAOS"); await until(() => document.querySelectorAll("#chPlain .cs").length === 32); await ready();
  check((await count("#chPlain .cs")) === 32, "CHAOS: the loop's 32 steps");
  check((await cards()).map((c) => c.t).join(" ").startsWith("HOW MUCH WHERE FILL"), `CHAOS: its parts side by side (${(await cards()).map((c) => c.t).join(", ")})`);
  await turned("HOW MUCH", "CHAOS"); await turned("FILL", "FILL", "ArrowRight", 1);
  await tab("SPLIT"); await until(() => document.querySelector("#spLv button")); await ready();
  const lv = await text("#spLv .v, #spLv b, #spLv");
  await page.locator("#spLv button").first().click();
  check(await until((x) => document.querySelector("#spLv").textContent.trim() !== x, await text("#spLv")), `SPLIT: B LEVEL, only from the Studio (${lv} -> ${await text("#spLv")})`);
  // EDIT, the kick: every tab, every part of it
  await cat("EDIT"); await until(() => view.id === "kick"); await ready();
  const KT = ["PRESET", "ATTACK", "BODY", "TAIL", "DIST", "EQ", "FX"];
  check((await tabs()).join(" ").startsWith(KT.join(" ")), `EDIT: the kick's tabs (${(await tabs()).join(" ")})`);
  const info = await page.evaluate(() => info.sects.map((s) => [s.name, s.parts.map((p) => p.name)]));
  for (const t of KT) {
    await tab(t); await until((n) => M.tabs[M.on] === n && view.tab === n, t); await ready();
    const cs = await cards(), parts = info.find((s) => s[0] === t)[1], got = cs.map((c) => c.t);
    const has = (p) => (t === "FX" ? got.some((g) => g.startsWith(p)) || got.length >= 2 : t === "EQ" ? got.some((g) => g.startsWith(p)) : got.includes(p));
    check(parts.every(has), `EDIT › KICK › ${t}: a card for each part (${got.join(", ")})`);
    if (t === "PRESET") {
      for (const n of ["SOUND", "MAKE"]) {
        const c = cs.find((x) => x.t === n), bare = c.s.filter(([k, x]) => (k === "bar" || k === "step") && x !== "DICE");   // (DICE: a throw's number)
        check(c.s.length === 4 && !bare.length, `${n}: four settings, their values listed (${c.s.map((r) => r.join(" ")).join(" | ")})`);
      }
      const more = info.find((s) => s[0] === "MORE")[1].filter((x) => !["GRIT", "STACK", "DRIVE ENV", "TOK", "WAVE"].includes(x));
      check(more.every((x) => got.includes(x)), `MORE's settings too, those with no part on a tab (${more.join(", ")})`);
    }
    if (t === "ATTACK") { await kickCards(); check((await count("#view .vr.tiles .tile, #view .vr.seg .seg")) > 0, "tiles and buttons where the values are few"); }
    if (t === "EQ") check((await count(".vgraph canvas")) === 2, "KICK › EQ: the PRE EQ's and the KICK EQ's curves");
    if (t === "DIST") check(!(await page.$eval(".dtype", (e) => e.classList.contains("hidden"))), "KICK › DIST: the TYPE's curve");
    if (t === "FX") check((await count(".fxlist .fxl button")) >= 10, "KICK › FX: the effects listed, twice");
    await shot(`studio_kick_${t.toLowerCase()}.png`);
  }
  if (drums) {
    await tab("DRUMS"); await until(() => view.id === "drums" && M.label === "DRUMS");
    await cardsAre(["SOUND", "SHAPE", "SPACE"], "EDIT › DRUMS: SOUND, SHAPE, and SPACE from the Studio");
    await turned("SPACE", "DROP"); await turned("SHAPE", "TONE");
    for (const t of ["HAT", "CLAP"]) { await tab(t); check(await until((n) => M.tabs[M.on] === n, t), `EDIT › DRUMS › ${t}: there`); }
    await ready(); await shot("studio_drums.png");
  } else check(!(await page.locator("#nav button", { hasText: /^DRUMS$/ }).count()), "a CUSTOM without the drums: no DRUMS");
  await tab("BREAK"); check(await until(() => view.id === "brk" && /EDIT \/ BREAK/.test(document.getElementById("crumb").textContent)), "EDIT › BREAK: there"); await ready();
  await turned("BREAK", "STRETCH");
  // SEQ: a step, the 64 patterns, SWING
  await cat("SEQ"); await tab("PATTERN"); await until(() => view.id === "seq"); await ready(); await shot("studio_seq.png");
  await turned("", "SWING").catch(() => check(false, "SEQ: SWING")); check(await expect("swing", 53), "SWING: the FM-1 has it");
  await tab("64 PATTERNS"); await until(() => view.id === "pat"); await quiet(); await shot("studio_patterns.png");
  check((await text("#view")).includes("P64"), "the 64 patterns, a page of the Studio's own");
  // FX: the effects under PRESETS, then what only the Studio turns
  await cat("FX"); await until(() => view.id === "fx"); await ready();
  const pick = async (n) => { await page.locator("#view .fxlist .fxl button", { hasText: new RegExp("^" + n + "$") }).first().click(); await until((x) => M.tabs[M.on] === x, n); await ready(); };
  await pick("DRIVE");
  await cardsAre(["DRIVE", "DRIVE MORE", "DRIVE MOD"], "FX: DRIVE, its MORE and its MOD").catch(() => {});
  await turned("DRIVE MORE", "BIAS"); await turned("DRIVE MOD", "DEPTH");
  await row("DRIVE MORE", "SHAPE").locator("button", { hasText: "HARD" }).click(); await quiet();
  check((await val("DRIVE MORE", "SHAPE")) === "HARD", "DRIVE MORE › SHAPE: HARD by a click");
  await page.evaluate(() => ask(13, [14, 0, 1, 1234 & 255, 1234 >> 8])); await page.evaluate(() => Promise.all(view.panels.map((p) => p.read()))); await quiet();
  const as = () => page.evaluate(async () => { const r = await ask(13, [14, 0, 255, 0, 0]); return r.data[4 + 2] | r.data[5 + 2] << 8; });
  check((await val("DRIVE MORE", "BIAS")) === "26%" && (await as()) === 1234, `a save's value between two steps: said, and left as it is (${await val("DRIVE MORE", "BIAS")}, ${await as()})`);
  await row("DRIVE MORE", "BIAS").focus(); await page.keyboard.press("ArrowRight"); await quiet();
  check((await as()) === 1248, `turned once: to the next step (${await as()})`);
  await pick("COMP");
  await cardsAre(["COMP", "COMP LOW", "COMP MID", "COMP HIGH", "COMP GAIN", "COMP X-OVER"], "FX: COMP's three bands, their gains, where they meet");
  const th = await val("COMP LOW", "THRESH"); await turned("COMP LOW", "THRESH", "ArrowLeft", 4);
  check(/DB$/.test(th) && await expect("mb_thr_low", 1) !== null, `COMP: the thresholds in dB (${th})`);
  await shot("studio_fx.png");
  const t0 = await tabs();
  await page.locator("#view .fxmv button").last().click();
  check(await until((x) => M.on === 1 && M.tabs[1] === "COMP" && M.tabs[0] === x, t0[1]), `an effect one place later (${t0.slice(0, 4).join(" ")} -> ${(await tabs()).slice(0, 4).join(" ")})`);
  await page.locator("#view .fxmv button").first().click(); await until(() => M.on === 0 && M.tabs[0] === "COMP"); await ready();
  // LFO: what goes with a page's card
  await cat("LFO"); await tab("MASTER"); await until(() => M.tabs[M.on] === "MASTER" && view.panels.length >= 3); await ready();
  await turned("COMP", "RATIO", "ArrowRight", 1); await turned("COMP", "ATTACK"); await turned("FILTERS", "KICK SWITCH", "ArrowRight", 1);
  await tab("DUCK"); await until(() => M.tabs[M.on] === "DUCK" && view.panels.length >= 2); await ready();
  await cardsAre(["DUCK", "DUCK"], "DUCK: its ATTACK beside it");
  if (drums) { await tab("LEVELS"); await until(() => M.tabs[M.on] === "LEVELS" && view.panels.length >= 2); await ready(); await turned("DRUMS", "DRUMS", "ArrowRight", 1); await shot("studio_mix.png"); }
  // ENV, ARP
  await cat("ENV"); await tab("DROP"); await until(() => view.id === "drop");
  await cardsAre(["BUILD", "AFTER", "SOUND"], "DROP: BUILD, AFTER, SOUND side by side");
  await cat("ARP"); await tab("EFFECTS"); await until(() => view.id === "arpfx"); await ready(); await shot("studio_arp.png");
  check((await count(".arpgrid .ap")) === 16, "ARP › EFFECTS: the sixteen");
  await tab("KEYS"); await until(() => view.id === "bkeys" && document.querySelectorAll("#bkGrid button").length > 30); await quiet();
  check((await count("#bkGrid button")) > 30, "KEYS: the functions by family");
  check((await page.$$eval("#view button", (b) => b.map((x) => x.textContent))).filter((x) => ["PLAIN", "SEL +", "REC +"].includes(x)).length === 3, "KEYS: PLAIN, SEL +, REC +");
  if (!(CU & 4)) { await tab("MOTION"); await until(() => document.querySelectorAll(".molane").length === 4); check((await count(".molane")) === 4, "MOTION: four lanes, a page of the Studio's until a pattern has one"); await shot("studio_motion.png"); }
} else {
  /* ---------------------------------------------------------------- an FM-1 of before: its categories, its pages */
  check(cats.join(" ").startsWith("Live") || /LIVE/i.test(cats[0]), `an older FM-1: its own categories (${cats.join(" ")})`);
  const go = async (c, t, name) => { await page.click(`#cats button:nth-child(${c})`); await settle(1300); if (t) await page.click(`#nav button:nth-child(${t})`); await settle(1500); await quiet(); await shot(name); };
  await go(1, 0, "studio_live.png");
  await go(2, 1, "studio_kick.png");
  check(/Sounds \/ Kick/i.test(await text("#crumb")), `where you are: ${await text("#crumb")}`);
  await ready();
  const pc = await cards();
  if (pc.some((c) => c.t === "MAKE")) for (const c of pc) {   // (MOTEUR 2's P: PRESET, MAKE, and LEVEL's words where the FM-1 has them)
    const bare = c.s.filter(([k, x]) => (k === "bar" || k === "step") && x !== "DICE");
    check(c.s.length === 4 && !bare.length, `KICK › P › ${c.t}: four settings, their values listed (${c.s.map((r) => r.join(" ")).join(" | ")})`);
  }
  const ktab = async (i) => { await page.click(`#nav button[data-i="${i}"]`); await settle(1500); await ready(); };
  await ktab(1); await kickCards(); check((await count(".vr.tiles .tile, .vr.seg .seg")) > 0, "tiles and buttons where the values are few"); await shot("studio_kick_attack.png");
  await ktab(5); check((await count(".vgraph canvas")) === 2, "KICK › EQ: the PRE EQ's and the KICK EQ's curves"); await shot("studio_kick_eq.png");
  await ktab(4); check(!(await page.$eval(".dtype", (e) => e.classList.contains("hidden"))), "KICK › DIST: the D+ TYPE's curve"); await shot("studio_kick_dist.png");
  await ktab(6); check((await count(".fxlist .fxl button")) > 10, "KICK › FX1: the effects listed"); await shot("studio_kick_fx1.png");
  if (drums) { await go(2, 2, "studio_drums.png"); await page.click('#nav button[data-i="1"]'); await settle(1200); await ready(); check((await tabs()).length >= 4 && (await cards()).every((c) => c.s.length), `the drums' cards (${(await cards()).map((c) => c.t).join(", ")})`); }
  await go(3, 1, "studio_seq.png");
  await go(4, 0, "studio_tracks.png");
  await go(5, 0, "studio_mix.png");
  // FX: an effect picked in the list, its pages MAIN MORE MOD (COMP: its bands), the FM-1's own
  await go(6, 0, "studio_fx.png"); await ready();
  const old = await text("#view .fxlist .fxl button[aria-pressed='true']"), want = /^TAPE$/.test(old) ? "PUNCH" : "TAPE";   // (several effects away)
  await page.locator("#view .fxlist .fxl button", { hasText: new RegExp("^" + want + "$") }).first().click();
  check(await until((n) => { const b = document.querySelector("#view .fxlist .fxl button[aria-pressed='true']"); return b && b.textContent.trim() === n; }, want, 12000), `FX: ${want} picked in the list (it was ${old})`);
  await ready(); check((await cards()).length >= 3, `FX: its pages as cards (${(await cards()).map((c) => c.t).join(", ")})`);
  await go(7, 0, "studio_arp.png"); await go(8, 0, "studio_system.png");
  const tabTo = async (c, name, file) => {           // a category (its page button), then a tab (SELECT, LIVE: HOME held)
    const at = () => until((n) => !!(M && M.tabs.includes(n) && [...document.querySelectorAll("#nav button[data-i]")].some((b) => b.textContent === n)), name, 2500);
    await page.click(`#cats button:nth-child(${c})`); await settle(700);
    if (!(await at())) { await page.click(`#cats button:nth-child(${c})`); await settle(700); await at(); }   // (on the other page: the button again)
    const i = (await tabs()).indexOf(name);
    if (i >= 0) await page.click(`#nav button[data-i="${i}"]`);
    check(await until((n) => document.getElementById("crumb").textContent.includes(n), name), `the FM-1 taken to ${name} (${await text("#crumb")})`);
    await settle(900); await quiet(); if (file) await shot(file);
  };
  await tabTo(1, "BSQ", "studio_bseq.png");
  check(await until(() => document.querySelectorAll(".bqgrid .lane").length === 5, null, 9000), "BRK SEQ: its five lanes"); await quiet();
  const on0 = await count(".bqgrid .bs.on");
  await page.click('.bqgrid .bs[data-l="1"][data-s="2"]');
  check(await until((n) => document.querySelectorAll(".bqgrid .bs.on").length !== n, on0), "BRK SEQ: a step clicked, on the FM-1");
  await page.click('.bqgrid .lname[data-l="2"][data-b="0"]');
  check(await until(() => document.querySelector('.bqgrid .lname[data-l="2"]').closest(".brow").classList.contains("fm1")), "BRK SEQ: the FM-1's row framed where clicked");
  check(await until(() => document.querySelector("#kbar .kc .kn2").textContent === "LENGTH"), `the K1-K4 bar: the FM-1's foot (${await text("#kbar .kc .kn2")})`);
  await tabTo(1, "CHAOS", "studio_chaos.png"); check((await count("#chPlain .cs")) === 32, "CHAOS: the loop's 32 steps");
  await tabTo(1, "SPLIT", "studio_split.png");
  await tabTo(4, "DROP", "studio_drop.png"); check((await count(".drcols .card")) === 3, "DROP / BUILD / BUILD BRK side by side");
  await tabTo(3, "STEP", "studio_step.png"); check((await count("#stSteps .ss")) >= 32, "STEP: the steps");
  await tabTo(7, "BLACK", "studio_bkeys.png"); check((await count("#bkGrid button")) > 30, "the black keys: the grid by family");
  if (!(CU & 4)) { await tabTo(7, "MOTION", "studio_motion.png"); check((await count(".molane")) === 4, "MOTION: four lanes"); }
}

/* ------------------------------------------------------------------ PLAY, then the Studio X, on any FM-1 */
await page.click("#cats button:nth-child(1)"); await settle(900); await quiet();
await page.click("#play");
check(await until(() => /stop/i.test(document.getElementById("play").textContent)), "PLAY: it plays (the header's PLAY says STOP)");
await page.click("#cats button:nth-child(3)"); await settle(1800);
await shot("studio_seq_playing.png");
await page.click("#play"); await until(() => /play/i.test(document.getElementById("play").textContent)); await quiet();
await page.click("#xGear"); await settle(150);
check(await page.isVisible("#xGm"), "the side's gear opens its menu");
await page.click('#xLay button[data-l="x"]');
await until(() => view.id === "x" && document.querySelectorAll("#xG .xl").length > 5); await ready();
check(await page.evaluate(() => document.body.classList.contains("studiox") && localStorage.getItem("lb.layout") === "x"), "STUDIO X picked, kept");
check(!(await page.isVisible("#cats")) && !(await page.isVisible("#kbar")), "STUDIO X: no categories, no K1-K4 bar");
const rows = await page.$$eval("#xG .xl", (r) => r.map((e) => e.querySelector("b").textContent));
check(rows.join(" ") === "BREAK B.KICK B.SNARE B.HAT B.LOOP B.FX KICK" + (drums ? " SNARE HAT CLAP" : ""), `STUDIO X: the grid's rows (${rows.join(" ")})`);
check((await count('#xG .xc[data-k="drum"][data-r="0"]')) === 32, "STUDIO X: a window of 32 steps");
const pn = await page.$$eval("#xPads .xpad small", (b) => b.map((x) => x.textContent));
check(pn.length === 12 && pn.slice(0, 11).every((t) => t.length), `STUDIO X: the black keys' functions (${pn.join(" ")})`);
check((await page.$$eval(".xfoot .xcard", (c) => c.filter((e) => e.offsetParent).length)) === (drums ? 3 : 2), "STUDIO X: KICK, DRUMS, MIX");
const lane = drums ? 1 : 0, ks0 = await count(`#xG .xc[data-k="drum"][data-r="${lane}"].on`);
await page.click(`#xG .xc[data-k="drum"][data-r="${lane}"][data-i="6"]`);
check(await until(([l, n]) => document.querySelectorAll(`#xG .xc[data-k="drum"][data-r="${l}"].on`).length !== n, [lane, ks0]), "STUDIO X: a step clicked");
check(new RegExp(drums ? "SNARE" : "KICK").test(await text("#xIn")), "STUDIO X: the step's settings");
const xk = page.locator(".xkc .xg .xk:not(.xoff)").first(), xv = () => xk.locator(".xv").textContent();
const xv0 = await xv();
await xk.focus();
for (let i = 0; i < 4; i++) await page.keyboard.press("ArrowUp");
await until((x) => document.querySelector(".xkc .xg .xk:not(.xoff) .xv").textContent !== x, xv0); await quiet();
const xv1 = await xv();
check(xv1 !== xv0, `STUDIO X: a round knob turned on the FM-1 (${xv0} -> ${xv1})`);
const xb = await xk.locator("svg").boundingBox();
await page.mouse.move(xb.x + xb.width / 2, xb.y + xb.height / 2);
await page.mouse.down();
await page.mouse.move(xb.x + xb.width / 2, xb.y - 40, { steps: 6 });
await page.mouse.up();
check(await until((x) => document.querySelector(".xkc .xg .xk:not(.xoff) .xv").textContent !== x, xv1), "STUDIO X: a knob dragged up"); await quiet();
await shot("studiox.png");
const win = async (name, sel, what, n = 1) => {       // a window: opened, every one of its groups answered by the FM-1
  await page.click(`.xview [data-xwin="${name}"]`);
  await until((w) => XWINS[w] && XWINS[w].panels.every((p) => p.ks || (p.x && p.x.el.classList.contains("xnone"))), name); await quiet();
  const none = await page.$$eval(".xwin .xg.xnone", (g) => g.map((e) => (e.querySelector("b") || { textContent: "?" }).textContent));
  check((await page.isVisible(".xwin")) && !none.length, `STUDIO X: the ${name} window${none.length ? ": not on this FM-1: " + none.join(", ") : ""}`);
  if (sel) check((await count(sel)) >= n, `STUDIO X: ${what}`);
  await shot(`studiox_${name.toLowerCase().replace(/ /g, "")}.png`);
  await page.click(".xwin .xwx");
};
await win("KICK", ".xwin .xtabs button", "the kick's sections as tabs", 7);
await win("PRE EQ", ".xwin .xeq canvas", "the PRE EQ's curve");
await win("KICK EQ", ".xwin .xeq canvas", "the KICK EQ's curve");
await win("DISTO", ".xwin .xdt canvas", "the TYPE's curve");
await win("SUB"); await win("SCULPT");
await win("CHAOS", ".xwin .xg", "CHAOS: its parts, each its own knobs", 3);
if (drums) { await win("SNARE", NOW ? ".xwin .xg" : ".xwin .xtabs button", "the snare's sections", NOW ? 3 : 8); await win("HAT"); await win("CLAP"); }
await win("FX", ".xwin .xfx", "the chain's four slots", 4);
for (const w of ["BUILD", "SPLIT", "BRK MIX", "ARP", "BREAK", "DUCK", "CROSS", "FILTER", "MASTER"]) await win(w);
await page.click('.xkc [data-a="kc"]');
check(await until(() => /COPIED/.test(document.getElementById("deckTxt").textContent)), "STUDIO X: COPY the kick (the FM-1 says COPIED)");
await page.click("#xGear");
await page.click('#xLay button[data-l=""]');
await until(() => !document.body.classList.contains("studiox")); await quiet();
check(await page.isVisible("#cats"), "back to STUDIO");
check(!errors.length, `nothing on the browser's console (${errors.slice(0, 3).join(" / ")})`);
await FM.close();

/* ------------------------------------------------------------------ an FM-1 whose names are markup */
const un = (p) => { const u = []; for (let i = 0; i < p.length; i += 8) for (let j = 1; j < 8 && i + j < p.length; j++) u.push(p[i + j] | ((p[i] >> (j - 1)) & 1) << 7); return Buffer.from(u); };
const re = (b) => { const o = []; for (let i = 0; i < b.length; i += 7) { const g = [...b.subarray(i, i + 7)]; o.push(g.reduce((a, v, j) => a | ((v >> 7) & 1) << j, 0), ...g.map((v) => v & 127)); } return Buffer.from(o); };
let bad = 0;
const HF = await studio({ site, out, name: "studio_sx2", edit(f) {   // every five-letter word of its answers a tag, the longer ones a tag too
  if (f[1] !== 0x7D || f[2] !== 0x43 || f[3] !== 0x48) return f;
  const s = un(f.subarray(6, f.length - 1)).toString("latin1"), t = s.replace(/[A-Z]{5,}/g, (w) => { bad++; return ("<u z>" + w.slice(5)); });
  return t === s ? f : Buffer.concat([f.subarray(0, 6), re(Buffer.from(t, "latin1")), Buffer.from([0xF7])]);
} });
await HF.page.click("#connect"); await HF.settle(3500);
let seen = 0, tagged = 0;
for (let c = 1; c <= 8; c++) {
  await HF.page.click(`#cats button:nth-child(${c})`).catch(() => {}); await HF.settle(900);
  const n = await HF.page.$$eval("#nav button", (b) => b.length);
  for (let i = 1; i <= Math.min(n, 5); i++) { await HF.page.click(`#nav button:nth-child(${i})`, { timeout: 1500 }).catch(() => {}); await HF.settle(500); seen++; tagged += await HF.page.$$eval("u[z]", (u) => u.length); }
}
check(bad > 200 && seen > 15 && !tagged, `names that are markup: shown as text (${bad} names of the FM-1's made tags, ${seen} pages, ${tagged} of them became a tag)`);
check(!HF.errors.length, `and nothing breaks (${HF.errors.slice(0, 2).join(" / ")})`);
await HF.page.screenshot({ path: join(out, "studio_markup.png") });
await HF.close();
console.log(fails ? `studio_page: ${fails} failed` : "studio_page: all passed");
process.exit(fails ? 1 : 0);
