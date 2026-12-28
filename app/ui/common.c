/* SPDX-License-Identifier: MPL-2.0 */
/* CHOPPAH: the UI's state, its text helpers, messages, tap tempo, the screen's colours and big text. (Part of
 * app.c's unity: included there in order.) */

/* the screen's maths: the engine's shared copies (brk_math.c), not an inline copy at every call (the flash is full) */
#define brk_exp2f brk_exp2f_c
#define brk_log2f brk_log2f_c
#define brk_sin_turns brk_sin_turns_c

/* (4 Dec 2026, FLEXOR: "un petit cran de sécurité qui dure quelques millisecondes pour que je puisse retourner à off
 * rapidement"; "tous les paramètres comme ça ... quand je reparte, ça me le mette à fond"): a setting with an OFF or
 * CLEAN (DISTO, SCREAM, X FREQ, SUB DIRT, HARMONICS, MB DRIVE, GATE, CHAOS, ROLLS ... every knob function) stops there:
 * turned onto OFF, it stays OFF for OFF_GUARD_MS whatever comes, then a detent at a time as ever. (The back-from-OFF
 * recall of the same day, the value before OFF at the next detent, is gone: it jumped to the top.) Not DRUM FLT / BRK
 * FLT, whose OFF is their middle swept through live. off_turn: 1 done (the caller returns), 0 the caller turns as ever
 * (inside a turn of its own, a preset putting values back, the VST's menus: off_hold) */
#define OFF_GUARD_MS 300u
static uint8_t off_busy, off_hold;
static uint16_t off_gk;                  /* (the setting come to OFF last, and when) */
static uint32_t off_gt;
typedef void (*off_tf)(uint32_t c, uint8_t i, int32_t d);   /* (i a uint8_t on purpose: the FM-1's stack check follows a function given as
                                          * a parameter nowhere, so it takes every one of the same types: a door's turn (ui/page.h), a held
                                          * key's, are (.., int32_t d): with an int here each of them seemed to call itself) */
typedef void (*off_vf)(uint32_t c, uint8_t i, char *t);
static int off_eq(const char *a, const char *b)   /* (the device has no strcmp) */
{
    while (*a && *a == *b)
        a++, b++;
    return *a == *b;
}
static int off_is(const char *t) { return off_eq(t, "OFF") || off_eq(t, "CLEAN"); }
static int off_turn(uint32_t key, uint32_t c, int i, int32_t d, off_tf turn, off_vf val)
{
    char a[20], b[20];
    if (off_busy || off_hold)
        return 0;
    off_busy = 1u;
    key = key * 4u + ((uint32_t)i & 3u);
    a[0] = b[0] = 0;
    val(c, i, a);
    if (!(off_is(a) && off_gk == (uint16_t)key && plat_ms() - off_gt < OFF_GUARD_MS)) {   /* (just come to OFF: held) */
        turn(c, i, d);
        val(c, i, b);
        if (!off_is(a) && off_is(b)) {
            off_gk = (uint16_t)key;
            off_gt = plat_ms();
        }
    }
    off_busy = 0u;
    return 1;
}

/* LOAF BREAKER: WAVE ZOOM (GLO MORE, PRESETS): how much of the past the screen's width holds, in twelfths of a bar
 * (cdj.c; each pixel back is CDJ_Z / 12 of the render's columns): 1/2, 2/3, 5/6, 1 (as it was), 1 1/4, 1 1/2, 2 bars */
#define CDJ_ZN 7u
static const uint8_t CDJ_Z[CDJ_ZN] = {6u, 8u, 10u, 12u, 15u, 18u, 24u};
static const char *const CDJ_ZNAME[CDJ_ZN] = {"1/2 BAR", "2/3 BAR", "5/6 BAR", "1 BAR", "1 1/4 BARS", "1 1/2 BARS",
                                             "2 BARS"};
/* LOAF BREAKER: the screen's EFFECTS (GLO MORE K3), K1 their AMOUNT: every blit of the UI's goes through here and the
 * canvas (a strip of at most 240 x 60, big-endian RGB565) is worked on before it goes out. CRT: every other row dimmed;
 * VHS: bands that slip sideways, more on a kick; GRAIN: specks that move; RGB: the red a few pixels off the rest;
 * SHAKE: the strip pushed aside on a kick, hard at the drop; STROBE: the colours turned over at the drop (and on the
 * kicks, past half); 8-BIT: fewer colours. The kick and the drop are seen through kick_hit_n and build_p (app.c) */
enum { SFX_OFF, SFX_CRT, SFX_VHS, SFX_GRAIN, SFX_RGB, SFX_SHAKE, SFX_STROBE, SFX_8BIT, SFX_RAIN, SFX_N };
static const char *const SFX_NAME[SFX_N] = {"OFF", "CRT", "VHS", "GRAIN", "RGB", "SHAKE", "STROBE", "8-BIT", "LOAF LORD"};
static uint32_t sfx_rand(void)
{
    static uint32_t x = 0x9E3779B9u;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    return x;
}
static void sfx_slide(uint16_t *p, uint32_t w, int32_t d)   /* a row moved d pixels (black where it left) */
{
    int32_t i, n = (int32_t)w;
    if (d > 0) {
        for (i = n - 1; i >= 0; i--)
            p[i] = i >= d ? p[i - d] : 0u;
    } else if (d < 0) {
        for (i = 0; i < n; i++)
            p[i] = i - d < n ? p[i - d] : 0u;
    }
}
static uint32_t sfx_kick_t, sfx_drop_t;   /* the last kick, the last drop (plat_ms | 1; 0 none) */
static uint8_t sfx_splash_d;            /* LOAF BREAKER: the splash's chromatic aberration (its red this far off; 0 none) */
static uint32_t sfx_win(uint32_t ms)     /* a kick's or a drop's moment, by GLO EFFECTS' LENGTH (50: as given) */
{
    return ms * (50u + (set.sfx_len > 100u ? 100u : set.sfx_len)) / 100u;
}
#define SFX_ON(e) (sfx_splash_d ? sfx_splash_d < 255u && (e) == SFX_RGB : (set.sfx_on >> ((e) - 1u)) & 1u)
                                         /* (several at once; sfx_splash_d 255: none, PRESS PLAY's wave) */
static int sfx_live(uint32_t now)       /* a kick's or a drop's moment of SHAKE, STROBE or VHS (main.c redraws the
                                          * whole screen as it starts and ends, so no strip keeps it) */
{
    static uint32_t kseen;
    static float bp_was = -1.0f;
    uint32_t sk, sd, km, dm;
    if (kick_hit_n != kseen) {
        kseen = kick_hit_n;
        sfx_kick_t = now | 1u;
    }
    if (bp_was >= 0.0f && build_p < 0.0f)
        sfx_drop_t = now | 1u;           /* (the build just ended: the drop) */
    bp_was = build_p;
    sk = sfx_kick_t ? now - sfx_kick_t : 99999u;
    sd = sfx_drop_t ? now - sfx_drop_t : 99999u;
    km = set.sfx_kick && sk < sfx_win(100u);
    dm = set.sfx_drop && sd < sfx_win(300u);
    return ((SFX_ON(SFX_SHAKE) || SFX_ON(SFX_VHS)) && (km || dm)) ||
           (SFX_ON(SFX_STROBE) && ((set.sfx_drop && sd < sfx_win(160u)) || (set.sfx_kick > 50u && km)));
}
/* LOAF BREAKER (0.9.87, FLEXOR: "LOAF RAIN, une pluie de loaf lord pixélisés ... pleuvoir et rebondir ... tomberont en bas
 * de l'écran après leur premier rebond"; then "moins pixélisées": his choice C): SCREEN FX's eighth (LOAF LORD on the screen, FLEXOR), LOAF LORDS falling
 * from the top, bouncing once on the screen's bottom, then through it. Each the LOAF LORD's face (the VST's
 * loaflord_face.png, its shadows lifted, the whole face from the dome to the chin, the mouth
 * centred: FLEXOR, "il manque un bout du bas de son visage"; its outline the photo's own, the dome over the slice:
 * "moins droits, comme sur le dessin original"; under the
 * crust its right side the left's mirror, the dip under the cheek too: "exactement comme le coté gauche",
 * "mirror aussi le renfoncement", a pixel lower: "un tout petit peu plus bas"), 32 x 32 at the screen's own pixels, 4 bits a pixel (0 none, 1..15 a tone of
 * LOAF_PAL from near black to bone; LOAF_PX's rows of 16 bytes, the left pixel the low bits; 512 B), drawn over every
 * strip in crt_blit (under the other effects); main.c's rain_frame moves them and redraws the parts of the screen they
 * cross. AMOUNT a steady rain (0: none), ON A KICK a loaf a kick at that chance, AT THE DROP a burst. RAM only */
static const uint16_t LOAF_PAL[15] = {0x1081u, 0x20E2u, 0x3164u, 0x41C5u, 0x5A47u, 0x6AC8u, 0x7B2Au, 0x8BABu, 0x9C2Du, 0xACB0u, 0xB532u, 0xC5B4u, 0xD636u, 0xE6B8u, 0xEF3Au};
/* the pictures' range decoder (5 Dec 2026, FLEXOR: "grapiller un peu de mémoire partout"; 27 Dec, shorter again: tools/
 * make_egg.py --ac2, LZMA's binary coder): each pixel's grey (4 bits, MSB first, a 16-node tree), each bit's probability
 * the mean of two, one for each way of looking round the pixel: the grey above with its step from the left (-1, 0, +1),
 * and the mean of the left's and the up right's (0 outside the picture). 16 bits each, adapting by 1/8, set at first as
 * if their grey was the likely one. The four pixels round it all of one grey: one bit first, "the same" (node 0). The
 * splash (screen.c grey_draw) and VINYL BREAK's face (pads.c); `ac_mem_t` 2.6 KB: the caller's stack, or the canvas while
 * nothing is in it (the splash is drawn in strips of 60 rows, SCREEN FX's effects see where they end: never shorter) */
#define AC_N (64u * 16u)
typedef struct {
    uint16_t p[AC_N];
    uint8_t row[2][258];
} ac_mem_t;
typedef struct {
    const uint8_t *b;
    uint32_t rng, code;
    uint16_t *p, *q;
    ac_mem_t *m;
} ac_t;
static uint32_t ac_bit(ac_t *a, uint32_t node)   /* one bit, its probability the mean of two */
{
    uint16_t *p = a->p + node, *q = a->q + node;
    uint32_t v = *p, w = *q, bound = (a->rng >> 12) * ((v + w) >> 5 | 1u), bit = a->code >= bound;
    int32_t to = 65535;
    if (bit) {
        a->code -= bound;
        bound = a->rng - bound;
        to = 0;
    }
    a->rng = bound;
    *p = (uint16_t)(v + (uint32_t)((to - (int32_t)v) >> 3));
    *q = (uint16_t)(w + (uint32_t)((to - (int32_t)w) >> 3));
    while (a->rng < 1u << 24) {
        a->rng <<= 8;
        a->code = a->code << 8 | *a->b++;   /* (never past the end: make_egg.py reads it back so) */
    }
    return bit;
}
static void ac_start(ac_t *a, const uint8_t *s)
{
    lcd_sync();                          /* (the last blit may still read the canvas) */
    a->b = s + 4;
    a->rng = 0xFFFFFFFFu;
    a->code = (uint32_t)s[0] << 24 | (uint32_t)s[1] << 16 | (uint32_t)s[2] << 8 | s[3];
}
static void ac_open(ac_t *a, ac_mem_t *m, const uint8_t *s)
{
    uint32_t i, n;
    ac_start(a, s + 1);
    a->m = m;
    memset(m->row, 0, sizeof m->row);
    for (i = 0; i < AC_N; i++)
        m->p[i] = 0x8000u;
    for (i = 0; i < 64u; i++)
        for (n = 16u + (i < 48u ? i / 3u : i - 48u); n;) {
            uint32_t bit = n & 1u;
            n >>= 1;
            m->p[i * 16u + n] = bit ? 0x2000u : 0xDFFFu;
        }
}
static const uint8_t *ac_row(ac_t *a, uint32_t y, uint32_t w)   /* the picture's row y (each in turn): its w greys (256 at most) */
{
    uint8_t *c = a->m->row[y & 1u] + 1;
    const uint8_t *u = a->m->row[(y & 1u) ^ 1u] + 1;
    uint32_t x, l = 0u, ul = 0u;
    for (x = 0; x < w; x++) {
        uint32_t up = u[x], ur = u[x + 1u], node = 1u;
        a->p = a->m->p + (up * 3u + (up > l ? 2u : up == l)) * 16u;
        a->q = a->m->p + (48u + ((l + ur + 1u) >> 1)) * 16u;
        if (l == up && l == ul && l == ur && ac_bit(a, 0u))
            node = 16u + l;
        while (node < 16u)
            node = node * 2u + ac_bit(a, node);
        c[x] = (uint8_t)(l = node - 16u);
        ul = up;
    }
    return c;
}
/* (27 Dec 2026, for room) A byte table read now and then, whole: TAB(t, s) is that table, in the canvas (its last bytes), good until something else is
 * drawn or read there. On an FM-1 tools/tab_pass.py codes it in the image and says how: by the byte s places before. Here, the simulator, the
 * table itself, copied to the same place, the rest of the canvas spoiled as there */
