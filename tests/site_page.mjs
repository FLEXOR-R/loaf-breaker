// SPDX-License-Identifier: MPL-2.0
// LOAF BREAKER (25 Dec 2026): a whole built site, page by page, as a visitor sees it: on a computer (1280 px) and on a phone (390 px), no error in the
// console, nothing wider than the screen, every picture there, and every link that stays on the site followed: the page is there, and so is the place on
// it (#...); the site's own addresses written whole too, on it and in the README, the manual and the release note. The addresses that leave the site
// are not asked (AWAY=1 lists them).
//   node tests/site_page.mjs SITE [PAGE ..]      SITE: the folder tools/site_style.py ends with; PAGE: install/ ..; all of them without
import { createServer } from "node:http"
import { existsSync, readFileSync, readdirSync, statSync } from "node:fs"
import { extname, join, relative } from "node:path"
import { createRequire } from "node:module"
const { chromium } = createRequire(import.meta.url)("playwright")

const SITE = process.argv[2], only = process.argv.slice(3)
const TYPE = { ".html": "text/html", ".js": "text/javascript", ".mjs": "text/javascript", ".css": "text/css", ".json": "application/json", ".webmanifest": "application/manifest+json",
  ".png": "image/png", ".jpg": "image/jpeg", ".svg": "image/svg+xml", ".wasm": "application/wasm", ".woff2": "font/woff2" }
const all = (d) => readdirSync(d, { withFileTypes: true }).flatMap((e) => e.isDirectory() ? all(join(d, e.name)) : e.name === "index.html" ? [relative(SITE, d)] : [])
const pages = all(SITE).map((p) => p ? p + "/" : "").filter((p) => !only.length || only.includes(p)).sort()
const file = (path) => { let f = join(SITE, decodeURIComponent(path)); if (existsSync(f) && statSync(f).isDirectory()) f = join(f, "index.html"); return existsSync(f) ? f : null }
const srv = createServer((q, r) => {
  const path = q.url.split("?")[0], f = path === "/favicon.ico" ? "" : file(path)
  if (!f) { r.writeHead(f === "" ? 204 : 404); r.end(); return }
  r.writeHead(200, { "content-type": TYPE[extname(f)] || "application/octet-stream" }); r.end(readFileSync(f))
}).listen(0)
const HERE = `http://localhost:${srv.address().port}/`
const browser = await chromium.launch()
const ids = new Map(), links = [], away = new Set()
let bad = 0
const say = (page, what) => { bad++; console.log(`  FAIL ${page || "(front)"} ${what}`) }

for (const p of pages)
  for (const [w, h] of [[1280, 900], [390, 844]]) {
    const pg = await browser.newPage({ viewport: { width: w, height: h } }), errs = new Set()
    await pg.route((u) => /^https?:$/.test(u.protocol) && u.hostname !== "localhost", (r) => r.abort())
    pg.on("console", (m) => { if (m.type() === "error" && !/ERR_FAILED/.test(m.text())) errs.add(m.text() + (m.location().url ? " " + m.location().url.replace(HERE, "") : "")) })
    pg.on("pageerror", (e) => errs.add(e.message))
    await pg.goto(HERE + p)
    const o = await pg.evaluate(async () => {
      for (const i of document.querySelectorAll('img[loading="lazy"]')) i.loading = "eager"
      const seen = Promise.all([...document.images].map((i) => i.complete || new Promise((r) => { i.onload = i.onerror = r })))
      await Promise.race([seen, new Promise((r) => setTimeout(r, 5000))])
      await new Promise((r) => setTimeout(r, 300))
      const e = document.documentElement
      return { wide: e.scrollWidth - innerWidth, lost: [...document.images].filter((i) => i.getAttribute("src") && !i.naturalWidth && i.getClientRects().length).map((i) => i.getAttribute("src")),
        ids: [...document.querySelectorAll("[id],a[name]")].map((x) => x.id || x.name), links: [...document.querySelectorAll("a[href]")].map((a) => [a.href, a.textContent.trim().slice(0, 40)]) }
    })
    if (o.wide > 1) say(p, `at ${w}: ${o.wide} px wider than the screen`)
    for (const i of o.lost) say(p, `at ${w}: no picture ${i}`)
    for (const e of errs) say(p, `at ${w}: ${e.slice(0, 200)}`)
    ids.set(p, new Set([...(ids.get(p) || []), ...o.ids]))
    for (const [href, text] of o.links) links.push([p, href, text])
    await pg.close()
  }
await browser.close()
srv.close()

const BY_THE_PAGE = { "breaks/": /^custom(-|$)/ }     // (a mode, not a place: the page's own script reads it)
const LIVE = "https://flexor-r.github.io/loaf-breaker/", told = new Set()
if (!only.length)
  for (const f of ["README.md", "docs/NEXT.md", "app/docs/MANUAL.md"])
    for (const u of readFileSync(new URL("../" + f, import.meta.url), "utf8").match(/https:\/\/flexor-r\.github\.io\/loaf-breaker\/[^\s)"'<>]*/g) || []) links.push([f, u, u])
for (const [p, was, text] of links) {
  const href = was.replace(LIVE, HERE)
  if (!href.startsWith(HERE)) { if (/^https?:/.test(href)) away.add(href); continue }
  const u = new URL(href), path = u.pathname.slice(1), f = file(path), key = `${p} ${href}`
  if (told.has(key)) continue
  told.add(key)
  if (!f) say(p, `"${text}" goes to ${path || "/"}, which isn't there`)
  else if (u.hash.length > 1 && f.endsWith("index.html")) {
    const to = path && !path.endsWith("/") ? path.replace(/index\.html$/, "") + (path.endsWith("index.html") ? "" : "/") : path
    if (ids.has(to) && !ids.get(to).has(decodeURIComponent(u.hash.slice(1))) && !BY_THE_PAGE[to]?.test(u.hash.slice(1))) say(p, `"${text}" goes to ${path}${u.hash}, no such place on it`)
  }
}
console.log(`site_page: ${pages.length} pages at 1280 and 390 px, ${told.size} links on the site followed, ${away.size} that leave it: ${bad ? bad + " wrong" : "ok"}`)
if (process.env.AWAY) console.log([...away].sort().join("\n"))
process.exit(bad ? 1 : 0)
