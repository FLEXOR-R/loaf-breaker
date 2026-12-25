// SPDX-License-Identifier: MPL-2.0
// The Studio (app/site/editor.html), or another page (path), in Chromium, its Web MIDI wired to the host simulator run as an FM-1 over USB,
// for the tests that open it (studio_page.mjs, backup_page.mjs). The simulator's scenario is read from this script's pipe: "sysex HEX" in, "wait" the time gone by, and the frames it
// sent meanwhile from a "sysex_log" file a cycle, closed and so whole when the next one opens.
//   const s = await studio({ site, out, host, name, before });   before: scenario lines run first (a save loaded, say)
//   device(hex): an array of frames answers what the page sent in the simulator's place (the update's own frames, which no app sees)
//   s.page (Playwright's), s.settle(ms), s.expect(what, value) (a probe of the FM-1's), s.sim(lines) (scenario lines), s.errors, s.close()
import { spawn, execFileSync } from "node:child_process";
import { createServer } from "node:http";
import { readFileSync, existsSync, statSync, mkdirSync, createWriteStream, rmSync } from "node:fs";
import { join, extname, resolve } from "node:path";
import { createRequire } from "node:module";
const require = createRequire(import.meta.url);
const { chromium } = require("playwright");

export async function studio({ site, out, host, name = "studio_sx", before = "wait 4200\n", size = { width: 1440, height: 900 }, edit = null, env = {}, path = "editor", device = null }) {
  const logs = resolve(out, name);
  rmSync(logs, { recursive: true, force: true });    // (the cycles' files of a run before)
  mkdirSync(logs, { recursive: true });
  const fifo = join(logs, "scenario.fifo");          // (a named pipe: Node's own stdin pipe is a socket, no file to open)
  if (!existsSync(fifo)) execFileSync("mkfifo", [fifo]);
  const proc = spawn("stdbuf", ["-oL", host || process.env.STUDIO_HOST || "app/build/host/loaf-breaker_host", fifo, out], { stdio: ["ignore", "pipe", "inherit"], env: { ...process.env, ...env } });
  let dead = false;
  proc.on("exit", () => { dead = true; });
  const toSim = createWriteStream(fifo);
  let said = "", cyc = 0, toHost = [];               // toHost: what the page sent, for the next cycle
  proc.stdout.on("data", (d) => { said += d; });
  const logOf = (n) => join(logs, `c${n}.bin`);
  toSim.write(`${before}sysex_log ${logOf(0)}\n`);
  const frames = (b) => { const f = []; let s = -1; for (let i = 0; i < b.length; i++) { if (b[i] === 0xF0) s = i; else if (b[i] === 0xF7 && s >= 0) { f.push(b.subarray(s, i + 1)); s = -1; } } return f; };
  let last = Date.now();
  async function cycle(extra = "") {                 // the page's bytes in, as much of the FM-1's time as went by here, what it sent back
    const send = toHost; toHost = [];
    const n = cyc++, t0 = Date.now(), ms = Math.min(120, Math.max(20, t0 - last));   // (a button held 550 ms on the page is held 550 ms there)
    last = t0;
    toSim.write(send.map((h) => "sysex " + h + "\n").join("") + extra + `wait ${ms}\nsysex_log off\nsysex_log ${logOf(n + 1)}\n`);
    while (!existsSync(logOf(n + 1))) { if (dead) throw new Error("the simulator stopped"); await new Promise((r) => setTimeout(r, 3)); }
    if (Date.now() - t0 < 25) await new Promise((r) => setTimeout(r, 25 - (Date.now() - t0)));   // (18 Dec 2026: the FM-1's time
    // about the page's: a button tapped (70 ms) not seen held 0.7 s, SEQ's clear)
    const b = readFileSync(logOf(n));
    if (n > 1) rmSync(logOf(n - 1), { force: true });
    return frames(b);
  }
  const types = { ".html": "text/html", ".js": "text/javascript", ".png": "image/png", ".webmanifest": "application/manifest+json" };
  const srv = createServer((q, r) => {
    let p = join(site, decodeURIComponent(q.url.split("?")[0]));
    if (existsSync(p) && statSync(p).isDirectory()) p = join(p, "index.html");
    if (!existsSync(p)) { r.writeHead(p.endsWith("favicon.ico") ? 204 : 404); r.end(); return; }   // (a bare page's icon: the whole site's)
    r.writeHead(200, { "content-type": types[extname(p)] || "application/octet-stream" }); r.end(readFileSync(p));
  }).listen(0);
  const port = srv.address().port;
  const browser = await chromium.launch();
  const page = await browser.newPage({ viewport: size, deviceScaleFactor: 1 });
  const errors = [];
  await page.route((u) => /^https?:$/.test(u.protocol) && u.hostname !== "localhost", (r) => r.abort());   // (the fonts, the visit counter: not from a test)
  page.on("console", (m) => { if ((m.type() === "error" || m.type() === "warning") && !/ERR_FAILED/.test(m.text())) { errors.push(m.text()); console.log("  console: " + m.text()); } });
  page.on("pageerror", (e) => { errors.push(e.message); console.log("  pageerror: " + e.message + " " + String(e.stack).split("\n")[1]); });
  const fromHost = (h) => page.evaluate((x) => window.__fromHost(x), h).catch(() => {});
  await page.exposeFunction("__toHost", (hex) => { const a = device && device(hex); if (a) a.forEach(fromHost); else toHost.push(hex); });
  await page.addInitScript(() => {                   // Web MIDI: one FM-1, its bytes to and from the simulator
    const input = { id: "i", name: "LOAF BREAKER", state: "connected", onmidimessage: null, async open() {} };
    const output = { id: "o", name: "LOAF BREAKER", state: "connected", async open() {},
                     send(d) { window.__toHost(Array.from(d, (b) => b.toString(16).padStart(2, "0")).join("")); } };
    window.__fromHost = (hex) => { const d = Uint8Array.from(hex.match(/../g).map((h) => parseInt(h, 16))); input.onmidimessage?.({ data: d }); };
    navigator.requestMIDIAccess = async () => ({ inputs: new Map([["i", input]]), outputs: new Map([["o", output]]), onstatechange: null });
  });
  let running = true, extra = "", extraDone = null;
  const loop = (async () => {                        // the cable, a cycle after another
    while (running) {
      const x = extra, done = extraDone; extra = ""; extraDone = null;
      const got = await cycle(x);
      if (done) done();
      for (let f of got) {
        if (edit) f = edit(Buffer.from(f));          // (a test's own FM-1: its answers changed on their way)
        await fromHost(Buffer.from(f).toString("hex"));
      }
    }
  })();
  const settle = (ms) => new Promise((r) => setTimeout(r, ms));
  const sim = async (lines) => { const was = said.length; await new Promise((r) => { extra = lines; extraDone = r; }); await settle(50); return said.slice(was); };
  const expect = async (what, v) => (await sim(`expect ${what} ${v}\n`)).includes(`ok ${what}`);   // a probe of the FM-1's, checked in the next cycle
  await page.goto(`http://localhost:${port}/${path}/`);
  await settle(300);
  return { page, port, settle, sim, expect, errors, async close() {
    running = false;
    await loop.catch(() => {});
    toSim.end();
    await browser.close();
    srv.close();
    proc.kill();
    rmSync(logs, { recursive: true, force: true });
  } };
}