#ifdef PLAT_HOST
static const void *tab_at(const void *x, uint32_t n, uint32_t s)
{
    uint8_t *o = (uint8_t *)(void *)(cv_px + CV_MAX) - n;
    lcd_sync();
    memset(cv_px, 0x5A, 34u * 256u * 2u);
    (void)s;
    return memcpy(o, x, n);
}
#else
static __attribute__((noinline)) const void *tab_at(const void *x, uint32_t n, uint32_t s)
{
    uint8_t *o = (uint8_t *)(void *)(cv_px + CV_MAX) - n;
    uint32_t i;
    ac_t a;
    ac_start(&a, (const uint8_t *)x);
    for (i = 0; i < 34u * 256u; i++)
        cv_px[i] = 0x8000u;
    for (i = 0; i < n; i++) {
        uint32_t v = 1u;
        a.p = cv_px + (i >= s ? (uint32_t)o[i - s] >> 3 : 0u) * 256u;
        a.q = cv_px + (32u + (i & 1u)) * 256u;
        while (v < 256u)
            v = v * 2u + ac_bit(&a, v);
        o[i] = (uint8_t)v;
    }
    return o;
}
#endif
#define TAB(t, s) tab_at(t, sizeof t, s)
static const uint8_t LOAF_PX[512] = {
    0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x11u, 0x11u, 0x11u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u,
    0x00u, 0x00u, 0x00u, 0x00u, 0x10u, 0x11u, 0x54u, 0x55u, 0x55u, 0x11u, 0x11u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u,
    0x00u, 0x00u, 0x00u, 0x10u, 0x71u, 0xA9u, 0xCBu, 0xCCu, 0xBCu, 0x9Au, 0x57u, 0x11u, 0x00u, 0x00u, 0x00u, 0x00u,
    0x00u, 0x00u, 0x00u, 0x91u, 0xECu, 0xFFu, 0xEFu, 0xEEu, 0xEEu, 0xEEu, 0xCEu, 0x79u, 0x01u, 0x00u, 0x00u, 0x00u,
    0x00u, 0x00u, 0x11u, 0xEDu, 0xEFu, 0xEEu, 0xDDu, 0xDDu, 0xDDu, 0xEEu, 0xFEu, 0xDEu, 0x1Bu, 0x01u, 0x00u, 0x00u,
    0x00u, 0x10u, 0xEAu, 0xFFu, 0xDEu, 0xCDu, 0xCCu, 0xCCu, 0xCCu, 0xDCu, 0xEDu, 0xEEu, 0xEEu, 0x1Au, 0x00u, 0x00u,
    0x00u, 0x91u, 0xFEu, 0xEEu, 0xCDu, 0xCCu, 0xBBu, 0xBBu, 0xBBu, 0xCBu, 0xCCu, 0xEDu, 0xFEu, 0xDEu, 0x01u, 0x00u,
    0x00u, 0xD1u, 0xEFu, 0xDDu, 0xCCu, 0xBBu, 0xAAu, 0xAAu, 0xAAu, 0xAAu, 0xBBu, 0xCCu, 0xEDu, 0xDFu, 0x1Cu, 0x00u,
    0x10u, 0xEAu, 0xDEu, 0xBCu, 0xBBu, 0xAAu, 0xAAu, 0x99u, 0x9Au, 0x9Au, 0xB9u, 0xBBu, 0xDCu, 0xEDu, 0xADu, 0x01u,
    0x10u, 0xEDu, 0xCDu, 0xBBu, 0xABu, 0xAAu, 0x99u, 0x99u, 0x99u, 0x98u, 0x88u, 0xA8u, 0xCBu, 0xDCu, 0xBEu, 0x01u,
    0x10u, 0xECu, 0xCDu, 0x7Au, 0x88u, 0x66u, 0x65u, 0x88u, 0x88u, 0x88u, 0x99u, 0x78u, 0xA8u, 0xCBu, 0xCEu, 0x01u,
    0x10u, 0xCBu, 0xBBu, 0x8Au, 0x76u, 0x57u, 0x63u, 0x87u, 0x66u, 0x86u, 0xAAu, 0x9Au, 0x99u, 0xBAu, 0xBCu, 0x01u,
    0x10u, 0xC9u, 0x7Au, 0x76u, 0x33u, 0x84u, 0x67u, 0xA9u, 0x37u, 0x76u, 0x76u, 0x89u, 0x99u, 0xA9u, 0xBBu, 0x01u,
    0x10u, 0xA7u, 0x9Bu, 0x26u, 0x21u, 0x36u, 0x97u, 0x99u, 0x69u, 0x15u, 0x21u, 0x64u, 0x95u, 0xBAu, 0x8Au, 0x01u,
    0x00u, 0xB1u, 0xCCu, 0x68u, 0x44u, 0x67u, 0x96u, 0x78u, 0x99u, 0x45u, 0x32u, 0x32u, 0x96u, 0xAAu, 0x19u, 0x00u,
    0x00u, 0xB1u, 0xDEu, 0xACu, 0x99u, 0x98u, 0xAAu, 0x68u, 0x89u, 0x87u, 0x77u, 0x57u, 0xBAu, 0xBBu, 0x16u, 0x00u,
    0x00u, 0xC1u, 0xEEu, 0xDEu, 0xBBu, 0xCCu, 0xACu, 0x89u, 0xA9u, 0x9Au, 0x68u, 0xB7u, 0xDDu, 0xACu, 0x14u, 0x00u,
    0x00u, 0xB1u, 0xDDu, 0xCDu, 0xBCu, 0xABu, 0xBAu, 0xBBu, 0xBAu, 0xCCu, 0xBBu, 0xDBu, 0xCCu, 0xBCu, 0x16u, 0x00u,
    0x00u, 0xA1u, 0xBBu, 0xABu, 0x78u, 0x97u, 0xBBu, 0xBBu, 0xBBu, 0xACu, 0xAAu, 0xBBu, 0xCCu, 0xBBu, 0x15u, 0x00u,
    0x00u, 0x91u, 0x99u, 0x89u, 0x56u, 0x56u, 0x96u, 0xAAu, 0x8Au, 0x87u, 0x88u, 0xA9u, 0xBBu, 0xAAu, 0x16u, 0x00u,
    0x00u, 0x41u, 0x54u, 0x66u, 0x35u, 0x41u, 0x9Au, 0x88u, 0xB9u, 0x37u, 0x97u, 0x99u, 0x99u, 0x99u, 0x01u, 0x00u,
    0x00u, 0x10u, 0x22u, 0x22u, 0x11u, 0x51u, 0x34u, 0x33u, 0x34u, 0x14u, 0x52u, 0x87u, 0x77u, 0x77u, 0x01u, 0x00u,
    0x00u, 0x10u, 0x23u, 0x22u, 0x52u, 0x58u, 0x11u, 0x11u, 0x11u, 0x74u, 0x12u, 0x53u, 0x66u, 0x56u, 0x01u, 0x00u,
    0x00u, 0x10u, 0x45u, 0x33u, 0x72u, 0x8Au, 0x23u, 0x23u, 0x22u, 0xA7u, 0x38u, 0x32u, 0x44u, 0x44u, 0x01u, 0x00u,
    0x00u, 0x10u, 0x98u, 0x25u, 0x62u, 0x89u, 0x34u, 0x33u, 0x43u, 0xA9u, 0x48u, 0x33u, 0x43u, 0x44u, 0x01u, 0x00u,
    0x00u, 0x10u, 0xA9u, 0x47u, 0x34u, 0x75u, 0x35u, 0x44u, 0x53u, 0x67u, 0x34u, 0x33u, 0x44u, 0x44u, 0x01u, 0x00u,
    0x00u, 0x10u, 0x99u, 0x99u, 0x79u, 0x45u, 0x34u, 0x44u, 0x33u, 0x34u, 0x44u, 0x54u, 0x55u, 0x56u, 0x01u, 0x00u,
    0x00u, 0x10u, 0x99u, 0xABu, 0x89u, 0x76u, 0x57u, 0x54u, 0x76u, 0x88u, 0x88u, 0x8Au, 0x66u, 0x57u, 0x01u, 0x00u,
    0x00u, 0x10u, 0xA9u, 0xABu, 0x8Au, 0x34u, 0x55u, 0x55u, 0x87u, 0x57u, 0xA9u, 0xAAu, 0x79u, 0x55u, 0x01u, 0x00u,
    0x00u, 0x10u, 0x98u, 0xAAu, 0x99u, 0x57u, 0x44u, 0x44u, 0x44u, 0x74u, 0xAAu, 0xBBu, 0x8Au, 0x16u, 0x00u, 0x00u,
    0x00u, 0x00u, 0x91u, 0x99u, 0x89u, 0x88u, 0x45u, 0x54u, 0x54u, 0x97u, 0xAAu, 0x99u, 0x78u, 0x15u, 0x00u, 0x00u,
    0x00u, 0x00u, 0x10u, 0x11u, 0x11u, 0x11u, 0x11u, 0x11u, 0x11u, 0x11u, 0x11u, 0x11u, 0x11u, 0x01u, 0x00u, 0x00u,
};
#define RAIN_N 8u                        /* (loaves at once) */
#define RAIN_PX 32                       /* (a loaf's size on the screen) */
static struct { float x, y, vx, vy; int16_t sx, sy; uint8_t on, hop; } rain[RAIN_N];
static void rain_put(int32_t sx, int32_t sy, int32_t x0, int32_t y0)   /* a loaf at screen (sx, sy), into the strip
                                          * whose top left is screen (x0, y0) */
{
    int32_t r, c, px, py;
    for (r = 0; r < RAIN_PX; r++) {
        py = sy + r - y0;
        if (py < 0 || py >= (int32_t)cv_h)
            continue;
        for (c = 0; c < RAIN_PX; c++) {
            uint32_t k = (uint32_t)LOAF_PX[r * 16 + (c >> 1)] >> ((c & 1) * 4) & 15u;
            px = sx + c - x0;
            if (k && px >= 0 && px < (int32_t)cv_w)
                cv_px[(uint32_t)py * cv_w + (uint32_t)px] = swap16(LOAF_PAL[k - 1u]);
        }
    }
}
static uint32_t ui_blits;                /* LOAF BREAKER: the strips sent to the screen (GLO MORE's METER) */
/* LOAF BREAKER: what each screen row shows, as a hash of its pixels (0: not known): a full-width strip sends only its
 * rows that changed (none: nothing sent). A narrower strip, a fill, a page's whole redraw forget the rows they touch */
#ifdef FONT_TRIM
/* a letter of face f: its bits (or its rows), its lit box in the letter (left, top, rows, width), how far the pen goes. FONT_FACES (27 Dec 2026, for
 * room: the faces as tools/font_cut.py lays them out): each different box kept once for the three faces, a letter two bytes (its box's number, its
 * bits' place after its eight's) */
typedef struct { const uint8_t *p; int32_t l, t, h, w, adv; } face_gl_t;
static __attribute__((noinline)) void face_gl(face_gl_t *o, const felucca_font_t *f, char c)
{
    uint32_t gi = glyph(f, (uint8_t)c);
#ifdef FONT_FACES
    const uint8_t *g = f->bw + gi * 2u, *b = FACE_BOX[g[0]];
    o->p = f->data + f->off[gi >> 3] + g[1];
    o->w = b[3];
#else
    const uint8_t *b = f->data + f->off[gi];
    o->p = b + 3;
    o->w = f->bw[gi];
#endif
    o->l = b[0];
    o->t = b[1];
    o->h = b[2];
    o->adv = f->adv[gi];
}
#endif
#if defined(PLAT_HOST) && !defined(PLAT_WEB) && !LB_BIG
/* The framing check (15 Dec 2026, FLEXOR: "que ce soit quelque chose que tu vérifies systématiquement pour que tout soit
 * bien cadré"): with LOAF_LAYOUT=FILE, every text drawn is noted (its lit box, from the glyphs' own boxes) and, as its
 * strip goes out, looked at in the pixels: the colour round it (its ground), then how far each side's first other pixel
 * is. TOUCH: something drawn against the letters (0 px). VCENTER: a box above and below within 8 px, 2 px or more
 * further one way than the other. CLIP: the letters past the strip or the screen. SAID (24 Dec 2026): a message longer
 * than the 23 characters app_say keeps of a line, its end never shown. tools/layout_check.sh runs every
 * scenario with it; a line of tests/layout_ok.txt accepts one (a picture under a label, a scale's figures). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef struct { int16_t x0, y0, x1, y1; char s[28]; uint8_t clip, left; long ra; } lc_rec_t;
static lc_rec_t lc_r[160];
static uint32_t lc_n, lc_on = 2u, lc_mute, lc_loose;   /* (lc_loose: a mark in a cell too small to frame, on purpose) */
static FILE *lc_f;
static uint32_t lc_page(void);
static uint32_t lc_seen[4096];
static uint32_t lc_tot, lc_pgs;          /* (24 Dec 2026: how much was looked at: the texts, the pages, a bit each) */
static uint16_t lc_row[ROWS];            /* (and the tabs, page.c's lines, a bit a part; not those a stand-in fills, `trial`) */
static uint8_t lc_trial;
static void lc_bye(void)                 /* (the file's last line: a scenario that doesn't end hasn't got it) */
{
    for (uint32_t r = 0; r < ROWS; r++)
        fprintf(lc_f, "ROW\t%s\t%s\t%d\t%u\t%x\n", pg_btn(r), ROW[r].tab ? ROW[r].tab : "SLOT", pg_there(r), ROW[r].n, lc_row[r]);
    fprintf(lc_f, "LOOKED\t%u\t%x\n", (unsigned)lc_tot, (unsigned)lc_pgs);
    fclose(lc_f);
}
static int lc_enabled(void)
{
    if (lc_on == 2u) {
        const char *e = getenv("LOAF_LAYOUT");
        lc_on = e && *e ? 1u : 0u;
        if (lc_on)
            lc_f = fopen(e, "a");
        if (!lc_f)
            lc_on = 0u;
        else
            atexit(lc_bye);
    }
    return (int)lc_on;
}
static char lc_txt[32768];               /* (24 Dec 2026: each text drawn since the scenario's "texts", a line each:
                                          * its expect_text, expect_no_text) */
