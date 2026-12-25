// SPDX-License-Identifier: MPL-2.0
// The site's "What moved" page (app/site/moved.html) in Chromium, at a computer's and at a phone's width: every page and every knob 0.9.137 had
// (tests/moved_old.txt) typed as a player would, the page's name, the knob's, the two together, finds a line; a word that isn't one says so; a
// link can ask (?q=SHRED); every place a line names is on the control map (app/site/controlmap.html, itself held to the simulator by
// tests/map_page.sh); no console error, nothing wider than the screen.   node tests/moved_page.mjs SITE
import { createServer } from "node:http";
import { readFileSync, existsSync, statSync } from "node:fs";
import { join, extname } from "node:path";
import { createRequire } from "node:module";
import { places } from "./sim_model.mjs";
const { chromium } = createRequire(import.meta.url)("playwright");
const SITE = process.argv[2];
let bad = 0;
const fall = (t) => { console.log("FAIL " + t); bad++; };
const TYPES = { ".html": "text/html", ".js": "text/javascript", ".png": "image/png", ".css": "text/css", ".webmanifest": "application/manifest+json" };
const srv = createServer((q, r) => {
  let p = join(SITE, decodeURIComponent(q.url.split("?")[0]));
  if (existsSync(p) && statSync(p).isDirectory()) p = join(p, "index.html");
  if (!existsSync(p)) { r.writeHead(404); r.end(); return; }
  r.writeHead(200, { "content-type": TYPES[extname(p)] || "application/octet-stream" }); r.end(readFileSync(p));
}).listen(0);
const base = `http://localhost:${srv.address().port}/moved/`;
const old = [];                                      // [group, [the page's names], [its knobs]]
{ let g = "";
  for (const l of readFileSync("tests/moved_old.txt", "utf8").split("\n")) {
    if (!l || l.startsWith("#")) continue;
    if (l.startsWith("[")) { g = l.slice(1, -1); continue; }
    const i = l.indexOf(": ") < 0 ? l.length - 1 : l.indexOf(": ");
    old.push([g, l.slice(0, i).split(" = "), l.slice(i + 2).split(", ").filter(Boolean)]);
  } }
const b = await chromium.launch();
for (const [w, h] of [[1280, 900], [390, 844]]) {
  const p = await b.newPage({ viewport: { width: w, height: h } });
  await p.route((u) => u.hostname !== "localhost", (r) => r.abort());       // (the fonts: not here)
  p.on("console", (m) => { if (m.type() === "error" && !/ERR_FAILED/.test(m.text())) fall(`${w}: console: ${m.text()}`); });
  p.on("pageerror", (e) => fall(`${w}: ${e.message}`));
  await p.goto(base);
  const type = (words) => p.evaluate((words) => { const q = document.getElementById("q"); return words.map((v) => { q.value = v; q.dispatchEvent(new Event("input")); const n = [...document.querySelectorAll(".mv tbody tr:not(.gr)")].filter((r) => !r.hidden && !r.parentNode.hidden && !r.closest("table").hidden).length; return [v, n, document.getElementById("said").textContent, !document.getElementById("none").hidden, document.documentElement.scrollWidth]; }); }, words);
  const all = await type([""]);
  if (all[0][1] < 90 || all[0][3]) fall(`${w}: nothing typed: ${all[0]}`);
  if (all[0][4] > w) fall(`${w}: ${all[0][4]} px wide`);
  const words = [];
  for (const [g, tabs, knobs] of old) for (const t of tabs) { words.push(t); for (const k of knobs) { if (!words.includes(k)) words.push(k); if (k !== t) words.push(t + " " + k); } if (w === 390) break; }
  for (const x of words.slice(0, 40)) words.push(x.toLowerCase());
  let n = 0;
  for (const [v, k, said, none, wide] of await type(words)) { n++; if (!k || none) fall(`${w}: "${v}" finds nothing`); else if (!said.startsWith(k + " line")) fall(`${w}: "${v}": ${k} lines, it says ${said}`); if (wide > w) fall(`${w}: "${v}": ${wide} px wide`); }
  const no = (await type(["ZZTOP"]))[0]; if (no[1] || !no[3]) fall(`${w}: a word that isn't one: ${no}`);
  await p.goto(base + "?q=shred"); const q = await p.evaluate(() => [document.getElementById("q").value, document.getElementById("said").textContent, document.getElementById("first").hidden]);
  if (q[0] !== "shred" || !/^\d+ line/.test(q[1]) || !q[2]) fall(`${w}: a link that asks: ${q}`);
  if (w === 390) { const c = await p.evaluate(() => { const d = document.querySelector("#t1 tbody:not([hidden]) tr:not(.gr):not([hidden]) td"); return [getComputedStyle(d).display, getComputedStyle(d, "::before").content]; }); if (c[0] !== "block" || !/It was/.test(c[1])) fall(`390: a line isn't a block with its words: ${c}`); }
  else {
    const at = await p.evaluate(() => [...document.querySelectorAll(".mv .at, .first .at, main p .at")].map((e) => e.textContent.trim())), map = [...places().keys()];
    for (const a of new Set(at)) if (!/^(SEL|REC|OCT|SAVE)/.test(a) && !map.some((m) => m === a || m.startsWith(a + " › "))) fall(`"${a}" isn't on the control map`);
    const links = await p.evaluate(() => [...document.querySelectorAll("main a")].map((a) => a.getAttribute("href")));
    for (const l of links) if (!/^(#|\.\.\/(manual|start|backup|editor|moved|import|breaks)\/(#[\w-]+)?$)/.test(l)) fall(`a link elsewhere: ${l}`);
    console.log(`moved_page: ${old.length} old pages, ${n} words typed, ${new Set(at).size} places on the control map`);
  }
  await p.close();
}
await b.close(); srv.close();
console.log(bad ? `moved_page: ${bad} FAILED` : "moved_page: ok");
process.exit(bad ? 1 : 0);
