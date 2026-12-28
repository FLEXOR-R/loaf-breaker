/* SPDX-License-Identifier: MPL-2.0 */
/* tests/bank_same.sh: the bank built into the firmware (app/bank_data.h, coded) read by the firmware's own reader (dsp/adpcm.c) against the plain bank
 * made with it (app/build/bank.bin, dsp/adpcm.c's plain decoder): every sample of every break, whole, in chunks of any size as the glide and
 * the split read them, and from its second bar alone, nothing before it there to look back at. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "adpcm.h"
#include "brk_bank.h"
#include "bank_data.h"

static uint32_t rnd = 1u;
static uint32_t chance(uint32_t n)
{
    rnd = rnd * 1103515245u + 12345u;
    return (rnd >> 8) % n;
}
static const bank_slot_t *slot(const uint8_t *b, uint32_t size, uint32_t i) { return (const bank_slot_t *)(const void *)(b + 16u + size * i); }

int main(int argc, char **argv)
{
    static int16_t want[1 << 17], got[1 << 17];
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
        const adpcm_reader_t *bar2 = 0;
        if (s->len != p->len || s->len > 1u << 17 || memcmp(s->name, p->name, 12)) {
            printf("bank_same: slot %u isn't the plain bank's\n", i);
            return 1;
        }
        adpcm_decode(&st, plain + p->data_off, want, p->len);
        for (k = 0; k < CH_BANK_NMID; k++)
            if ((uint32_t)(CH_BANK_MID[k].p - data) < s->data_len)
                bar2 = &CH_BANK_MID[k];
        for (t = 0; t < 42u; t++) {      /* 0, 1 whole; then chunks: app.c's 12,288, any up to 700, any at all; every other one the second bar */
            uint32_t at = 0, n;
            adpcm_reader_t r;
            memset(&r, 0, sizeof r);
            r.p = data;
            if (s->rsv & BANK_CODED) {
                memcpy(&r.x, data, 4);
                r.p += 4;
            }
            if (t & 1u) {
                if (!(s->rsv & BANK_CODED) || s->bars < 2u)
                    continue;
                if (!bar2) {
                    printf("bank_same: %.12s: no reader for its second bar\n", s->name);
                    return 1;
                }
                r = *bar2;
                at = mid;
            }
            for (k = 0; k < 1u << 17; k++)
                got[k] = (int16_t)chance(65536u);        /* (whatever lay there: the reader looks at what it wrote alone) */
            for (k = at; at < s->len; at += n) {
                n = t < 2u ? s->len : t < 4u ? 12288u : 1u + chance(t < 22u ? 700u : 40000u);
                n = n < s->len - at ? n : s->len - at;
                adpcm_read(&r, CH_BANK_ODDS, got + at, n);
            }
            for (; k < s->len; k++, total++)
                wrong += got[k] != want[k];
            if ((s->rsv & BANK_CODED) && (r.p != data + s->data_len || r.x != 65536u || r.left))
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