static uint32_t lc_tn;
static void lc_words(const char *s)
{
    uint32_t n = (uint32_t)strlen(s);
    if (lc_tn + n + 2u < sizeof lc_txt) {
        memcpy(lc_txt + lc_tn, s, n);
        lc_txt[lc_tn += n] = '\n';
        lc_txt[++lc_tn] = 0;
    }
}
static void lc_note(int32_t x, int32_t y, const felucca_font_t *f, const char *s, uint32_t n, void *ra)
{
    int32_t x0 = 99999, y0 = 99999, x1 = -99999, y1 = -99999;
    const char *q;
    lc_rec_t *r;
    lc_words(s);
    if (lc_mute || lc_loose || !lc_enabled() || lc_n >= 160u || !*s)
        return;
    for (q = s; *q; q++) {
#ifdef FONT_TRIM
        face_gl_t g;
        face_gl(&g, f, *q);
        if (g.h && g.w) {
            int32_t bx = x + (int32_t)n * (g.l - f->pad), by = y + (int32_t)n * g.t;
            x0 = bx < x0 ? bx : x0;
            y0 = by < y0 ? by : y0;
            x1 = bx + (int32_t)n * g.w > x1 ? bx + (int32_t)n * g.w : x1;
            y1 = by + (int32_t)n * g.h > y1 ? by + (int32_t)n * g.h : y1;
        }
#endif
        x += (int32_t)n * f->adv[glyph(f, (uint8_t)*q)];
    }
    if (x1 <= x0)
        return;
    r = &lc_r[lc_n++];
    r->x0 = (int16_t)x0;
    r->y0 = (int16_t)(y0 + cv_oy);
    r->x1 = (int16_t)x1;
    r->y1 = (int16_t)(y1 + cv_oy);
    r->clip = (uint8_t)(x0 < 0 || x1 > (int32_t)cv_w || y0 + cv_oy < cv_y0 || y1 + cv_oy > cv_y1);
    r->ra = (long)((char *)ra - (char *)lc_note);
    r->left = 0u;
    strncpy(r->s, s, sizeof r->s - 1u);
    r->s[sizeof r->s - 1u] = 0;
}
static uint16_t lc_px(int32_t x, int32_t y) { return cv_px[(uint32_t)y * cv_w + (uint32_t)x]; }
static void lc_say(uint32_t sy, const lc_rec_t *r, const char *what, int32_t a, int32_t b)
{
    uint32_t h = 2166136261u, i;
    const char *q;
    for (q = r->s; *q; q++)
        h = (h ^ (uint8_t)*q) * 16777619u;
    h = (h ^ (uint32_t)r->x0) * 16777619u;
    h = (h ^ (uint32_t)(r->y0 + (int32_t)sy)) * 16777619u;
    h = (h ^ (uint8_t)what[0]) * 16777619u;
    for (i = 0; i < 4096u && lc_seen[i]; i++)
        if (lc_seen[i] == h)
            return;
    if (i < 4096u)
        lc_seen[i] = h;
    {                                    /* (LOAF_LAYOUT_CROPS=DIR: the place, 12 px round, as a PPM to look at) */
        const char *cd = getenv("LOAF_LAYOUT_CROPS");
        if (cd && *cd) {
            char fn[512];
            FILE *o;
            int32_t cx0 = r->x0 - 14 < 0 ? 0 : r->x0 - 14, cx1 = r->x1 + 14 > (int32_t)cv_w ? (int32_t)cv_w : r->x1 + 14;
            int32_t cy0 = r->y0 - 12 < 0 ? 0 : r->y0 - 12, cy1 = r->y1 + 12 > (int32_t)cv_h ? (int32_t)cv_h : r->y1 + 12, x, y;
            snprintf(fn, sizeof fn, "%s/%08x.ppm", cd, (unsigned)h);
            if ((o = fopen(fn, "wb")) != 0) {
                fprintf(o, "P6 %d %d 255\n", (int)(cx1 - cx0), (int)(cy1 - cy0));
                for (y = cy0; y < cy1; y++)
                    for (x = cx0; x < cx1; x++) {
                        uint32_t v = swap16(lc_px(x, y));
                        fputc((int)(((v >> 11) & 31u) * 255u / 31u), o);
                        fputc((int)(((v >> 5) & 63u) * 255u / 63u), o);
                        fputc((int)((v & 31u) * 255u / 31u), o);
                    }
                fclose(o);
            }
        }
    }
    fprintf(lc_f, "%s\tpage %u\t%d,%d %dx%d\t%d %d\t\"%s\"\t%08x\t%ld\n", what, (unsigned)lc_page(), r->x0,
            r->y0 + (int32_t)sy, r->x1 - r->x0, r->y1 - r->y0, (int)a, (int)b, r->s, (unsigned)h, r->ra);
    fflush(lc_f);
}
static int32_t lc_edge(int32_t x0, int32_t x1, int32_t y0, int32_t y1, uint16_t bg)
{                                        /* (an edge: most of the run one colour, not the ground: a line, a box's side) */
    uint16_t c[8];
    uint32_t n[8], nc = 0, j, best = 0, len = (uint32_t)((x1 - x0) * (y1 - y0));
    int32_t x, y;
    for (y = y0; y < y1; y++)
        for (x = x0; x < x1; x++) {
            uint16_t v = lc_px(x, y);
            if (v == bg)
                continue;
            for (j = 0; j < nc && c[j] != v; j++)
                ;
            if (j == nc && nc < 8u)
                c[nc] = v, n[nc++] = 0u;
            if (j < 8u)
                n[j]++;
        }
    for (j = 0; j < nc; j++)
        best += n[j];                    /* (a fader of two colours is one; letters, their blended shades, are not) */
    return nc <= 3u && best * 10u >= len * 7u;
}
static void lc_check(uint32_t sy)        /* (the strip at screen row sy) */
{
    uint32_t k;
    if (!lc_on || !lc_n)
        return;
    lc_tot += lc_n;
    lc_pgs |= 1u << lc_page();
    if (!lc_trial && (k = pg_row()) < ROWS)
        lc_row[k] |= (uint16_t)(1u << (pg_part() - ROW[k].first));
    for (k = 0; k < lc_n; k++) {
        const lc_rec_t *r = &lc_r[k];
        int32_t x0 = r->x0, y0 = r->y0, x1 = r->x1, y1 = r->y1, x, y, d[4], i;
        uint16_t c[64], bg = 0;
        uint32_t nc = 0, cnt[64], j, best = 0;
        if (r->clip) {
            if (x0 < 0 || x1 > 240)
                lc_say(sy, r, "CLIP", x0, x1);
            continue;
        }
        if (x0 < 1 || y0 < 1 || x1 >= (int32_t)cv_w || y1 >= (int32_t)cv_h)
        {
            if (getenv("LOAF_LAYOUT_ALL"))
                lc_say(sy, r, "EDGE", x0, y0);
            continue;                    /* (against the strip's own edge: the next strip says) */
        }
        for (x = x0 - 1; x <= x1; x++)   /* (the ring round the letters: its commonest colour is the ground) */
            for (i = 0; i < 2; i++) {
                uint16_t v = lc_px(x, i ? y1 : y0 - 1);
                for (j = 0; j < nc && c[j] != v; j++)
                    ;
                if (j == nc && nc < 64u)
                    c[nc] = v, cnt[nc++] = 0u;
                if (j < 64u)
                    cnt[j]++;
            }
        for (y = y0; y < y1; y++)
            for (i = 0; i < 2; i++) {
                uint16_t v = lc_px(i ? x1 : x0 - 1, y);
                for (j = 0; j < nc && c[j] != v; j++)
                    ;
                if (j == nc && nc < 64u)
                    c[nc] = v, cnt[nc++] = 0u;
                if (j < 64u)
                    cnt[j]++;
            }
        for (j = 0; j < nc; j++)
            if (cnt[j] > best)
                best = cnt[j], bg = c[j];
        for (i = 0; i < 4; i++) {        /* (up, down, left, right: the first row / column not all ground) */
            int32_t t;
            d[i] = -1;
            for (t = 0; t < 9; t++) {
                int32_t hit = 0;
                if (i < 2) {             /* (an edge: most of the row along the letters not ground, a line or a box's
                                          * side; a picture's odd pixels are not one) */
                    y = i == 0 ? y0 - 1 - t : y1 + t;
                    if (y < 0 || y >= (int32_t)cv_h)
                        break;
                    hit = lc_edge(x0, x1, y, y + 1, bg);
                } else {
                    x = i == 2 ? x0 - 1 - t : x1 + t;
                    if (x < 0 || x >= (int32_t)cv_w)
                        break;
                    hit = lc_edge(x, x + 1, y0, y1, bg);
                }
                if (hit) {
                    d[i] = t;
                    break;
                }
            }
        }
        if (!d[0] || !d[1] || !d[2] || !d[3])
            lc_say(sy, r, "TOUCH", !d[0] ? 0 : !d[1] ? 1 : !d[2] ? 2 : 3, d[0] * 100 + d[1]);
        else if (d[0] > 0 && d[1] > 0 && (d[0] - d[1] >= 2 || d[1] - d[0] >= 2))
            lc_say(sy, r, "VCENTER", d[0], d[1]);
        else if (!r->left && d[2] > 0 && d[3] > 0 && (d[2] - d[3] >= 3 || d[3] - d[2] >= 3))
            lc_say(sy, r, "HCENTER", d[2], d[3]);
        else if (getenv("LOAF_LAYOUT_ALL"))
            lc_say(sy, r, "OK", d[0] * 100 + d[1], d[2] * 100 + d[3]);
    }
    lc_n = 0u;
}
#define LC_NOTE(x, y, f, s, n) lc_note(x, y, f, s, n, __builtin_return_address(0))
static void lc_box(int32_t x0, int32_t y0, int32_t x1, int32_t y1, const char *s, int left, void *ra)
{
    lc_rec_t *r;
    if (lc_loose || !lc_enabled() || lc_n >= 160u)
        return;
    r = &lc_r[lc_n++];
    r->x0 = (int16_t)x0;
    r->y0 = (int16_t)(y0 + cv_oy);
    r->x1 = (int16_t)x1;
    r->y1 = (int16_t)(y1 + cv_oy);
    r->clip = (uint8_t)(x0 < 0 || x1 > (int32_t)cv_w || y0 + cv_oy < cv_y0 || y1 + cv_oy > cv_y1);
    r->ra = (long)((char *)ra - (char *)lc_note);
    r->left = (uint8_t)left;
    strncpy(r->s, s, sizeof r->s - 1u);
    r->s[sizeof r->s - 1u] = 0;
}
#define LC_BOX(x0, y0, x1, y1, s, l) lc_box(x0, y0, x1, y1, s, l, __builtin_return_address(0))
#define LC_MUTE(v) (lc_mute = (v))
#define LC_LOOSE(v) (lc_loose = (v))
#define LC_GROW() (lc_n && !lc_mute ? (lc_r[lc_n - 1u].x0--, lc_r[lc_n - 1u].y0--, lc_r[lc_n - 1u].x1++, lc_r[lc_n - 1u].y1++) : 0)
#define LC_MORE(n) (lc_n && !lc_mute ? (lc_r[lc_n - 1u].x1 += (n)) : 0)   /* (the words after a boxed one, moved right) */
#define LC_KEYX(x) (lc_n && !lc_mute && lc_r[lc_n - 1u].x1 < (x) ? (lc_r[lc_n - 1u].x1 = (x)) : 0)   /* (a boxed word's own box) */
#define LC_NOINLINE __attribute__((noinline))
#define LC_CHECK(sy) lc_check(sy)
#define LC_DROP() (lc_n = 0u)
static uint16_t lc_fb[240 * 240];        /* (24 Dec 2026: the strips as the screen got them: the host's expect_lum) */
static void lc_keep(uint32_t x, uint32_t y)
{
    uint32_t r;
    for (r = 0; r < cv_h && y + r < 240u; r++)
        memcpy(lc_fb + (y + r) * 240u + x, cv_px + r * cv_w, (x + cv_w > 240u ? 240u - x : cv_w) * 2u);
}
#define LC_KEEP(x, y) lc_keep(x, y)
static void lc_fill(uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint16_t c)   /* (28 Dec 2026: and what is wiped, scr_fill) */
{
    uint32_t r, i;
    for (r = y; r < y + h && r < 240u; r++)
        for (i = x; i < x + w && i < 240u; i++)
            lc_fb[r * 240u + i] = swap16(c);
}
#define LC_FILL(x, y, w, h, c) lc_fill(x, y, w, h, c)
static void lc_said(const char *s, void *ra)   /* (app_say's line, whole) */
{
    if (s && strlen(s) > 23u && lc_enabled()) {
        fprintf(lc_f, "SAID\tpage %u\t0,0 0x0\t%d 23\t\"%s\"\t0\t%ld\n", (unsigned)lc_page(), (int)strlen(s), s,
                (long)((char *)ra - (char *)lc_note));
        fflush(lc_f);
    }
}
#define LC_SAID(s) lc_said(s, __builtin_return_address(0))
#else
#define LC_NOTE(x, y, f, s, n) ((void)0)
#define LC_BOX(x0, y0, x1, y1, s, l) ((void)0)
#define LC_LOOSE(v) ((void)0)
#define LC_MUTE(v) ((void)0)
#define LC_GROW() ((void)0)
#define LC_KEYX(x) ((void)0)
#define LC_MORE(n) ((void)0)
#define LC_NOINLINE
#define LC_CHECK(sy) ((void)0)
#define LC_DROP() ((void)0)
#define LC_KEEP(x, y) ((void)0)
#define LC_FILL(x, y, w, h, c) ((void)0)
#define LC_SAID(s) ((void)0)
#endif
#if defined(__GNUC__)                    /* (the canvas's pixels two at a time: the fills below, rows_send's sums) */
typedef uint32_t lb_px2 __attribute__((__may_alias__));
#define LB_FENCE() __asm__ volatile("" ::: "memory")
#if defined(__BYTE_ORDER__) && defined(__ORDER_LITTLE_ENDIAN__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
#define LB_ROWW 1                        /* (rows_send: a row's words read whole, p[i] | p[i + 1] << 16; 17 Dec 2026) */
#endif
#endif
static uint32_t row_h[240];
static void rows_forget(uint32_t y, uint32_t h)
{
    uint32_t i;
    for (i = y; i < y + h && i < 240u; i++)
        row_h[i] = 0u;
}
static void rows_send(uint32_t x, uint32_t y)
{
    uint32_t r, r0 = cv_h, r1 = 0u, i;
    LC_CHECK(y);
    LC_KEEP(x, y);
    if (x || cv_w != 240u) {             /* (a narrow one: sent, its rows no longer known) */
        rows_forget(y, cv_h);
        ui_blits++;
        cv_blit(x, y);
        return;
    }
#ifdef LB_ROWW
    LB_FENCE();
#endif
    for (r = 0; r < cv_h && y + r < 240u; r++) {
        const uint16_t *p = cv_px + r * 240u;
        uint32_t h = 2166136261u;
#ifdef LB_ROWW
        if (!((uintptr_t)p & 3u)) {
            const lb_px2 *a = (const lb_px2 *)(const void *)p, *e = a + 120;
            do
                h = (h ^ *a) * 16777619u;
            while (++a < e);
        } else
#endif
            for (i = 0; i < 240u; i += 2u)
                h = (h ^ ((uint32_t)p[i] | (uint32_t)p[i + 1u] << 16)) * 16777619u;
        h |= 1u;                         /* (never 0: 0 is "not known") */
        if (h != row_h[y + r]) {
            row_h[y + r] = h;
            r0 = r < r0 ? r : r0;
            r1 = r + 1u;
        }
    }
    if (r0 < r1) {
        ui_blits++;
        lcd_blit(x, y + r0, 240u, r1 - r0, cv_px + r0 * 240u);
    }
}
static void crt_blit(uint32_t x, uint32_t y)   /* (the effects on, in this order: LOAF RAIN, 8-BIT, GRAIN, CRT, RGB, VHS, SHAKE,
                                          * STROBE) */
{
    uint32_t amt = set.scrfx > 100u ? 100u : set.scrfx, now = plat_ms() | 1u, r, i;
    uint32_t sinc_kick = sfx_kick_t ? now - sfx_kick_t : 99999u, sinc_drop = sfx_drop_t ? now - sfx_drop_t : 99999u;
    uint32_t ks = set.sfx_kick > 100u ? 100u : set.sfx_kick, ds = set.sfx_drop > 100u ? 100u : set.sfx_drop;
    int km = ks && sinc_kick < sfx_win(100u), dm = ds && sinc_drop < sfx_win(300u);
    LC_CHECK(y);                         /* (the framing check: the strip as drawn, before the effects) */
    if (SFX_ON(SFX_RAIN))            /* (0.9.87: the LOAF LORDS falling, the effects after over them too) */
        for (i = 0; i < RAIN_N; i++)
            if (rain[i].on)
                rain_put(rain[i].sx, rain[i].sy, (int32_t)x, (int32_t)y);
    if (SFX_ON(SFX_8BIT)) {          /* 3 bits a colour, or 2 past half */
        uint16_t m = amt > 50u ? 0xC618u : 0xE71Cu;
        for (i = 0; i < cv_w * cv_h; i++)
            cv_px[i] = swap16((uint16_t)(swap16(cv_px[i]) & m));
    }
    if (SFX_ON(SFX_GRAIN)) {         /* specks: a pixel darkened or lit, amt / 8 % of them, more on a kick */
        uint32_t n = cv_w * cv_h * (amt + 4u) / 800u * (km ? 1u + ks / 50u : 1u);
        while (n--) {
            uint32_t at = sfx_rand() % (cv_w * cv_h);
            uint16_t c = swap16(cv_px[at]);
            cv_px[at] = swap16((sfx_rand() & 1u) ? (uint16_t)((c >> 1) & 0x7BEFu) : (uint16_t)(c | 0x2104u));
        }
    }
    if (SFX_ON(SFX_CRT)) {           /* the odd rows at 3/4, 1/2 or 1/4 */
        for (r = (y & 1u) ? 0u : 1u; r < cv_h; r += 2u) {
            uint16_t *p = cv_px + r * cv_w;
            for (i = 0; i < cv_w; i++) {
                uint16_t c = swap16(p[i]), h = (uint16_t)((c >> 1) & 0x7BEFu), q = (uint16_t)((c >> 2) & 0x39E7u);
                p[i] = swap16(amt < 34u ? (uint16_t)(h + q) : amt < 67u ? h : q);
            }
        }
    }
    if (SFX_ON(SFX_RGB)) {           /* the red 1..4 pixels right of the green and blue, more on a kick */
        uint32_t d = sfx_splash_d ? sfx_splash_d : 1u + amt / 34u + (km ? ks / 34u : 0u);
        for (r = 0; r < cv_h; r++) {
            uint16_t *p = cv_px + r * cv_w;
            for (i = cv_w; i-- > 0;) {
                uint16_t c = swap16(p[i]), red = i >= d ? (uint16_t)(swap16(p[i - d]) & 0xF800u) : 0u;
                p[i] = swap16((uint16_t)((c & 0x07FFu) | red));
            }
        }
    }
    if (SFX_ON(SFX_VHS)) {           /* a band or two slipping, more on a kick and at the drop */
        uint32_t bands = (km ? ks / 25u : 0u) + (dm ? 2u + ds / 20u : 0u) + (sfx_rand() % 100u < amt / 3u ? 1u : 0u);
        while (bands--) {
            uint32_t r0 = sfx_rand() % cv_h, n = 2u + sfx_rand() % (2u + amt / 10u);
            int32_t d = (int32_t)(1u + sfx_rand() % (1u + amt / 12u)) * ((sfx_rand() & 1u) ? 1 : -1);
            for (r = r0; r < cv_h && r < r0 + n; r++)
                sfx_slide(cv_px + r * cv_w, cv_w, d);
        }
    }
    if (SFX_ON(SFX_SHAKE) && (km || dm)) {   /* the strip pushed aside, hard at the drop */
        int32_t d = (int32_t)((1u + amt / 30u) * (dm ? 1u + ds / 25u : (ks + 49u) / 50u)) * ((now / 23u) & 1u ? 1 : -1);
        for (r = 0; r < cv_h; r++)
            sfx_slide(cv_px + r * cv_w, cv_w, d);
    }
    if (SFX_ON(SFX_STROBE) && ((ds && sinc_drop < sfx_win(160u)) || (ks > 50u && km)))
        for (i = 0; i < cv_w * cv_h; i++)
            cv_px[i] = (uint16_t)~cv_px[i];
    rows_send(x, y);                     /* (only the rows that changed) */
}
#if LB_CUT_SFX
#define cv_blit rows_send                /* (CUSTOM: no SCREEN FX, the strips go out as they are) */
#else
#define cv_blit crt_blit
#endif
static void scr_fill(uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint16_t c)
{
    rows_forget(y, h);                   /* (the rows it covers no longer known) */
    LC_FILL(x, y, w, h, c);
    lcd_fill(x, y, w, h, c);
}
#define lcd_fill scr_fill

/* ---------------------------------------------------------------- fills --- */
/* gfx.c's cv_begin and cv_rect, the same pixels written two at a time (17 Dec 2026, the frames' cost: the FM-1 stored
 * a pixel in three instructions, 43,200 to clear a strip of 60 rows; two words now in two instructions). The words
 * through a may_alias type and between fences: nothing else of the canvas moved across them (the host takes
 * __attribute__ away). Another compiler: gfx.c's own */
