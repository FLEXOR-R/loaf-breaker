// SPDX-License-Identifier: MPL-2.0
// The host simulator asked, page after page, what its screen says: its button, its tabs, the part under them, its four cards (the Studio's own
// question, ED_X 9, ui/studio.c), for tests/map_page.mjs and whoever writes about the pages. No browser.
//   const fm1 = await simulator({ host, before, env });  await fm1.run("tap HOME\nwait 200\n");  const m = await fm1.page();  fm1.close()
//   m: { btn, tabs, on, tab, part, cards: [[name, value] x 4], page, playing }   btn: HOME EDIT SEQ ENV FX LFO ARP GLO
// places(): the control map's list (app/site/controlmap.html PAGES) as addresses, "EDIT › KICK › PRESET › SOUND" -> its entry
import { spawn, execFileSync } from "node:child_process";
import { existsSync, mkdirSync, mkdtempSync, readFileSync, rmSync, createWriteStream } from "node:fs";
import { join } from "node:path";
import { tmpdir } from "node:os";

export const pack7 = (b) => { const o = []; for (let i = 0; i < b.length; i += 7) { const g = b.slice(i, i + 7); o.push(g.reduce((m, v, j) => m | ((v >> 7) & 1) << j, 0), ...g.map((v) => v & 127)); } return o; };
export const unpack7 = (p) => { const u = []; for (let i = 0; i < p.length; i += 8) for (let j = 1; j < 8; j++) if (i + j < p.length) u.push(p[i + j] | ((p[i] >> (j - 1)) & 1) << 7); return u; };
const text = (d, a, n) => { let s = ""; for (let i = a; i < a + n && d[i] >= 32 && d[i] < 127; i++) s += String.fromCharCode(d[i]); return s; };

export async function simulator({ host = process.env.SIM_HOST || "app/build/host/loaf-breaker_host", before = "wait 4200\n", env = {} } = {}) {
  const dir = mkdtempSync(join(process.env.SIM_TMP || tmpdir(), "lbsim-")), fifo = join(dir, "in");
  mkdirSync(join(dir, "out"));
  execFileSync("mkfifo", [fifo]);
  const p = spawn("stdbuf", ["-oL", host, fifo, join(dir, "out")], { stdio: ["ignore", "pipe", "ignore"], env: { ...process.env, ...env } });
  let said = "", dead = false, n = 0;
  p.stdout.on("data", (d) => { said += d; });
  p.on("exit", () => { dead = true; });
  const sim = createWriteStream(fifo), log = (i) => join(dir, `l${i}`);
  sim.write(`${before}sysex_log ${log(0)}\n`);
  async function run(lines) {                        // the lines played; what the FM-1 sent meanwhile, a frame an entry
    const i = n++;
    sim.write(`${lines}${lines.endsWith("\n") || !lines ? "" : "\n"}sysex_log off\nsysex_log ${log(i + 1)}\n`);
    while (!existsSync(log(i + 1))) { if (dead) throw new Error("the simulator stopped: " + said.slice(-300)); await new Promise((r) => setTimeout(r, 4)); }
    const b = readFileSync(log(i)), f = [];
    rmSync(log(i));
    for (let k = 0, s = -1; k < b.length; k++) { if (b[k] === 0xF0) s = k; else if (b[k] === 0xF7 && s >= 0) { f.push([...b.subarray(s, k + 1)]); s = -1; } }
    return f;
  }
  async function ask(cmd, bytes) {                   // a question of the Studio's, its answer's bytes
    const hex = [0xF0, 0x7D, 0x43, 0x48, cmd, ...pack7(bytes), 0xF7].map((v) => v.toString(16).padStart(2, "0")).join("");
    for (let t = 0; t < 4; t++) {
      const a = (await run(`sysex ${hex}\nwait 40\n`)).filter((x) => x[1] === 0x7D && x[2] === 0x43 && x[3] === 0x48).pop();
      if (a) return unpack7(a.slice(6, -1));
    }
    throw new Error("the FM-1 doesn't answer");
  }
  async function page() {
    const d = await ask(13, [9, 0]), tabs = [], cards = [];
    for (let i = 0; i < d[35]; i++) tabs.push(text(d, 37 + 10 * i, 10));
    for (let i = 0; i < 4; i++) cards.push([text(d, 197 + 31 * i, 12), text(d, 209 + 31 * i, 16)]);
    return { page: d[1], btn: text(d, 3, 8), part: text(d, 19, 16), tabs, on: d[36], tab: tabs[d[36]] || "", cards, words: d.slice(197 + 124 + 1 + 32 + 2 + 11 + 2) };
  }
  return { run, ask, page, said: () => said, close() { try { sim.end(); } catch (e) { /* gone */ } p.kill(); rmSync(dir, { recursive: true, force: true }); } };
}

export function mapPages(file = "app/site/controlmap.html") {     // PAGES, the page's own list, read as the browser does
  const s = readFileSync(file, "utf8"), i = s.indexOf("const PAGES = [") + "const PAGES = ".length;
  let j = i, d = 0, q = "";
  for (; j < s.length; j++) {
    const c = s[j];
    if (q) { if (c === "\\") j++; else if (c === q) q = ""; } else if (c === '"' || c === "'") q = c;
    else if (c === "[") d++; else if (c === "]" && !--d) break;
  }
  return new Function("return " + s.slice(i, j + 1))();
}
export const address = (p, s) => [p.btn, s.g === "KICK" ? "KICK" : "", s.tab, s.n].filter(Boolean).join(" › ");
export const places = (file) => new Map(mapPages(file).flatMap((p) => p.subs.map((s) => [address(p, s), { p, s }])));
