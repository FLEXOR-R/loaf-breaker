// SPDX-License-Identifier: MPL-2.0
// The site's Backup page asks before a restore where the breaks' numbers of the file aren't those of the FM-1 plugged in, and only there
// (app/site/backup.js): the page in Chromium, its FM-1 the host simulator for what the app answers (its breaks, what it leaves out), a few
// lines here for the update's own frames (who are you, a restore). The files: a backup the simulator makes, and the same with another
// LOAF BREAKER's first own break. STUDIO_HOST: another simulator (a CUSTOM's, 0.9.138's: the same checks, the words that hold for it).
//   node tests/backup_page.mjs SITE OUT
import { readFileSync, writeFileSync, existsSync, rmSync } from "node:fs";
import { join } from "node:path";
import zlib from "node:zlib";
import { studio } from "./studio_sim.mjs";

const [site, out] = process.argv.slice(2);
let fails = 0;
const check = (ok, msg) => { console.log(`${ok ? "  ok  " : "  FAIL"} ${msg}`); if (!ok) fails++; };

/* the update's frames: the stream of 7-bit bytes (base/web/backup, pack7), an identity, a report of the FM-1's */
const pack = (d) => { const o = []; let a = 0, n = 0; for (const b of d) { a |= b << n; n += 8; while (n >= 7) { o.push(a & 127); a >>>= 7; n -= 7; } } if (n) o.push(a & 127); return Buffer.from([0xF0, ...o, 0xF7]).toString("hex"); };
const unpack = (h) => { const o = []; let a = 0, n = 0; for (const b of Buffer.from(h, "hex").subarray(1, -1)) { a |= b << n; n += 7; while (n >= 8) { o.push(a & 255); a >>>= 8; n -= 8; } } return o; };
const identity = (t) => pack([0, 0x59, 0x11, 28, 0, 0, ...Array.from({ length: 28 }, (_, i) => t.charCodeAt(i) || 0)]);
const report = (addr) => { const b = [0, addr & 255, addr >>> 8 & 255, addr >>> 16 & 255, addr >>> 24, 0, 0, 0]; return pack([0, 0x59, 0x30, 8, 0, 0, ...b, ~b.reduce((x, y) => x + y, 0) & 255]); };
let restores = 0;
const device = (hex) => {
  if (hex === "f00032450000004" + "07ff7") return [identity("FM-1_262")];              /* (HS_QUERY: NAME_ and three digits) */
  if (hex === "f0003245080000400" + "07e01f7") return [identity("FM-1_2623000938")];
  if (hex.startsWith("f07d")) return null;                                               /* the app's: the simulator's */
  const u = unpack(hex);
  if (u[1] === 0x59 && u[2] === 0x41) { restores++; return [report(0xC0000000)]; }       /* a restore asked: taken, done */
  return [];
};

const own = join(out, "own.bak"), other = join(out, "other.bak");
rmSync(own, { force: true });
const s = await studio({ site, out, name: "backup_sx", path: "backup", before: "wait 4200\nbackup out:own.bak\nwait 300\n", device });
const { page } = s;
const text = (id) => page.$eval("#" + id, (e) => e.hidden ? "" : e.innerText);
const until = (f, a, ms = 15000) => page.waitForFunction(f, a, { timeout: ms, polling: 60 }).then(() => true, () => false);
for (let i = 0; i < 100 && !existsSync(own); i++) await s.settle(100);

/* what the page reads in the file and on the FM-1 */
const buf = readFileSync(own), n = buf.readUInt16LE(6);
let at = 16, klab = 0, len = 0;
for (let k = 0; k < n; k++) { const l = buf.readUInt16LE(at + 2); if (buf.readUInt16LE(at) === 21) { klab = at + 8; len = l; } at += 8 + (l === 0xFFFF ? 0 : l); }
const read = await page.evaluate((h) => lbFile(Uint8Array.from(h.match(/../g).map((x) => parseInt(x, 16)))), buf.toString("hex"));
const custom = read && read.base > 5;
check(read && buf[klab + 3619] === 0xD5 && read.base === buf[klab + 3620], `the file's own breaks begin at ${read && read.base}${read && read.six ? ", a sixth built in after them" : ""}`);

const choose = async (f) => { await page.setInputFiles("#file", f); await until(() => !document.getElementById("restore").disabled); await page.click("#restore"); await page.click("#askYes"); };
const done = () => until(() => /Done\.|Not restored/.test(document.getElementById("status").textContent + document.getElementById("alert").textContent));

await choose(own);
check(await done() && restores === 1 && /Done\./.test(await text("status")), "the FM-1's own backup: restored, nothing asked");

/* the same file, as another LOAF BREAKER's: seven breaks built in, or five */
const b = Buffer.from(buf);
b[klab + 3620] = custom ? 5 : 7;
b.writeUInt32LE(zlib.crc32(b.subarray(klab, klab + len)), klab - 4);
b.writeUInt32LE(zlib.crc32(b.subarray(0, b.length - 4)), b.length - 4);
writeFileSync(other, b);
await choose(other);
check(await until(() => !document.getElementById("lbask").hidden), "another LOAF BREAKER's backup: a question before anything is sent");
const words = await text("lbask");
check(restores === 1 && /other breaks built in/.test(words) && /snare, hat or clap/.test(words) === custom, `it says why: ${words.slice(0, 130).replace(/\n/g, " ")}...`);
await page.screenshot({ path: join(out, "backup_ask.png"), fullPage: true });
await page.click("#lbaskNo");
check(await done() && restores === 1 && /Nothing changed/.test(await text("status")) && await text("lbask") === "", "Cancel: nothing sent");
await choose(other);
await until(() => !document.getElementById("lbask").hidden);
await page.click("#lbaskYes");
check(await done() && restores === 2 && /Done\./.test(await text("status")), "Restore it here: restored");

/* a newer version's on an older one, and the other way round */
const say = (f, fm) => page.evaluate(([x, y]) => lbWords(x, y), [f, fm]);
check(/newer LOAF BREAKER/.test(await say({ base: 5, six: true }, { base: 5, built: 5, drums: true })), "a newer version's backup on 0.9.138: said");
check(await say({ base: 5, six: false }, { base: 5, built: 6, drums: true }) === "" && await say(null, { base: 5, built: 6, drums: true }) === "" && await say({ base: 5, six: true }, null) === "",
      "an older version's on this one, a file or an FM-1 that doesn't say: nothing asked");
check(!s.errors.length, `nothing on the browser's console (${s.errors.slice(0, 2).join(" / ")})`);
await s.close();
rmSync(own, { force: true }); rmSync(other, { force: true });
console.log(fails ? `backup_page: ${fails} failed` : "backup_page: all passed");
process.exit(fails ? 1 : 0);
