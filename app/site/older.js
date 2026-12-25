/* LOAF BREAKER (25 Dec 2026): an older LOAF BREAKER, its .fwsc chosen by the player (older.html). tools/site_style.py `older` puts this in
   the installer's module, before the Install button's handler: the site's own run(), under that package's identity. Only LOAF BREAKER's
   packages (the identity without its version's six digits, as the atelier's), checked as the site's own is. */
let old = null;
const oldFamily = (p) => String(p || "").replace(/\d{6}$/, "");
const oldSay = (txt) => { $("oldstate").textContent = txt; };
$("oldfile").addEventListener("change", async (e) => {
  old = null;
  $("oldgo").disabled = true;
  const f = e.target.files && e.target.files[0];
  if (!f) { oldSay(""); return; }
  try {
    const raw = new Uint8Array(await f.arrayBuffer()), product = productOf(raw);
    if (oldFamily(product) !== oldFamily(meta.product)) { oldSay(`${f.name} is not a LOAF BREAKER. Choose a loaf-breaker-….fwsc file.`); return; }
    const image = logicalImage(raw);
    try { checkUfw(image); } catch (_) { oldSay(`${f.name} is damaged. Download it again.`); return; }
    old = { image, product };
    $("oldgo").disabled = writing;
    oldSay(`${f.name} is a LOAF BREAKER, and whole. Press the button to install it.`);
  } catch (err) { oldSay(`${f.name}: ${err && err.message || err}`); }
});
$("oldgo").addEventListener("click", async () => {
  if (!old || writing) return;
  $("bar").scrollIntoView({ block: "center" });   /* (its progress is said up there) */
  $("oldgo").disabled = true;
  await run(old.image, old.product, false);
  $("oldgo").disabled = !old;
});
