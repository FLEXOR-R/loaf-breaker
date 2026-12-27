/* SPDX-License-Identifier: MPL-2.0 */
/* ARP's second sixteen, the kick's (LB_FX2). (Part of kick.c, before kick_render.) What app.c asks of the voice, once a block:
 * cut > 0: each kick's tail over after so many samples (TAIL CUT, DUB ALL); cut < 0: its tail held, no end to it (SUB DROP); 0: as it is.
 * bend: the held tail's note, a factor. A cut is taken as a kick is hit: a tail already sounding never jumps.
 * -2: from the tail that sounds, kick_rings: there is one to hold.
 * kick_bend: the kick that sounds goes to so many times its note, in some 25 ms (CLIMB, let go: home).
 * kick_choke: the tail that sounds is over at that sample of this block (FOLLOW: the break's next hit) */
static volatile float p_kcut, p_kbend = 1.0f, p_kgo = 1.0f;
static float kf_cut;
static uint8_t kf_go, kf_off;            /* (the blocks a bend takes still; the tail is past its cut) */
void kick_held(float cut, float bend) { p_kcut = cut; p_kbend = bend; }
void kick_bend(float f) { p_kgo = f; }
static volatile uint16_t p_kchk;         /* (that sample + 1; 0 none) */
void kick_choke(uint32_t at) { p_kchk = (uint16_t)(at + 1u); }
uint32_t kick_rings(void) { return kv.env[KL_SUB] > 0.3f && !kf_off; }
BRK_COLD static void kf_const(kc_t *c)   /* (the block's constants, after kc_make; STACK's attack after the kick's) */
{
    if (kv.t <= 256u || p_kcut < -1.0f)
        kf_cut = p_kcut;
    else if (p_kcut > 0.0f && kf_cut == 0.0f)
        kf_cut = p_kcut > (float)kv.t ? p_kcut : (float)kv.t;   /* (pressed in a tail: it falls from here) */
    else if (p_kcut == 0.0f && kf_cut > (float)kv.t)
        kf_cut = 0.0f;                   /* (let go before the cut: this tail is whole) */
    if (p_kchk) {
        float x = (float)(kv.t + p_kchk - 1u);
        if (kf_cut == 0.0f || (kf_cut > x && kf_cut > (float)kv.t))
            kf_cut = x;
        p_kchk = 0u;
    }
    if (p_kgo != 1.0f) {
        kv.pm_t *= p_kgo;
        p_kgo = 1.0f;
        kf_go = 6u;
    }
    if (kf_cut < 0.0f) {
        c->ch_n = c->end_n = c->g_len = 0u;
        if (p_kcut < 0.0f) {             /* (let go: it dies away as it would, at the note it had got to) */
            c->dec[KL_SUB] = 1.0f;
            kv.pm = kv.pm_t * p_kbend;
        }
    } else {
        if (kf_go)
            kv.pm += (kv.pm_t - kv.pm) * (--kf_go ? 0.4f : 1.0f);
        if (kf_cut > 0.0f && (!c->ch_n || kf_cut < (float)c->ch_n)) {
            c->ch_n = (uint32_t)kf_cut;
            c->ch_k = 1.0f / (kf_cut < 2200.0f ? kf_cut * 0.5f : 1100.0f);
            c->ak = 0.0f;
        }
    }
    kf_off = (c->ch_n && kv.t + 256u >= c->ch_n) || (c->end_n && kv.t + 256u >= c->end_n);
}