#if defined(__GNUC__)
static void lb_begin(uint32_t w, uint32_t h, uint16_t bg)
{
    uint32_t v = swap16(bg), n;
    uint16_t *p = cv_px;
    lb_px2 *a, *e;
    if (w * h > CV_MAX)
        h = CV_MAX / w;
    lcd_sync();                          /* the last blit may still read cv_px */
    cv_w = w;
    cv_h = h;
    cv_oy = cv_y0 = 0;
    cv_y1 = (int32_t)h;
    n = w * h;
    v |= v << 16;
    LB_FENCE();
    if (n && ((uintptr_t)p & 2u)) {      /* (a pixel first, to a word's start) */
        *p++ = (uint16_t)v;
        n--;
    }
    a = (lb_px2 *)(void *)p;
    for (e = a + (n >> 3 << 2); a < e; a += 4)
        a[0] = v, a[1] = v, a[2] = v, a[3] = v;
    for (e = a + (n >> 1 & 3u); a < e; a++)
        *a = v;
    if (n & 1u)
        *(uint16_t *)(void *)a = (uint16_t)v;
    LB_FENCE();
}
static void lb_rect(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c)
{
    int32_t x1 = x + w, y1 = y + h + cv_oy;
    uint32_t v = swap16(c), n;
    uint16_t *q;
    y += cv_oy;                          /* clipped once, then filled row by row */
    if (x < 0)
        x = 0;
    if (y < cv_y0)
        y = cv_y0;
    if (x1 > (int32_t)cv_w)
        x1 = (int32_t)cv_w;
    if (y1 > cv_y1)
        y1 = cv_y1;
    if (x >= x1 || y >= y1)
        return;
    n = (uint32_t)(x1 - x);
    q = cv_px + (uint32_t)y * cv_w + (uint32_t)x;
    LB_FENCE();
    if (n == 1u)                         /* (a column: a pixel a row) */
        do {
            *q = (uint16_t)v;
            q += cv_w;
        } while (++y < y1);
    else if (!(cv_w & 1u)) {             /* (every row's first pixel on the same side of a word) */
        uint32_t l = (uint32_t)((uintptr_t)q >> 1) & 1u, nw = (n - l) >> 1, t = (n - l) & 1u;
        v |= v << 16;
        do {
            lb_px2 *a = (lb_px2 *)(void *)(q + l), *e = a + nw;
            if (l)
                *q = (uint16_t)v;
            while (a < e)
                *a++ = v;
            if (t)
                q[n - 1u] = (uint16_t)v;
            q += cv_w;
        } while (++y < y1);
    } else
        do {
            uint32_t i;
            for (i = 0; i < n; i++)
                q[i] = (uint16_t)v;
            q += cv_w;
        } while (++y < y1);
    LB_FENCE();
}
#define cv_begin lb_begin
#define cv_rect lb_rect
#endif
/* (27 Dec 2026, for room: 290 places gave the 240, the black, the 1) a strip h high, black, the whole width; it out at y; a line across, a line
 * down; the whole screen black; n held in 0 .. 100 */
#define DRAW_FN static __attribute__((noinline, unused))
DRAW_FN void cv_new(uint32_t h) { cv_begin(240, h, C_BLACK); }
DRAW_FN void cv_put(uint32_t y) { cv_blit(0, y); }
DRAW_FN void cv_hl(int32_t x, int32_t y, int32_t w, uint16_t c) { cv_rect(x, y, w, 1, c); }
DRAW_FN void cv_vl(int32_t x, int32_t y, int32_t h, uint16_t c) { cv_rect(x, y, 1, h, c); }
DRAW_FN void lcd_black(void) { lcd_fill(0, 0, 240, 240, C_BLACK); }
DRAW_FN int32_t c100(int32_t n) { return clamp(n, 0, 100); }

/* ---------------------------------------------------------------- skins --- */
/* GLOUPI BREAKS: the screen's colours, picked on GLOBAL's MORE page (K1) and saved (set.skin). fm1-base's palette
 * (gfx.c pal[]: rules, dim, labels, secondary, values) and the app's own (a block's ground, the block sounding, the
 * white, TAP TEMPO's unlit segments and metronome) from one table */
#define NSKINS 24u
/* LOAF BREAKER (FLEXOR, 11 Nov 2026, 0.237: the 1.0's skins, picked, ordered and named by him on listening-page style
 * checklists from 48 rendered on the simulator; two rows of twelve swatches on SETUP). Saved as SKIN_NEW | its place:
 * an older save's place in the 18 before is mapped (SKIN_OLD) to the nearest kept */
#define SKIN_NEW 0x80u
#define SKIN_DEFAULT 10u                 /* (RED, LOAF BREAKER's own, 0.240; CHOPPAH 0.237-0.239) */
static const char *const SKIN_NAME[NSKINS] = {"CHROME", "FIRE&ICE", "AMBER", "GLOUPI", "TESS", "OUTRUN", "THUNDER", "CYBERPUNK", "MC SALO", "ACID", "RED", "GARRY", "PIP-BOY", "NEON", "BLACKLIGHT", "PATINA", "SYNTHWAVE", "MIAMI", "ELECTRIC", "ARCTIC", "BREADCRUMBZ", "IRIS", "GLUCKSMAN", "MAXENCE"};
static const uint8_t SKIN_OLD[18] = {10u, 2u, 19u, 12u, 21u, 23u, 15u, 20u, 0u, 23u, 16u, 17u, 11u, 17u, 3u, 6u, 3u, 9u};   /* (RED AMBER ICE-BLUE PIP-BOY IRIS
                                          * PINK MINT WHITE BLOOD MAXENCE SYNTHWAVE VAPOR TOXIC MIAMI LAVA GOLD BLAZE ACID) */
/* each: line, dim, gray, mid (secondary), hi (values), block, white */
static const uint8_t SKIN_RGB[NSKINS][7][3] = {
    {{41, 41, 48}, {101, 101, 116}, {198, 198, 208}, {255, 40, 60}, {235, 240, 250}, {21, 21, 24}, {253, 254, 254}}   /* CHROME: chrome white and hot red on black */,
    {{36, 36, 48}, {89, 89, 116}, {191, 191, 208}, {255, 60, 40}, {130, 230, 255}, {18, 18, 24}, {242, 252, 255}}   /* FIRE&ICE: icy cyan against fire red */,
    {{34, 34, 40}, {74, 74, 82}, {150, 150, 158}, {232, 136, 30}, {255, 184, 70}, {24, 24, 30}, {255, 255, 255}}   /* AMBER: orange (named CHOPPAH 0.237 to 0.9.138; AMBER again, FLEXOR, 26 Dec 2026) */,
    {{48, 24, 20}, {100, 56, 44}, {190, 160, 150}, {230, 30, 60}, {255, 140, 20}, {24, 10, 8}, {255, 240, 220}}   /* GLOUPI: LAVA until 0.236: molten orange over crimson */,
    {{41, 14, 48}, {101, 39, 116}, {198, 159, 208}, {245, 60, 130}, {255, 196, 90}, {21, 7, 24}, {255, 249, 238}}   /* TESS: golden peach and magenta, a violet night */,
    {{21, 10, 48}, {54, 31, 116}, {169, 155, 208}, {180, 60, 255}, {255, 140, 40}, {10, 5, 24}, {255, 244, 234}}   /* OUTRUN: retro orange and violet on a blue night */,
    {{13, 17, 48}, {37, 47, 116}, {158, 165, 208}, {40, 120, 255}, {255, 240, 60}, {7, 9, 24}, {255, 254, 236}}   /* THUNDER: lightning yellow and electric blue */,
    {{10, 43, 48}, {30, 105, 116}, {154, 201, 208}, {0, 240, 255}, {255, 236, 40}, {5, 22, 24}, {255, 253, 234}}   /* CYBERPUNK: neon yellow and cyan on a teal night */,
    {{36, 48, 18}, {89, 116, 48}, {191, 208, 165}, {40, 255, 120}, {255, 225, 0}, {18, 24, 9}, {255, 252, 230}}   /* MC SALO: hazard yellow and radioactive green */,
    {{46, 42, 14}, {98, 92, 40}, {196, 190, 140}, {255, 64, 28}, {255, 234, 0}, {22, 20, 6}, {255, 255, 228}}   /* ACID: acid yellow, a red-orange beside it */,
    {{34, 34, 40}, {74, 74, 82}, {150, 150, 158}, {232, 76, 60}, {255, 132, 112}, {24, 24, 30}, {255, 255, 255}}   /* RED: the red from the start, LOAF BREAKER's default (0.240, FLEXOR: in JUNGLE's place) */,
    {{24, 40, 20}, {60, 90, 50}, {160, 190, 150}, {170, 60, 255}, {190, 255, 40}, {10, 18, 8}, {235, 255, 220}}   /* GARRY: TOXIC until 0.239: acid green, poison purple */,
    {{14, 44, 22}, {30, 100, 54}, {80, 180, 110}, {40, 220, 100}, {140, 255, 170}, {8, 28, 14}, {200, 255, 210}}   /* PIP-BOY: an old terminal's green */,
    {{48, 48, 48}, {116, 116, 116}, {208, 208, 208}, {20, 180, 60}, {60, 255, 40}, {24, 24, 24}, {236, 255, 234}}   /* NEON: neon green on pure black (its pink gone, 0.9.83, FLEXOR: a deeper green) */,
    {{28, 12, 48}, {71, 35, 116}, {179, 157, 208}, {60, 255, 100}, {200, 100, 255}, {14, 6, 24}, {250, 240, 255}}   /* BLACKLIGHT: UV violet and fluorescent green */,
    {{48, 41, 34}, {116, 101, 85}, {208, 198, 188}, {225, 115, 55}, {60, 225, 195}, {24, 21, 17}, {236, 252, 249}}   /* PATINA: verdigris and copper */,
    {{44, 22, 82}, {96, 58, 150}, {186, 160, 226}, {255, 46, 170}, {40, 236, 255}, {20, 8, 44}, {255, 214, 236}}   /* SYNTHWAVE: neon cyan and hot magenta on indigo */,
    {{20, 40, 56}, {50, 90, 110}, {150, 190, 200}, {0, 210, 200}, {255, 110, 150}, {8, 22, 32}, {255, 240, 230}}   /* MIAMI: hot coral on deep teal, turquoise */,
    {{16, 16, 48}, {44, 44, 116}, {163, 163, 208}, {255, 40, 150}, {70, 170, 255}, {8, 8, 24}, {236, 246, 255}}   /* ELECTRIC: electric blue and hot pink */,
    {{13, 22, 48}, {37, 58, 116}, {158, 172, 208}, {60, 130, 255}, {190, 245, 255}, {6, 11, 24}, {248, 254, 255}}   /* ARCTIC: ice white and steel blue, a polar night */,
    {{34, 34, 40}, {74, 74, 82}, {150, 150, 158}, {196, 196, 202}, {236, 236, 240}, {24, 24, 30}, {255, 255, 255}}   /* BREADCRUMBZ: WHITE until 0.236: white and greys */,
    {{34, 32, 44}, {76, 72, 90}, {152, 148, 166}, {150, 100, 240}, {196, 166, 255}, {24, 22, 34}, {255, 255, 255}}   /* IRIS: iris violet */,
    {{21, 11, 48}, {56, 32, 116}, {170, 155, 208}, {255, 90, 200}, {140, 90, 255}, {11, 5, 24}, {244, 238, 255}}   /* GLUCKSMAN: deep violet and UV pink */,
    {{60, 12, 48}, {130, 36, 110}, {240, 170, 225}, {255, 0, 170}, {255, 70, 215}, {44, 0, 34}, {255, 232, 250}}   /* MAXENCE: a very loud pink, neon on plum */};
static uint32_t skin_idx(void) { return (set.skin & 0x7Fu) % NSKINS; }
static uint32_t skin_old(uint32_t s) { return s < 18u ? SKIN_OLD[s] : SKIN_DEFAULT; }
static uint16_t skin_block = RGB(24, 24, 30), skin_hi = RGB(255, 132, 112), skin_white = 0xFFFFu;
/* LOAF BREAKER: SERATO's colours for a wave's column: its lows, mids and highs (0..255 each) as one hue, red (the lows)
 * through yellow, green (the mids), cyan to blue (the highs), at full saturation, br bright (0..255) */
static uint16_t serato_col(uint32_t lo, uint32_t mi, uint32_t hi, uint32_t br)
{
    uint32_t a = 3u * lo, b = mi, c = hi, s = a + b + c, h, r, g, bl;   /* (the lows weighed three times: a loud
                                          * kick, its three bands near full, orange, its tail red; a snare yellow-green,
                                          * a hat blue) */
    if (!s)
        return RGB(0, 0, 0);
    h = (b * 120u + c * 240u) / s;       /* (0 red .. 120 green .. 240 blue) */
    if (h < 60u) {
        r = 255u;
        g = h * 255u / 60u;
        bl = 0u;
    } else if (h < 120u) {
        r = (120u - h) * 255u / 60u;
        g = 255u;
        bl = 0u;
    } else if (h < 180u) {
        r = 0u;
        g = 255u;
        bl = (h - 120u) * 255u / 60u;
    } else {
        r = 0u;
        g = (240u - h) * 255u / 60u;
        bl = 255u;
    }
    return RGB(r * br / 255u, g * br / 255u, bl * br / 255u);
}
/* LOAF BREAKER (0.9.70, FLEXOR: "rajoute aussi 3 band et blue aux waveform classiques"): WAVE TYPE (set.wstyle, SYSTEM ›
 * DISPLAY K2): RGB (rekordbox's, as ever; REKORDBOX until 0.9.69), SERATO, 3 BAND (rekordbox's: the lows blue behind, the
 * mids orange, the highs white in front), BLUE (rekordbox's classic: blue, lighter where there are highs). wave_col draws
 * one column of a coloured wave in it: the CDJ view, the kick's and the drums' pictures, the strip (strip_style) */
enum { WS_RGB, WS_SERATO, WS_3BAND, WS_BLUE, WS_N };
static const char *const WS_NAME[WS_N] = {"RGB", "SERATO", "3 BAND", "BLUE"};
static uint32_t ws_style(void) { return set.wstyle < WS_N ? set.wstyle : WS_RGB; }
static void wave_col(int32_t x, int32_t mid, int32_t h, uint32_t lo, uint32_t mi, uint32_t hi, uint32_t br, uint32_t st,
                     int sq)                /* (sq: RGB's bands squared, saturated, as the kick's and the drums' pictures) */
{
    uint32_t m = lo > mi ? lo : mi;
    m = hi > m ? hi : m;
    if (!m || h <= 0)
        return;
    if (st == WS_SERATO) {
        cv_vl(x, mid - h, 2 * h + 1, serato_col(lo, mi, hi, br));
    } else if (st == WS_3BAND) {         /* (each band as tall as it is against the strongest, the lows behind) */
        static const uint8_t C[3][3] = {{36, 104, 255}, {255, 150, 40}, {245, 245, 245}};
        static const uint8_t K[3] = {150, 95, 45};   /* (the lows the widest, as rekordbox draws them) */
        uint32_t v[3] = {lo, mi, hi}, j;
        for (j = 0; j < 3u; j++) {
            int32_t hh = (int32_t)((uint32_t)h * v[j] * K[j] / (100u * m));
            if (hh > h)
                hh = h;
            if (hh > 0 || (j == 0u && v[j]))
                cv_vl(x, mid - hh, 2 * hh + 1, RGB(C[j][0] * br / 255u, C[j][1] * br / 255u, C[j][2] * br / 255u));
        }
    } else if (st == WS_BLUE) {          /* (dark blue, to pale blue-white with the highs) */
        uint32_t s = lo + mi + hi, r = s ? hi * 560u / s : 0u;
        r = r > 255u ? 255u : r;
        cv_vl(x, mid - h, 2 * h + 1, RGB((20u + 150u * r / 255u) * br / 255u, (70u + 155u * r / 255u) * br / 255u,
                                              (210u + 45u * r / 255u) * br / 255u));
    } else {
        uint32_t r = lo * 255u / m, g = mi * 255u / m, b = hi * 255u / m;
        if (sq) {
            r = r * r / 255u;
            g = g * g / 255u;
            b = b * b / 255u;
        }
        cv_vl(x, mid - h, 2 * h + 1, RGB(r * br / 255u, g * br / 255u, b * br / 255u));
    }
}
/* a column of the scope's (scope[], wave_f[]: lows, mids, highs, peak) as PERFORM's wave has it: as tall as its peak (g of 256 of it), its colour
 * the bands' at full brightness, a touch dimmer when quiet. PERFORM's, and a held key's pictures (25 Dec 2026) */
