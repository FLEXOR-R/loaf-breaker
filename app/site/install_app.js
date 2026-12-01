/* CHOPPAH's own step around an install (fm1.toml install_app; fm1-base web/installer.html APP): an expression, an
   object with after(midi, ui, state), which the installer runs once the new firmware is in. CHOPPAH's: confetti over
   the page, in the firmware's colours, for about five seconds (with reduced motion asked for: a still scatter that
   fades). LOAF BREAKER (2 Dec 2026, FLEXOR: "au lieu des confettis ... des loaf lord à la place (garder le reste de
   l'effet)"): each piece the LOAF LORD's face (64 px, inline), thrown, falling and turning over as the confetti did.
   Nothing here talks to the FM-1. */
(() => {
  const LORD = new Image();
  LORD.src = "data:image/png;base64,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";
  async function confetti() {
    try { await LORD.decode(); } catch (e) { /* (drawn as soon as it is there) */ }
    const still = window.matchMedia && window.matchMedia("(prefers-reduced-motion: reduce)").matches;
    const c = document.createElement("canvas");
    c.setAttribute("aria-hidden", "true");
    c.style.cssText = "position:fixed;inset:0;width:100vw;height:100vh;pointer-events:none;z-index:2147483647";
    document.body.appendChild(c);
    const dpr = Math.min(2, window.devicePixelRatio || 1);
    const W = () => window.innerWidth, H = () => window.innerHeight;
    const size = () => { c.width = Math.round(W() * dpr); c.height = Math.round(H() * dpr); };
    size();
    window.addEventListener("resize", size);
    const g = c.getContext("2d");
    const rnd = (a, b) => a + Math.random() * (b - a);
    const bits = [];
    const burst = (x, y, n, dir) => {         /* n pieces from (x, y), thrown up and to one side */
      for (let i = 0; i < n; i++) {
        const a = dir + rnd(-0.5, 0.5), v = rnd(14, 28) * Math.min(1.4, Math.max(0.7, H() / 800));
        const sz = rnd(16, 30);
        bits.push({ x, y, vx: Math.cos(a) * v, vy: Math.sin(a) * v, w: sz, h: sz,
                    r: rnd(-0.6, 0.6), vr: rnd(-0.12, 0.12), wob: rnd(0, Math.PI * 2) });
      }
    };
    burst(0, H() * 0.75, 110, -Math.PI / 3);    /* from both bottom corners, up into the page */
    burst(W(), H() * 0.75, 110, -Math.PI * 2 / 3);
    for (let i = 0; i < 90; i++)               /* and a shower from above, across the page */
      burst(rnd(0, W()), rnd(-H() * 0.4, -10), 1, Math.PI / 2);
    if (still) {                               /* (no motion: where they would land, then a fade) */
      for (const b of bits) { b.x = rnd(0, W()); b.y = rnd(0, H()); }
    }
    const LIFE = still ? 2500 : 5000, t0 = performance.now();
    let last = t0;
    const frame = (now) => {
      const t = now - t0, dt = Math.min(2.5, (now - last) / 16.7);
      last = now;
      g.setTransform(dpr, 0, 0, dpr, 0, 0);
      g.clearRect(0, 0, W(), H());
      g.globalAlpha = t > LIFE - 800 ? Math.max(0, (LIFE - t) / 800) : 1;
      for (const b of bits) {
        if (!still) {
          b.vy += 0.25 * dt;                   /* gravity, air, a flutter; paper falls slowly */
          b.vx *= Math.pow(0.975, dt);
          b.vy *= Math.pow(0.975, dt);
          if (b.vy > 3.2) b.vy = 3.2;
          b.wob += 0.12 * dt;
          b.x += (b.vx + Math.sin(b.wob) * 0.8) * dt;
          b.y += b.vy * dt;
          b.r += b.vr * dt;
        }
        g.save();
        g.translate(b.x, b.y);
        g.rotate(b.r);
        g.scale(1, Math.cos(b.wob));           /* (turning over as it falls) */
        if (LORD.complete && LORD.naturalWidth)
          g.drawImage(LORD, -b.w / 2, -b.h / 2, b.w, b.h);
        g.restore();
      }
      if (t < LIFE) requestAnimationFrame(frame);
      else { window.removeEventListener("resize", size); c.remove(); }
    };
    requestAnimationFrame(frame);
  }
  return {
    after: async () => { confetti(); },     /* (the installer's own words say it is done) */
  };
})()
