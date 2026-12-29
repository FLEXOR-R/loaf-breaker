/* SPDX-License-Identifier: MPL-2.0 */
/* the drums, small (map-drums' prototype): three lanes beside the kick, SNARE, HAT, CLAP, each playing a SOUND: one of
 * the break's own hits (the Slice Map's), a synthesised one, or the player's sample. Platform-free: settings from the
 * main loop, hits at sample offsets in the render. */
#pragma once
#include <stdint.h>
#include "drf.h"
#include "../lb_custom.h"
enum { PV_SNARE, PV_HAT, PV_CLAP, PV_STAB, PERC_VOICES };   /* (PV_STAB: the hat hit open) */
extern const char *const PERC_VOICE_NAME[PERC_VOICES];
typedef struct {
    float level, tune, decay, tone, snap, drive;   /* 0..1 */
} perc_voice_t;
typedef struct {
    perc_voice_t v[PERC_VOICES];
    float volume;
} perc_t;
#define PERC_PRESETS 4u
extern const char *const PERC_PRESET_NAME[PERC_VOICES][PERC_PRESETS];
void perc_preset(perc_voice_t *v, uint32_t voice, uint32_t i);
extern const uint8_t PERC_DEF[PERC_VOICES];
void perc_defaults(perc_t *p);
float perc_tune_hz(uint32_t voice, float tune);
float perc_decay_ms(uint32_t voice, float decay);
void perc_init(void);
void perc_set(const perc_t *p);
enum { PX_DROP, PX_DTIME, PX_DIRT, PX_LIFT, PX_ROOM, PX_FX, PX_PRE, PX_RSV, PX_N };
enum { DIRT_SOFT, DIRT_HARD, DIRT_FOLD, DIRT_BITS, DIRT_N };
extern const char *const DIRT_NAME[DIRT_N];
void perc_set_x(uint32_t voice, const uint8_t *x);
#define PX_SAMPLE 0xA1u                  /* (PX_RSV: the player's sample) */
#define PX_BREAK 0xA2u                   /* (PX_RSV: the break's hit PX_PRE - PP_BRK of its role, round) */
#define PP_BRK 0xE0u
#if LB_BHIT
#define PX_HIT 0xA3u                     /* (PX_RSV: the hit PX_PRE of the drum's role in the break PX_DTIME - 1: the app's to hand over, as a sample
                                          * of the drum's second place, PERC_VOICES + v, its coder's first index above its rate's 16 bits) */
#define PS_N (PERC_VOICES + 2u)
#else
#define PS_N PERC_VOICES
#endif
void perc_set_sample(uint32_t voice, const uint8_t *adpcm, uint32_t len, uint32_t rate);
float perc_sample_ms(float decay);
#define PL_N 24u                         /* (a memory's bytes of its LAB, in set2) */
#define SNL_N 24u
#if !LAY_NO_LAB
void perc_set_lab(uint32_t voice, const uint8_t *l);   /* main loop: a drum's LAB (perc_lab.h), read at the next render; all 0: none */
#endif
#if DRF_BANK
const char *perc_bank_name(uint32_t voice, uint32_t i);   /* (the built-in samples: 5 snares, 3 hats, 2 claps) */
#define PERC_BANK_N(v) ((v) == PV_SNARE ? 5u : (v) == PV_HAT ? 3u : 2u)
#endif
void perc_hit(uint32_t voice);
void perc_render(float *out, uint32_t n, const uint16_t *at, const uint8_t *who, uint32_t nat);
void perc_speed(const float *sp);
void perc_hush(void);                    /* the render's: whatever rings stops at its next block (hits made ahead of their time, nobody's now) */
/* one hit's lows, mids, highs and peak a column, a slice at a time (1: done) */
void perc_pic_start(uint32_t voice, const perc_voice_t *v, uint8_t (*col)[4], uint32_t n, uint32_t ms);
int perc_pic_step(uint32_t ticks);
#if defined LB_BIG && LB_BIG
void perc_rgb(uint32_t voice, const perc_voice_t *v, uint8_t (*col)[4], uint32_t n, uint32_t ms);   /* (the VST's core: in one go) */
#endif