static void wave_full(int32_t x, int32_t mid, int32_t hm, const uint8_t *v, uint32_t g)
{
    int32_t h = (int32_t)((uint32_t)v[3] * (uint32_t)hm * g / (255u * 256u));
    if (h && (v[0] | v[1] | v[2]))
        wave_col(x, mid, h, v[0], v[1], v[2], 110u + (uint32_t)v[3] * 145u / 255u, ws_style(), 0);
}
/* (0.9.70, FLEXOR: "la petite waveform grise ... stylisée") the strip over the master's wave (screen.c draw_wave): RGB
 * (the start), 3 BAND, BLUE, SERATO, or GREY (as it always was); SYSTEM › DISPLAY's PRESETS. In set.bta_codec (no
 * Bluetooth: its old byte), 0xC0 | it; untagged RGB */
enum { SS_RGB, SS_3BAND, SS_BLUE, SS_SERATO, SS_GREY, SS_N };
static const char *const SS_NAME[SS_N] = {"RGB", "3 BAND", "BLUE", "SERATO", "GREY"};
static const uint8_t SS_WS[SS_N] = {WS_RGB, WS_3BAND, WS_BLUE, WS_SERATO, WS_RGB};
static uint32_t strip_style(void)
{
    return (set.bta_codec & 0xF0u) == 0xC0u && (set.bta_codec & 15u) < SS_N ? set.bta_codec & 15u : SS_RGB;
}
static void strip_put(uint32_t s) { set.bta_codec = (uint8_t)(0xC0u | s % SS_N); }
/* (2 Dec 2026, FLEXOR: "quand j'appuie sur les rolls des touches noires j'ai la waveform quand même ... une option pour
 * avoir la même vue du roll mais avec une waveform custom"): SYSTEM › SCREEN FX K3 ROLL VIEW, a roll key held (R8 R16
 * R32): ROLL its picture, WAVE no picture, the page as it was (the break's wave and slices, the knobs still the roll's).
 * COLOR, the picture in WAVE TYPE's colours beside a grey ROLL, until 25 Dec 2026: every held key's wave is PERFORM's now,
 * a save with it reads ROLL. The next LOAF BREAKER: GLO › SCREEN's ALGORITHM, ROLL or PAGE. set2.rollv */
enum { RV_ROLL, RV_WAVE = 2 };           /* (1: COLOR's, as ROLL) */
static const char *const RV_NAME[2] = {"ROLL", "PAGE"};
static uint32_t rv_mode(void) { return set2.rollv == RV_WAVE ? RV_WAVE : RV_ROLL; }
static uint16_t skin_rgb(const uint8_t *c, uint32_t pct)   /* a colour at pct % of its brightness */
{
    return RGB(c[0] * pct / 100u, c[1] * pct / 100u, c[2] * pct / 100u);
}
static void skin_apply(uint32_t s)
{
    const uint8_t (*c)[3] = SKIN_RGB[s % NSKINS];
    uint32_t k;
    for (k = 0; k < 5u; k++)             /* fm1-base's five (C_LINE .. C_HI) */
        pal[k] = skin_rgb(c[k], 100u);
    skin_block = skin_rgb(c[5], 100u);
    skin_hi = skin_rgb(c[4], 100u);
    skin_white = skin_rgb(c[6], 100u);
}
#undef C_WHITE                           /* (the app's white is the skin's: put back after the UI, app.c's end) */
#define C_WHITE skin_white

/* (30 Nov 2026, FLEXOR: "j'aimerais que PRESETS soit en blanc ou plus visible car là on dirait juste qu'il est marqué
 * presets core"; "fais pareil pour les K1 K2 K3 etc afin qu'ils se démarquent, dans tous les menus où c'est pertinent"):
 * in a page's words, the controls PRESETS, ALGORITHM and K1-K4 are drawn as keys, black on white, the words in
 * their places.
 * A word at its start or after a space, ( or ,; PRESETS before a space, : or the end, Kn before a space or : (so
 * "HOME K4", a tab, and "K1-K4", a range, stay plain) */
static uint32_t key_tok(const char *q)   /* its length, 0: not one */
{
    /* PRESETS and (19 Dec 2026, FLEXOR: "que l'algorithme soit surligné en blanc comme preset, vu que c'est un
     * knob") ALGORITHM, before a space, : or the end */
    static const char KT_W[3][10] = {"PRESETS", "ALGORITHM", "SELECT"};   /* (24 Dec 2026: SELECT too, SEL's and REC's cards) */
    uint32_t n;
    for (n = 0; n < 3u; n++) {
        const char *w = KT_W[n];
        uint32_t i = 0;
        while (w[i] && q[i] == w[i])
            i++;
        if (!w[i] && (!q[i] || q[i] == ' ' || q[i] == ':'))
            return i;
    }
    if (q[0] == 'K' && q[1] >= '1' && q[1] <= '4' && (q[2] == ' ' || q[2] == ':') && !(q[3] == 'T' && q[4] == 'O'))
        return 2u;                       /* ("K1 TO K4", a range: plain) */
    return 0u;
}
#ifdef FONT_FACES
/* (17 Dec 2026: a page's first frame was a quarter text, most of it the packed glyphs' decode and the font cache's
 * misses, 61 % of the glyphs) The packed glyphs (font_pack, 9 Dec 2026) read by tables, with no cache: the next GT_K
 * bits of a glyph give its next alpha and its code's length at once (gt_tab, made for a face when it is first drawn by
 * gt_long, font_alpha's own walk, over each GT_K-bit window: the same alpha for the same bits; a longer code walked a
 * bit at a time), from a 32-bit word of the glyph's bits. gfx.c's font_cached and its 1,412 B of RAM no longer built
 * (app.h). A partial alpha's colour kept for the pixel it went over (text on a box: the same few), worked out by
 * gfx.c's formula, its / 15 as * 34953 >> 19 (the same for every value up to 65535). The same pixels as gfx.c's
 * cv_text, glyph for glyph. 27 Dec 2026: the three faces have one code between them (tools/font_cut.py), so one table here. 28 Dec 2026: a row
 * that is the one above is a bit, and the code goes by the alpha above too: a glyph's rows are opened first (gt_decode), then drawn */
#define GT_TEXT 1
#define GT_K 6u
static uint8_t gt_tab[6u << GT_K];       /* the code (after a 0, another alpha, a 15; under one over 7: 3 more) and the next GT_K bits: the
                                          * alpha | the code's length << 4, 0 a longer one */
static uint8_t gt_ok;                    /* made */
static const uint8_t GT_CX[16] = {0, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 128};
/* a code at the top of buf (t the code's table: gfx.c font_alpha's walk over the word's bits): its alpha (0..15,
 * gen_font.py's symbols) | its length << 4 */
static __attribute__((noinline)) uint32_t gt_long(const uint8_t *t, uint32_t buf)
{
    uint32_t len, code = 0, first = 0, at = 0;
    for (len = 0; len < FONT_HUF_LEN; len++) {
        uint32_t n = t[len];
        code |= buf >> 31;
        buf <<= 1;
        if (code - first < n)
            return t[FONT_HUF_LEN + at + code - first] | (len + 1u) << 4;
        at += n;
        first = (first + n) << 1;
        code <<= 1;
    }
    return FONT_HUF_LEN << 4;
}
/* the tables (made at the first glyph) */
static const uint8_t *gt_tabs(void)
{
    uint32_t e;
    if (!gt_ok) {
        for (e = 0; e < (6u << GT_K); e++) {
            uint32_t v = gt_long(FACE_CODE + FONT_HUF_SZ * (e >> GT_K), e << (32u - GT_K));
            gt_tab[e] = (uint8_t)(v >> 4 <= GT_K ? v : 0u);
        }
        gt_ok = 1u;
    }
    return gt_tab;
}
/* 13 bits of the glyph at least in buf (a row's own, then the longest code): p its next byte, nb the bits there */
#define GT_FILL()                                                                                                      \
    do {                                                                                                               \
        if (nb < 13)                                                                                                   \
            for (; nb <= 24; nb += 8)                                                                                  \
                buf |= (uint32_t)*p++ << (24 - nb);                                                                    \
    } while (0)
/* the first rows of a glyph (p its coded rows, w wide) into a, which begins with a row of nothing: the alphas from a + w on (three bytes read past the
 * glyph at most: font_cut.py ends the faces with them) */
static void gt_decode(const uint8_t *p, uint8_t *a, uint32_t w, uint32_t rows)
{
    const uint8_t *tb = gt_tabs(), *up = a;
    uint32_t buf = 0u, v, j;
    int32_t nb = 0;
    for (v = 0; v < w; v++)
        *a++ = 0u;
    for (j = 0; j < rows; j++) {
        const uint8_t *e = a + w, *t = tb;
        GT_FILL();
        if (j) {
            v = buf >> 31;
            buf <<= 1;
            nb--;
            if (v) {                     /* (the row above again) */
                while (a < e)
                    *a++ = *up++;
                continue;
            }
        }
        while (a < e) {
            GT_FILL();
            if (*up++ & 8u)
                t += 3u << GT_K;
            v = t[buf >> (32u - GT_K)];
            if (!v)
                v = gt_long(FACE_CODE + FONT_HUF_SZ * (uint32_t)((t - tb) >> GT_K), buf);
            buf <<= v >> 4;
            nb -= (int32_t)(v >> 4);
            *a++ = (uint8_t)(v &= 15u);
            t = tb + GT_CX[v];
        }
    }
}
/* gfx.c's blend of colour (r, g, b) over the stored pixel v at alpha a */
static __attribute__((noinline)) uint16_t gt_mix(uint32_t r, uint32_t g, uint32_t b, uint32_t v, uint32_t a)
{
    uint32_t bg = swap16(v), na = 15u - a;
    uint32_t nr = (r * a + (bg >> 11) * na) * 34953u >> 19, ng = (g * a + (bg >> 5 & 63u) * na) * 34953u >> 19,
             nb = (b * a + (bg & 31u) * na) * 34953u >> 19;
    return swap16(nr << 11 | ng << 5 | nb);
}
/* alpha a over the pixel at q: full, or gfx.c's blend, kept for the pixel's value (mv, the alphas worked out mm, mr) */
#define GT_PUT(q, a)                                                                                                   \
    do {                                                                                                               \
        if (a == 15u) {                                                                                                \
            *q = sc;                                                                                                   \
        } else if (a) {                                                                                                \
            if (*q != mv) {              /* (the colours worked out over this one: forgotten for another) */          \
                mv = *q;                                                                                               \
                mm = 0u;                                                                                               \
            }                                                                                                          \
            if (!(mm >> a & 1u)) {                                                                                     \
                mr[a] = gt_mix(r, g, b, mv, a);                                                                        \
                mm |= 1u << a;                                                                                         \
            }                                                                                                          \
            *q = mr[a];                                                                                                \
        }                                                                                                              \
    } while (0)
#ifdef PLAT_HOST
static int host_fails;                   /* (host.c's) */
#endif
/* gfx.c's cv_text (its cached path: the glyph's box clipped once, nothing decoded for a glyph out of sight) */
static int32_t gt_text(int32_t x, int32_t y, const felucca_font_t *f, const char *s, uint16_t c)
{
    uint32_t r = c >> 11, g = (c >> 5) & 63u, b = c & 31u, mv = ~0u, mm = 0u;
    uint16_t sc = swap16(c), mr[16];
    uint8_t ab[FONT_BOX_MAX + FONT_BOX_W];
    for (; *s; s++) {
        face_gl_t g_;
        uint32_t w;
        face_gl(&g_, f, *s);
        w = (uint32_t)g_.w;
#ifdef PLAT_HOST
        if (!w && *s != ' ') {
            printf("FAIL the fonts have no %c (tools/font_cut.py KEEP): %s\n", *s, s);
            host_fails++;
        }
#endif
        int32_t bx = x - f->pad + g_.l, by = y + g_.t + cv_oy, rows = g_.h;
        int32_t x0 = bx < 0 ? -bx : 0, x1 = bx + (int32_t)w > (int32_t)cv_w ? (int32_t)cv_w - bx : (int32_t)w;
        int32_t y0 = by < cv_y0 ? cv_y0 - by : 0, y1 = by + rows > cv_y1 ? cv_y1 - by : rows, j;
        x += g_.adv;
        if (x0 >= x1 || y0 >= y1)
            continue;
        gt_decode(g_.p, ab, w, (uint32_t)y1);
        for (j = y0; j < y1; j++) {
            const uint8_t *ar = ab + (uint32_t)(j + 1) * w, *e = ar + x1;
            uint16_t *q = &cv_px[(uint32_t)(by + j) * cv_w + (uint32_t)(bx + x0)];
            for (ar += x0; ar < e; q++) {
                uint32_t a = *ar++;
                GT_PUT(q, a);
            }
        }
    }
    return x;
}
#define LB_TEXT gt_text
#else
#define LB_TEXT cv_text
#endif
static LC_NOINLINE int32_t cv_text_pr(int32_t x, int32_t y, const felucca_font_t *f, const char *s, uint16_t c)
{
    const char *p = s, *q;
    uint32_t tl = 0u;
    LC_NOTE(x, y, f, s, 1u);
    for (q = s; *q; q++)                 /* (none: the words as they are, no copy) */
        if ((q == s || q[-1] == ' ' || q[-1] == '(' || q[-1] == ',') && (tl = key_tok(q)) != 0u)
            break;
    if (!*q)
        return LB_TEXT(x, y, f, s, c);
    LC_GROW();                           /* (the keys' white a pixel round the letters: the text's own) */
    while (*p) {
        char b[48];
        uint32_t n;
        for (q = p, tl = 0u; *q; q++)
            if ((q == s || q[-1] == ' ' || q[-1] == '(' || q[-1] == ',') && (tl = key_tok(q)) != 0u)
                break;
        while (p < q) {                  /* (the words before it) */
            n = (uint32_t)(q - p) < sizeof b - 1u ? (uint32_t)(q - p) : (uint32_t)sizeof b - 1u;
            memcpy(b, p, n);
            b[n] = 0;
            x = LB_TEXT(x, y, f, b, c);
            p += n;
        }
        if (!*q)
            break;
        memcpy(b, q, tl);                /* (the key: on white within its own letters' room, never past it, so the
                                          * words keep their places as plain text: FLEXOR, "priorité à ce que le reste ne
                                          * soit pas dénaturé ou tronqué") */
        b[tl] = 0;
        n = (uint32_t)text_w(f, b);
        {                                /* (FLEXOR: "toutes les directions et surtout le bas et le haut": the box only
                                          * as high as its letters' lit rows, a pixel round them, never past the line) */
            int32_t t0 = (int32_t)f->h, t1 = 0;
#ifdef FONT_TRIM
            uint32_t k;
            for (k = 0; k < tl; k++) {
                face_gl_t g;
                face_gl(&g, f, b[k]);
                t0 = g.t < t0 ? g.t : t0;
                t1 = g.t + g.h > t1 ? g.t + g.h : t1;
            }
            t0 = t0 > 0 ? t0 - 1 : 0;
            t1 = t1 < (int32_t)f->h ? t1 + 1 : (int32_t)f->h;
#else
            t0 = 0;
            t1 = (int32_t)f->h;
#endif
            if (t1 > t0)
                cv_rect(x - 1, y + t0, (int32_t)n + 2, t1 - t0, C_WHITE);   /* (a pixel round its letters both sides) */
            LC_KEYX(x + (int32_t)n + 1);
        }
        LB_TEXT(x, y, f, b, C_BLACK);
        x += (int32_t)n;
        p = q + tl;
        if (*p) {                        /* (what follows clears the box: a colon stood half on its white, a word against it, 25 Dec 2026) */
            x += 2;
            LC_MORE(2);
        }
    }
    return x;
}
#define cv_text cv_text_pr
/* (27 Dec 2026, for room: 170 places gave the font, 6 B each, and the colour on the stack) a text in FONT_XS, in FONT_T; its width in the three */
#define SMALL_FN static __attribute__((noinline, unused))
SMALL_FN int32_t cv_xs(int32_t x, int32_t y, const char *s, uint16_t c) { return cv_text(x, y, &FONT_XS, s, c); }
SMALL_FN int32_t cv_t(int32_t x, int32_t y, const char *s, uint16_t c) { return cv_text(x, y, &FONT_T, s, c); }
SMALL_FN int32_t w_xs(const char *s) { return text_w(&FONT_XS, s); }
SMALL_FN int32_t w_t(const char *s) { return text_w(&FONT_T, s); }
SMALL_FN int32_t w_b(const char *s) { return text_w(&FONT_B, s); }
/* Text in a box (15 Dec 2026, FLEXOR: "que tout soit bien cadré ... une erreur qui ne se reproduise pas"): the letters'
 * own lit box (the glyphs' trimmed boxes, not the font's line), so a word sits centred on its ink, a pixel at least from
 * every side. text_ink: that box from the pen (x0 .. x1, y0 .. y1, ends excluded); `sq` pixels taken off each advance. */
