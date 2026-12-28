/* SPDX-License-Identifier: MPL-2.0 */
/* tests/bank_same.sh: the bank built into the firmware (app/bank_data.h, coded) read by the firmware's own reader (dsp/adpcm.c) against the plain bank
 * made with it (app/build/bank.bin, dsp/adpcm.c's plain decoder): every sample of every break, whole, in chunks of any size as the glide and
 * the split read them, and its second bar alone, in half the memory, wherever it goes there, nothing written outside it. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "adpcm.h"
#include "brk_bank.h"
#include "bank_data.h"

#define ROOM 106496u                     /* (app.h CH_PCM_MAX) */
static uint32_t rnd = 1u;
static uint32_t chance(uint32_t n)
{
    rnd = rnd * 1103515245u + 12345u;
    return (rnd >> 8) % n;
}
static const bank_slot_t *slot(const uint8_t *b, uint32_t size, uint32_t i) { return (const bank_slot_t *)(const void *)(b + 16u + size * i); }

int main(int argc, char **argv)
{
    static int16_t want[1 << 17], got[ROOM + 2u];
    static uint32_t file[1 << 18];
    const uint8_t *plain = (const uint8_t *)file;
    const bank_header_t *h = (const bank_header_t *)(const void *)CH_BANK, *hp = (const bank_header_t *)(const void *)file;
    FILE *f = argc > 1 ? fopen(argv[1], "rb") : 0;
    uint32_t i, k, t, total = 0, bad = 0, coded = 0;
    if (!f || !fread(file, 1, sizeof file, f) || hp->magic != BANK_MAGIC || hp->nslots != h->nslots) {
        printf("bank_same: no plain bank of the same breaks\n");
        return 1;
    }
    for (i = 0; i < h->nslots; i++) {
        const bank_slot_t *s = slot(CH_BANK, CH_BANK_SLOT, i), *p = slot(plain, 168u, i);
        const uint8_t *data = CH_BANK + s->data_off;
        uint32_t mid = (s->len / s->bars) & ~1u, wrong = 0;
        adpcm_state_t st = {0, 0, 0};
        if (s->len != p->len || s->len > ROOM || memcmp(s->name, p->name, 12)) {
            printf("bank_same: slot %u isn't the plain bank's\n", i);
            return 1;
        }
        adpcm_decode(&st, plain + p->data_off, want, p->len);
        for (t = 0; t < 42u; t++) {      /* 0, 1 whole; then chunks: app.c's 2,048, any up to 700, any at all; every other one the second bar */
            uint32_t at = 0, n, lo = 0, room = ROOM, dst = chance(ROOM - s->len + 1u);
            int16_t *g = got + 1;
            adpcm_reader_t r;
            memset(&r, 0, sizeof r);
            r.p = data;
            if (s->rsv & BANK_CODED) {
                memcpy(&r.x, data, 4);
                r.p += 4;
            }
            for (k = 0; k < ROOM + 2u; k++)
                got[k] = (int16_t)chance(65536u);        /* (whatever lay there: the reader looks at what it wrote alone) */
            if (t & 1u) {
                if (s->bars < 2u || mid > ROOM / 2u || s->len - mid > ROOM / 2u)
                    continue;
                at = mid;                /* (its place: the half's start, a break's or a split's A, its end, a split's B, or any) */
                room = ROOM / 2u;
                lo = t & 2u ? room : 0u;
                n = room - (s->len - mid);
                dst = lo + (t % 3u == 0u ? 0u : t % 3u == 1u ? n : chance(n + 1u));
            }
            r.lo = g + lo;
            r.hi = r.lo + room;
            r.d = r.lo + (dst - lo + (at > dst - lo ? (at / room + 1u) * room : 0u) - at) % room;
            got[0] = got[ROOM + 1u] = 0x55;
            if (lo)
                g[lo - 1u] = 0x55;
            else if (room < ROOM)
                g[room] = 0x55;
            for (k = 0; k < s->len; k += n) {
                n = t < 2u ? s->len : t < 4u ? 2048u : 1u + chance(t < 22u ? 700u : 40000u);
                n = n < s->len - k ? n : s->len - k;
                adpcm_read(&r, n);
            }
            for (k = at; k < s->len; k++, total++)
                wrong += g[dst + k - at] != want[k];
            if (got[0] != 0x55 || got[ROOM + 1u] != 0x55 || (lo ? g[lo - 1u] != 0x55 : room < ROOM && g[room] != 0x55))
                wrong++;                 /* (not a sample outside its room) */
            if ((s->rsv & BANK_CODED) && (r.p != data + s->data_len || r.x != 65536u))
                wrong++;                 /* (every word read, none over) */
        }
        coded += s->rsv & BANK_CODED ? s->data_len : 0u;
        bad += wrong;
        if (wrong)
            printf("bank_same: %.12s: %u samples differ\n", s->name, wrong);
    }
    printf("bank_same: %u breaks, %u samples read, %u differ; %u B coded for %u plain\n", h->nslots, total, bad, coded, hp->data_size - 168u * hp->nslots);
    return bad != 0u;
}
