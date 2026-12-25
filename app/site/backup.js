"use strict";
/* LOAF BREAKER (25 Dec 2026): asked before a restore, only when something would play otherwise here (tools/site_style.py `backup` calls lbAsk
   once the FM-1 is found, nothing sent yet). Breaks are saved by number, and the player's own begin after the ones built in: a CUSTOM's file on
   everybody's version, or the other way round, calls other breaks; a newer version's file on an older FM-1 loses what that one doesn't know.
   What the file says: OBJ_KLAB (app.h, 21), its set2 (app.c un_put): UN_TAG, un_base, the last byte's bit 6 (UN_SIX, the breaks' sixth).
   What the FM-1 says: INFO, ORDER (studio.c, the Breaks page's) and ED_INFO's last two bytes (0xC5, what it leaves out; 128 everybody's).
   An FM-1 too old to answer: nothing asked. tests/backup_page.sh */
const LB_KLAB = 21, LB_TAG = 3619, LB_CHP = 3803;
function lbFile(image) {                             /* {base: its first own break's number, six: made by a version with the sixth break} */
  const o = PB.parse(image).objs.find((x) => x.obj === LB_KLAB), d = o && o.data;
  return d && d.length > LB_TAG + 2 && d[LB_TAG] === 0xD5 ? { base: d[LB_TAG + 1], six: d.length > LB_CHP && !!(d[LB_CHP] & 0x40) } : null;
}
const lbUnpack = (p) => {                            /* (studio.c pack7: a byte of high bits, then seven bytes; not PB's) */
  const o = [];
  for (let i = 0; i < p.length; i += 8) for (let j = 1; j < 8 && i + j < p.length; j++) o.push(p[i + j] | (p[i] >> (j - 1) & 1) << 7);
  return o;
};
async function lbCall(link, cmd) {                   /* one of the app's own questions -> its bytes, null (no answer) */
  link.drain();
  link.send([0xF0, 0x7D, 0x43, 0x48, cmd, 0xF7]);
  for (const end = Date.now() + 1200; Date.now() < end;) {
    const p = await link.read(end - Date.now());
    if (p && p[1] === 0x7D && p[2] === 0x43 && p[3] === 0x48 && (p[4] & 0x3F) === cmd) return p[5] ? null : lbUnpack(p.slice(6, -1));
  }
  return null;
}
async function lbFm1(link) {                         /* {base, built: how many breaks built in, drums} */
  const info = await lbCall(link, 1), order = info && await lbCall(link, 14);
  if (!order) return null;
  const built = order[1] - info[2], ed = await lbCall(link, 7), n = ed ? ed.length : 0;
  const cut = n > 2 && ed[n - 2] === 0xC5 ? ed[n - 1] : -1;   /* (-1: 0.9.138 and before, everybody's, nothing left out) */
  return { base: built === 6 && cut >= 0 && cut & 128 ? 5 : built, built, drums: cut < 0 || !(cut & 1) };
}
function lbWords(file, fm) {                         /* what would play otherwise, in words; "" nothing */
  if (!file || !fm) return "";
  if (file.base !== fm.base)
    return "<b>This backup comes from a LOAF BREAKER with other breaks built in</b> than the one on this FM-1. Breaks are saved by their number: here its " +
      "patterns, drops and splits will call other breaks." + (fm.drums ? "" : " This one has no snare, hat or clap either: theirs stay silent.") +
      " The kicks, the rhythms, the chains and the keys play as they did, and the file keeps everything: on the LOAF BREAKER it was made with, all of it is as before.";
  if (file.six && fm.built < 6)
    return "<b>This backup was made by a newer LOAF BREAKER</b> than the one on this FM-1, which plays it without what it doesn't know: " +
      "<a href=\"../install/#older\" target=\"_blank\" rel=\"noopener\">the list</a>. <a href=\"../install/\" target=\"_blank\" rel=\"noopener\">Update the FM-1</a> first and nothing is missing.";
  return "";
}
async function lbAsk(link, image) {                  /* true: restore it */
  say("Looking at the FM-1's breaks&hellip;");
  let words = "";
  try { words = lbWords(lbFile(image), await lbFm1(link)); } catch (_) { /* (nothing to say) */ }
  link.drain();
  if (!words) return true;
  say("One thing to know before the restore, further down.", "ask");
  $("lbaskText").innerHTML = words;
  $("lbask").hidden = false;
  $("lbaskNo").focus();
  const yes = await new Promise((r) => { $("lbaskYes").onclick = () => r(true); $("lbaskNo").onclick = () => r(false); });
  $("lbask").hidden = true;
  return yes;
}