static void text_ink(const felucca_font_t *f, const char *s, int32_t sq, int32_t *x0, int32_t *x1, int32_t *y0, int32_t *y1)
{
    int32_t x = 0, a0 = 9999, a1 = -9999, b0 = 9999, b1 = -9999;
    for (; *s; s++) {
#ifdef FONT_TRIM
        face_gl_t g;
        face_gl(&g, f, *s);
        if (g.h && g.w) {
            int32_t gx = x - f->pad + g.l;
            a0 = gx < a0 ? gx : a0;
            a1 = gx + g.w > a1 ? gx + g.w : a1;
            b0 = g.t < b0 ? g.t : b0;
            b1 = g.t + g.h > b1 ? g.t + g.h : b1;
        }
        x += g.adv - sq;
#else
        uint32_t gi = glyph(f, (uint8_t)*s);
        a0 = a0 > x ? x : a0;
        a1 = x + f->adv[gi];
        b0 = 0;
        b1 = f->h;
        x += f->adv[gi] - sq;
#endif
    }
    if (a1 < a0)
        a0 = a1 = b0 = b1 = 0;
    *x0 = a0;
    *x1 = a1;
    *y0 = b0;
    *y1 = b1;
}
/* s in the box (x, y, w, h), centred on its ink: FONT_B if `big` is 2 and it fits, FONT_XS if `big` and it fits, else FONT_T, else FONT_T a pixel
 * tighter a letter (2 at most); still too wide: cut at the right. `left`: from the box's left + 2 instead of centred */
static LC_NOINLINE void text_fit(const felucca_font_t *f, int32_t x, int32_t y, int32_t w, int32_t h, const char *s, uint16_t c, int left);
static LC_NOINLINE void text_in(int32_t x, int32_t y, int32_t w, int32_t h, const char *s, uint16_t c, int big, int left)
{
    const felucca_font_t *f = big == 2 ? &FONT_B : big ? &FONT_XS : &FONT_T;
    int32_t x0, x1, y0, y1;
    text_ink(f, s, 0, &x0, &x1, &y0, &y1);
    if (big == 2 && (x1 - x0 > w - 4 || y1 - y0 > h - 2)) {
        f = &FONT_XS;
        text_ink(f, s, 0, &x0, &x1, &y0, &y1);
    }
    if (big && (x1 - x0 > w - 4 || y1 - y0 > h - 2))
        f = &FONT_T;
    text_fit(f, x, y, w, h, s, c, left);
}
/* (15 Dec 2026) the text in its box with the font given: centred on its own letters (or 2 px in, left), up to 2 px
 * tighter a letter when too wide */
static LC_NOINLINE void text_fit(const felucca_font_t *f, int32_t x, int32_t y, int32_t w, int32_t h, const char *s, uint16_t c, int left)
{
    int32_t sq = 0, x0, x1, y0, y1, px, py;
    if (!*s)
        return;
    text_ink(f, s, 0, &x0, &x1, &y0, &y1);
    while (x1 - x0 > w - 4 && sq < 2)
        text_ink(f, s, ++sq, &x0, &x1, &y0, &y1);
    px = left ? x + 2 - x0 : x + (w - (x1 - x0)) / 2 - x0;
    py = y + (h - (y1 - y0) + 1) / 2 - y0;
    LC_BOX(px + x0, py + y0, px + x1, py + y1, s, left);
    LC_MUTE(1);
    if (!sq) {
        cv_text(px, py, f, s, c);
        LC_MUTE(0);
        return;
    }
    for (; *s; s++) {                    /* (tighter: a letter at a time) */
        char b[2] = {*s, 0};
        uint32_t gi = glyph(f, (uint8_t)*s);
        cv_text(px, py, f, b, c);
        px += f->adv[gi] - sq;
    }
    LC_MUTE(0);
}

enum { PG_HOME, PG_GEN, PG_FX, PG_GLOBAL, PG_KICK, PG_MIX, PG_SEQ, PG_PERC, PG_TRACK, PG_OVL, PG_KEQ, PG_HSET, PG_SPLIT, PG_CHAOS, NPAGES };   /* (PG_SPLIT: HOME's third part, 0.9.71) */
#if LB_CUT_DRUMS                            /* (the CUSTOM: never the drums' pages) */
#define IS_PERC 0
#define NOT_PERC 1
#else
#define IS_PERC (ui.page == PG_PERC)
#define NOT_PERC (ui.page != PG_PERC)
#endif
#if LB_BIG
#define KEQ_PG (ui.page == PG_KEQ)
#else
#define KEQ_PG 0
#endif   /* (8 Dec 2026: the old KICK EQ page, never the FM-1's own page: the
                                          * Studio's parts 11 / 12 pass through it headless; the VST's core) */
#define HOME_PG(p) ((p) == PG_HOME || (p) == PG_SPLIT || (p) == PG_CHAOS)   /* (0.9.75: CHAOS; BRK SEQ
                                          * (chpg 3) PATTERN's on 3 Dec 2026, HOME's last tab again on 4 Dec, FLEXOR) */   /* (HOME's parts: PERFORM, GENERATOR, SPLIT) */
#define PL_PAGE (ui.page == PG_CHAOS && ui.chpg == 3u)   /* (HOME's BRK SEQ: the wave 20 rows,
                                         * the grid to 205, the cards alone from 206 as SEQ's) */
#define IS_KFX() (ui.page == PG_FX && ui.fx_focus >= BRK_FX_SLOTS)   /* (KICK FX: the FX page on the kick's slots, 4 and 5) */
/* (3 Dec 2026, FLEXOR: "colore le séquenceur de l'onglet full comme ... bar, lane etc. pareil pour les couleurs du
 * séquenceur de break") the drums' colours (the VST's layers'): KICK red, SNARE amber, HAT cyan, CLAP violet; SEQ's
 * BAR, LANE and FULL, BRK SEQ's K S H alike */
static const uint16_t DR_COL[4] = {RGB(255, 88, 72), RGB(255, 180, 56), RGB(80, 204, 236), RGB(184, 124, 255)};
/* (LOAF BREAKER, 0.9.2, FLEXOR: PG_HSET, HOME's SETTINGS after PERFORM and GENERATOR) */
                                         /* (LOAF BREAKER: PG_KEQ, HOME's third part, the KICK EQ; PG_TRACK, ENV's
                                          * TRACKS, PLAY, DROP where TAP TEMPO was) */
/* LOAF BREAKER (11 Nov 2026): the black keys' functions' names (app.c BKF_*), as the strip shows them */
static const char *const BKF_NAME[BKF_N] = {"R8", "R16", "R32", "REV", "FRZ", "HLF", "VNL", "GAT", "RND", "FLT", "DUB",
                                            "ARP", "KIL", "DST", "SUB", "DRV", "X2", "X4", "TRI", "SDR", "KBR", "CHS", "SPL",
                                            "KCK", "SNR", "HAT", "CLP", "XSB", "MOT", "PEQ", "KDR", "KSN", "KHH", "KCP", "SHR", "SCH", "BSQ", "BTM",
                                            "HRM", "SCR", "SCK", "D+", "WRK", "MBD", "DEN", "PNC", "GRT", LB_KM2 ? "HIT" : "CLK", "BMX", "NTE", "MEQ"
#if LB_KM2
                                            , "MOD", "AIR", "CRK", "RSB"
#endif
#if LB_TRK
                                            , "TRK"
#endif
#if LB_MYK
                                            , "MYK"
#endif
                                            };
static const char *const BKF_LONG[BKF_N] = {"ROLL 1/8", "ROLL 1/16", "ROLL 1/32", "REVERSE", "FREEZE", "HALF SPEED",
                                            "VINYL BREAK", "GATE", "RANDOM", "FILTER", "DUB", "ARP",
                                            "KICKS OFF", "DISTO", "SUB FX", "DRIVE", "KICKS X2",
                                            "KICKS X4", "TRIPLETS", "SUB DRIVE", "KILL BREAK", "CHAOS", "SPLIT",
                                            "KICK", "SNARE", "HAT", "CLAP", "XSUB", "MOTION", "PRE EQ",
                                            "KILL DRUMS", "KILL SNARE", "KILL HAT", "KILL CLAP", "CHAOS FILL",
                                            "BRK SEQ", "BRK SEQ", "BREAK TIME", "HARM", "SCREAM",
                                            "SCREECH", "DISTO +", "WRECK", "MB DRIVE", "DRIVE ENV", "PUNCH LAYER",
                                            "GRIT LAYER", LB_KM2 ? "HIT LAYER" : "CLICK LAYER", "BRK MIX", "NOTE", "MID EQ"
#if LB_KM2
                                            , "KICK MODES", "KICK AIR", "KICK CRACK", "ROLL SUB"
#endif
#if LB_TRK
                                            , "TRICK"
#endif
#if LB_MYK
                                            , "MY KEYS"
#endif
                                            };
static const char *const BKP_NAME[BKP_N] = {"LOAF 1", LB_CUSTOM ? "FLEXOR" : "FLEXOR 1", "YOURS", KY_LOAF, LB_CUSTOM ? "FLEXOR 2" : "FLEXOR"};
static const uint8_t WK[16] = PLAT_WHITE_KEYS, BK[11] = PLAT_BLACK_KEYS;
/* LOAF BREAKER (0.216, FLEXOR): EDIT ZOOM, how much time EDIT's pictures show (SYSTEM › EFFECTS, PRESETS) */
#define EZ_N 7u
static const uint16_t EZ_MS[EZ_N] = {0u, 250u, 500u, 750u, 1000u, 1500u, 2000u};   /* (0.257, FLEXOR: 750 MS) */
static const char *const EZ_NAME[EZ_N] = {"AUTO", "250 MS", "500 MS", "750 MS", "1 S", "1.5 S", "2 S"};
#define EZ_TAG 0x40u                     /* (set.ezoom: EZ_TAG | the index since 0.257; an older save's 0..5, 750 MS not
                                          * there yet: 3.. one further on) */
static uint32_t ez_idx(void)             /* (CUT_VIEWS: no card for it any more, so a save's is left alone, unread: AUTO) */
{
    uint32_t v = CUT_VIEWS ? 0u : set.ezoom;
    if (v & EZ_TAG)
        return (v & 0x3Fu) % EZ_N;
    v %= 6u;
    return v >= 3u ? v + 1u : v;
}
/* LOAF BREAKER (11 Nov 2026): the keys of a function (BKF_*) in the layout in use (app.c bk_fn), a bit each (none:
 * 0). The pads' code asks PAD_BIT(pad) */
#define OCT_KBIT 27u                     /* (2 Dec 2026: SEL / REC + OCT- / OCT+ as two more black keys, bits 27 and 28 of
                                          * the keys: the FM-1 has 27 keys, 0..26) */
/* (9 Dec 2026, FLEXOR: "quand le break change et que je lance un kick ça loupe l'input": input() asked bk_fn some
 * 13,000 times a frame through PAD_BIT) each key's function worked out once and kept while nothing it hangs on moved:
 * the frame (bkm_seq, bumped by input() and each encoder detent: a layout edited), SEL's and REC's keys down */
static uint32_t bkm_seq, bkm_at = 0xFFFFFFFFu;
static uint16_t bkm_sel, bkm_rec;
static uint8_t bkm_f[13];
static uint32_t bkm_has[2];              /* (17 Dec 2026) the functions on a key, a bit each below 64: a function on none
                                          * (most of input()'s 150-odd asks a frame) answered 0 at once, not by the keys'
                                          * loop; the same answers */
static uint32_t bkf_mask(uint32_t f)
{
    uint32_t j, m = 0u;
    if (bkm_at != bkm_seq || bkm_sel != bk_sel_dn || bkm_rec != bk_rec_dn B4_MOVED) {
        bkm_has[0] = bkm_has[1] = 0u;
        for (j = 0; j < 13u; j++) {
            bkm_f[j] = (uint8_t)bk_fn(j);
            if (bkm_f[j] < 64u)
                bkm_has[bkm_f[j] >> 5] |= 1u << (bkm_f[j] & 31u);
        }
        bkm_at = bkm_seq;
        bkm_sel = bk_sel_dn;
        bkm_rec = bk_rec_dn;
#if LB_BK4
        bkm_b4 = bk_b4_dn;
#endif
    }
#if LB_MYK
    m = my_bkm(f);                       /* (MY KEYS: a white key that does it, pressed there) */
#endif
    if (f < 64u && !(bkm_has[f >> 5] >> (f & 31u) & 1u))
        return m;
    for (j = 0; j < 13u; j++)            /* (2 Dec 2026: 11 / 12 SEL or REC + OCT- / OCT+, bits OCT_KBIT + 0 / 1) */
        if (bkm_f[j] == f)
            m |= 1u << (j < 11u ? BK[j] : OCT_KBIT + j - 11u);
    return m;
}
#define PAD_BIT(i) bkf_mask((uint32_t)(i))
/* LOAF BREAKER (0.9.96): the KSN KHH KCP keys' drums in drum_mute (app.c), KDR all three */
static const uint8_t KDR_BIT[3] = {1u << PV_SNARE, 1u << PV_HAT, 1u << PV_CLAP};
#define KDR_ALL ((uint8_t)(1u << PV_SNARE | 1u << PV_HAT | 1u << PV_CLAP))
#define KDR_LAT_OFF(n) (set2.ch[4] >> (2u + (n)) & 1u)   /* (1 Dec 2026: KDR KSN KHH KCP's K1 LATCH OFF, n 0..3:
                                          * off while held) */

