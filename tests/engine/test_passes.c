/* SPDX-License-Identifier: MPL-2.0 */
/* The FX chain in two passes (26 Dec 2026, LB_CPU2K): brk_fx_pre is the second core's, while the first makes the kick, and has SPACE with it (the
 * echo after the chain, the plate); brk_fx_post the first's, the kick made. Whatever plays, their samples are those of brk_fx_process, which makes
 * it all in one go (one core's, and the simulator's reference), bit for bit, the pass made before the kick's own effects or after them: random
 * programmes (the rooms, DUB, KILL BREAK, a REVERB or a DELAY in a slot, the FILTER key's THRU, the tempo, the guard), the same in three
 * processes, each block's samples compared. Usage: test_passes [PROGRAMMES [BLOCKS]] */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>
#include "brk.h"
#include "brk_fx.h"

#define BLK 256u
static uint32_t rs, seen[8];
static uint32_t rn(void) { rs ^= rs << 13; rs ^= rs >> 17; rs ^= rs << 5; return rs; }
static float rf(float a, float b) { return a + (b - a) * (float)(rn() >> 8) * (1.0f / 16777216.0f); }
static int one_in(uint32_t k) { return rn() % k == 0u; }
static uint64_t mix(uint64_t h, const float *x, uint32_t n)
{
    uint32_t i, u;
    for (i = 0; i < n; i++) {
        memcpy(&u, x + i, 4u);
        h = (h ^ u) * 1099511628211ull;
    }
    return h;
}
/* a programme, one core's (0), two passes, the first before the kick's effects (1) or after (2); each block's samples to `out` */
static void play(uint32_t seed, uint32_t blocks, int how, uint64_t *out)
{
    static int16_t line[32768];
    static float in[BLK], echo[BLK], verb[BLK], room[BLK], kick[BLK], drums[BLK], l[BLK], r[BLK];
    brk_fx_t p;
    uint32_t b, i, k, pads = 0u, dry = 0u;
    float bpm = 170.0f, ph = 0.0f, dj = 0.0f;
    rs = seed * 2654435761u + 1u;
    for (i = 0; i < 8u; i++)
        (void)rn();
    brk_fx_init();
    brk_fx_delay_buffer(line, 32768u);
    brk_fx_defaults(&p);
    brk_fx_set(&p);
    for (b = 0; b < blocks; b++) {
        uint32_t n = one_in(25u) ? 1u + rn() % BLK : BLK, hush = (b / 97u) % 5u == 4u;
        int te = one_in(6u), tv = one_in(6u);
        if (one_in(30u)) {               /* a slot of the chain's, one of the kick's */
            brk_fxslot_t s;
            brk_fxx_t x;
            k = rn() % BRK_FX_SLOTS;
            brk_fx_slot_defaults(&p.slot[k], one_in(3u) ? (one_in(2u) ? FXT_REVERB : FXT_DELAY) : (int)(rn() % BRK_NFXT));
            p.slot[k].on = (uint8_t)!one_in(3u);
            brk_fxx_defaults(&x, p.slot[k].type);
            brk_fx_set_fxx(k, &x);
            brk_fx_slot_defaults(&s, (int)(rn() % BRK_NFXT));
            s.on = (uint8_t)one_in(2u);
            brk_fx_set_kick_slot(rn() % BRK_KFX_SLOTS, &s);
        }
        if (one_in(25u)) {
            p.wet = one_in(2u) ? 1.0f : rf(0, 1);
            p.dj = one_in(2u) ? 0.0f : rf(-1, 1);
            p.flt_target = rf(-1, 1), p.flt_res = rf(0, 0.95f), p.flt_speed = rf(0, 1);
            p.dub_div = (uint8_t)(rn() % BRK_DUB_DIVS), p.dub_fb = rf(0, 0.95f), p.dub_mix = rf(0, 1);
        }
        if (one_in(35u))
            pads ^= 1u << (one_in(2u) ? PAD_FILTER : PAD_DUB);
        if (one_in(40u))
            brk_fx_flt_thru(rn() % 3u);
        if (one_in(40u))
            brk_fx_brk_type(rn() % BRK_DFTS);
        if (one_in(40u))                 /* SPACE: a room, or none */
            brk_fx_sends(one_in(2u) ? rf(0, 1) : 0.0f, one_in(2u) ? rf(0, 1) : 0.0f, rf(0, 1), rn() & 1u);
        if (one_in(50u)) {               /* KILL BREAK's tail, its echo */
            k = one_in(2u);
            brk_fx_tail(k);
            brk_fx_kill_echo(k ? rn() % 5u : 0u);
        }
        if (one_in(20u))
            brk_fx_tempo(bpm = one_in(2u) ? rf(60, 300) : bpm + rf(-1, 1));
        if (one_in(50u))
            dry ^= 1u;
        if (one_in(50u))
            dj = one_in(2u) ? 0.0f : rf(-1, 1);
        if (b % 1500u > 900u && b % 1500u < 960u && one_in(4u))
            brk_fx_overload();
        brk_fx_set(&p);
        for (i = 0; i < n; i++) {
            ph += 0.013f;
            ph = ph > 1.0f ? ph - 1.0f : ph;
            in[i] = hush ? 0.0f : 0.5f * rf(-1, 1);
            echo[i] = te ? in[i] : 0.0f;
            verb[i] = tv ? in[i] : 0.0f;
            kick[i] = hush ? 0.0f : ph < 0.5f ? 0.7f : -0.7f;
            drums[i] = hush ? 0.0f : 0.3f * rf(-1, 1);
            room[i] = l[i] = r[i] = 1e9f;
        }
        brk_fx_late_limit(dry);
#if LB_CPU2K
        if (how == 1)
            brk_fx_pre(in, echo, verb, room, l, r, n, pads);
#endif
        brk_fx_kick_eq(kick, n);
        brk_fx_kick(kick, n, one_in(12u));
#if LB_CPU2K
        if (how == 2)
            brk_fx_pre(in, echo, verb, room, l, r, n, pads);
#endif
        brk_fx_drums_dj(kick, drums, n, dj);
        if (!dry)
            for (i = 0; i < n; i++)
                kick[i] += drums[i];
#if LB_CPU2K
        if (how)
            brk_fx_post(in, echo, verb, dry ? drums : kick, l, r, n);
        else
#endif
            brk_fx_process(in, 0, echo, verb, dry ? drums : kick, l, r, n, pads);
        if (dry)
            brk_fx_add_dry(l, r, kick, kick, n);
        out[b] = mix(mix(1469598103934665603ull, l, n), r, n);
        seen[0]++;
        seen[1] += brk_fx_shed_space() != 0u;
        for (i = 0; i < n && !hush && l[i] == r[i]; i++)
            ;
        seen[2] += i < n;                /* (two sides: an echo, the plate, a stereo slot) */
    }
}
int main(int argc, char **argv)
{
    uint32_t np = argc > 1 ? (uint32_t)atoi(argv[1]) : 24u, nb = argc > 2 ? (uint32_t)atoi(argv[2]) : 2000u, s, b, bad = 0u;
    uint64_t *a = malloc(nb * 8u), *c = malloc(nb * 8u);
    int how;
    if (!a || !c)
        return 2;
    for (s = 1u; s <= np; s++) {
        int fd[3][2];
        for (how = 1; how < 3; how++) {  /* (processes of their own: the chain's state is the file's) */
            if (pipe(fd[how]))
                return 2;
            if (!fork()) {
                const char *q = (const char *)a;
                size_t left = nb * 8u;
                play(s, nb, how, a);
                while (left) {
                    ssize_t w = write(fd[how][1], q, left);
                    if (w <= 0)
                        _exit(1);
                    q += w, left -= (size_t)w;
                }
                _exit(0);
            }
            close(fd[how][1]);
        }
        if (!fork()) {                   /* (and so does one core's: the next programme starts from nothing) */
            play(s, nb, 0, a);
            for (how = 1; how < 3; how++) {
                char *q = (char *)c;
                size_t got = 0u;
                ssize_t w;
                while (got < nb * 8u && (w = read(fd[how][0], q + got, nb * 8u - got)) > 0)
                    got += (size_t)w;
                for (b = 0; b < nb && got == nb * 8u && a[b] == c[b]; b++)
                    ;
                if (b < nb) {
                    printf("FAIL programme %u, block %u: two passes (the first %s the kick's effects) aren't one\n", s, b, how == 1 ? "before" : "after");
                    fflush(stdout);
                    _exit(1);
                }
            }
            if (!seen[1] || seen[2] * 4u < seen[0])
                printf("FAIL programme %u: it tries nothing (%u blocks, %u with SPACE shed, %u in stereo)\n", s, seen[0], seen[1], seen[2]), fflush(stdout), _exit(1);
            _exit(0);
        }
        for (how = 1; how < 3; how++)
            close(fd[how][0]);
        for (how = 0; how < 3; how++) {
            int st = 1;
            (void)wait(&st);
            bad += st != 0;
        }
    }
    printf("test_passes: %u programmes of %u blocks, the chain in two passes and in one: %s\n", np, nb, bad ? "DIFFERENT" : "the same samples");
    return bad != 0u;
}
