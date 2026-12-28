// SPDX-License-Identifier: MPL-2.0
// (27 Dec 2026) Where the screens' texts are read, on the FM-1 alone: tools/text_pass.py keeps them coded (a byte is a sign, or a pair of two of these
// bytes), hands them about as numbers under 65,536 (a pointer never is one) and puts a call to tx_open where a function begins to read one. No source
// includes this file: the pass compiles it and adds it to the unity's code, with TX_CODE bytes of texts and TX_PAIRS pairs. The simulator has the texts
// as they are.
// What it gives is the text laid out in tx_ring, good until TX_RING - 2 * TX_LONG more bytes have been laid out: the pass says no to a function that keeps
// one longer. The main loop's only (the pass checks it too). Any other pointer, and none, comes back as it is.
#include <stdint.h>
extern const uint8_t tx_code[TX_CODE], tx_pair[TX_PAIRS][2];
static char tx_ring[TX_RING];
static struct { char *text; uint16_t of, at; } tx_last;

const char *tx_open(const char *s) {
    uintptr_t n = (uintptr_t)s;
    unsigned k = 0;
    uint8_t wait[TX_DEEP];
    char *to;
    const uint8_t *c;
    if (n - 1u >= 0xFFFFu) return s;
    if (n == tx_last.of) return tx_last.text;
    if (tx_last.at > TX_RING - TX_LONG) tx_last.at = 0;
    to = tx_last.text = tx_ring + tx_last.at;
    tx_last.of = (uint16_t)n;
    c = tx_code + n;
    for (;;) {
        unsigned b = k ? wait[--k] : *c++, p;
        while (b && (p = (b - 96u) & 255u) < 192u) {   // (32 to 95: the sign itself)
            unsigned then = tx_pair[p][1];
            b = tx_pair[p][0];
            if (!b) {                                  // (a small letter)
                b = then;
                break;
            }
            wait[k++] = (uint8_t)then;
        }
        *to++ = (char)b;
        if (!b) break;
    }
    tx_last.at = (uint16_t)(to - tx_ring);
    return tx_last.text;
}