#define POS_N 42u                        /* (ui.pos: its bytes) */
static struct {
    /* (23 Dec 2026, for the code's size: the order of the fields is how short the FM-1's instructions that reach them are:
     * the most used first (a byte up to 15 and a word up to 60 in 2 bytes), then the bytes (4 bytes up to 255, 8 past
     * it), the words last. RAM only, never saved: any order does) */
    uint32_t redraw;                     /* RG_* bits: the regions to draw again */
    union {                              /* WHERE THE SCREEN IS: every page's and part's byte, copied whole by what keeps a place
                                          * and comes back to it (pos_get, pos_put: the Studio's asks, a page held). A new page's
                                          * or part's byte goes here and nowhere else; what a page's knob turns doesn't (its turn
                                          * would be undone). The twelve first: the most used (above) */
        uint8_t pos[POS_N];
        struct {
            uint8_t page;                /* PG_* */
            uint8_t kpage;               /* the KICK page's (KP_*) */
            uint8_t opage;               /* ARP's tab: 0 EFFECTS, 1 BLACK, 2 SEL BLACK, 3 ASSIGN, 4 HOME K4, 5 MOTION, 6 M SET,
                                          * 7 REC BLK, 8 REC K, 9 EFFECTS 2 (LB_FX2) */
            uint8_t seq_lane;
            uint8_t gpage;               /* GLO's: 0 SYNC, 1 GP_BREAK, 2 SETUP, 3 SCREEN, 5 RESET */
            uint8_t tpage;               /* ENV's: 0 TRACKS, 1 PLAY, 2 DROP, 7 DROP BANK, 8 CHAIN, 9 BRK CHAIN */
            uint8_t fx_page;             /* the focused slot's part: MAIN, MORE, MOD (an MB COMP: MBP_*) */
            uint8_t bk_sel;              /* the key BLACK KEYS edits (0..10) */
            uint8_t chpg;                /* PG_CHAOS: 0 CHAOS, 1 CHAOS+, 2 SHRED, 3 BRK SEQ */
            uint8_t pvoice;              /* the drums' page: its voice (PV_*) */
            uint8_t mpage;               /* LFO's: 0 LEVELS, 1 ROUTING, 2 MASTER, 3 DUCK, 4 FILTERS, 5 BRK MIX, 6 CROSS */
            uint8_t einst;               /* EDIT's sound: DR_*: the kick (PG_KICK), the snare, the hat, the clap (PG_PERC) */
            uint8_t ppage;               /* the drums' page: its part (perc_pg) */
            uint8_t fx_focus;            /* the FX chain's slot the FX page tunes (0..3) */
            uint8_t fx_main, kfx_last;   /* (KICK FX: the FX page on slot 4 or 5; the chain's slot kept meanwhile, and the
                                          * kick's last) */
            uint8_t sp_tab;              /* FX's fifth tab, SPACE */
            uint8_t sppg, spgrid, spbar; /* HOME's SPLIT: 0 SPLIT, 1 SPLIT+; SPLIT's PRESETS the GRID mode; the grid's bar on
                                          * the keys */
            uint8_t plane;               /* BRK SEQ's row: 0 KICK, 1 SNARE, 2 HAT, 3 MIX */
            uint8_t seq_brk;             /* EXPERT's SEQ on its BREAK entry (above the lanes): SEQ_BRK */
            uint8_t seqv;                /* SEQ's view: 0 the grid, SV_BAR, SV_SCENE, SV_KK */
            uint8_t hkick;               /* HOME's KICKS tab (PG_HOME) */
            uint8_t hdisp;               /* PG_HSET, SYSTEM's DISPLAY, as a tab of HOME */
            uint8_t ksect, kpos[9];      /* the KICK menu's section, each one's part */
            uint8_t klayer, keq_part;    /* the KICK page's layer; the KICK EQ's: 0 its bands, 1 their shape */
            uint8_t kks;                 /* KNOBS' K SET: the knob 0..3 */
            uint8_t dp_part;             /* DROP's: 0 BUILD, 1 AFTER, 2 SOUND */
            uint8_t chn_c, chn_r;        /* CHAIN's: the chain and the place in it edited (both tabs) */
            uint8_t trk_cur;             /* TRACKS' item edited */
        };
    };
    uint32_t keys;
    uint32_t btn;
    uint32_t panel_drawn;                /* the GLOBAL panel's, the MB COMP meter's last frame */
    uint32_t pad_since;
    uint32_t aud_t;                      /* LOAF BREAKER: a drum played on its key (the classic view, the drums' pages):
                                          * when, which */
    uint32_t lobo_t;                     /* RESET ALL done: the lobotomy screen, since then (0: not showing) */
    uint32_t rst_ask;                    /* (LOAF BREAKER, 0.239: the clicks done, GLO asked for: since when, |1; 0 none) */
    uint32_t msg_until;
    uint32_t kick_t;                     /* LOAF BREAKER TEST: when the kick last hit (the header's flash) */
    uint32_t drop_t;
    uint32_t rst_arm;                    /* (the last click of K2-K4: when; RST_TURNS clicks, each within 2 s, the reset) */
    uint8_t tap_pend, tap_combo;         /* SEL down as a tap; something else touched while it was held */
    uint8_t aud_d;
    uint8_t intro, intro_drawn;          /* showing it; blocks drawn so far */
    uint8_t touched;                     /* a key, button or encoder moved since app_frame last looked */
    int8_t pad_focus;                    /* the pad held last (its animation, K1-K4 tune it); -1 none */
    int8_t key_focus;                    /* the white key held that loops (its view, K1-K4 tune it); -1 none */
    uint8_t key_layer_;                   /* K1-K4 on a key held: 0 its loop, 1 its slice's effect (FX flips) */
    uint8_t key_turned;                  /* a knob turned while it is held: its view at once */
    uint8_t kpreset;                     /* the KICK page's preset */
    uint8_t seq_step;          /* the SEQ page: the lane (SL_*) and the break step (0..31) it edits */
    uint8_t rec;                         /* REC: white keys and MIDI notes write into the pattern as it plays */
    uint8_t help;                        /* SEL pressed alone: the SEL combinations on the strip, until the next press */
    uint8_t sel_foot;                    /* (the foot showing SEL + K1-K4's, drawn so) */
    uint8_t kk_edit;                     /* (18 Dec 2026: SEQ › KICK KEYS, the key edited, 0..15) */
    uint8_t pgr, pgp;                    /* (ui/page.c: the line shown + 1 and its part, as its door was last told) */
    uint8_t pgl[ROWS], pgb[10], pgw[16]; /* (the part each line was left on; the line + 1 each button was, EDIT's groups apart; the line
                                          * + 1 whose door took each white key down) */
    uint8_t home_hold, home_combo;       /* HOME held on its page (up alone: its other part); PLAY pressed meanwhile */
    uint8_t cdj, blocks;                 /* LOAF BREAKER: the CDJ view up (PERFORM / GENERATOR's default); the slice blocks
                                          * instead (SEL + HOME: either) */
    uint8_t drop_seen;                   /* the drops shown (drop_n's) */
    uint8_t drop_pat;                    /* the pattern the drop moves to (0xFF: none) */
    uint8_t drop_early, drop_asked;      /* (crossbreed) the drop asked early; its break asked for */
    uint8_t note_key, note_turned;       /* (crossbreed) SEQ, a kick lane: the key held + 1 (0 none); K1 turned since */
    uint8_t kil_focus;                   /* LOAF BREAKER: KIL held (its K1: LATCH) */
    uint8_t x2_focus;                    /* (0.9.48: X2 held, its K1: LATCH; 0.9.55: 1 X2, 2 X4, 3 TRI) */
    uint8_t seq_manual;                  /* LOAF BREAKER: SEQ's lane picked by hand while playing: the bar playing not
                                          * followed until the next stop */
    uint8_t meter_on;                    /* (TEST) SYSTEM › MIDI K3 METER (EXPERT): the load, once a second in the header */
    uint8_t rst_sel;                     /* LOAF BREAKER: ENV's RESET: what it resets (RST_*) */
    uint8_t rst_n;                       /* (the clicks so far) */
    uint8_t lfo_hold;                    /* LOAF BREAKER: LFO down (1), a level turned with it (2): no page then */
    uint8_t sel_lock, sel_raw;           /* LOAF BREAKER: SEL locked down (SEL x2; pressed again: free); SEL's
                                          * own state last frame */
    uint8_t knfn;                        /* KNOB's function: 0 DUCK (K1), 1 TERROR 2, 2 COMP, 3 TERROR (K4) */
    uint8_t trk_from;                    /* PLAY's first item */
    uint8_t trk_on;                      /* a track playing (2: starting, not yet heard) */
    uint8_t trk_pos, trk_loops, trk_cnt; /* its item, the loops it played, this loop counted */
    uint8_t trk_drop, trk_stop;          /* the item a drop of it goes to (0xFF none); the stop at the loop's end */
    uint8_t sel_clicks;                  /* SEL's clicks in a row (three: the build) */
    uint8_t reset_n;                     /* GLOUPI BREAKS: its turns so far, each within 3 s of the last (it wants 15) */
    int16_t shown;                       /* the strip shows: -1 the blocks, 0..10 a pad, 100 + k white key k */
    int16_t trk_prev;                    /* the step seen last (a wrap: a new loop) */
    int16_t meter_x;                     /* the header's level meter: where (0: not shown now, a message is) */
    uint32_t tap_t;                      /* SEL went down then: a tap if it comes up alone */
    uint32_t oct_t, oct_rep;             /* OCT- / OCT+ held: repeats that speed up */
    int32_t last_step, last_slice;
    uint32_t last_pads, last_keys, last_hdr;
    uint32_t kick_seen;
    uint32_t kscope_drawn;
    uint32_t intro_t0;                   /* the start screen: when it began (0: over) */
    uint32_t key_since;                  /* when it was pressed */
    uint32_t sel_t;                      /* LOAF BREAKER (0.258): when SEL went down (held a moment: the foot its knobs) */
    uint32_t reset_t;                    /* GLOBAL's RESET ALL: when it was last turned */
    uint32_t build_said;         /* LOAF BREAKER: the DROP's flash since (0: not); the build's last word */
    uint32_t rst_done;                   /* (LOAF BREAKER: a reset done, when: the RESET page's knobs do nothing for
                                          * RST_COOL ms after, the clicks past the last one lost, DONE left to read) */
    uint32_t sel_click_t;
    uint32_t meter_drawn;
    uint32_t fx_drawn;        /* when it was pressed; the animation's last frame */
    float reel;                          /* the tape stop's reels, turns */
    char msg[2][24];
    uint8_t ppreset[PERC_VOICES];        /* the SNARE / HAT page's presets */
    float mb_hold[3];                    /* its bands' reduction peaks held (dB), and since when */
    uint32_t mb_hold_t[3];
} ui;
_Static_assert(offsetof(__typeof__(ui), trk_cur) + 1u == offsetof(__typeof__(ui), pos) + POS_N, "ui.pos: its size is POS_N, its last byte trk_cur");
/* the place kept, and put back: no redraw (the caller knows whether anything was shown meanwhile) */
typedef struct { uint8_t b[POS_N]; } pos_t;
static void pos_get(pos_t *p) { memcpy(p->b, ui.pos, POS_N); }
static void pos_put(const pos_t *p) { memcpy(ui.pos, p->b, POS_N); }
#if LB_CUSTOM || MS_NOTRK                /* (22 Dec 2026, for room: a track playing, never in the CUSTOM: what follows from it
                                          * folded away there) */
#define TRK_ON 0
#else
#define TRK_ON ui.trk_on
#endif
#if defined(PLAT_HOST) && !defined(PLAT_WEB) && !LB_BIG
static uint32_t lc_page(void) { return ui.page; }
#endif
/* the white keys play slices (or, on the SEQ, KICK and SNARE / HAT pages, steps) */
static void page_say(void);              /* the header: the page's button and part, as its tabs (main.c) */
#define SEQ_BRK (!MS_NOSEQBRK && ui.seq_brk && !NOVICE)
#if LB_BIG
static uint8_t lb_ctl_slices;            /* (0.9.80, the VST: the FM-1 playing it, its white keys the slices on SEQ too,
                                          * as on HOME, FLEXOR: "ne pas commander les pas du séquenceur de la VST en mode
                                          * controleur avec les 16 white keys"; lbcore's lb_ctl_keys) */
#define LB_SEQ_KEYS (!lb_ctl_slices)
#else
#define LB_SEQ_KEYS 1
#endif
#define SV_ONE 8u                        /* SEQ's KICK, SNARE, HAT, CLAP, BREAK: one instrument alone, SV_ONE + 0 .. 4 (seq.c) */
#define SV_SCENE (MS_SCENE ? 5u : 0xFFF5u)   /* PROTOTYPE: the pattern's own KICK, BREAK, BRK SEQ */
#define SV_KK (MS_NOKKPAGE ? 0xFFF4u : 4u)                         /* (18 Dec 2026: SEQ's page 2, KICK KEYS, the white keys' kick rhythms, seq.c) */
static int slices_page(void) { return pg_slices(); }
enum { RG_HEAD = 1, RG_WAVE = 2, RG_BLOCKS = 4, RG_FOOT = 8, RG_ALL = 15, RG_FX = 16 };

static void text_cat(char *d, const char *s)
{
    while (*d)
        d++;
    while (*s)
        *d++ = *s++;
    *d = 0;
}

static __attribute__((noinline, unused)) const char *on_off(int on) { return on ? "ON" : "OFF"; }   /* (27 Dec 2026, for room: the two words once) */

static void int_text(int32_t v, char *b)
{
    char t[12];
    int n = 0;
    uint32_t u = v < 0 ? 0u - (uint32_t)v : (uint32_t)v;   /* (16 Dec 2026: no -v, undefined for INT_MIN) */
    do
        t[n++] = (char)('0' + u % 10u);
    while ((u /= 10u) && n < 11);
    if (v < 0)
        *b++ = '-';
    while (n)
        *b++ = t[--n];
    *b = 0;
}

/* (27 Dec 2026, for room) the texts' usual pieces, a call each: a after what t holds, a number after it, b after that (0: none); a number, its unit */
#define TEXT_FN static __attribute__((noinline, unused))
TEXT_FN void cat_two(char *t, const char *a, const char *b)
{
    text_cat(t, a);
    text_cat(t, b);
}
TEXT_FN void num_unit(int32_t v, char *t, const char *u)
{
    int_text(v, t);
    text_cat(t, u);
}
TEXT_FN void num_cat(int32_t v, char *t)  /* (text_cat's, of a number) */
{
    while (*t)
        t++;
    int_text(v, t);
}
TEXT_FN void cat_num(char *t, const char *a, int32_t v, const char *b)
{
    if (a)
        text_cat(t, a);
    num_cat(v, t);
    if (b)
        text_cat(t, b);
}

static void tenths_text(int32_t v, char *b)   /* 1700 -> "170.0" */
{
    char t[12];
    int_text(v / 10, b);
    t[0] = '.';
    t[1] = (char)('0' + (v < 0 ? -v : v) % 10);
    t[2] = 0;
    text_cat(b, t);
}

static uint8_t msg_keep;                 /* (the message up stays: what a pattern brings with it is said with its number, pat_said) */
void app_say(const char *a, const char *b)
{
    uint32_t i;
    if (msg_keep)
        return;
    LC_SAID(a);
    LC_SAID(b);
    for (i = 0; i < 23u && a && a[i]; i++)
        ui.msg[0][i] = a[i];
    ui.msg[0][i] = 0;
    for (i = 0; i < 23u && b && b[i]; i++)
        ui.msg[1][i] = b[i];
    ui.msg[1][i] = 0;
    ui.msg_until = plat_ms() + 1300u;
    ui.redraw |= 1u;               /* RG_HEAD: the message */
}
static const char *head_l[2];            /* (24 Dec 2026) the header's two small lines, a sentence that needs them: a hint, why PLAY is */
static uint8_t head_ttl;                 /* (it is a page's title: the next press or turn ends it, pg_say) */
static uint32_t head_until;              /* silent, whose save this is; under a message; 0 none */
static void head_say(const char *a, const char *b, uint32_t ms)   /* (the two pointers kept: never a text on the stack) */
{
    head_l[0] = a;
    head_l[1] = b;
    head_until = plat_ms() + ms;
    head_ttl = 0u;
    ui.redraw |= 1u;               /* RG_HEAD */
}
static void head_off(void)               /* (the first press or turn on a page: its title gone, the live header back) */
{
    if (head_ttl)
        head_until = head_ttl = 0u, ui.redraw |= 1u;
}
/* THE FOOT'S LINE (24 Dec 2026): one line in the four cards' place for 1.5 s, or until the next press or turn: what a knob
 * can't move for (808 SETS IT), why a key does nothing. The pointer kept: a constant's (ui/words.c), or a static text's.
 * Drawn by draw_foot */
static const char *foot_l;
static uint32_t foot_until;
static void foot_say(const char *s)
{
    foot_l = s;
    foot_until = plat_ms() + 1500u;
    ui.redraw |= RG_FOOT;
}
static void foot_off(void)
{
    if (foot_l)
        ui.redraw |= RG_FOOT;
    foot_l = 0;
}
/* A KNOB TURNS (25 Dec 2026, FLEXOR, on version 3: "même si ça ne sert à rien de les bouger ... ce serait quand même mieux de pouvoir y toucher.
 * J'aime pas trop le délire des paramètres grisés"), whatever else is off or at 0, and says so while nothing of it is heard. A door's wait()
 * (ui/page.h) gives such a reason through nh(): only a hint. Any other text it returns is a refusal: nothing can move there, the card grey */
static const char *nh_w;                 /* (the hint given last: a refusal is never the same text) */
static const char *nh(const char *why) { return nh_w = why; }
static int nh_is(const char *w) { return w && w == nh_w; }
static const char *nh_off(const char *name, const char *val)   /* DISTO IS OFF, LEVEL IS AT 0: by what that card reads */
{
    static char t[24];
    t[0] = 0;
    cat_two(t, name, off_is(val) ? NH_IS_OFF : NH_IS_0);
    return nh(t);
}
static void nh_say(const char *name, const char *val, const char *why)   /* the header's two small lines, 1.5 s after the last detent: the
                                          * knob and its value, then why nothing of it is heard. (The foot's line would cover the four cards) */
{
    static char a[48], b[48];            /* (head_say keeps their address) */
    a[0] = b[0] = 0;
    cat_two(a, name, "  ");
    text_cat(a, val);
    cat_two(b, NOT_HEARD, why);
    ui.msg_until = 0u;                   /* (in place of what the turn said) */
    head_say(a, b, 1500u);
    head_ttl = 1u;
}
/* A SHORT LIST ON A KNOB (rule 6: a wheel never loses what a save holds): the value after v, d detents on, in list[0..n-1].
 * A v that isn't in the list (saved by another version, made by the Studio) is shown by the page under its own name; turned,
 * it leaves for the list's first (right) or last (left), and past either end it is found again, until another page, part,
 * kick, pattern or effect. The list's address tells one wheel from another: a table of its own a wheel. Four are remembered,
 * the knobs of a page: turning one forgets nothing of the others */
static struct { const uint8_t *l; uint32_t at, v; } wheel_own[4];   /* (such a value: its list, where it was met) */
static __attribute__((unused)) uint32_t wheel_step(uint32_t v, int32_t d, const uint8_t *list, uint32_t n)
{
    static uint8_t next;
    uint32_t at = 2166136261u, i, m, o;
    for (i = 0; i < POS_N; i++)
        at = (at ^ ui.pos[i]) * 16777619u;
    for (i = 0; i < BRK_FX_ALL; i++)
        at = (at ^ (i < BRK_FX_SLOTS ? set.fx.slot[i].type : set.kfx[i - BRK_FX_SLOTS].type)) * 16777619u;
    if (ui.page == PG_KICK || KEQ_PG || ui.page == PG_FX)
        at += set.kslot;
    if (ui.page == PG_SEQ || ui.page == PG_CHAOS)
        at += pat_cur() << 8;
    for (o = 0; o < 4u && wheel_own[o].l != list; o++)
        ;
    for (i = 0; i < n && list[i] != v; i++)
        ;
    if (i == n) {
        o = o < 4u ? o : next++ & 3u;    /* (a fifth wheel: the oldest forgotten) */
        wheel_own[o].l = list;
        wheel_own[o].at = at;
        wheel_own[o].v = v;
    } else if (o < 4u && wheel_own[o].at != at) {
        wheel_own[o].l = 0;
        o = 4u;
    }
    m = n + (o < 4u);                    /* (its place: n, between the last and the first) */
    for (; d; d += d > 0 ? -1 : 1) {
        if (m == n && i == (d > 0 ? n - 1u : 0u))
            break;                       /* (none: the wheel stops at its ends) */
        i = (i + (d > 0 ? 1u : m - 1u)) % m;
    }
    return i == n ? wheel_own[o].v : list[i];
}
/* WHAT IS TURNED IS HEARD (the players' review, 23 Dec 2026): stopped, EDIT's sound plays once, 140 ms after its knob or its
 * PRESETS rests; playing, never: no hit on a stage that a hand didn't play. page.c asks (LY_HEAR), input polls. Not while
 * REC writes: put aside for that hit */
static uint32_t hear_t;
static uint8_t hear_pg, dr_open;         /* (perc.c: OH DECAY was turned last: white key 3, stopped, is the open hat) */
#ifdef PLAT_HOST
static int hear_n;                      /* (how many times since the last look: `expect heard`; khits counts none while stopped) */
#endif
static void hear_ask(void)
{
    if (!LAY_HEAR || playing_now())
        return;
    hear_t = plat_ms() | 1u;
    hear_pg = ui.page;
}
static void hear_poll(uint32_t now)
{
    uint8_t r = ui.rec;
    if (!LAY_HEAR || !hear_t || (int32_t)(now - hear_t) < 140)   /* (signed: `now` is the pass's, a tick older than hear_t at times) */
        return;
    hear_t = 0u;
    if (playing_now() || ui.page != hear_pg)
        return;
    ui.rec = 0u;
    if (IS_PERC && dr_open)
        midi_ohat();
    else
        midi_drum(IS_PERC ? ui.einst : DR_KICK);
    ui.rec = r;
#ifdef PLAT_HOST
    hear_n++;
#endif
}

static void say_int(const char *what, int32_t v, const char *unit)
{
    char t[24];
    num_unit(v, t, unit);
    app_say(what, t);
}

static float knob_f(float v, int32_t d, float step, float lo, float hi)
{
    v += (float)d * step;
    return v < lo ? lo : v > hi ? hi : v;
}
/* (27 Dec 2026, for room) a number with its sign, its unit after it (0: none); an amount, 0 OFF */
TEXT_FN void num_sgn(int32_t v, char *t, const char *u) { cat_num(t, v > 0 ? "+" : 0, v, u); }
TEXT_FN void off_pct(int32_t v, char *t)
{
    if (v)
        num_unit(v, t, "%");
    else
        text_cat(t, "OFF");
}
/* (27 Dec 2026, for room) the same turns, on the setting where it is: a call each instead of its value read, bounded and put back */
#define KNOB_FN static __attribute__((noinline, unused))
KNOB_FN void u8_bit(uint8_t *p, uint32_t b, int32_t d) { *p = (uint8_t)(d > 0 ? *p | b : *p & ~b); }   /* (its bits b on to the right, off to the left) */
/* (27 Dec 2026, for room) a setting changed, and the page's blocks and its foot to draw again: at 50 places */
KNOB_FN void redraw_bf(void) { ui.redraw |= RG_BLOCKS | RG_FOOT; }
KNOB_FN void changed_kick_bf(void) { redraw_bf(); changed_kick(); }
KNOB_FN void changed_bf(void) { redraw_bf(); changed(); }
KNOB_FN void dirty_bf(void) { redraw_bf(); dirty(); }
KNOB_FN void f1_by(float *p, int32_t d, float step) { *p = knob_f(*p, d, step, 0.0f, 1.0f); }
KNOB_FN void f1_pct(float *p, int32_t d) { f1_by(p, d, 0.02f); }
KNOB_FN void u8_by(uint8_t *p, int32_t d, int32_t lo, int32_t hi) { *p = (uint8_t)clamp((int32_t)*p + d, lo, hi); }
KNOB_FN int32_t by_one(int32_t v, int32_t d, int32_t hi) { return clamp(v + (d > 0 ? 1 : -1), 0, hi); }   /* (a place a turn, however fast, 0 to hi) */
KNOB_FN int32_t by_pct(int32_t v, int32_t d) { return c100(v + d * 2); }
KNOB_FN void u8_pct(uint8_t *p, int32_t d) { *p = (uint8_t)by_pct((int32_t)*p, d); }   /* (0 to 100, two a detent) */
KNOB_FN void u8_one(uint8_t *p, int32_t d, int32_t hi) { *p = (uint8_t)by_one((int32_t)*p, d, hi); }

/* ------------------------------------------------------------- the FX chain --- */

static void hz_text(float hz, char *t)   /* 340 -> "340HZ", 1234 -> "1.2KHZ" (LOAF BREAKER, 0.217: the unit always) */
{
    t[0] = 0;
    if (!(hz < 99999.0f))                /* (no number, or huge: a damaged save's, as pct_text) */
        hz = 0.0f;
    if (hz >= 1000.0f) {
        tenths_text((int32_t)(hz / 100.0f + 0.5f), t);
        text_cat(t, "KHZ");
    } else {
        num_unit((int32_t)(hz + 0.5f), t, "HZ");
    }
}

static void hundredths_text(float v, char *t)   /* 0.25 -> "0.25" (0..99.99) */
{
    int32_t c = (int32_t)(v * 100.0f + 0.5f);
    char d[4];
    num_unit(c / 100, t, ".");
    d[0] = (char)('0' + c / 10 % 10);
    d[1] = (char)('0' + c % 10);
    d[2] = 0;
    text_cat(t, d);
}

static void pct_text(float v, char *t)   /* 0.42 -> "42%" */
{
    if (!(v > -1000.0f && v < 1000.0f))  /* (16 Dec 2026: a damaged or another firmware's save's float, NaN or huge:
                                          * 0, never "-2147483648%" written past a caller's short buffer, as draw_tabs'
                                          * FX MIX; every real value is far inside) */
        v = 0.0f;
    num_unit((int32_t)(v * 100.0f + (v < 0.0f ? -0.5f : 0.5f)), t, "%");
}
static void signed_tenths(float v, const char *unit, char *t)   /* -1.5 -> "-1.5ST" */
{
    int32_t x = (int32_t)(v * 10.0f + (v < 0.0f ? -0.5f : 0.5f));
    t[0] = x > 0 ? '+' : 0;
    t[1] = 0;
    tenths_text(x, t + (x > 0));
    if (x < 0 && x > -10) {              /* tenths_text drops the sign of -0.x */
        t[0] = '-';
        tenths_text(-x, t + 1);
    }
    text_cat(t, unit);
}
static void times_text(float v, char *t) /* 0.5 -> "x0.50" */
{
    t[0] = 'x';
    hundredths_text(v, t + 1);
}

/* ------------------------------------------------------------- start screen --- */
#define C_BLOCK skin_block              /* a slice block's ground (the skin's) */
#define C_BLOCK_HI skin_hi                /* the block sounding */

/* big text: a font at twice its size, each of its pixels a 2 x 2 block (blended as cv_text blends). It stands in for
 * a 31-pixel font: that one costs 20 KB of flash, which Bluetooth audio needed */
/* (27 Dec 2026, for room: written out at 40 places) a text that ends at x; one in the middle of the screen */
KNOB_FN void cv_right(int32_t x, int32_t y, const felucca_font_t *f, const char *s, uint16_t c) { cv_text(x - text_w(f, s), y, f, s, c); }
KNOB_FN void cv_mid(int32_t y, const felucca_font_t *f, const char *s, uint16_t c) { cv_text((240 - text_w(f, s)) / 2, y, f, s, c); }
/* (27 Dec 2026, for room: the two written out at 15 places) a box in `bg` and its text in `c`, as text_in's: how 0..2 its `big`, + 4 from the left */
KNOB_FN void box_in(int32_t x, int32_t y, int32_t w, int32_t h, const char *s, uint16_t bg, uint16_t c, uint32_t how)
{
    cv_rect(x, y, w, h, bg);
    text_in(x, y, w, h, s, c, (int)(how & 3u), (int)(how >> 2));
}
static int32_t text2_w(const felucca_font_t *f, const char *s) { return 2 * text_w(f, s); }
static int32_t cv_textn(int32_t x, int32_t y, const felucca_font_t *f, const char *s, uint16_t c, uint32_t n);
static uint8_t fc_dim;                   /* (24 Dec 2026: the card of a knob that can't move, page_wait: grey) */
static uint8_t foot_bip;                 /* (0.9.82: the last foot_norm's setting both ways, its fader from the middle: the DJ filters) */
static void card_bar(int32_t x, int32_t y, int32_t h, float norm, int bip, uint16_t on)   /* (a card's fader, its left end at x, h rows from y) */
{
    int32_t w = norm > 0.0f ? (int32_t)(46.0f * (norm < 1.0f ? norm : 1.0f) + 0.5f) : 0, m = bip ? 23 : 0;   /* (no number: 0) */
    cv_rect(x, y, 46, h, C_BLOCK);
    cv_rect(x + (w < m ? w : m), y, w < m ? m - w : w - m, h, on);
    if (bip)                             /* (both ways: from the middle, its notch) */
        cv_rect(x + 22, y - 1, 2, h + 2, C_GRAY);
}
static void big_card2(int32_t x, int32_t h, const char *name, const char *val, float norm, int bip)   /* (2 Dec 2026, FLEXOR:
                                          * the foot's cards' look, "bandeau et contour", on the KICK menu's and the
                                          * drums' larger cards: outlined, the name in a band, the value large and
                                          * centred, the bar at the foot) */
{
    if (!name[0])                        /* (24 Dec 2026: a knob with nothing to do has no card, not an empty frame) */
        return;
    cv_rect(x, 0, 56, h, C_LINE);        /* (the band 15 rows, the name's 9 rows of ink 3 from its top: centred; the
                                          * value's ink centred between the band and the bar: FONT_B's 11 rows 2 under
                                          * its y, FONT_XS's 9 rows 3 under) */
    cv_rect(x + 1, 15, 54, h - 16, C_BLACK);
    text_in(x + 1, 0, 54, 15, name, fc_dim ? C_GRAY : C_WHITE, 1, 0);   /* (15 Dec 2026: centred on their own letters, text_in) */
    text_in(x + 1, 15, 54, h - 7 - 15, val, fc_dim ? C_DIM : C_WHITE, 2, 0);
    card_bar(x + 5, h - 7, 3, norm, bip, fc_dim ? C_DIM : C_HI);
}
static int32_t cv_text2(int32_t x, int32_t y, const felucca_font_t *f, const char *s, uint16_t c)
{
    return cv_textn(x, y, f, s, c, 2u);
}
/* a font at n times its size (TAP's tempo: 3) */
static LC_NOINLINE int32_t cv_textn(int32_t x, int32_t y, const felucca_font_t *f, const char *s, uint16_t c, uint32_t n)
{
    uint32_t r = c >> 11, g = (c >> 5) & 63u, b = c & 31u;
    LC_NOTE(x, y, f, s, n);
    for (; *s; s++) {
        uint32_t gi = glyph(f, (uint8_t)*s), gx, gy;
#ifdef FONT_TRIM                         /* (LOAF BREAKER: the fonts stored trimmed, fm1.toml font_trim: the glyph its lit box) */
        face_gl_t g_;
        const uint8_t *gd;
        uint32_t w, rows, bpr;
        int32_t ox, oy;
        face_gl(&g_, f, *s);
        gd = g_.p;
        w = (uint32_t)g_.w;
        bpr = (w + 1u) / 2u;
        ox = g_.l;
        oy = g_.t;
        rows = (uint32_t)g_.h;
#else
        uint32_t w = f->bw[gi], bpr = (w + 1u) / 2u;
        const uint8_t *gd = f->data + f->off[gi];
        int32_t ox = 0, oy = 0;
        uint32_t rows = f->h;
#endif
#ifdef FONT_PACK                         /* (14 Dec 2026, FLEXOR: "un espèce d'artefact bizarre ... pas le chiffre": since
                                          * font_pack (9 Dec) the rows are Huffman-coded; read as nibbles they were noise.
                                          * Decoded as cv_text does: by gt_decode's tables, else in turn) */
#ifdef GT_TEXT
        uint8_t ca[FONT_BOX_MAX + FONT_BOX_W];
        gt_decode(gd, ca, w, rows);
#else
        uint32_t bit = 0, prev = 0;
#endif
        (void)bpr;
#endif
        for (gy = 0; gy < rows; gy++)
            for (gx = 0; gx < w; gx++) {
#ifdef FONT_PACK
#ifdef GT_TEXT
                uint32_t a = ca[(gy + 1u) * w + gx], k;
#else
                uint32_t a = font_alpha(f->data + FONT_HUF_SZ * (prev == 0u ? 0u : prev == 15u ? 1u : 2u), gd, &bit), k;
                prev = a;
#endif
#else
                uint32_t a = gd[gy * bpr + gx / 2u], k;
                a = (gx & 1u) ? (a & 15u) : (a >> 4);
#endif
                if (!a)
                    continue;
                for (k = 0; k < n * n; k++) {
                    int32_t px = x + (int32_t)n * ((int32_t)gx + ox - f->pad) + (int32_t)(k % n),
                            py = y + (int32_t)n * ((int32_t)gy + oy) + (int32_t)(k / n) + cv_oy;
                    uint32_t at, bg;
                    if ((uint32_t)px >= cv_w || py < cv_y0 || py >= cv_y1)
                        continue;
                    at = (uint32_t)py * cv_w + (uint32_t)px;
                    bg = swap16(cv_px[at]);
                    cv_px[at] = swap16((((r * a + (bg >> 11) * (15u - a)) / 15u) << 11) |
                                       (((g * a + ((bg >> 5) & 63u) * (15u - a)) / 15u) << 5) |
                                       ((b * a + (bg & 31u) * (15u - a)) / 15u));
                }
            }
        x += (int32_t)n * f->adv[gi];
    }
    return x;
}

static const char *knob_name(int i);
