/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 hacha */
/* RhinoTiger's engine (psy.h): the kick, the rolling FM bass, the percussion, the events (events.c) and an echo.
 *
 * The grid: 24 ticks a beat, so that both the sixteenth (6 ticks) and the sixteenth triplet (4) fall on it. The kick
 * is on a beat's first tick; the bass fills the beat's other sixteenths (K-B-B-B) or its other triplet sixteenths
 * (K-b-b-b-b-b). The two never sound at once: the kick is over before the bass's first note, the bass does not start
 * before it. No side-chain, only places.
 *
 * The percussion: closed hats on the sixteenths (the offbeat eighth left to the open hat), a clap on 2 and 4, a ride
 * on the eighths in some worlds. They come in over the first bars (hats, then the open hat, the clap, the ride) and
 * now and then one sits out a phrase (8 bars). A fill's beat (the bass resting) is a clap roll.
 *
 * The macros (MAIN) lean several things at once, each from its middle (50: the world as it is):
 *   Energy   the events' density, the hats' weak sixteenths, how often a part sits out
 *   Detail   the events' runs (how often, how long, sixteenths or 32nds), the hats' 32nd flams
 *   Dark     the events' families (low and middle against high) and notes (seconds and tritones against fifths
 *            and octaves), the bass's brightness
 *   Drift    how much of the events' loop changes as a phrase begins, how far the bass slowly opens and closes, how
 *            often a break comes on its own
 *
 * The sections (psy.h): the groove; a break, the kick, the bass and the percussion out, the atmos up and the events
 * fewer; its build, a clap roll quickening (quarters, eighths, sixteenths, and an ending: the last beat silent, a
 * breath, or another) under a noise rising, over BUILD's bars (4 unless moved); the drop, on a bar's first beat: a crash, the phrases counted from
 * it, the events' loop drawn anew, and the bass a shade other (another of its colours: its ratio, its bite). A cue
 * (SAVE) acts as the next bar begins; a break on its own comes as a 32-bar block begins (how likely: Drift and
 * BREAKS), GAP bars after the last drop at least, and lasts BREAK's bars or the world's (then builds and drops on its
 * own); a cued one waits for a build's cue.
 *
 * The atmos: a held chord of three notes over the root (fifths and the octave; at high Dark a second and a tritone),
 * each a little apart left and right and lightly frequency-modulated, and a band of noise wandering (Air). Quiet under
 * the groove as the world has it, up in a break, back down after the drop.
 *
 * Memory (the device's pool, 336 KB): the template's 68 KB, the echo's 64 KB, the effects' buffer 128 KB (fx.c): about
 * 76 KB left. What changes slowly is worked out as a block begins (coefs()), not every sample. */
#define TPB PS_TPB                     /* ticks a beat */
#define TPBAR (4u * TPB)
#include "psy.h"
#include "fastmath.h"
#include "plat.h"                     /* PLAT_POOL: the big buffers in the pool on the device */

#define NTURN 5u                       /* the bass's turns (TURN) */

typedef struct {
    const char *name;
    float bpm;
    int root;                          /* MIDI note of the bass (and the kick's tuning) */
    /* the bass: K-B-B-B, and now and then a phrase of another shape (a gallop, K-.-B-B, may sit better, a little more
     * of it; an offbeat, K-.-B-., too); triplets one bar only, a touch (the user: "there may be some, but rare"; a
     * phrase of them, too much). How often each comes, counted: tools/stats.c */
    uint8_t trip;                      /* % of phrases with a bar of sixteenth triplets (K-b-b-b-b-b): its 4th or 8th */
    uint8_t gallop, off;               /* % of phrases in a gallop, an offbeat */
    uint8_t bk[PS_NBUILD - 1];         /* the builds' leaning (AUTO): ROLL, KICK, FILTER, TRIPLET, STUTTER, POLY, SINK,
                                        * FAKE, HALF, ACID, STAIRS, GATE, out of their sum */
    uint8_t turn;                      /* % of phrases whose end the bass turns (leaves the root for a few notes) */
    uint8_t tk[NTURN];                 /* the turns' leaning: STEP, FALL, CLIMB, FIFTH, JUMP (TURN), out of their sum */
    uint8_t skip, jump;                /* % of notes resting (a stutter), jumping (an octave or a fifth up) */
    float ratio;                       /* the bass's modulator to carrier */
    float index, index_ms;             /* the modulation at the note's start, and how fast it falls (ms to 1/e) */
    float floor;                       /* the modulation it falls to */
    float gate;                        /* the note's length, of its step */
    float drive;
    float kick_len;                    /* the kick's length, of the bass's step */
    float kick_bright;                 /* its punch and click, of Punch's */
    /* the percussion */
    float hat_ms, open_ms;             /* the closed and the open hat's decay (ms to 1/e) */
    float hat_hp;                      /* the hats' high-pass, 0..1 (higher: thinner) */
    float clap_hz;                     /* the clap's band */
    uint8_t ride;                      /* a ride on the eighths */
    /* the events (events.c) */
    uint8_t ev_density;                /* recipes in the 4-bar loop */
    uint8_t ev_low, ev_mid;            /* % of them low (dive, growl) and middle (zap, gurgle); the rest high */
    uint8_t ev_runs;                   /* % of them runs */
    /* the atmos and the sections */
    float atmos;                       /* the atmos under the groove, of its level in a break */
    uint8_t brk;                       /* a break's bars when it comes on its own */
    /* the line (line.c) */
    float line;                        /* the share of phrases it plays (0: none) */
    float line_dens;                   /* its steps on, of the most */
    int8_t line_oct;                   /* its register over the root, semitones */
    uint8_t line_range;                /* how far its notes go up, semitones */
    uint8_t line_chrom, line_slide;    /* % of steps creeping a semitone, sliding to the next */
    float line_ratio, line_index, line_ms;   /* its FM: ratio, the modulation and its fall (ms to 1/e) */
    float line_gate;                   /* its notes' length, of their step */
    float line_wah;                    /* the modulation swinging with the note, 0..1 */
    /* ROCKET TIGER: the Ukrainian worlds */
    const int8_t *scale;               /* the line's and the riff's scale (0: Phrygian, as RhinoTiger's) */
    uint8_t folk;                      /* % of riffs that are a song's cell (FOLK), on the sixteenths */
    uint8_t songs;                     /* which songs (FOLK's bits) */
} world_t;

/* ROCKET TIGER: the songs the riff takes up: each one's first bar as a cell of sixteenths, semitones from the world's root
 * (the song's tonic; minor) */
typedef struct { const char *name; uint8_t len; int8_t n[8]; } folk_t;
enum { F_SHCHEDRYK, F_NOVA_RADIST, F_KOLIADNYTSIA, F_SHCHEDRIVOCHKA, F_ZOZULENKA, F_PODOLIANOCHKA, FOLK_N };
static const folk_t FOLK[FOLK_N] = {
    {"ЩЕДРИК", 4, {3, 2, 3, 0}},                             /* (Leontovych) B-flat A B-flat G in G minor */
    {"НОВА РАДІСТЬ СТАЛА", 8, {0, 0, 0, 3, 2, 0, -1, 0}},    /* A A A C B A G-sharp A in A minor */
    {"КОЛЯД, КОЛЯД, КОЛЯДНИЦЯ", 8, {2, 2, 2, 0, -2, -2, 3, 3}},   /* A A A G F F B-flat B-flat over G (Homin, p. 138) */
    {"ЩЕДРІВОЧКА ЩЕДРУВАЛА", 6, {2, 2, 2, 0, -2, 3}},        /* the same chant, its end held (Homin, p. 141) */
    {"ОЙ СИВАЯ ТА Й ЗОЗУЛЕНЬКА", 8, {0, 7, 7, 7, 5, 3, 2, 0}},   /* G D D D C B-flat A G in G minor */
    {"ПОДОЛЯНОЧКА", 8, {0, 3, 7, 7, 5, 7, 8, 7}},            /* D F A A G A B-flat A in D minor */
};
#define FB(x) (1u << (x))

/* ROCKET PUMA: the songs written in FM1 Pocket's composer, a block behind the marker RKPUMA-SONGS-001 that the app
 * rewrites in a built package (hitech_bank.js's patchMarked): one tempo for them all (the worlds keep it), and up to
 * PUMA_SONGS, each bound to a world (its arrangement: the world's sound and groove), in its own key and scale (the bass,
 * the line, the arps and the riff take them up) and a way: LEAD the song as the line, RIFF its first bar (up to 8
 * sixteenths) as the riff, BOTH 8 bars of each. A song's steps are sixteenths: semitones from its tonic, PUMA_REST a rest,
 * PUMA_TIE the note before held on. res[0], res[1]: the bars where the song may be broken off (a verse's end, the chorus's
 * start: the composer's ||), besides its end; 0 none. The screen names a world by its song */
#include "puma_cfg.h"
#if ROCKET_PUMA
#define PUMA_SONGS 8u
#define PUMA_STEPS 256u
#define PUMA_REST (-128)
#define PUMA_TIE 127
enum { PUMA_LEAD, PUMA_RIFF, PUMA_BOTH };
typedef struct { char name[16]; uint8_t world, mode, len_lo, len_hi, key, scale, res[2]; int8_t n[PUMA_STEPS]; } puma_song_t;
typedef struct { uint8_t magic[16], count, bpm, res[2]; puma_song_t s[PUMA_SONGS]; } puma_block_t;
static const puma_block_t *volatile puma_p;
static const puma_song_t *puma_song_for(int w)   /* the song written for world w, if one is */
{
    const puma_block_t *b = puma_p;
    uint32_t k, n = b->count < PUMA_SONGS ? b->count : PUMA_SONGS;
    for (k = 0; k < n; k++)
        if (b->s[k].world == (uint8_t)w && (b->s[k].len_lo | b->s[k].len_hi))
            return &b->s[k];
    return 0;
}
static int puma_root(const puma_song_t *ps) { return 26 + (ps->key % 12 + 10) % 12; }   /* (D1 .. C#2, the bass's) */
static float puma_bpm(void) { uint8_t b = puma_p->bpm; return b >= 100u && b <= 220u ? (float)b : 150.0f; }
#include "puma_songs.h"                 /* (static const puma_block_t PUMA_BLOCK: tools/make_puma.py's) */
/* (a volatile pointer: read at run time, so no read of the block is worked out from the bytes built in) */
static const puma_block_t *volatile puma_p = &PUMA_BLOCK;
#endif

/* the scales the line and the riff walk */
static const int8_t SC_UA_DORIAN[7] = {0, 2, 3, 6, 7, 9, 10};    /* the Ukrainian Dorian: minor, its fourth raised */
static const int8_t SC_HARM_MINOR[7] = {0, 2, 3, 5, 7, 8, 11};   /* the harmonic minor (the Cossack songs' leading note) */
static const int8_t SC_PHRYG_DOM[7] = {0, 1, 4, 5, 7, 8, 10};    /* Phrygian dominant (the Carpathians' and the Danube's) */
#if ROCKET_PUMA
static const int8_t SC_NAT_MINOR[7] = {0, 2, 3, 5, 7, 8, 10}, SC_MAJOR[7] = {0, 2, 4, 5, 7, 9, 11};
static const int8_t *puma_scale(const puma_song_t *ps)   /* a song's scale: minor, major, harmonic minor, Ukrainian
                                                          * Dorian, Phrygian dominant */
{
    static const int8_t *const SC[5] = {SC_NAT_MINOR, SC_MAJOR, SC_HARM_MINOR, SC_UA_DORIAN, SC_PHRYG_DOM};
    return SC[ps->scale % 5u];
}
#endif

/* the eight worlds, slow and wet to fast and fine (notes/psytrance.md 6) */
static world_t W[PS_NWORLD] = {          /* (in RAM: FM1 Pocket's GROOVE may rewrite them, groove_apply) */
    /* low and muffled, a soft stuttering bass, wet clicks, a thick murmur */
    {.name = "POLISSIA", .scale = SC_UA_DORIAN, .folk = 30, .songs = FB(F_PODOLIANOCHKA) | FB(F_ZOZULENKA), .bpm = 145, .root = 29, .gallop = 20, .off = 15, .bk = {25, 15, 30, 5, 10, 5, 10, 10, 15, 15, 5, 5}, .skip = 9,
     .turn = 35, .tk = {40, 30, 10, 10, 10},
     .ratio = 1.0f, .index = 1.8f, .index_ms = 22, .floor = 0.2f, .gate = 0.82f, .drive = 1.1f, .kick_len = 1.0f, .kick_bright = 0.5f,
     .hat_ms = 18, .open_ms = 70, .hat_hp = 0.70f, .clap_hz = 900,
     .ev_density = 6, .ev_low = 35, .ev_mid = 45, .ev_runs = 10, .atmos = 0.8f, .brk = 16,
     .line = 0.1f, .line_dens = 0.25f, .line_oct = 24, .line_range = 7, .line_chrom = 30, .line_slide = 30,
     .line_ratio = 1.0f, .line_index = 1.5f, .line_ms = 60, .line_gate = 0.6f, .line_wah = 0.3f},
    /* deep and long, a thick low bass, a growl now and then, sinking sounds, a dark swell; long breaks */
    {.name = "CHORNOZEM", .scale = SC_HARM_MINOR, .folk = 0, .bpm = 148, .root = 28, .gallop = 15, .off = 15, .bk = {25, 15, 30, 5, 10, 5, 10, 10, 15, 15, 5, 5},
     .turn = 40, .tk = {40, 40, 15, 0, 5},
     .ratio = 0.5f, .index = 2.6f, .index_ms = 18, .floor = 0.3f, .gate = 0.8f, .drive = 1.5f, .kick_len = 1.0f, .kick_bright = 0.7f,
     .hat_ms = 14, .open_ms = 60, .hat_hp = 0.78f, .clap_hz = 1000,
     .ev_density = 4, .ev_low = 55, .ev_mid = 30, .ev_runs = 10, .atmos = 0.55f, .brk = 24,
     .line = 0.35f, .line_dens = 0.3f, .line_oct = 12, .line_range = 5, .line_chrom = 50, .line_slide = 50,
     .line_ratio = 1.5f, .line_index = 3.0f, .line_ms = 120, .line_gate = 0.9f, .line_wah = 0.2f},
    /* cold dark psy: hard, short sixteenths, a short phrase creeping in semitones, lasers, a thin band of noise */
    {.name = "KHOLODNYI YAR", .scale = 0, .folk = 0, .bpm = 152, .root = 30, .gallop = 15, .off = 10, .bk = {25, 25, 20, 5, 10, 10, 5, 10, 10, 10, 10, 10},
     .turn = 50, .tk = {45, 35, 15, 0, 5},
     .ratio = 1.0f, .index = 3.2f, .index_ms = 14, .floor = 0.35f, .gate = 0.72f, .drive = 1.6f, .kick_len = 0.95f, .kick_bright = 1.0f,
     .hat_ms = 14, .open_ms = 55, .hat_hp = 0.80f, .clap_hz = 1100,
     .ev_density = 5, .ev_low = 30, .ev_mid = 55, .ev_runs = 15, .atmos = 0.2f, .brk = 16,
     .line = 0.6f, .line_dens = 0.35f, .line_oct = 24, .line_range = 4, .line_chrom = 70, .line_slide = 10,
     .line_ratio = 3.0f, .line_index = 2.5f, .line_ms = 25, .line_gate = 0.45f},
    /* bouncing: the bass jumps now and then, a talking FM line, gurgles; sudden turns */
    {.name = "VERTEP", .scale = SC_UA_DORIAN, .folk = 60, .songs = FB(F_SHCHEDRYK) | FB(F_NOVA_RADIST) | FB(F_KOLIADNYTSIA) | FB(F_SHCHEDRIVOCHKA), .bpm = 156, .root = 31, .trip = 25, .gallop = 25, .off = 10, .bk = {20, 20, 15, 20, 10, 15, 5, 10, 10, 15, 15, 10}, .jump = 12,
     .turn = 65, .tk = {10, 10, 25, 25, 30},
     .ratio = 1.0f, .index = 3.0f, .index_ms = 16, .floor = 0.3f, .gate = 0.6f, .drive = 1.4f, .kick_len = 0.9f, .kick_bright = 1.2f,
     .hat_ms = 12, .open_ms = 50, .hat_hp = 0.82f, .clap_hz = 1300,
     .ev_density = 7, .ev_low = 20, .ev_mid = 60, .ev_runs = 20, .atmos = 0.1f, .brk = 8,
     .line = 0.7f, .line_dens = 0.45f, .line_oct = 24, .line_range = 9, .line_chrom = 20, .line_slide = 35,
     .line_ratio = 1.0f, .line_index = 4.0f, .line_ms = 40, .line_gate = 0.6f, .line_wah = 0.8f},
    /* heavy, a distorted bass, a long dragging phrase, groans; big breaks */
    {.name = "DNIPRO", .scale = SC_HARM_MINOR, .folk = 0, .bpm = 160, .root = 28, .gallop = 15, .off = 10, .bk = {25, 25, 20, 5, 10, 5, 10, 10, 15, 15, 5, 10},
     .turn = 45, .tk = {35, 45, 15, 5, 0},
     .ratio = 1.0f, .index = 3.6f, .index_ms = 20, .floor = 0.45f, .gate = 0.75f, .drive = 2.2f, .kick_len = 1.0f, .kick_bright = 1.1f,
     .hat_ms = 14, .open_ms = 55, .hat_hp = 0.78f, .clap_hz = 1000,
     .ev_density = 9, .ev_low = 50, .ev_mid = 35, .ev_runs = 15, .atmos = 0.25f, .brk = 16,
     .line = 0.6f, .line_dens = 0.25f, .line_oct = 12, .line_range = 6, .line_chrom = 50, .line_slide = 60,
     .line_ratio = 2.0f, .line_index = 3.5f, .line_ms = 200, .line_gate = 1.0f, .line_wah = 0.1f},
    /* tight, a short metallic repeat, the staircases begin; now and then a bar of triplets */
    {.name = "TRYPILLIA", .scale = SC_PHRYG_DOM, .folk = 0, .bpm = 168, .root = 29, .trip = 40, .gallop = 15, .off = 5, .bk = {20, 20, 15, 20, 10, 15, 5, 10, 5, 15, 10, 15},
     .turn = 55, .tk = {25, 25, 20, 15, 15},
     .ratio = 2.0f, .index = 2.8f, .index_ms = 11, .floor = 0.3f, .gate = 0.72f, .drive = 1.5f, .kick_len = 0.93f, .kick_bright = 1.1f,
     .hat_ms = 11, .open_ms = 45, .hat_hp = 0.85f, .clap_hz = 1300, .ride = 1,
     .ev_density = 8, .ev_low = 20, .ev_mid = 45, .ev_runs = 30, .atmos = 0.1f, .brk = 8,
     .line = 0.7f, .line_dens = 0.4f, .line_oct = 36, .line_range = 5, .line_chrom = 30, .line_slide = 5,
     .line_ratio = 3.5f, .line_index = 2.5f, .line_ms = 18, .line_gate = 0.5f},
    /* bright hi-tech: clean sixteenths, a bright metallic lead, staircases flying left and right; short breaks */
    {.name = "ZHAR-PTYTSIA", .scale = SC_UA_DORIAN, .folk = 35, .songs = FB(F_SHCHEDRYK) | FB(F_ZOZULENKA) | FB(F_PODOLIANOCHKA), .bpm = 176, .root = 30, .gallop = 10, .off = 5, .bk = {20, 25, 10, 20, 15, 10, 5, 10, 5, 10, 15, 15},
     .turn = 60, .tk = {10, 15, 20, 25, 30},
     .ratio = 2.0f, .index = 2.4f, .index_ms = 9, .floor = 0.25f, .gate = 0.76f, .drive = 1.3f, .kick_len = 0.92f, .kick_bright = 1.2f,
     .hat_ms = 10, .open_ms = 40, .hat_hp = 0.88f, .clap_hz = 1500, .ride = 1,
     .ev_density = 9, .ev_low = 10, .ev_mid = 40, .ev_runs = 35, .atmos = 0.05f, .brk = 8,
     .line = 0.6f, .line_dens = 0.4f, .line_oct = 36, .line_range = 12, .line_slide = 15,
     .line_ratio = 2.0f, .line_index = 2.0f, .line_ms = 30, .line_gate = 0.6f},
    /* fast and fine: the detail in the line's fragments and the events, the densest; changing all the time */
    {.name = "HOPAK", .scale = SC_HARM_MINOR, .folk = 30, .songs = FB(F_KOLIADNYTSIA) | FB(F_NOVA_RADIST), .bpm = 186, .root = 31, .gallop = 5, .off = 5, .bk = {20, 25, 5, 20, 15, 10, 5, 10, 5, 10, 15, 20},
     .turn = 65, .tk = {15, 15, 20, 20, 30},
     .ratio = 2.0f, .index = 2.2f, .index_ms = 8, .floor = 0.25f, .gate = 0.7f, .drive = 1.3f, .kick_len = 0.9f, .kick_bright = 1.3f,
     .hat_ms = 8, .open_ms = 35, .hat_hp = 0.90f, .clap_hz = 1700, .ride = 1,
     .ev_density = 14, .ev_low = 10, .ev_mid = 35, .ev_runs = 50, .brk = 4,
     .line = 0.8f, .line_dens = 0.55f, .line_oct = 36, .line_range = 12, .line_chrom = 20,
     .line_ratio = 3.0f, .line_index = 2.2f, .line_ms = 12, .line_gate = 0.4f},
};

/* FM1 Pocket's GROOVE: the worlds' numbers, rewritten in a built package by the app (hitech_bank.js's patchMarked), a
 * block behind the marker RKGROOVE-WORLD01: for each world GR_NF values in GR's order, 0x7FFF where the world keeps
 * its own. Put over W as the engine starts (groove_apply). Kinds: a byte, a signed byte, a whole number, a float as it
 * is, a float in hundredths, the scale (0 Phrygian, 1 Ukrainian Dorian, 2 harmonic minor, 3 Phrygian dominant). */
#define GR_NF 64u
#define GR_KEEP 0x7FFF
typedef struct { uint8_t magic[16]; uint16_t nf, nw; int16_t v[PS_NWORLD * GR_NF]; } groove_block_t;
static const groove_block_t GROOVE_RAW __attribute__((used, aligned(4))) = {
    {'R', 'K', 'G', 'R', 'O', 'O', 'V', 'E', '-', 'W', 'O', 'R', 'L', 'D', '0', '1'}, GR_NF, PS_NWORLD,
    {[0 ... PS_NWORLD * GR_NF - 1] = GR_KEEP}};
static const groove_block_t *volatile groove_p = &GROOVE_RAW;   /* (read at run time, never folded at build time) */
enum { GT_U8, GT_I8, GT_INT, GT_F1, GT_F100, GT_SCALE };
typedef struct { uint16_t off; uint8_t t; } gf_t;
#define GF(f, t) {(uint16_t)__builtin_offsetof(world_t, f), t}
#define GFA(f, i) {(uint16_t)(__builtin_offsetof(world_t, f) + (i)), GT_U8}
static const gf_t GR[] = {
    GF(bpm, GT_F1), GF(root, GT_INT), GF(trip, GT_U8), GF(gallop, GT_U8), GF(off, GT_U8),
    GFA(bk, 0), GFA(bk, 1), GFA(bk, 2), GFA(bk, 3), GFA(bk, 4), GFA(bk, 5), GFA(bk, 6), GFA(bk, 7), GFA(bk, 8), GFA(bk, 9), GFA(bk, 10), GFA(bk, 11),
    GF(turn, GT_U8), GFA(tk, 0), GFA(tk, 1), GFA(tk, 2), GFA(tk, 3), GFA(tk, 4), GF(skip, GT_U8), GF(jump, GT_U8),
    GF(ratio, GT_F100), GF(index, GT_F100), GF(index_ms, GT_F1), GF(floor, GT_F100), GF(gate, GT_F100), GF(drive, GT_F100),
    GF(kick_len, GT_F100), GF(kick_bright, GT_F100),
    GF(hat_ms, GT_F1), GF(open_ms, GT_F1), GF(hat_hp, GT_F100), GF(clap_hz, GT_F1), GF(ride, GT_U8),
    GF(ev_density, GT_U8), GF(ev_low, GT_U8), GF(ev_mid, GT_U8), GF(ev_runs, GT_U8), GF(atmos, GT_F100), GF(brk, GT_U8),
    GF(line, GT_F100), GF(line_dens, GT_F100), GF(line_oct, GT_I8), GF(line_range, GT_U8), GF(line_chrom, GT_U8), GF(line_slide, GT_U8),
    GF(line_ratio, GT_F100), GF(line_index, GT_F100), GF(line_ms, GT_F1), GF(line_gate, GT_F100), GF(line_wah, GT_F100),
    GF(folk, GT_U8), GF(songs, GT_U8), GF(scale, GT_SCALE)};
_Static_assert(sizeof GR / sizeof GR[0] <= GR_NF, "GROOVE's fields");
static void groove_apply(void)
{
    const groove_block_t *b = groove_p;
    uint32_t w, f;
    if (b->nf != GR_NF || b->nw != PS_NWORLD) return;
    for (w = 0; w < PS_NWORLD; w++)
        for (f = 0; f < sizeof GR / sizeof GR[0]; f++) {
            int v = b->v[w * GR_NF + f];
            uint8_t *p = (uint8_t *)&W[w] + GR[f].off;
            if (v == GR_KEEP) continue;
            switch (GR[f].t) {
            case GT_U8: *p = (uint8_t)(v < 0 ? 0 : v > 255 ? 255 : v); break;
            case GT_I8: *(int8_t *)p = (int8_t)(v < -127 ? -127 : v > 127 ? 127 : v); break;
            case GT_INT: *(int *)(void *)p = v; break;
            case GT_F1: *(float *)(void *)p = (float)v; break;
            case GT_F100: *(float *)(void *)p = (float)v * 0.01f; break;
            default: {
                static const int8_t *const SCL[4] = {0, SC_UA_DORIAN, SC_HARM_MINOR, SC_PHRYG_DOM};
                *(const int8_t **)(void *)p = SCL[v & 3];
            }
            }
        }
}

const char *ps_world_name(int w)
{
#if ROCKET_PUMA
    static char nm[PUMA_SONGS][17];    /* (PUMA: its song's name) */
    const puma_song_t *ps = puma_song_for((int)((unsigned)w % PS_NWORLD));
    if (ps && ps->name[0]) {
        uint32_t k = (unsigned)w % PS_NWORLD % PUMA_SONGS, i;
        for (i = 0; i < 16u && ps->name[i]; i++)
            nm[k][i] = ps->name[i];
        nm[k][i] = 0;
        return nm[k];
    }
#endif
    return W[(unsigned)w % PS_NWORLD].name;
}

/* the parameters */
static const ps_param_t PAR[P_NPARAMS] = {
    {"ENERGY", 0, 100, 50}, {"DETAIL", 0, 100, 50}, {"DARK", 0, 100, 50}, {"DRIFT", 0, 100, 50},
    {"TEMPO", -20, 20, 0}, {"ROOT", -5, 6, 0}, {"FILLS", 0, 4, 3}, {"SIT OUT", 0, 100, 25},
    {"LEVEL", 0, 100, 80}, {"TUNE", -6, 6, 0}, {"DRIVE", 0, 100, 50}, {"PUNCH", 0, 100, 50},
    {"LEVEL", 0, 100, 80}, {"BITE", 0, 100, 50}, {"LENGTH", 0, 100, 50}, {"DRIVE", 0, 100, 50},
    {"LEVEL", 0, 100, 80}, {"HATS", 0, 100, 50}, {"TONE", 0, 100, 50}, {"CLAP", 0, 100, 50},
    {"LEVEL", 0, 100, 80}, {"DENSITY", 0, 100, 50}, {"RUNS", 0, 100, 50}, {"ECHO", 0, 100, 50},
    {"LEVEL", 0, 100, 50}, {"FEEDBACK", 0, 90, 42}, {"TONE", 0, 100, 50}, {"TIME", 0, 3, 0},
    {"LEVEL", 0, 100, 70}, {"COLOUR", 0, 100, 50}, {"AIR", 0, 100, 50}, {"WASH", 0, 100, 50},
    {"LEVEL", 0, 100, 70}, {"DENSITY", 0, 100, 50}, {"LENGTH", 0, 100, 50}, {"MUTATE", 0, 100, 50},
    {"BREAKS", 0, 100, 50}, {"LENGTH", 0, 4, 0}, {"LENGTH", 0, 2, 1}, {"GAP", 0, 3, 1},
    {"RANGE", 0, 100, 50}, {"SLIDE", 0, 100, 50}, {"BITE", 0, 100, 50}, {"DECAY", 0, 100, 50},
    {"SEND", 0, 100, 0}, {"SEND", 0, 100, 50},
    {"DECAY", 0, 100, 50}, {"DECAY", 0, 100, 50}, {"OPEN", 0, 100, 50}, {"DRIVE", 0, 100, 0},
    {"PITCH", -12, 12, 0}, {"SPREAD", 0, 100, 50}, {"MOTION", 0, 100, 50}, {"DEPTH", 0, 100, 50},
    {"MORPH", 0, 100, 40},
    {"MODE", 0, PS_NLBMODE - 1, 1}, {"LEVEL", 0, 100, 70}, {"OCTAVE", -1, 1, 0}, {"DENSITY", 0, 100, 50},
    {"DENSITY", 0, 100, 50}, {"MUTATE", 0, 100, 50}, {"JUMP", 0, 100, 50}, {"HOLD", 0, 100, 30},
    {"TONE", 0, 100, 40}, {"DECAY", 0, 100, 35}, {"MOD", 0, 100, 0}, {"DRIVE", 0, 100, 50},
    {"RIFF", 0, 100, 50}, {"SWAP", 0, 100, 40}, {"DENSITY", 0, 100, 50}, {"MUTATE", 0, 100, 50},
#if ROCKET_HITIGER
    {"PROG", 0, 4, 1}, {"TURN", 0, 100, 60}, {"OCTAVE", 0, 2, 2}, {"STAB", 0, 100, 70},
    {"LEVEL", 0, 100, 75}, {"CUTOFF", 0, 100, 35}, {"RESO", 0, 100, 85}, {"SPLASH", 0, 100, 70},
    {"INSTR", 0, 4, 1}, {"PRESET", 0, 7, 0}, {"GLIDE", 0, 100, 20}, {"LEVEL", 0, 100, 70},
    {"WAVE", 0, 100, 50}, {"DETUNE", 0, 100, 17}, {"FOLD", 0, 100, 50}, {"DRIVE", 0, 100, 40},
    {"CUTOFF", 0, 100, 70}, {"RESO", 0, 100, 30}, {"ENV", 0, 100, 35}, {"DECAY", 0, 100, 50},
    {"KICK", 0, 100, 50}, {"BASS", 0, 100, 50}, {"SYNTH", 0, 100, 50}, {"ACID", 0, 100, 50},
    {"X", 0, 100, 50}, {"Y", 0, 100, 50}, {"MODE", 0, 3, 0}, {"AMOUNT", 0, 100, 0},
    {"AGE", 0, 3, 2}, {"DEPTH", 0, 100, 60}, {"ARC", 0, 3, 1}, {"MELODY", 0, 100, 60},
    {"PERC", 0, 100, 50}, {"EVENTS", 0, 100, 50}, {"ATMOS", 0, 100, 50}, {"LINE", 0, 100, 50},
#endif
#if ROCKET_R10
    {"SPLIT", 0, 3, 1}, {"BUBBLE 1", 0, 100, 78}, {"BUBBLE 2", 0, 100, 72}, {"AGE", 0, 3, 2},
    {"ACID", 0, 100, 65}, {"CUTOFF", 0, 100, 40}, {"LFO", 0, 7, 1}, {"DEPTH", 0, 100, 70},
#endif
};
static const uint8_t BREAK_BARS[5] = {0, 4, 8, 16, 32};   /* P_BREAK_LEN (0: the world's) */
static const uint8_t BUILD_BARS[3] = {2, 4, 8};           /* P_BUILD_LEN */
static const uint8_t GAP_BARS[4] = {32, 64, 96, 128};     /* P_GAP */
const char *ps_phase_name(int p, int v)
{
    static const char *const BRK[5] = {"WORLD", "4", "8", "16", "32"}, *const BLD[3] = {"2", "4", "8"},
                             *const GAP[4] = {"32", "64", "96", "128"};
    if (p == P_BREAKS)
        return v <= 0 ? "CUED" : 0;
    if (p == P_BREAK_LEN)
        return BRK[v < 0 ? 0 : v > 4 ? 4 : v];
    if (p == P_BUILD_LEN)
        return BLD[v < 0 ? 0 : v > 2 ? 2 : v];
    if (p == P_GAP)
        return GAP[v < 0 ? 0 : v > 3 ? 3 : v];
    return 0;
}
static volatile int16_t par[P_NPARAMS];
const ps_param_t *ps_param(int p) { return &PAR[(unsigned)p % P_NPARAMS]; }
int ps_get(int p) { return par[(unsigned)p % P_NPARAMS]; }
void ps_set(int p, int v)
{
    const ps_param_t *d = ps_param(p);
    par[(unsigned)p % P_NPARAMS] = (int16_t)(v < d->lo ? d->lo : v > d->hi ? d->hi : v);
}
static const uint8_t ECHO_TICKS[4] = {18, 12, 16, 9};   /* a dotted eighth, an eighth, a triplet quarter, a dotted sixteenth */
static const char *const ECHO_TIME_NAME[4] = {"3/16", "1/8", "1/4T", "3/32"};
const char *ps_echo_time_name(int v) { return ECHO_TIME_NAME[(unsigned)v % 4u]; }

ps_ui_t ps_ui;

static volatile int want_world, want_play;
static volatile uint32_t restart_n;    /* restarts asked for, counted */
static uint32_t restart_seen;
static volatile float ext_bpm;         /* a MIDI clock's tempo (0: the world's) */
static volatile float auto_bpm;        /* AUTO PLAY's tempo (0: the world's), its root (0: the world's), and the world */
static volatile int auto_root;         /* and the root it takes as a drop's bar begins (1 + world, the root << 8; 0: none) */
static volatile uint32_t stage;
#if ROCKET_PUMA
static volatile uint32_t puma_wait;    /* a world staged: its build waits for the melody's end (or a break written in it) */
#endif
static int world, playing;

typedef struct {
    float e, d, tau, tn;               /* exp(-t / tau) now; a sample's step; the tau it was made for; the t next */
} dec_t;
static struct {
    float tick_len, next;              /* samples a tick, and samples to the next */
    uint32_t tick;                     /* ticks since PLAY */
    /* the kick */
    float k_t, k_ph;                   /* seconds since it struck (< 0: silent), its phase (turns) */
    float k_len;
    /* the bass */
    float b_t, b_gate;                 /* seconds since the note, how long it is held */
    float b_cph, b_mph, b_inc;         /* carrier and modulator phase (turns), the carrier's step */
    float lp;                          /* the bass's one-pole low-pass */
    float drift;                       /* the slow movement: 0..1 over 16 bars */
    /* the percussion: each a hit's age (s, < 0 silent) and level */
    float h_t, h_v, o_t, o_v, c_t, c_v, r_t, r_v;
    /* their decays, each a level multiplied down sample by sample (its step taken as it strikes: no exp a sample) */
    float h_e, h_d, o_e, o_d, r_e, r_d, x_e, x_d;
    float c_e, c_d, c_bd, c_u;         /* the clap's: now, the tail's step, a burst's step, the burst's age last */
    uint8_t c_tail;                    /* its tail begun */
    float h_hp1, h_hp2, h_x1, h_x2;    /* the hats' two one-pole high-passes (shared by closed and open) */
    float c_low, c_band;               /* the clap's band-pass (state variable) */
    float r_ph[3];                     /* the ride's partials */
    const float *k_ty;                 /* the kick's type, taken as it strikes (KICK_TYPE) */
    float k_mph;                       /* KNOCK's modulator */
    uint32_t k_nz;                     /* CRACK's noise: its own dice */
    dec_t k_dfall, k_dbody, k_dfm, k_dnz;   /* the kick's decays (dec: its pitch's fall, its body, KNOCK's, CRACK's) */
    dec_t b_didx, b_dblip;             /* the bass's: its index closing, SNAP's */
    float k_nb, k_nl;                  /* (rounded, and its last sample: the lows taken off) */
    float k_dr, k_cmp;                 /* its drive (the type's, DRIVE's), and the level keeping its peak */
    float h_k, o_k, c_k, r_k;          /* each one's decay, of the world's: its type's, taken as it strikes */
    float h_a, o_a;                    /* the hats' attack (s; SEED's), taken as they strike */
    float p_bead, p_bt;                /* SEED's grain: on or low now and then, smoothed to it */
    float p_sw, p_slow, p_sband;       /* SEED's band: its weight (moving to it), its filter */
    uint32_t p_bc;
    float p_w[4];                      /* the percussion's source, moving to its type's: noise, metal, grit; its level */
    float p_ph[6], p_nh;               /* TIN's six squares; GRIT's noise held, */
    uint32_t p_hc;                     /* its count */
    uint32_t rng;
    uint8_t out;                       /* the part sitting out this phrase: 0 none, 1 hats, 2 open, 3 clap, 4 ride */
    uint8_t pat;                       /* the bass's shape this phrase: 0 K-B-B-B, 1 a gallop (K-.-B-B), 3 an offbeat
                                        * (K-.-B-.); 2 triplets (a bar's: bass_pat()) */
    uint8_t trip_at;                   /* the phrase's bar of triplets (3 or 7; 255: none) */
    uint8_t kit_pat, kit_bars;         /* the kit's shape over the groove's (s.pat's values), its bars to go (0: none) */
    uint8_t shape_was;                 /* GROOVE's ALGORITHM as the last bar began (turned: the kit's shape gone) */
    uint8_t turn;                      /* the bass's turn at the phrase's end (1 + its row of TURN; 0: none) */
    uint8_t kf, kf_bars;               /* the phrase's kick twist at its end (KF_*), BARE's bars (1 or 2) */
    /* the echo: ping-pong */
    float e_lp[2];
    float e_route, e_smear, e_tape;    /* the echo's kind, by degrees: STRAIGHT's share, SMEAR's, TAPE's */
    float e_wow, e_flut;               /* TAPE's waver (turns) */
    float lim;                         /* the master limiter's gain */
#define NG 7
    float g[NG];                       /* the levels, gliding: kick, bass, perc, events, line, the events' send, the echo */
    float echo_d;                      /* the echo's delay in frames, gliding (a tempo moved, a time changed) */
    float dub_ph;                      /* DUB's waver (turns) */
    float frz_t;                       /* FREEZE: samples since it was pressed (0: not held) */
    uint8_t gap;                       /* GAP: this beat silent (the bar's last) */
    float gap_g;                       /* its gain, gliding (~2 ms) */
    float p_lp[2];                     /* the percussion's TONE's low-pass */
    float up[2];                       /* the music above the kick and the bass, the sample before (FREEZE's) */
    /* the sections */
    uint8_t sec, drops;
    uint8_t type[NPART];                 /* each part's type (PART_*: the bass's is its colour) */
    uint32_t origin;                   /* the bar the phrases count from: the last drop's */
    uint32_t last_drop;
    uint32_t builds;                   /* builds so far (their lengths' dice) */
    uint32_t sec_bar, sec_len;         /* bars into the section; a break's length (0: until cued), a build's */
    uint8_t bk;                        /* the build's kind (PS_BUILD_ROLL ..), taken as it begins */
    uint8_t be;                        /* its ending (PS_END_BREATH ..), taken so too */
    int8_t lift;                       /* STAIRS: semitones the bass, the line, the atmos and the events go up (0 none) */
    float hp_hz, hp_b[2], hp_u[2][2];  /* FILTER's high-pass: its cutoff (glides; 0 none), the bass's, the upper's */
    float lp_g, lp_u[2][2];            /* SINK's low-pass over the upper: its share (glides), its states */
    uint32_t cue_seen, drop_seen, build_seen;
    uint8_t fill_beat;                 /* this beat a fill (cued by a black key) */
    float part_g[NPART];               /* the parts' gains, gliding to their mutes */
    float x_t;                         /* the crash's age (s, < 0 silent) */
    float z_g, z_low, z_band;          /* the riser: its level (glides), its band-pass */
    /* the atmos */
    float a_lvl;                       /* its level now (glides between the sections) */
    float a_ph[3][2], a_mph[3];        /* the chord's notes, left and right; each note's modulator */
    float a_m[7];                      /* the atmos's type, moving to it: AM_* */
    float a_pg;                        /* PULSE's gate, following its pattern (~4 ms) */
    float a_genv, a_gtar;              /* GRAIN: the chord's gate now, the grain's level */
    uint32_t a_gn, a_rng, a_nz;        /* samples to the next grain, its own dice (the music's stay as they were); the
                                        * air's own noise */
    float a_vg[3];                     /* the chord's notes' gains (lighter: the upper two fade, and back) */
    float a_lfo, a_lp[2];              /* the slow wander; the chord's low-pass */
    float a_low, a_band;               /* the air's band-pass */
} s;
static volatile uint32_t cue_n, drop_n, build_n;   /* the UI's cues (a break, the drop, a build), counted: the render
                                                    * acts on a change */
static volatile uint8_t shed;          /* lighter: the render near its time (APP_OVERLOAD) */
static uint32_t atm_rd, atm_have;      /* the atmos's buffer this block reads; the samples ready in it (atmos_job) */
static void c2_init(void);
static volatile int key_oct;           /* the keys' events: octaves up or down */
static volatile uint8_t line_new;      /* the line drawn anew at the next bar */
static volatile uint32_t kit_fwd, kit_back;   /* MAIN's ALGORITHM, its turns each way, counted: the render acts on
                                               * the change as a bar begins */

/* the macros, -1..1 from their middle (Drift 0..1), and what the parameters make of the world: set as a block
 * begins (mods()) */
static struct {
    float energy, detail, dark, drift;
    int root;
    float bpm;
} m;

/* what changes slowly, worked out as a block begins (coefs()) rather than every sample */
static struct {
    float kick_f0;                     /* the kick's resting pitch, Hz */
    float kick_bright;                 /* the world's punch */
    float clap_f, z_f;
    float lp_f;                        /* SINK's low-pass */
    float k_drive;                     /* DRIVE: the kick's, of its type's */          /* the clap's, the riser's and the atmos's air's band-passes */
    float a_inc[3];                    /* the atmos's notes, turns a sample */
    float k_body;                      /* DECAY: the kick's body, of its type's (50: 1) */
    float k_cut, k_fade;               /* DECAY: under 50 the kick cut short after its drive (1/s, 0: none); over, its
                                        * end's fade held off (the power of t over its length, 1: straight) */
    float b_lp;                        /* the bass's low-pass (Dark) */
    float acid;                        /* ACID: how far through it (0..1; 0 none): the bass's bite opening, staying */
    float b_idx_k;                     /* DECAY: how fast the bass's bite closes (1/s) */
    float b_floor;                     /* DECAY under 50: what stays of the bite, of the world's (1: all) */
    float b_len;                       /* LENGTH: its notes', of the world's */
    float o_len;                       /* OPEN: the open hat's length, of its type's (50: 1) */
    float l_wet, l_k, l_g;             /* the line's DRIVE: its layer's share (0: none), its shaper's gain, the
                                        * voice's level kept */
    float lb_tone;                     /* LINE 2 SOUND's TONE: B's modulation, of A's (1: as A's) */
    float lb_dep, lb_inc, lb_am;       /* MOD: its swing's depth (0: none), its step (turns a sample), the level's
                                        * share swung (fast: a buzz) */
    uint8_t lb_sync;                   /* (the swing on the beat's divisions: anew each beat) */
    float lb_wet, lb_k, lb_g;          /* DRIVE: B's, as the line's (LINE's, less or more) */
    float a_rate;                      /* MOTION: the atmos's sway, turns a sample */
    float a_more;                      /* MOTION past the middle: the sway deeper and opening the atmos (0..1) */
    float p_thin, p_lp;                /* the percussion's TONE: over 50 the hats thinner (their high-passes' a, less);
                                        * under, a low-pass over all of it (its coefficient; 1: none) */
} cf;

#define ECHO_N 20480u                  /* (a dotted eighth at 125 bpm, the slowest a world can be moved to: 15876; DUB
                                        * stretches it as far as this holds, half again at 145) */
static PLAT_POOL int16_t echo_buf[2][ECHO_N];
static uint32_t echo_w;

/* commands from the UI: keys (the render drains them as a block begins) */
#define CMD_N 256u                     /* (a key's up must not be lost: room for a dense MIDI burst and the keys) */
static volatile uint32_t cmd_q[CMD_N], cmd_w, cmd_r;
static void cmd_post(uint32_t c)
{
    uint32_t w = cmd_w;
    if (w - cmd_r >= CMD_N)
        return;                        /* full: dropped */
    cmd_q[w % CMD_N] = c;
    cmd_w = w + 1u;
}

static uint32_t rnd(void)
{
    s.rng ^= s.rng << 13;
    s.rng ^= s.rng >> 17;
    s.rng ^= s.rng << 5;
    return s.rng;
}
static float note_hz(int note) { return 440.0f * fm_exp2f((float)(note - 69) / 12.0f); }
static int clampi(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }

/* what events.c asks of the world, as the macros and the EVENTS page lean it */
static int ev_density_now(const world_t *w)
{
    float k = (float)par[P_EV_DENSITY] / 50.0f * (1.0f + 0.6f * m.energy) * (s.sec == SEC_BREAK ? 0.5f : 1.0f);
#if ROCKET_R10
    k *= 0.5f;                         /* (FM1010010: the events half as often) */
#endif
    return clampi((int)((float)w->ev_density * k + 0.5f), 0, 24);
}
static int ev_runs_now(const world_t *w)
{
    float k = (float)par[P_EV_RUNS] / 50.0f * (1.0f + m.detail);
    return clampi((int)((float)w->ev_runs * k + 0.5f), 0, 100);
}
static int ev_low_now(const world_t *w) { return clampi((int)w->ev_low + (int)(25.0f * m.dark), 0, 100); }
static int ev_mid_now(const world_t *w) { return clampi((int)w->ev_mid + (int)(10.0f * m.dark), 0, 100 - ev_low_now(w)); }
static int ev_run_step(void) { return m.detail > 0.4f ? 3 : 6; }   /* sixteenths, or 32nds at high Detail */
static int ev_run_len(void) { return 3 + (m.detail > 0.0f ? (int)(2.0f * m.detail + 0.5f) : 0); }
static int ev_changes(void)            /* recipes changed as a phrase begins: 0..3 */
{
    return clampi((int)(m.drift * 3.0f + (float)(rnd() % 100u) / 100.0f), 0, 3);
}
static float ev_dark(void) { return m.dark; }

/* a high-pass, 12 dB an octave (two one-poles): the sub kept to the kick and the bass */
typedef struct { float y1, x1, y2, x2; } hp2_t;
#define HP150 0.97885f                 /* exp(-2 pi 150 / 44100) */
static float hp2(hp2_t *h, float x, float a)
{
    float y1 = a * (h->y1 + x - h->x1), y2;
    h->x1 = x;
    h->y1 = y1;
    y2 = a * (h->y2 + y1 - h->x2);
    h->x2 = y1;
    h->y2 = y2;
    return y2;
}
static hp2_t echo_hp;                  /* the echo's input */
/* SMEAR: three all-passes a side in the echo's loop, each repeat through them again (lengths prime, the sides apart) */
#define AP_N 6
static const uint16_t AP_LEN[AP_N] = {142, 379, 607, 163, 401, 641};
static float ap_buf[142 + 379 + 607 + 163 + 401 + 641];
static uint16_t ap_pos[AP_N];
/* tanh from a table (linearly between its points: within 3e-5), and decays taken a sample at a time: the render's
 * per-sample sums without exp or tanh worked out each time */
#define TANH_N 1024u
#define TANH_X 8.0f                    /* (past it: +-1, within 3e-7) */
static float tanh_t[TANH_N + 1u];
static void tanh_init(void)
{
    uint32_t i;
    for (i = 0; i <= TANH_N; i++)
        tanh_t[i] = fm_tanhf(-TANH_X + 2.0f * TANH_X * (float)i / (float)TANH_N);
}
static inline float tanh_l(float x)
{
    float u = (x + TANH_X) * ((float)TANH_N / (2.0f * TANH_X)), f;
    uint32_t i;
    if (!(u > 0.0f))                   /* (and not a number: the low end) */
        return tanh_t[0];
    if (u >= (float)TANH_N)
        return tanh_t[TANH_N];
    i = (uint32_t)u;
    f = u - (float)i;
    return tanh_t[i] + (tanh_t[i + 1u] - tanh_t[i]) * f;
}
/* exp(-t / tau), t one sample (dt) on from the last call's: the last times the step; a new t (a strike, a gap) or
 * a new tau (a knob, the tempo) and it is worked out again */
static inline float dec(dec_t *q, float t, float tau, float dt)
{
    if (t != q->tn || tau != q->tau) {
        q->tau = tau;
        q->e = fm_expf(-t / tau);
        q->d = fm_expf(-dt / tau);
    } else
        q->e *= q->d;
    q->tn = t + dt;
    return q->e;
}

static float smear(int ch, float x)
{
    int k;
    float *b = ap_buf;
    for (k = 0; k < ch * 3; k++)
        b += AP_LEN[k];
    for (k = ch * 3; k < ch * 3 + 3; k++) {
        float y, d = b[ap_pos[k]];
        y = d - 0.55f * x;
        b[ap_pos[k]] = x + 0.55f * y;
        if (++ap_pos[k] >= AP_LEN[k])
            ap_pos[k] = 0;
        b += AP_LEN[k];
        x = y;
    }
    return x;
}

static int build_breath(uint32_t beat);
#include "events.c"
#include "fx.c"
#include "line.c"
#include "hands.c"

/* the queue's commands: bits 16.. the kind (0 a key, 1 an effect, 2 a mute, 3 out, 4 a fill) */
enum { CMD_KEY, CMD_FX, CMD_MUTE, CMD_OUT, CMD_FILL, CMD_TYPE, CMD_REC, CMD_HALF, CMD_GAP, CMD_HTNOTE, CMD_HTTOUCH };
#if ROCKET_HITIGER
static void ht_note_do(int note, int vel, int on);
static uint8_t ht_touch;               /* the phone's finger on the XY pad */
#endif
static const char *const TYPE_NAME[6][PS_NTYPE] = {   /* PART_*; as many as each has */
    [PART_KICK] = {"SOLID", "HARD", "KNOCK", "ZIP", "CRACK"},
    [PART_BASS] = {"ROUND", "BITTEN", "METAL", "HOLLOW", "SNAP", "NASAL"},
    [PART_LINE] = {"ACID", "GLASS", "GROWL", "REED", "BEND", "CRUSH", "PLUCK", "YOI", "TWIN"},
    [PART_PERC] = {"HISS", "TIN", "TICK", "GRIT", "SEED"},
    [PART_EVENTS] = {"ALIVE", "METAL", "LIQUID", "SHARD", "GHOST", "RATCHET"},
    [PART_ATMOS] = {"MIST", "CHIME", "DRONE", "GRAIN", "PULSE"},
};
static uint32_t ntypes(int part)
{
    uint32_t n = 0;
    while (n < PS_NTYPE && TYPE_NAME[part][n])
        n++;
    return n;
}
/* the atmos's types (ALGORITHM on the ATMOS page), its values moving from one to the next:
 *   MIST   the world's own: soft, a fifth's shimmer
 *   CHIME  the modulator off the harmonics, brighter, the notes closer: bells far off
 *   DRONE  the modulator on the note, deeper, darker, the notes apart: a slow beating hum
 *   GRAIN  the chord broken into grains, more air: a forest's crackle
 *   PULSE  the chord cut in time with the music, sixteenths in a pattern of the bar, brighter, less air: a pad that
 *          breathes with the groove */
enum { AM_RATIO, AM_IDX, AM_DET, AM_LP, AM_AIR, AM_GRAIN, AM_PULSE, AM_N };
static const float ATMOS_TYPE[PS_NTYPE][AM_N] = {
    /* ratio  index  detune   lowpass  air    grain   (levels matched to MIST's: the index and the lowpass) */
    {2.0f, 1.0f, 0.0016f, 1.0f, 1.0f, 0.0f},
    {3.5f, 0.7f, 0.0008f, 1.6f, 0.6f, 0.0f},
    {1.0f, 1.8f, 0.006f, 0.5f, 0.5f, 0.0f},
    {2.0f, 1.2f, 0.0016f, 1.2f, 1.6f, 1.0f},
    {2.0f, 1.3f, 0.003f, 1.5f, 0.4f, 0.0f, 1.0f},
};

/* the percussion's types (ALGORITHM on the PERC page): the hats' source (moving to it) and each one's decay (taken as
 * it strikes), of the world's:
 *   HISS  the world's own: noise
 *   TIN   six squares, inharmonic, a little noise, ringing longer: a small cheap cymbal
 *   TICK  short and thin, the clap's tail clipped: dry ticks
 *   GRIT  the noise held in steps (a lower rate), the clap too: dust in the machine
 *   SEED  the hats a narrow band of noise round 4.5 kHz (not all of its top), swelling in over ~15 ms, longer, crackling in
 *         sparse grains: a shaker's seeds */
enum { PT_HAT, PT_OPEN, PT_CLAP, PT_RIDE, PT_THIN, PT_NOISE, PT_METAL, PT_GRIT, PT_LEVEL, PT_ATTACK, PT_N };
static const float PERC_TYPE[PS_NTYPE][PT_N] = {
    /* decays: hat  open   clap   ride   thin   noise  metal  grit   level (matched to HISS's) */
    {1.0f, 1.0f, 1.0f, 1.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f},
    {1.4f, 1.3f, 1.0f, 1.3f, 0.0f, 0.3f, 1.0f, 0.0f, 1.15f},
    {0.45f, 0.5f, 0.4f, 0.5f, 0.06f, 1.0f, 0.0f, 0.0f, 1.25f},
    {1.1f, 1.1f, 1.2f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.55f},
    {2.2f, 0.8f, 0.9f, 1.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.13f, 0.015f},   /* (attack: s) */
};

/* the kick's types (ALGORITHM on the KICK page), taken as it strikes. None longer than the world's: after it is the
 * bass's place.
 *   SOLID  the world's own
 *   HARD   the pitch falling faster, the click louder, driven: a harder edge
 *   KNOCK  a modulator a little off the note, gone in a few ms, the body shorter: wood under the boom
 *   ZIP    the pitch falling from higher and slower, the body shorter: the zip of a dark kick
 *   CRACK  a burst of bright noise on its first ms, driven with it, the fall fast, the body tight: the snap of a
 *          hi-tech kick */
enum { KT_FALL, KT_SWEEP, KT_BODY, KT_CLICK, KT_DRIVE, KT_FM, KT_LEVEL, KT_NOISE, KT_N };
static const float KICK_TYPE[PS_NTYPE][KT_N] = {
    /* fall (s)  sweep  body   click  drive  fm     level (matched to SOLID's) */
    {0.011f, 1.0f, 0.45f, 1.0f, 1.8f, 0.0f, 1.0f},
    {0.008f, 1.2f, 0.40f, 1.6f, 3.2f, 0.0f, 0.77f},
    {0.011f, 0.9f, 0.35f, 0.6f, 1.8f, 2.5f, 1.08f},
    {0.022f, 1.6f, 0.40f, 0.8f, 2.0f, 0.0f, 1.0f},
    {0.007f, 1.1f, 0.36f, 0.4f, 2.4f, 0.0f, 0.92f, 1.0f},
};

int ps_ntypes(int part) { return part >= 0 && part < NPART ? (int)ntypes(part) : 1; }
const char *ps_type_name(int part, int t)
{
    return part >= 0 && part < NPART && t >= 0 && t < PS_NTYPE && TYPE_NAME[part][t] ? TYPE_NAME[part][t] : "WORLD";
}
void ps_type(int part, int t)
{
    if (part >= 0 && part < NPART && t >= 0 && t < ps_ntypes(part))
        cmd_post((uint32_t)CMD_TYPE << 16 | (uint32_t)part << 8 | (uint32_t)t);
}
int ps_type_now(int part) { return part >= 0 && part < NPART ? s.type[part] : 0; }
void ps_colour(int c) { ps_type(PART_BASS, c); }
int ps_colour_now(void) { return s.type[PART_BASS]; }
void ps_line_new(void) { line_new = 1; }
void ps_line_b_type(int t)
{
    if (t >= 0 && t < PS_NLBTYPE)
        cmd_post((uint32_t)CMD_TYPE << 16 | 7u << 8 | (uint32_t)t);   /* (7: B's) */
}
int ps_line_b_type_now(void) { return ln.b_type; }
void ps_line_style(int v)
{
    if (v >= 0 && v < LS_N)
        cmd_post((uint32_t)CMD_TYPE << 16 | 6u << 8 | (uint32_t)v);   /* (6: the line's style) */
}
int ps_line_style_now(void) { return ln.style; }
int ps_line_riff_now(void) { return ln_riff(); }
const char *ps_line_style_name(int v) { return LS_NAME[(unsigned)v % LS_N]; }
const char *ps_line_b_type_name(int t)   /* SAME (A's), then the line's */
{
    t = (int)((unsigned)t % PS_NLBTYPE);
    return t ? TYPE_NAME[PART_LINE][t - 1] : "SAME";
}
const char *ps_lb_mode_name(int v)
{
    static const char *const NAME[PS_NLBMODE] = {"OFF", "AUTO", "FILL", "ANSWER 1/2", "ANSWER 1", "ANSWER 2", "ANSWER 4", "CANON"};
    return NAME[(unsigned)v % PS_NLBMODE];
}
static volatile int shape_want;        /* PS_SHAPE_* (AUTO: the world's) */

/* the kit (ALGORITHM on MAIN): the turns of a bar taken together as the next bar begins (stopped: at once). Forward,
 * another type for one part or a few (one turn: one, now and then two; more turns: as many, up to three), chosen
 * among the parts heard now (not muted or out, the kick and the bass not in a break, the line not resting, the events
 * not before they come in), not the ones the last kit changed if others are there, each to a type other than its
 * own; each part takes it at its next note. The groove too, the bass heard in the groove: another shape for four
 * bars over GROOVE's (AUTO's or the one held, which stays; GROOVE's ALGORITHM turned meanwhile: gone). Back, the kit
 * before (up to eight; the kit's shape gone). */
#define KIT_GROOVE PS_KIT_GROOVE       /* the groove's bit in the kit's parts (after the parts') */
#define KIT_HIST 8
static struct {
    uint32_t fwd_seen, back_seen;
    uint8_t hist[KIT_HIST][NPART], depth, top;
    uint8_t last;                      /* the parts the last kit changed */
} kit;
void ps_kit(int turns)
{
    if (turns > 0)
        kit_fwd += (uint32_t)turns;
    else
        kit_back += (uint32_t)-turns;
}

static uint32_t kit_heard(void)        /* the parts heard now, 1 << PART_* (and the groove's, where AUTO's) */
{
    uint32_t m = (1u << (NPART + 1)) - 1u, bar = s.tick / TPBAR;
    m &= ~(uint32_t)(fx.muted | fx.out | fx.auto_out);
    if (s.sec == SEC_BREAK)
        m &= ~(1u << PART_KICK | 1u << PART_BASS);
    if (!ln.playing)
        m &= ~(1u << PART_LINE);
    if ((bar < 4u && !s.drops) || s.sec == SEC_BUILD)
        m &= ~(1u << PART_EVENTS);
    if (s.sec != SEC_MAIN || !(m >> PART_BASS & 1u))
        m &= ~(1u << KIT_GROOVE);
    return m;
}

static void kit_forward(int n)         /* n parts or so, or the groove, another type: the kit before kept (forward) */
{
    uint32_t heard, pick = 0, p;
    heard = kit_heard();
    if (!heard)
        heard = (1u << NPART) - 1u;
    if (s.kit_bars)                    /* (a shape still over AUTO's: not again) */
        heard &= ~(1u << KIT_GROOVE);
    for (; n > 0; n--) {               /* one at a time: from the heard not changed last, else the heard */
        uint32_t from = heard & ~pick & ~(uint32_t)kit.last, c = 0, k;
        if (!from)
            from = heard & ~pick;
        if (!from)
            break;
        for (p = 0; p <= KIT_GROOVE; p++)
            c += from >> p & 1u;
        k = rnd() % c;
        for (p = 0; p <= KIT_GROOVE; p++)
            if ((from >> p & 1u) && k-- == 0u)
                break;
        pick |= 1u << p;
    }
    for (p = 0; p < NPART; p++)        /* the kit as it was, kept for going back */
        kit.hist[kit.top][p] = s.type[p];
    kit.top = (uint8_t)((kit.top + 1u) % KIT_HIST);
    if (kit.depth < KIT_HIST)
        kit.depth++;
    for (p = 0; p < NPART; p++)
        if (pick >> p & 1u)
            s.type[p] = (uint8_t)((s.type[p] + 1u + rnd() % (ntypes((int)p) - 1u)) % ntypes((int)p));
    if (pick >> KIT_GROOVE & 1u) {     /* the groove: another shape than this bar's, four bars */
        static const uint8_t SHAPE[3] = {0, 1, 3};
        uint32_t now = (s.tick / TPBAR - s.origin) % 8u == s.trip_at ? 2u : s.pat, j = rnd() % 3u;
        if (SHAPE[j] == now)
            j = (j + 1u + rnd() % 2u) % 3u;
        s.kit_pat = SHAPE[j];
        s.kit_bars = 4;
    }
    kit.last = (uint8_t)pick;
    if (pick) {
        ps_ui.kit_parts = (uint8_t)pick;
        ps_ui.kits++;
    }
    ps_ui.kit_depth = kit.depth;
}

/* MORPH: now and then, on its own, the kit forward (a drop's; a 32-bar block's in a long groove, half as likely): more
 * likely and more parts the higher, and the longer since the last the likelier (half again each chance gone by) */
static uint8_t morph_wait;             /* the chances gone by since the kit last changed on its own */
static void kit_morph(float chance)
{
    float m = (float)par[P_MORPH] / 100.0f;
    if (m <= 0.0f)
        return;
    if ((float)(rnd() % 1000u) >= 1000.0f * m * chance * (1.0f + 0.5f * (float)morph_wait)) {
        if (morph_wait < 255u)
            morph_wait++;
        return;
    }
    morph_wait = 0;
    kit_forward(1 + ((float)(rnd() % 100u) < 60.0f * m) + ((float)(rnd() % 100u) < 25.0f * m));
}

static void kit_step(void)
{
    int net = (int)(kit_fwd - kit.fwd_seen) - (int)(kit_back - kit.back_seen);
    uint32_t pick = 0, p;
    int n;
    kit.fwd_seen = kit_fwd;
    kit.back_seen = kit_back;
    if (s.kit_bars)                    /* a bar of the groove's shape gone */
        s.kit_bars--;
    if (shape_want != s.shape_was) {   /* GROOVE's ALGORITHM turned: the kit's shape gone (before this kit's) */
        s.shape_was = (uint8_t)shape_want;
        s.kit_bars = 0;
    }
    if (net < 0) {                     /* back: the kits before, as far as they go */
        uint8_t was[NPART];
        for (p = 0; p < NPART; p++)
            was[p] = s.type[p];
        if (s.kit_bars && kit.depth) {
            s.kit_bars = 0;
            pick |= 1u << KIT_GROOVE;
        }
        for (; net < 0 && kit.depth; net++) {
            kit.top = (uint8_t)((kit.top + KIT_HIST - 1u) % KIT_HIST);
            kit.depth--;
            for (p = 0; p < NPART; p++)
                s.type[p] = kit.hist[kit.top][p];
        }
        for (p = 0; p < NPART; p++)
            if (s.type[p] != was[p])
                pick |= 1u << p;
        kit.last = (uint8_t)pick;
    } else if (net > 0) {
        n = net > 1 ? (net > 3 ? 3 : net) : rnd() % 100u < 30u ? 2 : 1;
        kit_forward(n);
    }
    if (pick) {
        ps_ui.kit_parts = (uint8_t)pick;
        ps_ui.kits++;
    }
    ps_ui.kit_depth = kit.depth;
    ps_ui.kit_shape = (int8_t)(s.kit_bars ? (s.kit_pat == 1u ? PS_SHAPE_GALLOP : s.kit_pat == 3u ? PS_SHAPE_OFF
                                                                                : PS_SHAPE_ROLL) : PS_SHAPE_AUTO);
}
static volatile int build_want;        /* PS_BUILD_* (AUTO: the world leans) */
static volatile int end_want;          /* PS_END_* (AUTO: any but the last) */
static volatile int echo_kind;         /* PS_ECHO_* */
void ps_bass_shape(int k) { shape_want = k >= 0 && k < PS_NSHAPE ? k : PS_SHAPE_AUTO; }
int ps_bass_shape_now(void) { return shape_want; }
const char *ps_bass_shape_name(int k)
{
    static const char *const N[PS_NSHAPE] = {"AUTO", "K-B-B-B", "GALLOP", "OFFBEAT"};
    return N[(unsigned)k % PS_NSHAPE];
}
void ps_echo_kind(int k) { echo_kind = k >= 0 && k < PS_NECHO ? k : PS_ECHO_PING; }
int ps_echo_kind_now(void) { return echo_kind; }
const char *ps_echo_kind_name(int k)
{
    static const char *const N[PS_NECHO] = {"PING-PONG", "STRAIGHT", "TAPE", "SMEAR"};
    return N[(unsigned)k % PS_NECHO];
}
void ps_build_kind(int k) { build_want = k >= 0 && k < PS_NBUILD ? k : PS_BUILD_AUTO; }
int ps_build_kind_now(void) { return build_want; }
void ps_build_end(int k) { end_want = k >= 0 && k < PS_NEND ? k : PS_END_AUTO; }
int ps_build_end_now(void) { return end_want; }
const char *ps_end_name(int k)
{
    static const char *const N[PS_NEND] = {"AUTO", "BREATH", "RUSH", "VOID", "TAPE", "REVERSE", "ECHO", "PICKUP"};
    return N[(unsigned)k % PS_NEND];
}
const char *ps_build_name(int k)
{
    static const char *const N[PS_NBUILD] = {"AUTO", "ROLL", "KICK", "FILTER", "TRIPLET", "STUTTER", "POLY", "SINK",
                                             "FAKE", "HALF", "ACID", "STAIRS", "GATE"};
    return N[(unsigned)k % PS_NBUILD];
}
void ps_octave(int o) { key_oct = o < -1 ? -1 : o > 2 ? 2 : o; }
void ps_shed(int on) { shed = (uint8_t)(on != 0); }
int ps_shedding(void) { return shed; }
void ps_fx(int id, int on) { cmd_post((uint32_t)CMD_FX << 16 | (uint32_t)(id & 31) | (uint32_t)(on != 0) << 5); }
const char *ps_fx_name(int id) { return FX_NAME[(unsigned)id % FX_N]; }
void ps_mute(int part) { cmd_post((uint32_t)CMD_MUTE << 16 | (uint32_t)(part & 7)); }
void ps_out(int part, int on) { cmd_post((uint32_t)CMD_OUT << 16 | (uint32_t)(part & 7) | (uint32_t)(on != 0) << 5); }
#if ROCKET_HITIGER
void ps_ht_note(int note, int vel, int on)
{
    cmd_post((uint32_t)CMD_HTNOTE << 16 | (uint32_t)clampi(note, 0, 127) | (uint32_t)(on != 0) << 7 |
             (uint32_t)clampi(vel, 1, 127) << 8);
}
void ps_ht_xy_touch(int on) { cmd_post((uint32_t)CMD_HTTOUCH << 16 | (uint32_t)(on != 0) << 5); }
#endif
void ps_fill(void) { cmd_post((uint32_t)CMD_FILL << 16); }
void ps_half(int on) { cmd_post((uint32_t)CMD_HALF << 16 | (uint32_t)(on != 0) << 5); }
void ps_gap(void) { cmd_post((uint32_t)CMD_GAP << 16); }
void ps_rec(int on) { cmd_post((uint32_t)CMD_REC << 16 | (uint32_t)(on != 0)); }
#if ROCKET_HITIGER
static uint32_t ht_take_n;
int ps_take(void) { return take.n + (int)ht_take_n; }
#else
int ps_take(void) { return take.n; }
#endif
int ps_rec_state(void) { return take.rec ? 2 : take.arm ? 1 : 0; }
int ps_rec_bar(int *of)
{
    uint32_t st = take.start, en = take.end, t = s.tick;
    if (of)
        *of = (int)((en - st) / TPBAR);
    return t < st ? 1 : (int)((t - st) / TPBAR) + 1;
}

static void cmd_do(uint32_t c)         /* (render, as a block begins) */
{
    uint32_t a = c & 31u, b = c >> 5 & 1u;
    switch (c >> 16) {
    case CMD_KEY:
        ev_key((int)(c & 31u), (int)(c >> 5 & 3u), (int)(c >> 8 & 127u));
        break;
    case CMD_FX:
        fx_cmd((int)a, (int)b);
        break;
#if ROCKET_HITIGER
    case CMD_HTNOTE:
        ht_note_do((int)(c & 127u), (int)(c >> 8 & 127u), (int)(c >> 7 & 1u));
        break;
    case CMD_HTTOUCH:
        ht_touch = (uint8_t)b;
        break;
#endif
    case CMD_MUTE:
        fx.muted ^= (uint8_t)(1u << a);
        ps_ui.muted = fx.muted;
        break;
    case CMD_OUT:
        fx.out = (uint8_t)(b ? fx.out | 1u << a : fx.out & ~(1u << a));
        break;
    case CMD_FILL:
        fx.fill_req = 1;
        break;
    case CMD_HALF:
        fx.half = (uint8_t)b;
        break;
    case CMD_GAP:
        fx.gap_req = 1;
        break;
    case CMD_TYPE:
        if ((c >> 8 & 7u) < NPART && (c & 255u) < ntypes((int)(c >> 8 & 7u)))
            s.type[c >> 8 & 7u] = (uint8_t)(c & 255u);
        else if ((c >> 8 & 7u) == 7u && (c & 255u) < PS_NLBTYPE)   /* the line's B */
            ln.b_type = (uint8_t)(c & 255u);
        else if ((c >> 8 & 7u) == 6u && (c & 7u) < LS_N)      /* the line's style */
            ln.style = (uint8_t)(c & 7u);
        break;
    case CMD_REC:                      /* 1 (a tap): armed, from the next bar (armed: not; taking: it ends with the
                                        * bar, the loop so long); 0 (held): the loop gone */
        if (!(c & 1u)) {
            take.n = take.arm = take.rec = 0;
#if ROCKET_HITIGER
            ht_take_n = 0;
#endif
        }
        else if (take.rec)
            take_close();
        else
            take.arm = (uint8_t)!take.arm;
        break;
    }
}

void ps_key(int k, int down, int value)
{
    if (k < 0 || k >= 27)
        return;
    if (down == 2) {                   /* pressure: straight into the events' table (a byte: no queue to fill) */
        ev.press[k] = (uint8_t)value;
        return;
    }
    if (down)
        ev.press[k] = 0;
    cmd_post((uint32_t)(k & 31) | (uint32_t)(down & 3) << 5 | (uint32_t)(value & 127) << 8);
}

static int fill_now(uint32_t bar, uint32_t beat);
static int filter_in(int part, uint32_t beat);
static uint32_t build_len(void);
static uint32_t roll_every(uint32_t pb);
static int build_fake(void);
static int build_grooves(void);
static uint32_t poly_grid(uint32_t pb, uint32_t *st);
static int half_build(void);
static uint32_t bass_pat(uint32_t rb)  /* the shape of bar rb (the kit's over AUTO's while it lasts) */
{
    return s.kit_bars ? s.kit_pat : rb % 8u == s.trip_at ? 2u : s.pat;
}

/* the kick: four to the bar, and now and then, as a phrase ends (Fills: how often), a twist: DOUBLE (a kick on the
 * bar's last sixteenth too, into the next bar's: K . . K | K), ROLL (the last beat's sixteenths all the kick's, the
 * bass resting), BARE (its last bar or two without the kick, the bass alone), HALF (its last bar the kick on 1 and 3
 * only). Every 32nd bar, with Fills, its last beat without (as it was). */
enum { KF_NONE, KF_DOUBLE, KF_ROLL, KF_BARE, KF_HALF, KF_N };
static uint32_t kick_fill(uint32_t rb)  /* the twist acting in bar rb (KF_NONE: none) */
{
    if (s.sec != SEC_MAIN || s.kf == KF_NONE)
        return KF_NONE;
    if (s.kf == KF_BARE)
        return rb % 8u >= 8u - s.kf_bars ? KF_BARE : KF_NONE;
    return rb % 8u == 7u ? s.kf : KF_NONE;
}
static int kick_at(uint32_t rb, uint32_t beat, uint32_t t)   /* the kick strikes at tick t of beat */
{
    uint32_t kf = kick_fill(rb);
    if (beat == 3u && ((kf == KF_DOUBLE && t == 18u) || (kf == KF_ROLL && t % 6u == 0u)))
        return 1;
    if (t)
        return 0;
    return !(par[P_FILLS] && rb % 32u == 31u && beat == 3u) && kf != KF_BARE && !(kf == KF_HALF && (beat & 1u));
}

/* a build's roll in a lane: n steps (16, or TRIPLET's 24), its every (roll_every); louder as it goes; the breath
 * empty */
static int lane_roll(uint8_t out[24], uint32_t lo)
{
    uint32_t len = build_len(), last = s.sec_bar + 1u >= len, trip = s.bk == PS_BUILD_TRIP, per = trip ? 6u : 4u, i;
    for (i = 0; i < per * 4u; i++) {
        uint32_t pb = s.sec_bar * 4u + i / per;
        if ((i % per) * (TPB / per) % roll_every(pb) == 0u && !build_breath(i / per))
            out[i] = (uint8_t)(lo + (pb >= 2u * len) + last);
    }
    return (int)(per * 4u);
}

static void lane_poly(uint8_t out[24])   /* POLY's kick: each sixteenth a dotted grid's stroke falls in */
{
    uint32_t i, d;
    for (i = 0; i < 16u; i++) {
        uint32_t pb = s.sec_bar * 4u + i / 4u, st, grid = poly_grid(pb, &st);
        if (build_breath(i / 4u))
            continue;
        for (d = 0; d < 6u; d++)
            if (((pb - st) * TPB + (i % 4u) * 6u + d) % grid == 0u)
                out[i] = 3;
    }
}

/* the bar now as it will play (psy.h): read by the UI while the render moves on (a frame's glance, no lock) */
int ps_lane(int lane, uint8_t out[24])
{
    const world_t *w = &W[world];
    uint32_t tick = s.tick ? s.tick - 1u : 0u, bar = tick / TPBAR, rb = bar - s.origin, i;
    int groove = s.sec == SEC_MAIN, n = 16, build = s.sec == SEC_BUILD;
    int gro = build_grooves(), fake = build_fake();   /* (the groove goes on; FAKE's false drop's bar) */
    for (i = 0; i < 24u; i++)
        out[i] = 0;
    if (!playing)
        return 16;
    switch (lane) {
    case LANE_KICK:
        if (build && s.bk == PS_BUILD_KICK) {
            n = lane_roll(out, 1u);
            break;
        }
        if (build && s.bk == PS_BUILD_POLY) {
            lane_poly(out);
            break;
        }
        if (groove || gro)
            for (i = 0; i < 16u; i++)
                if ((fx.half || fx.auto_half || half_build() ? i % 8u == 0u : kick_at(rb, i / 4u, (i % 4u) * 6u)) && !build_breath(i / 4u))
                    out[i] = 3;   /* (HALF: on 1 and 3) */
        if (fake)
            out[0] = 3;
        break;
    case LANE_BASS:
        if (build && s.bk == PS_BUILD_ACID) {   /* ACID: every sixteenth, every third an octave up */
            for (i = 0; i < 16u; i++)
                out[i] = build_breath(i / 4u) ? 0 : (s.sec_bar * 16u + i) % 3u == 2u ? 3 : 2;
            break;
        }
        if (!groove && !gro && !fake)
            break;
        if (fx.half || fx.auto_half || half_build()) {                 /* HALF: an eighth's roll after the kick on 1 and 3 */
            for (i = 0; i < 16u; i++)
                out[i] = i % 8u && !(i & 1u) && !build_breath(i / 4u) ? 2 : 0;
            break;
        }
        if (bass_pat(rb) == 2u) {      /* triplets: six a beat, the kick on the first */
            n = 24;
            for (i = 0; i < 24u; i++)
                out[i] = i % 6u ? 2 : 0;
        } else
            for (i = 0; i < 16u; i++)
                out[i] = i % 4u == 0u || (bass_pat(rb) == 1u && i % 4u == 1u) || (bass_pat(rb) == 3u && i % 4u != 2u)
                       ? 0 : 2;
        for (i = 0; i < (uint32_t)n; i++) {
            uint32_t b = i * 4u / (uint32_t)n;
            if ((fill_now(rb, 3) && b == 3u) || build_breath(b) || !filter_in(PART_BASS, b) || (fake && b))
                out[i] = 0;           /* (a fill's beat, the breath, not in yet; FAKE's: its first beat only) */
        }
        if (kick_fill(rb) == KF_ROLL || kick_fill(rb) == KF_DOUBLE)   /* the last beat: the kick's (DOUBLE: K-B-B-K) */
            for (i = (uint32_t)n * 3u / 4u; i < (uint32_t)n; i++)
                out[i] = kick_fill(rb) == KF_DOUBLE && !fill_now(rb, 3) && (n == 16 ? i == 13u || i == 14u
                                                                                    : i == 19u || i == 21u) ? 2 : 0;
        break;
    case LANE_PERC:
        if (fake) {                    /* the false drop: a beat, then the clap's sixteenths */
            for (i = 4; i < 16u; i++)
                out[i] = (uint8_t)(1u + (i >= 8u) + (i >= 12u));
        } else if (build && s.bk == PS_BUILD_POLY) {
            out[4] = out[12] = 3;
            if (build_breath(3))
                out[12] = 0;
        } else if (build && s.bk == PS_BUILD_ACID) {   /* ACID: the hats on the offbeats */
            for (i = 2; i < 16u; i += 4u)
                out[i] = build_breath(i / 4u) ? 0 : 2;
        } else if (build && !gro) {    /* the roll (KICK's in the kick's lane) */
            if (s.bk != PS_BUILD_KICK)
                n = lane_roll(out, 1u);
        } else if (groove || gro) {
            static const uint8_t HAT[4] = {1, 2, 0, 2};
            for (i = 0; i < 16u; i++) {
                uint32_t j = i % 4u;
                if (j != 2u && s.out != 1u && par[P_HATS] > 0)
                    out[i] = HAT[j];
                if (j == 2u && bar >= 8u && s.out != 2u && par[P_HATS] > 0)
                    out[i] = 3;
                if ((i == 4u || i == 12u) && bar >= 16u && s.out != 3u)
                    out[i] = 3;
            }
            if (groove && fill_now(rb, 3))
                for (i = 12; i < 16u; i++)
                    out[i] = (uint8_t)(1u + (i - 12u) / 2u + (i == 15u));
            for (i = 0; i < 16u; i++)  /* (the breath; FILTER's not in yet) */
                if (build_breath(i / 4u) || !filter_in(PART_PERC, i / 4u))
                    out[i] = 0;
        }
        break;
    case LANE_LINE:                    /* (B's where A rests: 0x80 over its height) */
        if (ln.playing)
            for (i = 0; i < 16u; i++) {
                uint32_t k = (rb % 2u) * 16u + i;
                if (ln_a_on(w, k))
                    out[i] = (uint8_t)(1 + clampi(ln_note(w, k) + 2, 0, 30));
                else if (lb_on(w, k))
                    out[i] = (uint8_t)(0x80u | (uint32_t)(1 + clampi(lb_note(w, k) + 2, 0, 30)));
            }
        break;
    case LANE_EVENTS:
        if ((bar >= 4u || s.drops) && s.sec != SEC_BUILD)
            for (i = 0; i < 16u; i++) {
                uint32_t sl = ev.at[(rb % 4u) * 16u + i];
                if (sl < ev.density)
                    out[i] = 2;
            }
        break;
    }
    return n;
}
int ps_line_range(void) { return ln_range(&W[world]) + 8; }   /* (+2 below the register, Dark's +6 above) */

void ps_init(void)
{
    int k;
    groove_apply();
#if ROCKET_PUMA
    want_world = world = 0;            /* (PUMA: the first song first: the anthem) */
#else
    want_world = world = 2;            /* COLD SIGNAL */
#endif
    grit_init();
    tanh_init();
    morph_wait = 0;
    want_play = playing = 1;
    for (k = 0; k < P_NPARAMS; k++)
        par[k] = PAR[k].def;
    s.k_t = s.b_t = -1.0f;
    s.h_t = s.o_t = s.c_t = s.r_t = -1.0f;
    s.h_k = s.o_k = s.c_k = s.r_k = 1.0f;
    s.h_a = s.o_a = 0.0001f;
    s.k_ty = KICK_TYPE[0];
    s.p_w[0] = s.p_w[3] = 1.0f;
    s.gap_g = 1.0f;
    s.rng = 0x9E3779B9u;
    s.lim = 1.0f;
    c2_init();
    for (k = 0; k < EV_NVOICE; k++)
        ev.v[k].t = -1.0f;
    LNA.t = LNB.t = -1.0f;
    ln.b_rng = 0x6C8E9CF5u;            /* (B's own dice) */
    ln.b_type = 0;                     /* (SAME) */
    ln.b_g = 1.0f;
    ln.auto_mode = LB_ANS_H;
    ln.rf_rng = 0x3C6EF372u;           /* (the riff's own dice) */
    ln.style = LS_AUTO;
    ln.auto_style = LS_SPARSE;
    rf_draw();
    ev.last_type = -1;
    ev.rk = -1;
    ev.lastk = -1;
    ps_ui.thrown_type = -1;
    s.tick = 0;
    s.next = 0.0f;
}

void ps_world(int w)
{
#if ROCKET_PUMA
    /* PUMA: while it plays, the next world (its song) comes in as a DJ's mix would: staged for the drop that ends a build
     * (cued now; the build as the BUILD page has it), the tempo as it was */
    if (playing) {
        stage = 1u + (unsigned)w % PS_NWORLD + (1u << 30);
        if (s.sec != SEC_BUILD)
            puma_wait = 1u;            /* (its build when the song's melody may be broken off: its end, or a || ) */
        return;
    }
#endif
    want_world = (int)((unsigned)w % PS_NWORLD);
}
void ps_play(int on) { want_play = on != 0; }
void ps_restart(void) { restart_n++; }
void ps_ext_bpm(float bpm) { ext_bpm = bpm; }
int ps_playing(void) { return playing; }
int ps_bar(void) { return (int)(s.tick / TPBAR); }
int ps_bpm(void)
{
    float e = ext_bpm, a = auto_bpm;
#if ROCKET_PUMA
    if (e <= 0.0f && a <= 0.0f)
        return (int)(puma_bpm() + (float)par[P_TEMPO]);
#endif
    return e > 0.0f ? (int)(e + 0.5f) : a > 0.0f ? (int)(a + 0.5f) : (int)(W[want_world].bpm + (float)par[P_TEMPO]);
}
int ps_root(void)
{
#if ROCKET_PUMA
    const puma_song_t *ps = puma_song_for(want_world);
    if (ps && !auto_root)
        return puma_root(ps) + par[P_ROOT];
#endif
    return auto_root ? auto_root : W[want_world].root + par[P_ROOT];
}
void ps_auto_bpm(float bpm) { auto_bpm = bpm; }
void ps_auto_root(int note) { auto_root = note; }
void ps_stage(int w, int root) { stage = w < 0 ? 0u : 1u + (unsigned)w % PS_NWORLD + ((uint32_t)(root & 255) << 8); }
void ps_stage_bar(int w, int root) { stage = 1u + (unsigned)w % PS_NWORLD + ((uint32_t)(root & 255) << 8) + (1u << 31); }
int ps_world_now(void)
{
#if ROCKET_PUMA
    uint32_t st = stage;               /* (PUMA: the world on its way, once chosen) */
    if (st && st >> 30 & 1u)
        return (int)((st & 255u) - 1u);
#endif
    return want_world;
}
int ps_world_bpm(int w) { return (int)W[(unsigned)w % PS_NWORLD].bpm; }
int ps_world_root(int w) { return W[(unsigned)w % PS_NWORLD].root; }
void ps_cue(int how)
{
    if (how == PS_CUE_DROP)
        drop_n++;
    else if (how == PS_CUE_BUILD)
        build_n++;
    else
        cue_n++;
}
int ps_section(void) { return s.sec; }
int ps_stat(int which)
{
    const world_t *w = &W[world];
    int r = 0;
    uint32_t i;
    if (which == 30) {                 /* the events sounding drawn out (LONG's: a second or more) */
        int k;
        for (k = 0; k < EV_NVOICE; k++)
            r += ev.v[k].t >= 0.0f && ev.v[k].dur >= 1.0f;
        return r;
    }
    if (which == 7)
        return fx.out;
    if (which == 8)
        return s.gap | fx.gap_req << 1 | fx.half << 2;
    if (which >= 15) {                 /* the line's second voice */
        if (which == 16)
            return lb_mode();
        if (which == 20)
            return ln_riff();
        if (which == 23)
            return ln_style_now();
        if (which == 24) {             /* the riff's held notes */
            for (i = 0; i < LN_STEPS; i++) {
                uint32_t st, len;
                r += rf_lay(i, &st, &len) && len >= 2u;
            }
            return r;
        }
        if (which >= 21) {             /* the riff's steps (of the 32) jumping off the pedal; doubled */
            for (i = 0; i < LN_STEPS; i++)
                r += ln_on(w, i) && (which == 21 ? !rf_ped(rf_k(i)) : rf_double(rf_k(i)));
            return r;
        }
        if (which == 17)
            return (int)ln.b_hits;
        for (i = 0; i < LN_STEPS; i++)
            r += which == 15 ? lb_on(w, i) : which == 18 ? ln_a_on(w, i) && lb_on(w, i) : ln_a_on(w, i);
        return r;
    }
    if (which >= 9)
        return which == 9 ? fx.auto_held | (fx.auto_key >= 0 ? 1 << fx.auto_key : 0) : which == 10 ? fx.auto_out | (fx.auto_atm < 0.5f ? 1 << PART_ATMOS : 0)
               : which == 11 ? ag_do : which == 12 ? (int)ag_thrown
               : which == 13 ? (int)ag_lights() : (int)(fx.auto_atm * 100.0f + 0.5f);
    if (which <= 3)
        return which == 0 ? (int)ev.fired : which == 1 ? ev.nmem : which == 2 ? ev.last_type : (int)ln.drawn;
    for (i = 0; i < LN_STEPS; i++)     /* the line's steps as heard now: 4 on, 5 the highest note, 6 sliding */
        r = which == 4 ? r + ln_on(w, i) : which == 5 ? (i && r > ln_note(w, i) ? r : ln_note(w, i))
                                                     : r + ln_slide(w, i);
    return r;
}
const char *ps_event_name(int type)
{
    return type >= EV_NTYPE ? KEY_SOUND[(unsigned)(type - EV_NTYPE) % 16u].name : EV_NAME[(unsigned)type % EV_NTYPE];
}
int ps_rhythm(void) { return ev.rk; }
const char *ps_rhythm_name(int k)
{
    static const char *const N[11] = {"3/16", "1/8", "1/8T", "CLIMB", "FALL", "WANDER", "SCATTER", "LEAP", "RISER",
                                      "DOWN", "LONG"};
    return k >= 0 && k < 27 && key_black(k) ? N[key_blacki(k)] : "";
}

static void mods(const world_t *w)     /* the macros and the moved tempo and root, as a block begins */
{
    m.energy = (float)(par[P_ENERGY] - 50) / 50.0f;
    m.detail = (float)(par[P_DETAIL] - 50) / 50.0f;
    m.dark = (float)(par[P_DARK] - 50) / 50.0f;
    m.drift = (float)par[P_DRIFT] / 100.0f;
    m.root = auto_root ? auto_root : w->root + par[P_ROOT];
    m.bpm = ext_bpm > 0.0f ? ext_bpm : auto_bpm > 0.0f ? auto_bpm : w->bpm + (float)par[P_TEMPO];
#if ROCKET_PUMA
    {                                  /* PUMA: the song's key; one tempo whatever the world */
        const puma_song_t *ps = puma_song_for((int)(w - W));
        if (ps && !auto_root)
            m.root = puma_root(ps) + par[P_ROOT];
        if (ext_bpm <= 0.0f && auto_bpm <= 0.0f)
            m.bpm = puma_bpm() + (float)par[P_TEMPO];
    }
#endif
}

/* a build's bars but FAKE's last (its false drop's) */
static uint32_t build_len(void) { return s.bk == PS_BUILD_FAKE && s.sec_len > 1u ? s.sec_len - 1u : s.sec_len; }
/* its ending's beats (its last bar's last: VOID the bar, or two in a 2-bar build; TAPE, ECHO two; the rest one), at
 * beat here (FAKE: before its false drop) */
static int build_end(uint32_t beat)
{
    uint32_t n = s.be == PS_END_VOID ? (build_len() > 2u ? 4u : 2u) : s.be == PS_END_TAPE || s.be == PS_END_ECHO ? 2u : 1u;
    return s.sec == SEC_BUILD && s.sec_bar + 1u == build_len() && beat + n >= 4u;
}
static int build_breath(uint32_t beat)   /* silent here: its ending's (BREATH, PICKUP its last beat; VOID its beats;
                                          * ECHO its last; RUSH, TAPE, REVERSE none: the music goes on beneath) */
{
    return build_end(beat) && s.be != PS_END_RUSH && s.be != PS_END_TAPE && s.be != PS_END_REVERSE &&
           (s.be != PS_END_ECHO || beat == 3u);
}
static int build_fake(void) { return s.sec == SEC_BUILD && s.bk == PS_BUILD_FAKE && s.sec_bar >= build_len(); }
static int build_grooves(void)         /* the groove goes on through it (FILTER: by turns; STUTTER: repeated; HALF:
                                        * in half time; STAIRS: rising; GATE: cut) */
{
    return s.sec == SEC_BUILD && (s.bk == PS_BUILD_FILTER || s.bk == PS_BUILD_STUTTER || s.bk == PS_BUILD_HALF ||
                                  s.bk == PS_BUILD_STAIRS || s.bk == PS_BUILD_GATE);
}
static int half_build(void) { return s.sec == SEC_BUILD && s.bk == PS_BUILD_HALF; }
static int acid_build(void) { return s.sec == SEC_BUILD && s.bk == PS_BUILD_ACID; }
/* FILTER's parts come in by turns, not all at once: the kick from its start, the perc from its second quarter, the
 * bass (thinned by then) from its half */
static int filter_in(int part, uint32_t beat)
{
    uint32_t pb = s.sec_bar * 4u + beat;
    return s.bk != PS_BUILD_FILTER || part == PART_KICK || pb >= s.sec_len * (part == PART_PERC ? 1u : 2u);
}

/* a roll's step in ticks at beat pb of the build: quarters for its first quarter, eighths for its second, then
 * sixteenths (TRIPLET: eighth and sixteenth triplets; SINK the other way, slowing) */
static uint32_t roll_every(uint32_t pb)
{
    uint32_t len = build_len(), q = pb < len ? 0u : pb < 2u * len ? 1u : 2u;
    static const uint8_t E[3][3] = {{24, 12, 6}, {24, 8, 4}, {6, 12, 24}};
    uint32_t e = E[s.bk == PS_BUILD_TRIP ? 1 : s.bk == PS_BUILD_SINK ? 2 : 0][q];
    return s.be == PS_END_RUSH && pb + 1u == 4u * len ? e / 2u : e;   /* (RUSH: its last beat twice as fast) */
}
/* POLY's kick: dotted eighths against the bar (from its half dotted sixteenths, its last quarter sixteenths; RUSH's
 * last beat 32nds); *st the beat its grid counts from */
static uint32_t poly_grid(uint32_t pb, uint32_t *st)
{
    uint32_t len = build_len();
    *st = pb < 2u * len ? 0u : pb < 3u * len ? 2u * len : 3u * len;
    return s.be == PS_END_RUSH && pb + 1u == 4u * len ? 3u : *st == 0u ? 18u : *st == 2u * len ? 9u : 6u;
}

/* the build's roll, louder beat by beat: a clap's, or (KICK) the kick's; its last beat silent. POLY: the kick on
 * dotted eighths against the bar (from its half on dotted sixteenths, its last quarter sixteenths), the clap on 2
 * and 4. FAKE's last bar: the drop for a beat (the kick, the bass, the crash), then sixteenths of the clap, rising.
 * FILTER and STUTTER: none (the groove goes on: perc_step) */
static void build_step(uint32_t t, uint32_t beat)
{
    uint32_t len = build_len(), pb = s.sec_bar * 4u + beat;
    if (build_breath(beat))
        return;
    if (s.bk == PS_BUILD_ACID) {       /* ACID: the hats on the offbeats, harder as it goes (the bass: step) */
        if (t == 12u) {
            s.h_t = 0.0f;
            s.h_v = (0.5f + 0.5f * (float)pb / (float)(4u * len)) * (float)par[P_HATS] / 50.0f;
            ps_ui.hits[HIT_PERC]++;
        }
        return;
    }
    if (build_fake()) {
        if (beat == 0u) {
            if (t == 0u) {
                s.x_t = 0.0f;          /* the crash, as if */
                ps_ui.hits[HIT_PERC]++;
            }
        } else if (t % 6u == 0u) {
            s.c_t = 0.0f;
            s.c_v = 0.45f + 0.55f * (float)((beat - 1u) * 4u + t / 6u) / 11.0f;
            ps_ui.hits[HIT_PERC]++;
        }
        return;
    }
    if (s.bk == PS_BUILD_POLY) {
        uint32_t st, grid = poly_grid(pb, &st);
        if (((pb - st) * TPB + t) % grid == 0u) {
            s.k_t = 0.0f;
            s.k_ph = 0.0f;
            ps_ui.hits[HIT_KICK]++;
        }
        if (t == 0u && (beat == 1u || beat == 3u)) {
            s.c_t = 0.0f;
            s.c_v = 0.6f + 0.4f * (float)pb / (float)(4u * len);
            ps_ui.hits[HIT_PERC]++;
        }
        return;
    }
    if (t % roll_every(pb))
        return;
    if (s.bk == PS_BUILD_KICK) {
        s.k_t = 0.0f;
        s.k_ph = 0.0f;
        ps_ui.hits[HIT_KICK]++;
        return;
    }
    s.c_t = 0.0f;
    s.c_v = 0.35f + 0.65f * (float)pb / (float)(4u * len - 1u);
    ps_ui.hits[HIT_PERC]++;
}

/* bar: since PLAY (the parts come in over the first bars); rb: since the last drop (the phrases) */
#if ROCKET_HITIGER
#endif
static void perc_step(const world_t *w, uint32_t t, uint32_t beat, uint32_t bar, uint32_t rb, int fill)
{
    uint32_t six = t / 6u;             /* the sixteenth in the beat */
    static const float HAT_V[4] = {0.55f, 0.80f, 0.0f, 1.0f};
    float hats = (float)par[P_HATS] / 50.0f;
    if (s.sec == SEC_BUILD && !build_grooves()) {
        build_step(t, beat);
        return;
    }
    if (s.sec == SEC_BUILD) {          /* FILTER, STUTTER: the groove's (FILTER: from its second quarter, the hats harder
                                        * as it rises); its last beat silent */
        if (build_breath(beat) || !filter_in(PART_PERC, beat))
            return;
        if (s.bk == PS_BUILD_FILTER)
            hats *= 1.0f + 0.6f * ((float)s.sec_bar * 4.0f + (float)beat) / (float)(4u * s.sec_len);
    }
    if (s.sec == SEC_BREAK)
        return;
    if (t % 6u) {                      /* between sixteenths: at high Detail, a 32nd flam on the hats now and then */
        if (t % 3u == 0u && six != 2u && m.detail > 0.3f && s.out != 1u && !fill &&
            (float)(rnd() % 100u) < 60.0f * (m.detail - 0.3f)) {
            s.h_t = 0.0f;
            s.h_v = 0.35f * hats;
            ps_ui.hits[HIT_PERC]++;
        }
        return;
    }
    if (t == 0u && beat == 0u && rb % 8u == 0u) {    /* a phrase begins: who sits it out */
        float p = (float)par[P_SITOUT] * (1.0f - 0.7f * m.energy);
        s.out = 0;
        if (bar >= 32u && rb > 0u && (float)(rnd() % 100u) < p)   /* (not on a drop's first phrase) */
            s.out = (uint8_t)(1u + rnd() % (w->ride ? 4u : 3u));
        ps_ui.sitting_out = (int8_t)s.out;
    }
    if (fill) {                        /* the fill's beat: a clap roll, rising */
        s.c_t = 0.0f;
        s.c_v = 0.45f + 0.18f * (float)six;
        ps_ui.hits[HIT_PERC]++;
        return;
    }
    if (six != 2u && s.out != 1u && hats > 0.0f) {
        int weak = six == 0u;          /* (on the kick) */
        if (!(weak && m.energy < 0.0f && (float)(rnd() % 100u) < -70.0f * m.energy)) {   /* low Energy: fewer */
            s.h_t = 0.0f;
            s.h_v = HAT_V[six] * hats * (0.85f + 0.15f * (float)(rnd() % 100u) / 100.0f);
            ps_ui.hits[HIT_PERC]++;
        }
    }
    if (six == 2u && bar >= 8u && s.out != 2u && hats > 0.0f) {
        s.o_t = 0.0f;
        s.o_v = hats > 1.0f ? 1.0f : hats;
        ps_ui.hits[HIT_PERC]++;
    }
    if (six == 0u && (half_build() ? beat == 2u : beat == 1u || beat == 3u) && bar >= 16u && s.out != 3u) {
        {
            s.c_t = 0.0f;
            s.c_v = (float)par[P_CLAP] / 50.0f;
        }
        ps_ui.hits[HIT_PERC]++;
    }
    if (w->ride && six % 2u == 0u && bar >= 24u && s.out != 4u) {
        s.r_t = 0.0f;
        s.r_v = six == 2u ? 1.0f : 0.6f;
    }
#if ROCKET_HITIGER
    if (six == 3u && bar >= 8u && par[P_HT_STAB] > 0 && s.out != 3u) {   /* STAB: each beat's last sixteenth */
        s.c_t = 0.0f;
        s.c_v = (float)par[P_HT_STAB] / 60.0f * (beat == 3u ? 1.0f : 0.8f);
        ps_ui.hits[HIT_PERC]++;
    }
#endif
}

/* The lengths' sway: FILLS, BUILD and GAP give the usual length, DRIFT how often it is the next one down or up
 * instead. Dice of their own, a hash of where and which (the music's own dice stay as they were): at DRIFT 0 the
 * lengths are the knobs' exactly. */
static float vary_u(uint32_t at, uint32_t salt)   /* 0..1, the same for the same place */
{
    uint32_t x = at * 0x9E3779B9u ^ salt ^ s.drops * 0x85EBCA6Bu;
    x ^= x >> 16;
    x *= 0x7FEB352Du;
    x ^= x >> 15;
    x *= 0x846CA68Bu;
    x ^= x >> 16;
    return (float)(x >> 8) / 16777216.0f;
}

static int vary_step(uint32_t at, uint32_t salt, float p)   /* -1, 0 or +1: down or up with p/2 each */
{
    float u = vary_u(at, salt);
    return u < 0.5f * p ? -1 : u < p ? 1 : 0;
}

#define VARY_P (0.6f * m.drift)        /* (DRIFT 50: three lengths in ten another) */

static int fill_now(uint32_t bar, uint32_t beat)   /* this beat a fill's (the bass rests) */
{                                      /* FILLS' period, each 32 bars: its own, or half or twice it */
    static const uint8_t EVERY[6] = {0, 32, 16, 8, 4, 4};
    int k = clampi(par[P_FILLS], 0, 4);
    uint32_t e;
    if (!k || beat != 3u)
        return 0;
    k += vary_step(bar / 32u, 0xF111u, VARY_P);   /* (a longer period: a step down the list) */
    e = k <= 0 ? 64u : EVERY[k];
    return bar % e == e - 1u;
}

static void enter(int sec, uint32_t len)
{
    s.sec = (uint8_t)sec;
    s.sec_bar = 0;
    s.sec_len = len;
    s.kit_bars = 0;                    /* (the kit's shape: the groove's only) */
    ag_section(sec);
}

static void enter_build(const world_t *w)   /* a build: BUILD's bars, its kind (AUTO: by the world's leaning, not the
                                             * last one again) */
{
    int k = build_want;
    if (k == PS_BUILD_AUTO) {
        uint32_t sum = 0, r, i;
        for (i = 0; i < PS_NBUILD - 1u; i++)
            sum += s.bk == PS_BUILD_ROLL + (int)i ? 0u : w->bk[i];
        r = sum ? rnd() % sum : 0u;
        for (i = 0; i < PS_NBUILD - 1u; i++) {
            uint32_t p = s.bk == PS_BUILD_ROLL + (int)i ? 0u : w->bk[i];
            if (r < p)
                break;
            r -= p;
        }
        k = PS_BUILD_ROLL + (int)(i < PS_NBUILD - 1u ? i : 0u);
    }
    s.bk = (uint8_t)k;
    ps_ui.build_kind = (int8_t)k;
    k = end_want;                      /* its ending (AUTO: any but the last) */
    if (k == PS_END_AUTO) {
        k = PS_END_BREATH + (int)(rnd() % (s.be >= PS_END_BREATH ? PS_NEND - 2u : PS_NEND - 1u));
        if (s.be >= PS_END_BREATH && k >= s.be)
            k++;
    }
    s.be = (uint8_t)k;
    ps_ui.build_end = (int8_t)k;
    float u = vary_u(s.builds++, 0xB111u);   /* its length swayed: longer as the rest (p/2), shorter a third as often */
    int d = u < VARY_P / 6.0f ? -1 : u >= 0.5f * VARY_P && u < VARY_P ? 1 : 0;
    enter(SEC_BUILD, BUILD_BARS[clampi(par[P_BUILD_LEN] + d, 0, 2)] +
                     (k == PS_BUILD_FAKE));   /* (FAKE: its false drop's bar) */
}

static void drop(uint32_t bar)         /* on this bar's first tick: the groove again, a shade other */
{
    enter(SEC_MAIN, 0);
    s.origin = s.last_drop = bar;
    s.drops++;
    {                                  /* another of the bass's colours; or, less often the higher DRIFT, the same */
        uint32_t n = ntypes(PART_BASS), r = rnd() % (n - 1u);
        if (vary_u(0u, 0xBA55u) >= 0.4f * (1.0f - m.drift))
            s.type[PART_BASS] = (uint8_t)((s.type[PART_BASS] + 1u + r) % n);
    }
    s.out = 0;
    ps_ui.sitting_out = 0;
    kit_morph(1.0f);                   /* (MORPH: now and then the kit too) */
    s.x_t = 0.0f;                      /* the crash */
    ps_ui.hits[HIT_PERC]++;
}

static int drop_next(void)             /* the bar about to begin is a drop's (as section_bar will have it) */
{
    return drop_n != s.drop_seen || (s.sec == SEC_BUILD && s.sec_bar + 1u >= s.sec_len);
}
static void section_bar(const world_t *w, uint32_t bar)   /* a bar begins: the cues, and what comes on its own */
{
    uint32_t cue = cue_n, dn = drop_n, bn = build_n;
    int brk = cue != s.cue_seen, now = dn != s.drop_seen, build = bn != s.build_seen;
    s.cue_seen = cue;
    s.drop_seen = dn;
    s.build_seen = bn;
    s.sec_bar++;
    if (now) {
        drop(bar);
        return;
    }
    if (s.sec == SEC_MAIN) {
        uint32_t rb = bar - s.origin;
        if (build)                     /* a build straight from the groove */
            enter_build(w);
        else if (brk)
            enter(SEC_BREAK, 0);
        else if (par[P_BREAKS] > 0 && rb && rb % 32u == 0u && bar - s.last_drop >= GAP_BARS[clampi(par[P_GAP] + vary_step(0u, 0x6A90u, VARY_P), 0, 3)] &&
                 (float)(rnd() % 100u) < 70.0f * m.drift * ((float)par[P_BREAKS] / 50.0f)) {
            int k = clampi(par[P_BREAK_LEN], 0, 4), d = vary_step(0u, 0xB7EAu, VARY_P);   /* (swayed as BUILD's) */
            uint32_t len = k ? BREAK_BARS[clampi(k + d, 1, 4)]   /* (the world's: half or twice it, 4 to 32) */
                             : (uint32_t)clampi(d < 0 ? w->brk / 2 : d > 0 ? w->brk * 2 : w->brk, 4, 32);
            enter(SEC_BREAK, len);
        }
        if (s.sec == SEC_MAIN && rb && rb % 32u == 0u)   /* a long groove: MORPH now and then, half as likely */
            kit_morph(0.5f);
    } else if (s.sec == SEC_BREAK) {
        if (build || (s.sec_len && s.sec_bar >= s.sec_len))   /* (a break cued in a break: nothing) */
            enter_build(w);
    } else if (s.sec_bar >= s.sec_len) {
        drop(bar);
    }
}

/* the bass's turns: at a phrase's end, two beats a few notes off the root (semitones, by the sixteenth; the offbeat's
 * one note takes the last). Up only: below the root is too low to hear. The second beat is the last the bass sounds
 * (before a fill or ROLL: a beat earlier) */
static const int8_t TURN[NTURN][2][4] = {
    {{0, 0, 0, 0}, {1, 1, 1, 1}},      /* STEP: a semitone up, leaning back on the root */
    {{3, 3, 3, 3}, {1, 1, 1, 1}},      /* FALL: a minor third, a semitone, and home */
    {{1, 1, 1, 1}, {3, 3, 3, 3}},      /* CLIMB: the other way */
    {{0, 0, 0, 0}, {7, 7, 7, 12}},     /* FIFTH: a fifth, and the octave last */
    {{0, 0, 0, 12}, {0, 0, 0, 12}},    /* JUMP: each beat's last an octave up */
};

static int bass_turn(uint32_t rb, uint32_t beat, uint32_t t, uint32_t pat)   /* the semitones a turn lifts this note */
{
    uint32_t last;
    if (!s.turn || s.sec != SEC_MAIN || rb % 8u != 7u)
        return 0;
    last = fill_now(rb, 3u) || kick_fill(rb) == KF_ROLL ? 2u : 3u;
    if (beat > last || beat + 1u < last)
        return 0;
    return TURN[(s.turn - 1u) % NTURN][beat + 1u - last][pat == 3u ? 3u : t / 6u];
}

static void turn_draw(const world_t *w, uint32_t rb)   /* a phrase begins: its end turned, and how (dice of their own:
                                                        * the music's stay as they were) */
{
    uint32_t sum = 0, r, i;
    s.turn = 0;
    if (vary_u(rb / 8u, 0x7012Eu + (uint32_t)world) * 100.0f >= (float)w->turn)
        return;
    for (i = 0; i < NTURN; i++)
        sum += w->tk[i];
    r = (uint32_t)(vary_u(rb / 8u, 0x70C1Du + (uint32_t)world) * (float)sum);
    for (i = 0; i < NTURN - 1u && r >= w->tk[i]; i++)
        r -= w->tk[i];
    s.turn = (uint8_t)(1u + i);
}

#if ROCKET_HITIGER
#ifndef HT_GATE   /* the bass as measured in the track's bass (Demucs), matched on the host: continuous, gone under the kick,
                   * each sixteenth up in 20 ms and sinking to 55 %; the octave -7 dB, the third -15 under the note */
#define HT_GATE 0.080f                 /* (the note at least this long: the next one takes over) */
#define HT_ATT 0.020f                  /* (the pump's rise) */
#define HT_IDX 0.6f                    /* (the FM's brightness, steady) */
#define HT_IDX_KEEP 1.0f
#define HT_OCT2 (-0.25f)               /* (the octave added, in the phase that adds to the FM's own) */
#define HT_DRIVE 1.6f
#endif
#ifndef HT_SW0
#define HT_SW0 0.45f                   /* (the pump: from 45 % up to full, then down to 55 %) */
#endif
#ifndef HT_SWEND
#define HT_SWEND 0.55f
#endif
static int ht_oct_now;                 /* the bass's octave now (HITIGER's OCTAVE): 0 or 12 */
#endif
static void bass_note(const world_t *w, uint32_t span, int turn)   /* the bass strikes, its room span ticks; turn: semitones
                                                                    * up (a jump then not) */
{
    int jump = w->jump && rnd() % 100u < w->jump ? ((rnd() & 1u) ? 12 : 7) : 0;
    s.b_t = 0.0f;
    s.b_cph = s.b_mph = 0.0f;          /* every note from the same place: the roll is tight */
    s.b_gate = w->gate * cf.b_len * s.tick_len * (float)span / PS_SR;   /* (LENGTH) */
    {   /* room for its 3 ms release before the next */
        float most = fm_minf(0.95f * s.tick_len * (float)span / PS_SR, s.tick_len * (float)span / PS_SR - 0.0035f);
        if (s.b_gate > most)
            s.b_gate = most;
    }
#if ROCKET_HITIGER
    s.b_inc = note_hz(m.root + s.lift + ht_oct_now + (turn ? turn : jump)) / PS_SR;
#else
    s.b_inc = note_hz(m.root + s.lift + (turn ? turn : jump)) / PS_SR;
#endif
    ps_ui.hits[HIT_BASS]++;
}

#if ROCKET_HITIGER
/* ------------------------------------------- ROCKET HITIGER: the hi-tech engine's own (tools/make_puma.py hitiger) ---
 * Heard in a hi-tech track taken apart (200 BPM, E Phrygian): the bass rolling on the sixteenths and turning up a
 * semitone on each beat's last one, before the kick (now and then a little melody of its own: F-E-E, D-Eb-F); its root
 * 8 bars on E, 8 on F#, a fourth up (A) through the build before a drop, walking (D, Eb, F#, G, F) through the break,
 * where the kick is out and the bass stays; low in the hard parts, an octave up between; a stab on each beat's last
 * sixteenth; the kick's fills at a phrase's end (dotted, eighths, stumbling, half); and acid splashes over it. */
/* the roots, 4 bars each (a 16-bar cycle); E-F#-F as the track's bass has it: 8 bars on E, 4 on F#, 4 on F */
static const int8_t HT_PROG[5][4] = {{0, 0, 0, 0}, {0, 0, 2, 1}, {0, 0, 3, 5}, {0, 0, -2, -4}, {0, 1, 0, -1}};
static const int8_t HT_WALK[8] = {-2, -1, -2, 2, -1, 0, 3, 1};    /* the break's, 4 bars each */
static int ht_prog(uint32_t rb)        /* the semitones over the root now (PROG) */
{
    int k = clampi(par[P_HT_PROG], 0, 4);
    if (!k)
        return 0;
    if (s.sec == SEC_BUILD)            /* the turn before the drop: a fourth up */
        return 5;
    if (s.sec == SEC_BREAK)
        return HT_WALK[(s.sec_bar / 4u) % 8u];
    return HT_PROG[k][(rb / 4u) % 4u];
}
static int ht_oct(uint32_t rb)        /* as the track: E2 in the grooves, an octave down (E1) through the peaks */
{
    int k = clampi(par[P_HT_OCT], 0, 2);
    return k == 0 ? -12 : k == 1 ? 0 : s.drops && (rb / 16u) % 2u == 0u ? -12 : 0;   /* (PHRASE: 16 bars low after a drop, 16 up) */
}
/* the bass's turns on the beats (TURN): up to 50, how many beats turn their last sixteenth up a semitone; over it, all
 * of them, and more and more beats a cell of their own (the 2nd, 3rd and 4th sixteenths), the same for two bars */
static const int8_t HT_MEL[8][3] = {{0, 0, 1}, {0, 0, 2}, {1, 0, 0}, {-2, -1, 1}, {0, 1, 0}, {0, 0, -1}, {3, 1, 0}, {0, 12, 0}};
static int ht_turn(uint32_t rb, uint32_t beat, uint32_t t)
{
    int v = par[P_HT_TURN];
    uint32_t six = t / 6u, at = (rb / 2u) * 8u + (rb & 1u) * 4u + beat, pick = 0;
    float u;
    if (v <= 0 || six == 0u || six > 3u)
        return 0;
    u = vary_u(at, 0x47A1u);
    if (v <= 50)
        return six == 3u && u * 50.0f < (float)v ? 1 : 0;
    if (u * 100.0f < (float)(v - 50) * 2.0f)
        pick = 1u + (uint32_t)(vary_u(at, 0x5EEDu) * 7.0f) % 7u;
    return HT_MEL[pick][six - 1u];
}
static uint16_t ht_kmask;              /* the kick this bar, a bit a sixteenth (0: as ever) */
static void ht_kfill_draw(uint32_t rb) /* a bar begins: the kick's fill at a 16-bar phrase's end (FILLS: how often) */
{
    static const uint16_t M[4] = {0x9999u, 0x5555u, 0x999Du, 0x0101u};   /* dotted, eighths, stumbling, half */
    int f = clampi(par[P_FILLS], 0, 4);
    ht_kmask = 0;
    if (!f || s.sec != SEC_MAIN || rb < 16u || rb % 16u != 15u || vary_u(rb, 0xD077u) * 4.0f >= (float)f)
        return;
    ht_kmask = M[(uint32_t)(vary_u(rb, 0xD07Eu) * 4.0f) & 3u];
}
/* ---------------------------------------------------------- HITIGER's synth: the riff's voice and the keys' ---
 * Each voice: three saws, spread in pitch and across the sides (DETUNE); a sub octave (WAVE's left) or a two-operator
 * FM with feedback (its right); the wave folded (FOLD's left) or hard-synced (its right); a resonant low-pass, twice a
 * sample, its envelope opening it (an accent more); driven (DRIVE's left) or crushed (its right); a pitch envelope
 * dropping from up to two octaves above (ENV's right: a zap). The pairs either side of a knob's middle each fade in
 * quickly and out slowly (40 ms, 1.5 s): a knob swung back leaves its sound to die away. */
typedef struct {
    float ph[3], sl, sph, fph, fmp, inc, inc_to, env, amp, lp, bp, lps[2], acc, zap, hold[2], hc, glide;
    uint8_t on, gate, lite;            /* (lite: one saw, the filter once a sample: the riff's, the CPU's sake) */
} hs_t;
static hs_t hs_riff = {.lite = 1}, hs_play;
static float hs_pa[5], hs_pb[5];       /* WAVE, FOLD, DRIVE, ENV, DETUNE: the left's amount, the right's (smoothed) */
/* BEND: each instrument's waves bent, a knob either side of its middle (as OSC's): left FOLD (the wave folded over
 * itself, swelling with a slow LFO, two bars), right BUBBLE (a resonant band sweeping on an LFO that quickens as it goes
 * up: a bar .. a sixteenth). Quickly in, slowly out. KICK BASS SYNTH ACID PERC EVENTS ATMOS LINE */
#define BD_N 8
static const uint8_t BD_P[BD_N] = {P_BD_KICK, P_BD_BASS, P_BD_SYN, P_BD_ACID, P_BD_PERC, P_BD_EV, P_BD_ATMOS, P_BD_LINE};
static float bd_a[BD_N], bd_b[BD_N], bd_ls[BD_N], bd_fc[BD_N], bd_ph[BD_N], bd_phs, bd_st[BD_N][2][2];
static float bd(int k, int ch, float x)   /* a sample of instrument k (channel ch) bent */
{
    float a = bd_a[k], b = bd_b[k];
    if (a > 0.003f) {                  /* FOLD: driven into a triangle fold (the level kept) */
        float g = 1.0f + 6.0f * a * bd_ls[k], y = x * g + 1.0f, f;
        y -= 4.0f * (float)(int32_t)(y * 0.25f + (y < 0.0f ? -1.0f : 0.0f));
        f = (y > 2.0f ? 4.0f - y : y) - 1.0f;
        x += (f * (1.0f - 0.25f * a) - x) * fm_minf(1.0f, 2.0f * a);
    }
    if (b > 0.003f) {                  /* BUBBLE: a Chamberlin band-pass, resonant, its cutoff on the LFO */
        float *st = bd_st[k][ch], hp = x - st[0] - 0.22f * st[1];
        st[1] += bd_fc[k] * hp;
        st[0] += bd_fc[k] * st[1];
        st[1] = fm_clampf(st[1], -4.0f, 4.0f);
        x = x * (1.0f - 0.55f * b) + 1.6f * b * st[1];
    }
    return x;
}
static int ht_play_note = -1, ht_live_root;   /* the keys' note sounding; BASS's key: the track's root moved */
static uint32_t ht_held[4];            /* the notes held (MIDI numbers, a bit each): the last one sounds */
/* the long story: the helpers (ACID's riff, LINE 2) walking a long arc over the pattern, four chapters, the riff taking
 * from the pattern's melody: as it is, an octave up and sparser, upside down, a fifth up; its filter and its density, LINE
 * 2's level riding slow waves across the arc. LFO held (ACID, STORY): the next chapter */
static uint32_t ht_story_bar, ht_story_skip;
static volatile float ht_agev[5];      /* AGE: the groups' resting, from the UI (the keys' synth, ACID, LINE, EVENTS, ATMOS) */
static float ht_ages[5];               /* (smoothed: out slowly, back quickly) */
void ps_ht_chapter(void) { ht_story_skip += 2u; }   /* (seen as a quarter arc on, at the next bar: below) */
void ps_ht_age(int g, float a) { if (g >= 0 && g < 5) ht_agev[g] = a; }
static uint32_t ht_arc(void) { return 16u << clampi(par[P_ST_ARC], 0, 3); }   /* (16, 32, 64, 128 bars) */
static uint32_t ht_story_six;          /* (the sixteenths within the bar, for the curve between bars) */
static float ht_story_p(void)
{
    return ((float)(ht_story_bar % ht_arc()) + (float)ht_story_six / 16.0f) / (float)ht_arc();
}
static float ht_story_c(void)          /* the story's curve: rising to its peak three quarters in, falling away after */
{
    float p = ht_story_p();
    return p < 0.75f ? p / 0.75f : (1.0f - p) / 0.25f;
}
/* the peak's arpeggio: past 85 % of the curve, the keys' synth (the main one, when no hand holds a note) runs up the
 * chord, 2 to 16 notes a bar as the track's intensity now has it (ENERGY, the drop, the curve itself) */
static uint8_t ht_arp_on;
static float ht_story_cv;              /* (the curve, as of this sixteenth) */
static void hs_trig(hs_t *v, float hz, float acc, int slide);
static void ht_arp_step(uint32_t beat, uint32_t t)
{
    static uint32_t i;
    float x, c;
    uint32_t n, per, q;
    if (t % 6u)
        return;
    q = beat * 4u + t / 6u;
    ht_story_six = q;
    ht_story_cv = ht_story_c();        /* (the mix reads it every sample: worked out once a sixteenth) */
    c = ht_story_cv;
    if (par[P_ST_DEPTH] <= 0 || c < 0.85f || ht_play_note >= 0 || s.sec == SEC_BREAK) {
        if (ht_arp_on) {
            hs_play.gate = 0;
            ht_arp_on = 0;
        }
        return;
    }
    x = 0.3f * (m.energy + 1.0f) + (s.sec == SEC_MAIN ? 0.15f : 0.0f) + 0.45f * (c - 0.85f) / 0.15f;
    n = x < 0.35f ? 2u : x < 0.6f ? 4u : x < 0.85f ? 8u : 16u;
    per = 16u / n;
    if (q % per == 0u) {
        static const int8_t UP[8] = {0, 2, 4, 7, 4, 2, 7, 9};   /* (the scale's degrees: up the chord and over) */
        int deg = UP[i++ % 8u];
        hs_play.glide = 1.0f;
        hs_trig(&hs_play, note_hz(m.root + s.lift + 36 + ln_scale_note(deg) + (deg >= 7 ? 0 : 0)), 0.6f, 0);
        ht_arp_on = 1;
    } else if (per >= 2u && q % per == per / 2u)
        hs_play.gate = 0;              /* (a note half its step: "pi") */
}
int ps_ht_story(void)
{
    uint32_t a = ht_arc(), b = ht_story_bar % a;
    return (int)(b * 4u / a) * 1000 + (int)(b % (a / 4u)) + 1;
}
static const int8_t HT_PRESET[8][8] = {   /* WAVE DETUNE (left: spread, right: spread breathing) FOLD DRIVE CUTOFF RESO ENV DECAY */
    {45, 15, 50, 55, 72, 25, 35, 55},      /* SUPERSAW: wide, bright */
    {50, 50, 50, 72, 22, 88, 8, 28},        /* ACID 303: one saw, the filter screaming */
    {92, 46, 50, 45, 92, 15, 88, 18},       /* FM LASER: FM, dropping from on high */
    {78, 35, 18, 78, 38, 62, 30, 60},      /* GROWL: FM folded, driven */
    {66, 50, 50, 50, 85, 35, 97, 12},       /* ZAP DOWN */
    {88, 50, 50, 38, 100, 8, 50, 75},       /* BELL */
    {44, 44, 34, 30, 18, 96, 6, 24},       /* SQUELCH */
    {30, 4, 82, 42, 62, 22, 66, 80},      /* HOOVER: spread, synced, bending */
};
const int8_t *ps_ht_preset(int k) { return HT_PRESET[(unsigned)k % 8u]; }
static float hs_hz(int note) { return 440.0f * fm_exp2f(((float)note - 69.0f) / 12.0f); }
static void hs_trig(hs_t *v, float hz, float acc, int slide)
{
    v->inc_to = fm_minf(hz / PS_SR, 0.45f);
    if (!slide || !v->on) {
        if (!v->on)
            v->inc = v->inc_to;
        v->env = 1.0f;
        v->acc = acc;
        v->zap = fm_exp2f(2.0f * hs_pb[3]) - 1.0f;   /* (ENV's right: up to two octaves above, falling) */
    }
    v->on = v->gate = 1;
}
/* the notes' loop (REC, as the events' keys have it: tapped, from the next bar, up to four bars, REC again to close;
 * held, gone): what the keys play on the synth or the VOICE track, each note where it fell, again each time round */
#define HT_TAKE_N 80u
static uint32_t ht_take[HT_TAKE_N];    /* (a note, packed: its tick 10 bits, note 7, velocity 7, on 1, inst 3) */
#define HTK_POS(e) ((int32_t)((e) & 0x3FFu))
static uint32_t ht_take_n, ht_take_start = 0xFFFFFFFFu;
static void ht_note_play(int inst, int note, int vel, int on);
static void ht_note_do(int note, int vel, int on)   /* (render) a key or a MIDI note, live: played, and taken */
{
    int inst = par[P_PL_INST];
    if (take.rec && inst >= 1 && inst != 4) {
        int32_t pos = (int32_t)(s.tick - take.start);
        if (take.start != ht_take_start) {
            ht_take_n = 0;
            ht_take_start = take.start;
        }
        if (pos >= 0 && pos < 1024 && ht_take_n < HT_TAKE_N)
            ht_take[ht_take_n++] = (uint32_t)pos | (uint32_t)(note & 127) << 10 | (uint32_t)(vel & 127) << 17
                                   | (uint32_t)(on != 0) << 24 | (uint32_t)(inst & 7) << 25;
    }
    ht_note_play(inst, note, vel, on);
}
static void ht_take_step(void)         /* (each tick) the notes' loop: cleared with a new take, played round */
{
    uint32_t i;
    int32_t pos;
    if (take.rec && take.start != ht_take_start) {
        ht_take_n = 0;
        ht_take_start = take.start;
    }
    if (take.rec || !take.len || !ht_take_n)
        return;
    pos = (int32_t)((s.tick - take.start) % take.len);
    for (i = 0; i < ht_take_n; i++)
        if (HTK_POS(ht_take[i]) == pos) {
            uint32_t e = ht_take[i];
            ht_note_play((int)(e >> 25 & 7u), (int)(e >> 10 & 127u), (int)(e >> 17 & 127u), (int)(e >> 24 & 1u));
        }
}
static void ht_note_play(int inst, int note, int vel, int on)
{
    if (inst == 4) {                   /* BASS: the key the track's root (its pitch class over E) */
        if (on)
            ht_live_root = ((note - 52) % 12 + 12) % 12 > 6 ? ((note - 52) % 12 + 12) % 12 - 12 : ((note - 52) % 12 + 12) % 12;
        return;
    }
    if (inst < 1 || inst > 3)
        return;
    if (on)
        ht_held[note >> 5] |= 1u << (note & 31);
    else
        ht_held[note >> 5] &= ~(1u << (note & 31));
    if (on) {                          /* a new note: it sounds (sliding over one held) */
        hs_play.glide = 1.0f - fm_expf(-1.0f / ((0.001f + 0.3f * (float)par[P_PL_GLIDE] / 100.0f) * PS_SR));   /* (to 300 ms) */
        hs_trig(&hs_play, hs_hz(note), (float)vel / 127.0f, ht_play_note >= 0 && par[P_PL_GLIDE] > 0);
        if (inst == 3 && hs_play.zap < 2.0f)   /* ZAP: from two octaves above, whatever ENV says */
            hs_play.zap = 3.0f;
        ht_play_note = note;
    } else if (note == ht_play_note) { /* the one sounding let go: back to the last still held, or released */
        int n, back = -1;
        for (n = 127; n >= 0; n--)
            if (ht_held[n >> 5] >> (n & 31) & 1u) {
                back = n;
                break;
            }
        if (back >= 0) {
            hs_trig(&hs_play, hs_hz(back), hs_play.acc, 1);
            ht_play_note = back;
        } else {
            hs_play.gate = 0;
            ht_play_note = -1;
        }
    }
}
/* the riff (ACID): two bars of sixteenths in the world's (the song's) scale, a new one each phrase; SPLASH more notes,
 * accents, octave jumps, more of it into the echo */
static void ht_acid_step(uint32_t rb, uint32_t beat, uint32_t t)
{
    float spl = (float)par[P_AC_SPLASH] / 100.0f, dens = 0.22f + 0.6f * spl;
    uint32_t q, k;
    if (t % 6u || par[P_AC_LEVEL] <= 0)
        return;
    q = (rb % 2u) * 16u + beat * 4u + t / 6u;
    k = q + (rb / 8u) * 64u + (uint32_t)world * 4096u;
    if (s.sec == SEC_BUILD)
        dens += 0.25f;
    else if (s.sec == SEC_BREAK)
        dens += 0.15f;
    dens += 0.15f * m.energy;
    dens += 0.35f * (float)par[P_ST_DEPTH] / 100.0f * (ht_story_c() - 0.4f);   /* (the story's curve) */
    if (vary_u(k, 0xAC1Du) >= dens) {
        hs_riff.gate = 0;
        return;
    }
    {
        int deg = (int)(vary_u(k, 0xAC2Du) * 8.0f) - 1, oct = vary_u(k, 0xAC3Du) < 0.12f + 0.38f * spl ? 12 : 0;
        int slide = hs_riff.on && hs_riff.gate && vary_u(k, 0xAC4Du) < 0.25f, n = ln_scale_note(deg);
#if ROCKET_PUMA
        {   /* the story: the pattern's melody, by its chapter */
            const puma_song_t *ps = puma_song_for(world);
            uint32_t len = ps ? (uint32_t)(ps->len_lo | ps->len_hi << 8) : 0u, ch = (uint32_t)(ht_story_p() * 4.0f);
            if (len && vary_u(k, 0xAC6Du) * 100.0f < (float)par[P_ST_MELODY]) {
                uint32_t pos = (q + ch * 16u + (rb / 2u) * 32u) % len;
                int v = ps->n[pos];
                if (v == PUMA_REST || (ch == 1u && (q & 1u))) {   /* (a rest; the second chapter sparser) */
                    hs_riff.gate = 0;
                    return;
                }
                if (v == PUMA_TIE)     /* (held: the note before goes on) */
                    return;
                n = ch == 0u ? v : ch == 1u ? v + 12 : ch == 2u ? -v : v + 7;
                oct = 0;
            }
        }
#endif
        hs_riff.glide = 0.0025f;
        hs_trig(&hs_riff, note_hz(m.root + s.lift + 24 + n + oct),
                vary_u(k, 0xAC5Du) < 0.18f + 0.42f * spl ? 1.0f : 0.0f, slide);
    }
}
#endif

static void step(const world_t *w)     /* a tick begins: what strikes on it */
{
    uint32_t t = s.tick % TPB, beat = s.tick / TPB % 4u, bar = s.tick / TPBAR, rb;
    int groove, on, bass_rests, kick_rests, bass;
    uint32_t kf;
    if (s.tick % TPBAR == 0u)
        section_bar(w, bar);
    ag_step();                         /* AUTO PLAY's hands */
    {   /* STUTTER: the music repeated, a quarter, then an eighth, a sixteenth, a 32nd of it (the buffer's, fx.c) */
        static const uint8_t SL[4] = {24, 12, 6, 3};
        fx.auto_slice = s.sec == SEC_BUILD && s.bk == PS_BUILD_STUTTER && !build_breath(beat)
                      ? SL[clampi((int)((s.sec_bar * 4u + beat) / build_len()), 0, 3)] : 0u;
    }
    {   /* STAIRS: a minor third higher each quarter of it; GATE: all of it cut, quarters to 32nds (not under TAPE's
         * or REVERSE's ending) */
        static const uint8_t SL[4] = {24, 12, 6, 3};
        uint32_t q = s.sec == SEC_BUILD && build_len() ? (uint32_t)clampi((int)((s.sec_bar * 4u + beat) / build_len()), 0, 3)
                                                       : 0u;   /* (no build, no length: nothing divided by it) */
        s.lift = (int8_t)(s.sec == SEC_BUILD && s.bk == PS_BUILD_STAIRS ? 3u * q : 0u);
#if ROCKET_HITIGER
        s.lift = (int8_t)(s.lift + ht_prog(bar - s.origin) + ht_live_root);   /* (PROG; BASS's key) */
#endif
        fx.auto_gate = (uint8_t)(s.sec == SEC_BUILD && s.bk == PS_BUILD_GATE && !build_breath(beat) &&
                                 !(build_end(beat) && (s.be == PS_END_TAPE || s.be == PS_END_REVERSE)) ? SL[q] : 0u);
        if (fx.auto_gate && s.tick % fx.auto_gate == 0u) {
            fx.ag_el = 0.0f;           /* (a slice begins) */
            fx.ag_len = fx.auto_gate;
        }
    }
    /* the ending's: TAPE, REVERSE the buffer's (from its first beat's tick); ECHO thrown into the echo, as DUB */
    fx.auto_buf = (uint8_t)(!build_end(beat) ? 0 : s.be == PS_END_TAPE ? FX_TAPE : s.be == PS_END_REVERSE ? FX_REVERSE : 0);
    fx.auto_dub = (uint8_t)(build_end(beat) && s.be == PS_END_ECHO);
    if (t % 6u == 0u)
        fx_sixteenth(t == 0u);
    if (t == 0u) {                     /* a fill cued (a black key): this beat */
        s.fill_beat = fx.fill_req;
        fx.fill_req = 0;
    }
    rb = bar - s.origin;
    groove = s.sec == SEC_MAIN;
    on = groove || (build_grooves() && !build_breath(beat)) || (build_fake() && beat == 0u);   /* the kick and the bass */
    bass_rests = !on || fill_now(rb, beat) || s.fill_beat || (!groove && !filter_in(PART_BASS, beat));
    kick_rests = !on;
#if ROCKET_HITIGER
    if (s.sec == SEC_BREAK && !fill_now(rb, beat) && !s.fill_beat)   /* the break: the kick out, the bass stays */
        bass_rests = 0;
    if (t == 0u && beat == 0u) {
        uint32_t qa = ht_arc() / 4u;
        ht_kfill_draw(rb);
        ht_oct_now = ht_oct(rb);
        if (ht_story_skip) {           /* (LFO held: the next chapter from this bar) */
            ht_story_bar += qa - ht_story_bar % qa;
            ht_story_skip = 0;
        } else
            ht_story_bar++;
    }
#endif
    kf = beat == 3u ? kick_fill(rb) : KF_NONE;   /* a twist on the last beat: DOUBLE, ROLL */
    perc_step(w, t, beat, bar, rb, groove && bass_rests && kf != KF_ROLL);   /* (ROLL: the kick's the fill) */
    if (kf == KF_ROLL)
        bass_rests = 1;
    ev_step(w, t, rb, (uint32_t)((s.tick - s.origin * TPBAR) / 6u), (bar < 4u && !s.drops) || s.sec == SEC_BUILD);
    ln_step(w, t, bar, rb, (uint32_t)((s.tick - s.origin * TPBAR) / 6u));
#if ROCKET_HITIGER
    ht_acid_step(rb, beat, t);
    ht_arp_step(beat, t);
    ht_take_step();
#endif
    if (t == 0u && beat == 0u && rb % 8u == 0u && groove) {   /* a phrase: the bass's shape, now and then another */
        uint32_t r = rnd() % 100u;
        s.pat = (uint8_t)(rb == 0u || r >= (uint32_t)(w->gallop + w->off) ? 0 : r < w->gallop ? 1 : 3);
        r = rnd() % 100u;              /* a bar of triplets: the half's end, the 4th bar or the 8th */
        s.trip_at = (uint8_t)(rb != 0u && r < w->trip ? (r & 1u ? 3u : 7u) : 255u);
        s.turn = 0;                    /* the bass's turn as it ends (not in the intro, nor a drop's first phrase) */
        if (bar >= 16u && rb != 0u)
            turn_draw(w, rb);
        s.kf = KF_NONE;                /* the kick's twist as it ends (not in the intro, nor where the 32nd bar's is) */
        if (bar >= 16u && rb != 0u && par[P_FILLS] && rb % 32u != 24u) {
            static const float F[5] = {0.0f, 0.4f, 0.7f, 1.0f, 1.4f};
            float f = F[clampi(par[P_FILLS], 0, 4)], half = w->bpm >= 168.0f ? 40.0f : 20.0f;
            float u = (float)(rnd() % 1000u);
            s.kf = (uint8_t)(u < 80.0f * f ? KF_DOUBLE : u < 130.0f * f ? KF_ROLL : u < 160.0f * f ? KF_BARE
                             : u < (160.0f + half) * f ? KF_HALF : KF_NONE);
            s.kf_bars = (uint8_t)(1u + (rnd() & 1u));
        }
    }
    if (t == 0u && beat == 0u && shape_want != PS_SHAPE_AUTO) {   /* a shape held (GROOVE's ALGORITHM): from this bar */
        static const uint8_t PAT[PS_NSHAPE] = {0, 0, 1, 3};
        s.pat = PAT[shape_want & 3];
        s.trip_at = 255;
    }
    ps_ui.section = (int8_t)s.sec;
    ps_ui.sec_bar = (uint8_t)(groove ? rb % 8u : s.sec_bar);
    ps_ui.sec_len = (uint8_t)(s.sec == SEC_BUILD ? s.sec_len : 0u);
    ps_ui.drops = s.drops;
    ps_ui.cued = (int8_t)(drop_n != s.drop_seen     ? PS_CUE_DROP
                          : build_n != s.build_seen ? PS_CUE_BUILD
                          : cue_n != s.cue_seen && s.sec == SEC_MAIN ? PS_CUE_BREAK : 0);
    if (t == 0u && beat == 3u && fx.gap_req) {   /* GAP (a black key): this bar's last beat silent */
        fx.gap_req = 0;
        s.gap = 1;
    } else if (t == 0u && beat == 0u)
        s.gap = 0;
    if (s.be == PS_END_PICKUP && build_end(beat) && t == 18u) {   /* PICKUP: its last sixteenth, the kick and the bass */
        s.k_t = 0.0f;
        s.k_ph = 0.0f;
        ps_ui.hits[HIT_KICK]++;
        bass_note(w, 6u, 0);
        return;
    }
    if (acid_build()) {                /* ACID: the bass alone, every sixteenth, an octave up every third (its breath:
                                        * none) */
        if (t % 6u == 0u && !build_breath(beat)) {
            bass_note(w, 6u, 0);
            if ((s.sec_bar * 16u + beat * 4u + t / 6u) % 3u == 2u)
                s.b_inc *= 2.0f;
        }
        return;
    }
    if (fx.half || fx.auto_half || half_build()) {     /* HALF (a black key held, or a build): half time, the kick on 1 and 3, the bass's roll over
                                        * two beats (K-B-B-B, an eighth each); the kick's twists not */
        uint32_t ht = (beat & 1u) * TPB + t;
        if (ht == 0u) {
            if (!kick_rests) {
                s.k_t = 0.0f;
                s.k_ph = 0.0f;
                ps_ui.hits[HIT_KICK]++;
            }
        } else if (ht % 12u == 0u && !bass_rests && !(w->skip && rnd() % 100u < w->skip))
            bass_note(w, 12u, 0);
        return;
    }
#if ROCKET_HITIGER
    if (ht_kmask && groove) {          /* the kick's fill: its sixteenths the kick's, the others the bass's */
        uint32_t q = beat * 4u + t / 6u;
        if (t % 6u)
            return;
        if (ht_kmask >> q & 1u) {
            if (!kick_rests) {
                s.k_t = 0.0f;
                s.k_ph = 0.0f;
                ps_ui.hits[HIT_KICK]++;
            }
        } else if (!bass_rests)
            bass_note(w, 6u, ht_turn(rb, beat, t));
        return;
    }
#endif
    if (t == 0u || (t % 6u == 0u && kf != KF_NONE && kick_at(rb, beat, t))) {   /* (a twist's: its tick the kick's) */
        if (!kick_rests && kick_at(rb, beat, t)) {
            s.k_t = 0.0f;
            s.k_ph = 0.0f;
            ps_ui.hits[HIT_KICK]++;
        }
        return;
    }
    {
        uint32_t pat = kf == KF_DOUBLE ? 0u : bass_pat(rb), roll = pat == 2u ? 4u : 6u;   /* (DOUBLE: K-B-B-K) */   /* triplets: K-b-b-b-b-b; a gallop: K-.-B-B; an
                                                                    * offbeat: K-.-B-. */
        uint32_t span = pat == 3u ? 12u : roll;   /* the room a note has (the offbeat's: to the next kick) */
        bass = t % roll == 0u && !(pat == 1u && t == 6u) && !(pat == 3u && t != 12u);
        if (!bass || bass_rests)
            return;
        if (w->skip && rnd() % 100u < w->skip)   /* a stutter: this one rests */
            return;
#if ROCKET_HITIGER
        {
            int tn = bass_turn(rb, beat, t, pat);
            bass_note(w, span, tn ? tn : ht_turn(rb, beat, t));
        }
#else
        bass_note(w, span, bass_turn(rb, beat, t, pat));
#endif
    }
}

static float kick(float dt)
{
    float f0, f, env, x, t = s.k_t, punch = (float)par[P_KICK_PUNCH] / 50.0f * cf.kick_bright;
    const float *ty;
    if (t < 0.0f)
        return 0.0f;
    if (t == 0.0f) {                                /* its type and DRIVE, as it strikes */
        s.k_ty = KICK_TYPE[s.type[PART_KICK]];
        s.k_mph = 0.0f;
        s.k_dr = s.k_ty[KT_DRIVE];
        s.k_cmp = 1.0f;
        if (cf.k_drive != 1.0f) {                   /* its peak kept the type's (and driven harder, denser: a little
                                                     * under it, the loudness about the same) */
            s.k_dr *= cf.k_drive;
            s.k_cmp = fm_tanhf(s.k_ty[KT_DRIVE]) / fm_tanhf(s.k_dr);
            if (cf.k_drive > 1.0f)
                s.k_cmp *= fm_powf(cf.k_drive, -0.32f);
        }
    }
    ty = s.k_ty;
    if (t >= s.k_len) {
        s.k_t = -1.0f;
        return 0.0f;
    }
    f0 = cf.kick_f0;                                /* tuned to the key */
    f = f0 + f0 * (4.0f + 5.0f * punch) * ty[KT_SWEEP] * dec(&s.k_dfall, t, ty[KT_FALL], dt);   /* the pitch falls: Punch,
                                                     * from how high */
    s.k_ph += f * dt;
    if (s.k_ph >= 1.0f)
        s.k_ph -= 1.0f;
    env = dec(&s.k_dbody, t, s.k_len * ty[KT_BODY] * cf.k_body, dt);   /* (DECAY: the body; its end stays the bass's) */
    env *= 1.0f - (cf.k_fade == 1.0f ? t / s.k_len : fm_powf(t / s.k_len, cf.k_fade));   /* to nothing by its end: the
                                                     * bass's place stays clear (DECAY over 50: later) */
    if (t < 0.0002f)                                /* its first 0.2 ms a slope, not a step (the click too) */
        env *= t / 0.0002f;
    if (ty[KT_FM] > 0.0f) {                         /* KNOCK: a modulator a little off the note, its depth falling fast */
        float mo = fm_sin_turns(s.k_mph) * ty[KT_FM] * dec(&s.k_dfm, t, 0.004f, dt) * 0.159155f;
        if ((s.k_mph += f * 1.53f * dt) >= 1.0f)
            s.k_mph -= 1.0f;
        x = fm_sin_turns(s.k_ph + mo) * env;
    } else
        x = fm_sin_turns(s.k_ph) * env;
    x += (t < 0.002f ? 0.35f * punch * ty[KT_CLICK] * (1.0f - t / 0.002f) : 0.0f) * fm_sin_turns(s.k_ph * 7.0f) *   /* the click */
         (t < 0.0002f ? t / 0.0002f : 1.0f);
    if (ty[KT_NOISE] > 0.0f && t < 0.012f) {       /* CRACK: noise, its lows taken off, gone in a few ms (its own dice) */
        float n;
        s.k_nz = s.k_nz * 1664525u + 1013904223u;
        n = (float)(int32_t)s.k_nz * (1.0f / 2147483648.0f);
        s.k_nb += 0.45f * (n - s.k_nb);           /* (its very top rounded: ~4 kHz up, not a sample's steps) */
        x += 0.6f * ty[KT_NOISE] * (0.6f + 0.4f * punch) * (s.k_nb - s.k_nl) * dec(&s.k_dnz, t, 0.0022f, dt) *
             (t < 0.0005f ? t / 0.0005f : 1.0f);
        s.k_nl = s.k_nb;
    }
    s.k_t = t + dt;
    x = tanh_l(x * s.k_dr) * ty[KT_LEVEL] * s.k_cmp;
    return cf.k_cut > 0.0f ? x * fm_expf(-t * cf.k_cut) : x;   /* (DECAY under 50: cut short after the drive) */
}

/* the bass's colours: ratio, bite, how fast the bite closes, and a blip of pitch as it strikes (octaves, gone in ~3 ms)
 *   ROUND BITTEN METAL HOLLOW  as they were
 *   SNAP   bitten hard and closing four times as fast, the pitch knocked up an instant: a click on each note, round
 *          under it
 *   NASAL  the modulator an octave over the note: odd harmonics only, a hollow buzz */
static const float COLOUR[PS_NTYPE][4] = {{1.0f, 1.0f, 1.0f, 0.0f}, {1.0f, 1.35f, 1.0f, 0.0f}, {1.5f, 0.8f, 1.0f, 0.0f},
                                          {0.5f, 1.25f, 1.0f, 0.0f}, {1.0f, 1.9f, 4.0f, 0.6f}, {2.0f, 0.95f, 1.0f, 0.0f}};

static float bass(const world_t *w, float dt)
{
    float t = s.b_t, idx, env, x, mo, bite = (float)par[P_BASS_BITE] / 50.0f * COLOUR[s.type[PART_BASS]][1];
    float depth = 0.5f * m.drift * 2.0f;           /* the slow movement's depth: Drift (50: as the world has it) */
    if (t < 0.0f)
        return s.lp *= 0.99f;
#if ROCKET_HITIGER
    /* the hi-tech roll, as measured in the track: each sixteenth swelling (~30 ms), a gap before the next (the note
     * ~58 ms of the 75), round: the octave strong, the third weak */
    {
        float gate = fm_maxf(s.b_gate, HT_GATE);   /* (continuous: the next sixteenth takes over) */
        if (t < gate)
            env = t < 0.001f ? t / 0.001f : 1.0f;   /* (the swell after the drive, below) */
        else {
            env = 1.0f - (t - gate) / 0.006f;
            if (env <= 0.0f) {
                s.b_t = -1.0f;
                env = 0.0f;
            }
        }
    }
    if (0) {
    } else
#endif
    if (t < s.b_gate)
        env = t < 0.001f ? t / 0.001f : 1.0f;
    else {
        env = 1.0f - (t - s.b_gate) / 0.003f;      /* a 3 ms release */
        if (env <= 0.0f) {
            s.b_t = -1.0f;
            env = 0.0f;
        }
    }
    idx = w->index * bite * (1.0f - 0.5f * depth + depth * s.drift);   /* the slow movement opens and closes it */
    idx = idx * dec(&s.b_didx, t, 1.0f / (cf.b_idx_k * COLOUR[s.type[PART_BASS]][2] * (1.0f - 0.8f * cf.acid)), dt) +
          w->floor * bite * cf.b_floor;   /* (DECAY: how fast it closes; ACID: slower, staying open) */
    idx *= 1.0f + 2.5f * cf.acid;      /* (ACID: opening, screaming) */
#if ROCKET_HITIGER   /* (steady through the note: its swell is the envelope's, not the brightness's) */
    idx = w->index * bite * HT_IDX * (1.0f - 0.5f * depth + depth * s.drift) + w->floor * bite * cf.b_floor;
    idx *= 1.0f + 2.5f * cf.acid;
#endif
    mo = fm_sin_turns(s.b_mph);
    x = fm_sin_turns(s.b_cph + idx * mo * 0.159155f) * env;
#if ROCKET_HITIGER
    {
        float p2 = 2.0f * s.b_cph;     /* (the octave in, plainly) */
        if (p2 >= 1.0f)
            p2 -= 1.0f;
        x = x * HT_IDX_KEEP + HT_OCT2 * fm_sin_turns(p2) * env;
    }
#endif
    {
        float inc = s.b_inc, blip = COLOUR[s.type[PART_BASS]][3];
        if (blip > 0.0f && t < 0.015f)             /* SNAP: the pitch knocked up as it strikes */
            inc *= fm_exp2f(blip * dec(&s.b_dblip, t, 0.003f, dt));
        s.b_cph += inc;
        if (s.b_cph >= 1.0f)
            s.b_cph -= 1.0f;
        s.b_mph += inc * w->ratio * COLOUR[s.type[PART_BASS]][0];
    }
    if (s.b_mph >= 1.0f)
        s.b_mph -= 1.0f;
    if (s.b_t >= 0.0f)
        s.b_t = t + dt;
#if ROCKET_HITIGER
    x = tanh_l(x * HT_DRIVE * w->drive * (0.5f + (float)par[P_BASS_DRIVE] / 100.0f) * (1.0f + 1.5f * cf.acid));
    if (t < HT_ATT)                    /* the pump: up quickly, after the drive, so it is heard ... */
        x *= HT_SW0 + (1.0f - HT_SW0) * t / HT_ATT;
    else                               /* ... and sinking through the rest of the sixteenth */
        x *= fm_maxf(HT_SWEND, 1.0f - (1.0f - HT_SWEND) * (t - HT_ATT) / (0.075f - HT_ATT));
#else
    x = tanh_l(x * w->drive * (0.5f + (float)par[P_BASS_DRIVE] / 100.0f) * (1.0f + 1.5f * cf.acid));
#endif
    s.lp += (x - s.lp) * (cf.b_lp + (1.0f - cf.b_lp) * cf.acid);   /* (Dark: darker; ACID: opening) */
    return s.lp;
}

#define MASTER_TRIM 0.65f
#if ROCKET_HITIGER
/* HITIGER's master, matched to the track's mix: a graphic equaliser over its seven measured bands (peaking filters,
 * an octave or so wide each; their gains found on the host, the mix's share of each band brought to the track's),
 * then the upper part made wide (15-18 % of it in the sides, as there): over 400 Hz its middle a few ms late to the
 * right, early to the left (Haas); the low left as it is */
#ifndef HT_EQ0                         /* (dB, at 40, 85, 175, 450, 1400, 4000, 10000 Hz: fitted on the host, five passes) */
#define HT_EQ0 (-2.0f)
#define HT_EQ1 3.2f
#define HT_EQ2 (-6.1f)
#define HT_EQ3 (-6.2f)
#define HT_EQ4 2.0f
#define HT_EQ5 6.5f
#define HT_EQ6 3.0f
#endif
#ifndef HT_WIDE
#define HT_WIDE 0.65f
#endif
#define HT_HAAS 512u
#define HT_NEQ 7
static struct { float b0[HT_NEQ], b1[HT_NEQ], b2[HT_NEQ], a1[HT_NEQ], a2[HT_NEQ], z[2][HT_NEQ][2], wl[2], wide[HT_HAAS];
                uint32_t w; int ready; } htm;
static void ht_master(float *l, float *r)
{
    static const float FC[HT_NEQ] = {40.0f, 85.0f, 175.0f, 450.0f, 1400.0f, 4000.0f, 10000.0f};
    static const float GDB[HT_NEQ] = {HT_EQ0, HT_EQ1, HT_EQ2, HT_EQ3, HT_EQ4, HT_EQ5, HT_EQ6};
    static float awl;
    float *x[2] = {l, r}, up[2];
    int c, k;
    if (!htm.ready) {                  /* (the peaking filters' coefficients, RBJ's, Q 0.9) */
        for (k = 0; k < HT_NEQ; k++) {
            float A = fm_exp2f(GDB[k] / 40.0f * 3.3219281f), w0 = FC[k] / PS_SR;
            float sn = fm_sin_turns(w0), cs = fm_sin_turns(w0 + 0.25f), al = sn / (2.0f * 0.9f), a0 = 1.0f + al / A;
            htm.b0[k] = (1.0f + al * A) / a0;
            htm.b1[k] = -2.0f * cs / a0;
            htm.b2[k] = (1.0f - al * A) / a0;
            htm.a1[k] = -2.0f * cs / a0;
            htm.a2[k] = (1.0f - al / A) / a0;
        }
        awl = 1.0f - fm_expf(-6.2831853f * 400.0f / PS_SR);
        htm.ready = 1;
    }
    {   /* the equaliser on the middle only (half the work; the sides are the upper part's alone) */
        float v = 0.5f * (*l + *r), sd = 0.5f * (*l - *r);
        for (k = 0; k < HT_NEQ; k++) {   /* (transposed direct form II) */
            float y = htm.b0[k] * v + htm.z[0][k][0];
            htm.z[0][k][0] = htm.b1[k] * v - htm.a1[k] * y + htm.z[0][k][1];
            htm.z[0][k][1] = htm.b2[k] * v - htm.a2[k] * y;
            v = y;
        }
        *l = v + sd;
        *r = v - sd;
    }
    for (c = 0; c < 2; c++) {
        htm.wl[c] += (*x[c] - htm.wl[c]) * awl;
        up[c] = *x[c] - htm.wl[c];
    }
    {
        float m = 0.5f * (up[0] + up[1]), d = htm.wide[(htm.w + HT_HAAS - (uint32_t)(0.009f * PS_SR)) % HT_HAAS];
        htm.wide[htm.w % HT_HAAS] = m;
        htm.w++;
        *l += HT_WIDE * (m - d) * 0.5f;
        *r -= HT_WIDE * (m - d) * 0.5f;
    }
}
#endif
static float soft(float x)             /* as it is below 0.7, then rounding off towards 1 (never past it) */
{
    float a = fm_fabsf(x), y;
    if (a <= 0.7f)
        return x;
    y = 0.7f + 0.3f * tanh_l((a - 0.7f) * (1.0f / 0.3f));
    return x < 0.0f ? -y : y;
}

static float noise(void) { return (float)(int32_t)rnd() * (1.0f / 2147483648.0f); }
#if ROCKET_HITIGER
/* ------------------------------------------------------------- HITIGER: the synth's sound, the shouts, the XY --- */
static float hs_saw(float ph, float inc)   /* a saw, its edge smoothed (polyBLEP) */
{
    float x = 2.0f * ph - 1.0f;
    if (ph < inc) {
        float u = ph / inc;
        x -= u + u - u * u - 1.0f;
    } else if (ph > 1.0f - inc) {
        float u = (ph - 1.0f) / inc;
        x -= u * u + u + u + 1.0f;
    }
    return x;
}
static void hs_ctrl(void)              /* the pairs' amounts, every 32 samples: quickly in, slowly out */
{
    static uint32_t n;
    static const uint8_t P[5] = {P_SY_WAVE, P_SY_FOLD, P_SY_DRIVE, P_SY_ENV, P_SY_DETUNE};
    float up = 1.0f - fm_expf(-32.0f / (0.04f * PS_SR)), dn = 1.0f - fm_expf(-32.0f / (1.5f * PS_SR));
    int k;
    if (n++ % 32u)
        return;
    for (k = 0; k < 5; k++) {          /* AGE: out over seconds, back quickly but faded in */
        float tv = par[P_ST_AGE] ? ht_agev[k] : 0.0f;
        ht_ages[k] += (tv - ht_ages[k]) * (tv > ht_ages[k] ? 0.00064f : 0.0012f);   /* (back: a fade-in, ~0.6 s) */
    }
    for (k = 0; k < 5; k++) {
        int v = par[P[k]];
        float ta = v < 50 ? (float)(50 - v) / 50.0f : 0.0f, tb = v > 50 ? (float)(v - 50) / 50.0f : 0.0f;
        hs_pa[k] += (ta - hs_pa[k]) * (ta > hs_pa[k] ? up : dn);
        hs_pb[k] += (tb - hs_pb[k]) * (tb > hs_pb[k] ? up : dn);
    }
    {   /* BEND: the amounts, the LFOs (on the tempo: two bars for FOLD, a bar .. a sixteenth for BUBBLE) */
        float tl = fm_maxf(s.tick_len, 1.0f), slow = 32.0f / (tl * (float)TPBAR * 2.0f);
        if ((bd_phs += slow) >= 1.0f)
            bd_phs -= 1.0f;
        for (k = 0; k < BD_N; k++) {
            int v = par[BD_P[k]];
            float ta = v < 50 ? (float)(50 - v) / 50.0f : 0.0f, tb = v > 50 ? (float)(v - 50) / 50.0f : 0.0f, ph, hz;
            bd_a[k] += (ta - bd_a[k]) * (ta > bd_a[k] ? up : dn);
            bd_b[k] += (tb - bd_b[k]) * (tb > bd_b[k] ? up : dn);
            ph = bd_phs + 0.125f * (float)k;
            bd_ls[k] = 0.6f + 0.4f * fm_sin_turns(ph - (float)(int32_t)ph);
            if ((bd_ph[k] += 32.0f / (tl * (float)TPBAR * fm_exp2f(-4.0f * tb))) >= 1.0f)
                bd_ph[k] -= 1.0f;
            hz = 280.0f * fm_exp2f(4.2f * (0.5f + 0.5f * fm_sin_turns(bd_ph[k])));   /* (280 Hz .. ~5 kHz) */
            bd_fc[k] = fm_minf(6.2831853f * hz / PS_SR, 0.8f);
        }
    }
}
/* a voice's sample, into l and r: cut, res 0..1; sus its sustain (0: none); bend its pitch (a factor) */
static void hs_render(hs_t *v, float cut, float res, float sus, float bend, float *l, float *r)
{
    float inc, x, side, d, fc, f, qd, y, envamt, decay = (float)par[P_SY_DECAY] / 100.0f;
    int i;
    if (!v->on && v->amp < 0.0003f) {
        v->lp = v->bp = v->lps[0] = v->lps[1] = 0.0f;
        return;
    }
    /* the envelopes: the amp up in 2 ms, down to the sustain over the decay, released in 60 ms */
    {
        float target = v->gate ? (v->env > 0.0f ? sus + (1.0f - sus) * v->env : sus) : 0.0f;
        v->amp += (target - v->amp) * (v->gate && target > v->amp ? 0.01f : v->gate ? 0.002f : 0.0004f * 4.0f);
        if (!v->gate && v->amp < 0.0003f)
            v->on = 0;
    }
    v->env *= 1.0f - 1.0f / ((0.03f + 1.2f * decay * decay) * PS_SR) * (1.0f + v->acc);
    v->zap *= 1.0f - 1.0f / ((0.015f + 0.12f * decay) * PS_SR);
    v->inc += (v->inc_to - v->inc) * v->glide;
    inc = fm_minf(v->inc * (1.0f + v->zap) * bend, 0.45f);
    /* DETUNE: left the saws spread; right spread too, breathing on the slow LFO (the synth's own BEND rides it) */
    d = 0.0006f + 0.013f * fm_maxf(hs_pa[4], hs_pb[4] * (0.25f + 0.75f * bd_ls[2] * bd_ls[2]));
    /* the three saws (the middle one synced when FOLD's right is up) */
    if ((v->ph[0] += inc) >= 1.0f) {
        v->ph[0] -= 1.0f;
        v->sl = 0.0f;                  /* (the master's turn: the slave from the top) */
    }
    if (v->lite) {                     /* the riff: a 303's plain saw, its filter, its drive */
        float hp;
        x = hs_saw(v->ph[0], inc);
        fc = fm_minf(60.0f * fm_exp2f(fm_minf(cut * 7.8f + v->env * (2.2f + 2.0f * v->acc), 7.9f)), 0.09f * PS_SR);
        f = 2.0f * 3.14159265f * fc / PS_SR;
        qd = 2.0f - 1.9f * res;
        hp = x - v->lp - qd * v->bp;
        v->bp += f * hp;
        v->lp += f * v->bp;
        y = v->lp * (1.4f + 1.2f * res + 0.8f * v->acc);
        y = y / (1.0f + fm_fabsf(y));
        *l += y * v->amp;
        *r += y * v->amp;
        return;
    }
    if (hs_pb[1] > 0.01f) {
        float si = inc * (1.0f + 3.0f * hs_pb[1]);
        if ((v->sl += si) >= 1.0f)
            v->sl -= 1.0f;
        x = hs_saw(v->sl, si);
    } else
        x = hs_saw(v->ph[0], inc);
    side = 0.0f;
    if (par[P_SY_DETUNE] > 0) {
        float i1 = inc * (1.0f + d), i2 = inc * (1.0f - d), a, b;
        if ((v->ph[1] += i1) >= 1.0f)
            v->ph[1] -= 1.0f;
        if ((v->ph[2] += i2) >= 1.0f)
            v->ph[2] -= 1.0f;
        a = hs_saw(v->ph[1], i1);
        b = hs_saw(v->ph[2], i2);
        x = 0.6f * x + 0.4f * (a + b);
        side = 0.5f * (a - b);
    }
    if (hs_pa[0] > 0.01f) {            /* WAVE left: the sub octave in */
        if ((v->sph += 0.5f * inc) >= 1.0f)
            v->sph -= 1.0f;
        x += 0.9f * hs_pa[0] * fm_sin_turns(v->sph);
    }
    if (hs_pb[0] > 0.01f) {            /* WAVE right: the FM pair (2:1, feedback), crossfading over the saws */
        float mo, c;
        if ((v->fph += 2.0f * inc) >= 1.0f)
            v->fph -= 1.0f;
        mo = fm_sin_turns(v->fph + 0.25f * v->fmp * hs_pb[0]);
        v->fmp = mo;
        c = fm_sin_turns(v->ph[0] + 0.8f * hs_pb[0] * (1.0f + v->env) * mo);
        x = x * (1.0f - 0.85f * hs_pb[0]) + 1.1f * hs_pb[0] * c;
        side *= 1.0f - 0.85f * hs_pb[0];
    }
    if (hs_pa[1] > 0.01f)              /* FOLD left: the wave folded back over itself */
        x = fm_sin_turns(x * (0.25f + 1.5f * hs_pa[1]));
    /* the filter: its cutoff 60 Hz .. 13 kHz, the envelope opening it (ENV's left more; an accent more) */
    envamt = 1.2f + 4.0f * hs_pa[3] + 1.5f * v->acc;
    fc = 60.0f * fm_exp2f(fm_minf(cut * 7.8f + v->env * envamt, 7.9f));
    fc = fm_minf(fc, 0.11f * PS_SR);
    f = 3.14159265f * fc / PS_SR;
    qd = 2.0f - 1.95f * res;
    for (i = 0; i < 2; i++) {
        float hp = x - v->lp - qd * v->bp;
        v->bp += f * hp;
        v->lp += f * v->bp;
    }
    y = v->lp * (1.0f + 0.5f * res);
    v->lps[0] += (side - v->lps[0]) * fm_minf(2.0f * f, 0.9f);   /* (the spread: a gentler filter of its own) */
    side = v->lps[0];
    /* DRIVE: left driven, right crushed (fewer bits, held samples) */
    {
        float g = 1.0f + 8.0f * hs_pa[2];
        y = y * g / (1.0f + fm_fabsf(y * g));
        side = side * g / (1.0f + fm_fabsf(side * g));
        if (hs_pb[2] > 0.02f) {
            float steps = 2.0f + 60.0f * (1.0f - hs_pb[2]), hold = 1.0f + 10.0f * hs_pb[2];
            if ((v->hc += 1.0f) >= hold) {
                v->hc -= hold;
                v->hold[0] = (float)(int32_t)(y * steps) / steps;
                v->hold[1] = (float)(int32_t)(side * steps) / steps;
            }
            y = v->hold[0];
            side = v->hold[1];
        }
    }
    *l += (y + side) * v->amp;
    *r += (y - side) * v->amp;
}

/* the XY: FILTER (X left a low-pass closing, right a high-pass rising; Y up the echo thrown, down the filter's peak),
 * QUAD (four corners at once: a repeat, space, the crusher, the flanger), PITCH (X the keys' synth bent an octave
 * either way, Y the synths' filters), BUILD (X a riser's noise and the low cut, Y the master gated: 1/8, 1/16, 1/32).
 * It comes in quickly and leaves slowly (40 ms, 1.2 s): let go, its tail rings */
static struct { float x, y, amt, lp[2], bp[2], fph, ns, nbp, nlp, ch[2], cc; int16_t fl[2][256]; uint32_t fw; } xy;   /* (the flanger's line in 16 bits: RAM is tight) */
static float ht_xy_send = 1.0f, ht_xy_bend = 1.0f, ht_xy_cut;
static void ht_xy(float *l, float *r)
{
    int mode = clampi(par[P_XY_MODE], 0, 3);
    float want = (float)par[P_XY_AMT] / 100.0f, X, Y;
    if (ht_touch)
        want = 1.0f;
    xy.amt += (want - xy.amt) * (want > xy.amt ? 0.0005f : 0.000017f);
    xy.x += ((float)par[P_XY_X] / 100.0f - xy.x) * 0.002f;
    xy.y += ((float)par[P_XY_Y] / 100.0f - xy.y) * 0.002f;
    ht_xy_send = 1.0f;
    ht_xy_bend = 1.0f;
    ht_xy_cut = 0.0f;
    if (xy.amt < 0.001f)
        return;
    X = xy.x;
    Y = xy.y;
    if (mode == 0 || mode == 3) {      /* a state-variable filter on the whole: low-pass or high-pass */
        float lo = mode == 0 && X < 0.5f ? (0.5f - X) * 2.0f : 0.0f;
        float hi = mode == 0 ? (X > 0.5f ? (X - 0.5f) * 2.0f : 0.0f) : X;
        float res = mode == 0 && Y < 0.5f ? (0.5f - Y) * 2.0f : 0.2f;
        float fc = lo > 0.0f ? 16000.0f * fm_exp2f(-7.0f * lo * xy.amt) : 30.0f * fm_exp2f(7.0f * hi * xy.amt);
        float f = 2.0f * fm_sin_turns(0.5f * fm_minf(fc, 0.2f * PS_SR) / PS_SR), q = 1.4f - 1.25f * res;
        float *ch[2] = {l, r};
        int c;
        for (c = 0; c < 2; c++) {
            float hp = *ch[c] - xy.lp[c] - q * xy.bp[c];
            xy.bp[c] += f * hp;
            xy.lp[c] += f * xy.bp[c];
            if (lo > 0.0f)
                *ch[c] = xy.lp[c];
            else if (hi > 0.0f)
                *ch[c] = *ch[c] + (hp - *ch[c]) * fm_minf(1.0f, 4.0f * hi * xy.amt);
        }
        if (mode == 0 && Y > 0.5f)
            ht_xy_send = 1.0f + 6.0f * (Y - 0.5f) * 2.0f * xy.amt;
        if (mode == 3) {               /* BUILD: the riser's noise, rising with X; the gate with Y */
            float n = noise(), ff = 2.0f * fm_sin_turns(0.5f * (300.0f + 7000.0f * X * X) / PS_SR), hp2v;
            hp2v = n - xy.nlp - 0.6f * xy.nbp;
            xy.nbp += ff * hp2v;
            xy.nlp += ff * xy.nbp;
            *l += xy.nbp * 0.35f * X * xy.amt;
            *r += xy.nbp * 0.35f * X * xy.amt;
            if (Y > 0.15f) {
                uint32_t div = Y < 0.45f ? 12u : Y < 0.75f ? 6u : 3u, ph = s.tick % div;
                float g = ph < (div + 1u) / 2u ? 1.0f : 0.0f;
                xy.cc += (g - xy.cc) * 0.02f;
                *l *= 1.0f - xy.amt * (1.0f - xy.cc);
                *r *= 1.0f - xy.amt * (1.0f - xy.cc);
            }
        }
        return;
    }
    if (mode == 2) {                   /* PITCH */
        ht_xy_bend = fm_exp2f((X - 0.5f) * 2.0f * xy.amt);
        ht_xy_cut = (Y - 0.5f) * 0.8f * xy.amt;
        return;
    }
    {                                  /* QUAD: the corners' weights */
        float tr = X * Y, bl = (1.0f - X) * (1.0f - Y), br = X * (1.0f - Y), a = xy.amt;
        ht_xy_send = 1.0f + 6.0f * tr * a;   /* (top right: space; top left: the repeat, the app's) */
        if (bl > 0.05f) {              /* bottom left: the crusher */
            float steps = 4.0f + 120.0f * (1.0f - bl * a), hold = 1.0f + 14.0f * bl * a;
            if ((xy.cc += 1.0f) >= hold) {
                xy.cc -= hold;
                xy.ch[0] = (float)(int32_t)(*l * steps) / steps;
                xy.ch[1] = (float)(int32_t)(*r * steps) / steps;
            }
            *l = xy.ch[0];
            *r = xy.ch[1];
        }
        if (br > 0.05f) {              /* bottom right: the flanger (1-6 ms, swept, fed back) */
            float dl = (0.001f + 0.0025f * (1.0f + fm_sin_turns(xy.fph))) * PS_SR, w = br * a;
            uint32_t di = (uint32_t)dl;
            float fr = dl - (float)di;
            int c;
            float *ch[2] = {l, r};
            if ((xy.fph += 0.25f / PS_SR) >= 1.0f)
                xy.fph -= 1.0f;
            for (c = 0; c < 2; c++) {
                float d0 = (float)xy.fl[c][(xy.fw - di) & 255u] / 16384.0f, d1 = (float)xy.fl[c][(xy.fw - di - 1u) & 255u] / 16384.0f;
                float dv = d0 + (d1 - d0) * fr, wv = fm_clampf(*ch[c] + 0.6f * dv, -1.99f, 1.99f);
                xy.fl[c][xy.fw & 255u] = (int16_t)(wv * 16384.0f);
                *ch[c] += w * dv;
            }
            xy.fw++;
        }
    }
}
#endif


/* the percussion, a sample: l and r added to */
static void perc(const world_t *w, float dt, float *l, float *r)
{
    const float *pt = PERC_TYPE[s.type[PART_PERC]];
    float n = noise(), hp, x, a, src, cn;
    int i;
    for (i = 0; i < 4; i++)            /* the source, moving to the type's over ~3 ms (the hats ring through it) */
        s.p_w[i] += (pt[PT_NOISE + i] - s.p_w[i]) * 0.008f;
    a = fm_clampf(w->hat_hp - cf.p_thin - 0.05f * m.dark + pt[PT_THIN], 0.4f, 0.97f);   /* (TONE over 50: thinner) */
    src = n * s.p_w[0];
    if (s.p_w[1] > 0.0005f) {          /* TIN: six squares, inharmonic */
        static const float SQ[6] = {307.9f, 456.6f, 554.4f, 784.0f, 810.0f, 1200.0f};
        float sq = 0.0f;
        for (i = 0; i < 6; i++) {
            if ((s.p_ph[i] += SQ[i] / PS_SR) >= 1.0f)
                s.p_ph[i] -= 1.0f;
            sq += s.p_ph[i] < 0.5f ? 1.0f : -1.0f;
        }
        src += sq * (1.0f / 6.0f) * s.p_w[1];
    }
    if (s.p_w[2] > 0.0005f) {          /* GRIT: the noise held six samples (about 7 kHz) */
        if (s.p_hc++ % 6u == 0u)
            s.p_nh = n;
        src += s.p_nh * s.p_w[2];
    }
    cn = (n * (1.0f - s.p_w[2]) + s.p_nh * s.p_w[2]) * s.p_w[3];   /* the clap's noise: GRIT's too */
    src *= s.p_w[3];
    /* the hats: noise through two high-passes */
    s.h_hp1 = a * (s.h_hp1 + src - s.h_x1);
    s.h_x1 = src;
    s.h_hp2 = a * (s.h_hp2 + s.h_hp1 - s.h_x2);
    s.h_x2 = s.h_hp1;
    hp = s.h_hp2;
    s.p_sw += ((pt[PT_ATTACK] > 0.0f ? 1.0f : 0.0f) - s.p_sw) * 0.008f;
    if (s.p_sw > 0.0005f) {            /* SEED: the hats from a band round 4.5 kHz instead */
        float hi = src - s.p_slow - 0.4f * s.p_sband;   /* (~4.5 kHz, narrow) */
        s.p_sband += 0.63f * hi;
        s.p_slow += 0.63f * s.p_sband;
        hp += s.p_sw * (0.6f * s.p_sband - hp);
    }
    if (s.h_t == 0.0f) {               /* (each takes its type's decay as it strikes) */
        s.h_k = pt[PT_HAT];
        s.h_a = fm_maxf(pt[PT_ATTACK], 0.0001f);
        s.h_e = 1.0f;
        s.h_d = fm_expf(-dt * 1000.0f / (w->hat_ms * s.h_k));
    }
    if (s.o_t == 0.0f) {
        s.o_k = pt[PT_OPEN] * cf.o_len;  /* (OPEN: longer or shorter) */
        s.o_a = fm_maxf(pt[PT_ATTACK], 0.0001f);
        s.o_e = 1.0f;
        s.o_d = fm_expf(-dt * 1000.0f / (w->open_ms * s.o_k));
    }
    if (s.p_bc++ % 40u == 0u)          /* SEED's grain: each ~0.9 ms a seed or nearly none, by the noise's size (the
                                        * music's dice as they are), */
        s.p_bt = fm_fabsf(n) > 0.55f ? 1.7f : 0.2f;
    s.p_bead += (s.p_bt - s.p_bead) * 0.03f;   /* reached in ~0.8 ms */
    if (s.c_t == 0.0f) {
        s.c_k = pt[PT_CLAP];
        s.c_tail = 0;
        s.c_u = 1.0f;                  /* (its first burst begins) */
        s.c_bd = fm_expf(-dt / 0.0025f);
    }
    if (s.r_t == 0.0f) {
        s.r_k = pt[PT_RIDE];
        s.r_e = 1.0f;
        s.r_d = fm_expf(-dt / (0.16f * s.r_k));
    }
    if (s.h_t >= 0.0f) {
        x = hp * s.h_v * s.h_e * 0.20f * (s.h_t < s.h_a ? s.h_t / s.h_a : 1.0f);
        s.h_e *= s.h_d;
        if (s.h_a > 0.001f)            /* (SEED: swelling slower at first, grainy) */
            x *= (s.h_t < s.h_a ? s.h_t / s.h_a : 1.0f) * s.p_bead;
        *l += 0.8f * x;
        *r += 1.1f * x;
        if ((s.h_t += dt) > w->hat_ms * s.h_k * 0.008f)
            s.h_t = -1.0f;
    }
    if (s.o_t >= 0.0f) {
        x = hp * s.o_v * s.o_e * 0.22f * (s.o_t < s.o_a ? s.o_t / s.o_a : 1.0f);
        s.o_e *= s.o_d;
        if (s.o_a > 0.001f)
            x *= (s.o_t < s.o_a ? s.o_t / s.o_a : 1.0f) * s.p_bead;
        *l += 1.05f * x;
        *r += 0.85f * x;
        if ((s.o_t += dt) > w->open_ms * s.o_k * 0.008f)
            s.o_t = -1.0f;
    }
    /* the clap: a band of noise, three quick bursts, then its tail */
    if (s.c_t >= 0.0f) {
        float t = s.c_t, f = cf.clap_f, hi, env;
        (void)w;
        hi = cn - s.c_low - 0.9f * s.c_band;
        s.c_band += f * hi;
        s.c_low += f * s.c_band;
        if (t < 0.024f) {
            float u = t - 0.008f * fm_floorf(t * 125.0f);
            if (u < s.c_u)             /* a burst begins: its decay from its start */
                s.c_e = fm_expf(-u / 0.0025f);
            else
                s.c_e *= s.c_bd;
            s.c_u = u;
            env = s.c_e * (u < 0.0001f ? u / 0.0001f : 1.0f);   /* (each burst from a slope) */
        } else {
            float u = t - 0.024f;      /* (from a slope as the bursts are: no step out of the third) */
            if (!s.c_tail) {
                s.c_tail = 1;
                s.c_e = 0.8f * fm_expf(-u / (0.045f * s.c_k));
                s.c_d = fm_expf(-dt / (0.045f * s.c_k));
            } else
                s.c_e *= s.c_d;
            env = s.c_e * (u < 0.0001f ? u / 0.0001f : 1.0f);
        }
        x = s.c_band * env * s.c_v * 1.4f * (t < 0.0001f ? t / 0.0001f : 1.0f);   /* (its first 0.1 ms a slope) */
        *l += x;
        *r += x;
        if ((s.c_t += dt) > 0.3f)
            s.c_t = -1.0f;
    }
    /* the ride: three inharmonic partials and a little of the hats' noise */
    if (s.r_t >= 0.0f) {
        static const float RH[3] = {3120.0f, 4617.0f, 7394.0f};
        float mo = 0.0f, env = s.r_e;
        int i;
        for (i = 0; i < 3; i++) {
            s.r_ph[i] += RH[i] * dt;
            if (s.r_ph[i] >= 1.0f)
                s.r_ph[i] -= 1.0f;
            mo += fm_sin_turns(s.r_ph[i]);
        }
        x = (0.35f * mo + 0.6f * hp) * env * s.r_v * 0.05f;
        s.r_e *= s.r_d;
        *l += 1.15f * x;
        *r += 0.75f * x;
        if ((s.r_t += dt) > 0.9f)
            s.r_t = -1.0f;
    }
    /* the drop's crash: the hats' noise, long */
    if (s.x_t >= 0.0f) {
        if (s.x_t == 0.0f) {
            s.x_e = 1.0f;
            s.x_d = fm_expf(-dt / 0.6f);
        }
        x = hp * s.x_e * 0.30f;
        s.x_e *= s.x_d;
        *l += 0.9f * x;
        *r += 1.1f * x;
        if ((s.x_t += dt) > 3.0f)
            s.x_t = -1.0f;
    }
}

/* the build's riser: a band of noise rising over its bars, gone for the breath; returns what goes to the echo */
static float build_progress(void)      /* 0..1 through a build's bars (FAKE's last: 1) */
{
    uint32_t tk = s.tick ? s.tick - 1u : 0u;   /* (the tick sounding: s.tick is the next's) */
    return s.sec == SEC_BUILD ? fm_minf(((float)s.sec_bar + (float)(tk % TPBAR) / (float)TPBAR) / (float)build_len(), 1.0f)
                              : 0.0f;
}

static float riser(float n, float *l, float *r)
{
    float p = build_progress(), target = 0.0f, f, x;
    uint32_t beat = (s.tick ? s.tick - 1u : 0u) / TPB % 4u;
    if (s.sec == SEC_BUILD && !(build_breath(beat) && (s.be != PS_END_VOID || beat == 3u)) && !build_fake())
        target = p * p;   /* (VOID's: on through its bar, but its last beat) */
    s.z_g += (target - s.z_g) * (target > s.z_g ? 0.0005f : 0.004f);
    if (s.z_g < 0.0003f)
        return 0.0f;
    f = cf.z_f;
    s.z_band += f * (n - s.z_low - 0.5f * s.z_band);
    s.z_low += f * s.z_band;
    x = s.z_band * s.z_g * 0.35f;
    *l += x;
    *r += x;
    return x;
}

/* the second core (fm1.toml cpu2): the atmos a block ahead, and the events a block behind. The block is cut at its
 * ticks; for each piece, from one tick to the next (the first from the block's start), one job: the events' samples
 * of that piece of this block (what the first core's steps and keys began or cut before it: ev_q, done at the
 * piece's start), heard in the next block (5.8 ms late), and the atmos's of that piece of the next block (atj: what
 * it needs, written down as the block begins, the ticks to come counted ahead). The first core hands a piece over as
 * its tick has passed, renders on, and waits for it as the next tick comes (or the block ends): one job at a time,
 * none outstanding as a block begins. The jobs alone touch the events' voices and their high-passes and the atmos's
 * state (s.a_*). Without the second core (off, given up, the host's tools) each job runs on the first in its turn:
 * the same sound */
#define ATM_N 256u                     /* a block's samples at most (APP_BLOCK) */
typedef struct {
    float target;                      /* its level's target (the section's, LEVEL, AUTO PLAY's ride; resting: 0) */
    float colour, depth, air, wash;    /* COLOUR (the build's opening in it), DEPTH, AIR, WASH */
    float rate, more, inc[3];          /* MOTION's (cf.a_rate, cf.a_more), the chord's notes (cf.a_inc) */
    float next, tick_len;              /* the ticks (PULSE): the next's in samples, their length (the jobs count on) */
    float f;                           /* the air's band (as the block begins) */
    uint32_t tick;                     /* the tick sounding */
    int type, shed, playing;
} atm_job_t;
static atm_job_t atj;
typedef struct {
    uint32_t a, b;                     /* the piece: samples a..b of the block */
    uint32_t nq;                       /* the events begun or cut at a (q) */
    ev_cmd_t q[EV_QN];
} c2_job_t;
static c2_job_t c2j;                   /* the piece handed over (written only with none outstanding) */
static float atm_buf[2][3][ATM_N];     /* the atmos's l, r and echo: [atm_rd] this block's, the other the next's
                                        * being made */
static PLAT_POOL float ev_buf[2][2][ATM_N];    /* the events' l and r (their echo's: the mean): [atm_rd] the last
                                                * block's (heard now), the other this block's being made */
static uint8_t c2_out;                 /* a job on the second core, not yet waited for */
static int (*core2_run)(void (*fn)(uint32_t), uint32_t arg);   /* the second core's (ps_cores); 0: one core */
static int (*core2_wait)(void);
static int (*core2_on)(void);

void ps_cores(int (*run)(void (*fn)(uint32_t), uint32_t arg), int (*wait)(void), int (*on)(void))
{
    core2_run = run;
    core2_wait = wait;
    core2_on = on;
}
static int lb_two(void) { return core2_on && core2_on(); }

static void atm_reset(void)            /* the atmos from nothing (ps_init; a block made wrong: c2_check) */
{
    int k;
    s.a_lvl = s.a_lfo = s.a_pg = s.a_genv = s.a_gtar = s.a_low = s.a_band = 0.0f;
    s.a_lp[0] = s.a_lp[1] = 0.0f;
    for (k = 0; k < 3; k++) {
        s.a_ph[k][0] = s.a_ph[k][1] = s.a_mph[k] = 0.0f;
        s.a_vg[k] = 1.0f;
    }
    for (k = 0; k < AM_N; k++)
        s.a_m[k] = ATMOS_TYPE[s.type[PART_ATMOS]][k];
    s.a_gn = 0u;
    s.a_rng = 0x2545F491u;
    s.a_nz = 0x6C8E9CF5u;
}
static void ev_reset(void)             /* the events silent, from nothing (a block made wrong) */
{
    static const evoice_t Z;
    int k;
    for (k = 0; k < EV_NVOICE; k++) {
        ev.v[k] = Z;
        ev.v[k].t = -1.0f;
    }
    for (k = 0; k < 2; k++)
        ev_hp[k][0] = ev_hp[k][1] = ev_hx[k][0] = ev_hx[k][1] = 0.0f, ev_hp2[k] = (hp2_t){0};
}

/* the atmos's samples a..b into atm_buf[which] */
static void atmos_range(uint32_t which, uint32_t a, uint32_t b)
{
    atm_job_t *j = &atj;
    const float *tt;
    float *bl = atm_buf[which][0], *br = atm_buf[which][1], *bw = atm_buf[which][2];
    float colour = j->colour, air = j->air, nx = j->next, f;
    uint32_t i, tick = j->tick;
    int k;
    if ((unsigned)j->type >= ntypes(PART_ATMOS))   /* (a misread on the second core kept inside the table) */
        j->type = 0;
    tt = ATMOS_TYPE[j->type];
    if (a == 0u) {                     /* as the block begins: what decays reaches nothing; the air's band, its centre
                                        * wandering with the sway and opening with COLOUR */
        s.a_lvl = fm_flush(s.a_lvl), s.a_lp[0] = fm_flush(s.a_lp[0]), s.a_lp[1] = fm_flush(s.a_lp[1]);
        s.a_low = fm_flush(s.a_low), s.a_band = fm_flush(s.a_band);
        j->f = 2.0f * fm_sinf(3.14159265f * (1200.0f + 900.0f * fm_sin_turns(s.a_lfo) + 1500.0f * colour) / PS_SR);
    }
    f = j->f;
    for (i = a; i < b; i++) {
        float wob, al = 0.0f, ar = 0.0f, kk, x, n;
        if (j->playing) {              /* the ticks as the render counts them (PULSE's pattern) */
            if (nx <= 0.0f) {
                tick++;
                nx += j->tick_len;
            }
            nx -= 1.0f;
        }
        s.a_lvl += (j->target - s.a_lvl) * (j->target > s.a_lvl ? 1.0f / (2.5f * PS_SR) : 1.0f / (1.5f * PS_SR));
        if (s.a_lvl < 0.0005f) {
            bl[i] = br[i] = bw[i] = 0.0f;
            continue;
        }
        s.a_nz ^= s.a_nz << 13;        /* its own noise (the music's dice stay as they were) */
        s.a_nz ^= s.a_nz >> 17;
        s.a_nz ^= s.a_nz << 5;
        n = (float)(int32_t)s.a_nz * (1.0f / 2147483648.0f);
        if ((s.a_lfo += j->rate) >= 1.0f)   /* MOTION: how fast it sways (50: 0.05 Hz) */
            s.a_lfo -= 1.0f;
        wob = fm_sin_turns(s.a_lfo) * j->depth * (1.0f + 0.6f * j->more);   /* DEPTH: how far (0..2, 50: 1; MOTION past
                                                                             * 50: more) */
        for (k = 0; k < AM_N; k++)     /* the type: each of its values moving to the type's over ~45 ms (a held
                                        * chord: no step) */
            s.a_m[k] += (tt[k] - s.a_m[k]) * 0.0005f;
        for (k = 0; k < 3; k++) {      /* the chord: each note a little apart left and right, its modulator shared
                                        * (lighter: its root alone, the others fading over ~20 ms, their phases on) */
            float inc = j->inc[k], idx = (0.15f + 1.2f * colour) * (0.75f + 0.25f * wob) * s.a_m[AM_IDX], mo,
                  g = (s.a_vg[k] += ((k && j->shed ? 0.0f : 1.0f) - s.a_vg[k]) * 0.0012f);
            if (g > 0.0005f) {
                mo = fm_sin_turns(s.a_mph[k]) * idx * 0.159155f;
                al += fm_sin_turns(s.a_ph[k][0] + mo) * g;
                ar += fm_sin_turns(s.a_ph[k][1] + mo) * g;
            }
            if ((s.a_mph[k] += s.a_m[AM_RATIO] * inc) >= 1.0f)
                s.a_mph[k] -= 1.0f;
            if ((s.a_ph[k][0] += inc * (1.0f - s.a_m[AM_DET] * (float)(k + 1))) >= 1.0f)
                s.a_ph[k][0] -= 1.0f;
            if ((s.a_ph[k][1] += inc * (1.0f + s.a_m[AM_DET] * (float)(k + 1))) >= 1.0f)
                s.a_ph[k][1] -= 1.0f;
        }
        kk = fm_minf(fm_clampf(0.03f + 0.35f * colour, 0.02f, 0.6f) * s.a_m[AM_LP] *
                     (j->more > 0.0f ? fm_exp2f(0.6f * j->more * wob) : 1.0f), 0.9f);   /* (MOTION past 50: opening and
                                                                                         * closing with the sway) */
        s.a_lp[0] += (al - s.a_lp[0]) * kk;
        s.a_lp[1] += (ar - s.a_lp[1]) * kk;
        /* the air: a band of noise, wandering, swaying left and right */
        s.a_band += f * (n - s.a_low - 0.7f * s.a_band);
        s.a_low += f * s.a_band;
        x = s.a_band * air * 0.5f * s.a_m[AM_AIR];
        {   /* GRAIN: the chord in grains, 15..60 ms each, each at its own level (often none), their edges ~2 ms */
            float g = s.a_m[AM_GRAIN], gate;
            if (g > 0.0005f) {
                if (s.a_gn == 0u) {
                    s.a_rng = s.a_rng * 1664525u + 1013904223u;
                    s.a_gn = 660u + (s.a_rng >> 8) % 2000u;
                    s.a_gtar = (s.a_rng >> 24) < 90u ? 0.0f : (float)((s.a_rng >> 16) & 255u) / 170.0f;   /* (to 1.5:
                                                                                     * the gaps' level back) */
                }
                s.a_gn--;
                s.a_genv += (s.a_gtar - s.a_genv) * 0.01f;
            }
            gate = 1.0f - g + g * s.a_genv;
            if (s.a_m[AM_PULSE] > 0.0005f) {   /* PULSE: on the sixteenths of 1101 1010 1101 1011, each its first 60% */
                uint32_t q = tick % TPBAR, st = q * 16u / TPBAR, in = q * 16u % TPBAR;
                float on = (0xDADBu >> (15u - st) & 1u) && in < TPBAR * 6u / 10u ? 1.0f : 0.0f;
                s.a_pg += (on - s.a_pg) * 0.006f;
                gate *= 1.0f - s.a_m[AM_PULSE] + s.a_m[AM_PULSE] * 1.7f * s.a_pg;   /* (the gaps' level back) */
            }
            al = s.a_lp[0] * 0.10f * gate + x * (0.6f + fm_clampf(0.35f * wob, -0.6f, 0.6f));
            ar = s.a_lp[1] * 0.10f * gate + x * (0.6f - fm_clampf(0.35f * wob, -0.6f, 0.6f));
        }
        bl[i] = al * s.a_lvl;
        br[i] = ar * s.a_lvl;
        bw[i] = (al + ar) * s.a_lvl * j->wash;
    }
    j->tick = tick;                    /* (the next piece counts on from here) */
    j->next = nx;
}

/* the events' samples a..b into ev_buf[which] (the voices together, EV_CHUNK at a time) */
static void ev_range(uint32_t which, uint32_t a, uint32_t b)
{
    float *bl = ev_buf[which][0], *br = ev_buf[which][1];
    const float dt = 1.0f / PS_SR;
    uint32_t i, k, m;
    for (i = a; i < b; i += m) {
        m = b - i < EV_CHUNK ? b - i : EV_CHUNK;
        ev_chunk(m, dt);
        for (k = 0; k < m; k++) {
            float l = 0.0f, r = 0.0f;
            (void)ev_render(k, &l, &r);
            bl[i + k] = l;
            br[i + k] = r;
        }
    }
}

static void core2_job(uint32_t which)  /* a piece (c2j): the events begun or cut, their samples; the atmos's */
{
    uint32_t a = c2j.a, b = c2j.b, nq = c2j.nq, k;   /* (read once: and kept in bounds, a misread on the second core
                                                      * never reaching past its buffers) */
    which &= 1u;
    if (b > ATM_N)
        b = ATM_N;
    if (a > b)
        a = b;
    if (nq > EV_QN)
        nq = EV_QN;
    for (k = 0; k < nq; k++) {         /* (in the order they came) */
        const ev_cmd_t *c = &c2j.q[k];
        if (c->kind == EVC_CUT)
            ev_cut_go(c->live);
        else if (c->kind == EVC_START && c->type < 6u && c->r.type < EV_NTYPE)
            ev_voice_go(c);
    }
    ev_range(which, a, b);
    atmos_range(which, a, b);
}

static uint32_t c2_which;              /* (the buffers the job handed over writes) */
static void c2_wait(void)              /* the job handed over, done (dropped by a second core given up: here) */
{
    if (c2_out) {
        c2_out = 0;
        if (core2_wait() != 0)
            core2_job(c2_which);
    }
}
static void c2_go(uint32_t a, uint32_t b)   /* the piece a..b handed over, with B's note this tick chose */
{
    c2_wait();
    c2j.a = a;
    c2j.b = b;
    for (c2j.nq = 0; c2j.nq < ev_qn; c2j.nq++)
        c2j.q[c2j.nq] = ev_q[c2j.nq];
    ev_qn = 0;
    c2_which = atm_rd ^ 1u;
    c2_out = (uint8_t)(core2_run && core2_run(core2_job, c2_which));
    if (!c2_out)                       /* one core: here, now */
        core2_job(c2_which);
}

/* what the next block's atmos needs, written down (from tick and next on) */
static void atm_snap(const world_t *w, uint32_t tick, float next)
{
    float lvl = (float)par[P_ATMOS_LEVEL] / 70.0f;
    int k;
    atj.target = playing ? (s.sec == SEC_MAIN ? w->atmos : 1.0f) * lvl * fx.auto_atm : 0.0f;   /* (resting: it fades
                                                                                                * away) */
    atj.colour = (float)par[P_ATMOS_COLOUR] / 100.0f + 0.4f * build_progress();   /* it opens as the build rises */
    atj.depth = (float)par[P_ATMOS_DEPTH] / 50.0f;
    atj.air = (float)par[P_ATMOS_AIR] / 100.0f;
    atj.wash = (float)par[P_ATMOS_WASH] / 100.0f;
    atj.rate = cf.a_rate;
    atj.more = cf.a_more;
    for (k = 0; k < 3; k++)
        atj.inc[k] = cf.a_inc[k];
    atj.next = next;
    atj.tick_len = s.tick_len;
    atj.tick = tick;
    atj.type = s.type[PART_ATMOS];
    atj.shed = shed;
    atj.playing = playing;
}

/* a block the jobs made, looked over: a value not a number or far out of bounds (the second core misreads on some
 * FM-1s) and that part's block is silence, the part begun again */
static int buf_bad(float (*b)[ATM_N], uint32_t nc, uint32_t n)
{
    uint32_t i, c;
    for (c = 0; c < nc; c++)
        for (i = 0; i < n; i++)
            if (!(fm_fabsf(b[c][i]) <= 4.0f)) {
                for (c = 0; c < nc; c++)
                    for (i = 0; i < ATM_N; i++)
                        b[c][i] = 0.0f;
                return 1;
            }
    return 0;
}
static void c2_check(uint32_t which, uint32_t n)
{
    if (buf_bad(atm_buf[which], 3u, n))
        atm_reset();
    if (buf_bad(ev_buf[which], 2u, n))
        ev_reset();
}

static void c2_init(void)              /* (ps_init) */
{
    uint32_t w, c, i;
    for (w = 0; w < 2u; w++)
        for (c = 0; c < 3u; c++)
            for (i = 0; i < ATM_N; i++) {
                atm_buf[w][c][i] = 0.0f;
                if (c < 2u)
                    ev_buf[w][c][i] = 0.0f;
            }
    atm_reset();
    atm_rd = atm_have = 0u;
    c2_out = 0;
    ev_qn = 0;
}

static void flush_states(void)         /* as a block begins: what decays towards nothing reaches it (no denormals) */
{
    s.lp = fm_flush(s.lp);
    s.z_g = fm_flush(s.z_g), s.z_low = fm_flush(s.z_low), s.z_band = fm_flush(s.z_band);   /* (the atmos's: its job) */
    s.e_lp[0] = fm_flush(s.e_lp[0]), s.e_lp[1] = fm_flush(s.e_lp[1]);
    s.c_low = fm_flush(s.c_low), s.c_band = fm_flush(s.c_band), s.p_lp[0] = fm_flush(s.p_lp[0]), s.p_lp[1] = fm_flush(s.p_lp[1]);
    LNA.lp = fm_flush(LNA.lp), LNB.lp = fm_flush(LNB.lp), LNA.dlp = fm_flush(LNA.dlp), LNB.dlp = fm_flush(LNB.dlp);
    LNA.slp = fm_flush(LNA.slp), LNB.slp = fm_flush(LNB.slp);
    fx.wet = fm_flush(fx.wet), fx.lo_g = fm_flush(fx.lo_g), fx.hi_g = fm_flush(fx.hi_g);
    fx.band_g = fm_flush(fx.band_g), fx.fl_g = fm_flush(fx.fl_g), fx.riser_g = fm_flush(fx.riser_g), fx.gate_g = fm_flush(fx.gate_g);
    fx.wash_g = fm_flush(fx.wash_g), fx.dub_g = fm_flush(fx.dub_g), fx.frz_g = fm_flush(fx.frz_g), fx.ret_lift = fm_flush(fx.ret_lift);
}


/* the line's DRIVE (A's; B's, from it): its layer's share, its shaper's gain, the voice's level kept */
static void line_drive(int v, float *wet, float *k, float *g)
{
    *wet = (float)v / 100.0f;
    *k = 1.0f + 3.0f * *wet;           /* x1 .. x4 into the tanh */
    *g = 1.0f / (1.0f + *wet * (0.4f + 0.6f * *wet));   /* (the layer's adding: by RMS, a riff alone) */
}
static void coefs(const world_t *w)    /* as a block begins: what changes slowly */
{
    static const int8_t IV[2][3] = {{24, 31, 36}, {24, 30, 25}};   /* the atmos over the root: fifths; dark, a tritone and a second */
    int i;
    float bp = s.sec == SEC_BUILD ? build_progress() : 0.0f;
    cf.kick_f0 = note_hz(m.root + par[P_KICK_TUNE]) * (s.bk == PS_BUILD_KICK ? fm_exp2f(bp) : 1.0f);   /* (KICK: an
                                                                                                       * octave up) */
    cf.kick_bright = w->kick_bright;
    cf.clap_f = 2.0f * fm_sinf(3.14159265f * w->clap_hz * fm_exp2f((float)(par[P_HAT_TONE] - 50) / 50.0f * 0.8f) *   /* (TONE:
                                                     * x0.57 .. x1.74; TRIPLET: rising; SINK: falling an octave) */
                               (s.bk == PS_BUILD_TRIP ? fm_exp2f(1.3f * bp) : s.bk == PS_BUILD_SINK ? fm_exp2f(-bp) : 1.0f) / PS_SR);
    cf.z_f = 2.0f * fm_sinf(3.14159265f * 300.0f *   /* 300 Hz to 6.8 kHz (SINK: down) */
                            fm_exp2f(4.5f * (s.bk == PS_BUILD_SINK && s.sec == SEC_BUILD ? 1.0f - bp : bp)) / PS_SR);
    cf.lp_f = 2.0f * fm_sinf(3.14159265f * 6000.0f * fm_exp2f(-4.3f * bp) / PS_SR);   /* SINK: 6 kHz down to ~300 Hz */
    for (i = 0; i < 3; i++)
        cf.a_inc[i] = note_hz(m.root + s.lift + IV[m.dark > 0.3f][i]) / PS_SR;
    cf.acid = acid_build() ? bp : 0.0f;
    {   /* the kick's DECAY: its body x0.4 .. x2.5; under 50 cut short after its drive too (its drive flattens the body:
         * the cut is heard), over 50 its end's fade held off (fuller to the bass) */
        float d = (float)(par[P_KICK_DECAY] - 50) / 50.0f;
        cf.k_body = fm_exp2f(d * 1.3f);
        cf.k_cut = d < 0.0f && s.k_len > 0.0f ? -d * 7.0f / s.k_len : 0.0f;
        cf.k_fade = d > 0.0f ? 1.0f + 3.0f * d : 1.0f;
    }
    cf.b_lp = fm_clampf(0.45f - 0.2f * m.dark, 0.06f, 0.95f);
    {   /* the percussion's TONE: 0 a low-pass at 1.8 kHz over all of it, 50 none, 100 the hats thinner (and the clap's
         * band higher: cf.clap_f) */
        int v = par[P_HAT_TONE];
        cf.p_thin = v > 50 ? 0.007f * (float)(v - 50) : 0.0f;
        cf.p_lp = v < 50 ? 1.0f - fm_expf(-6.2831853f * 1800.0f * fm_exp2f(3.3f * (float)v / 50.0f) / PS_SR) : 1.0f;
    }
    {   /* the bass's DECAY: how long its bite stays, of the world's: x0.25 .. x5 */
        float d = (float)(par[P_BASS_DECAY] - 50) / 50.0f;
        cf.b_idx_k = 1000.0f / (w->index_ms * fm_exp2f(d * (d < 0.0f ? 2.0f : 2.3f)));
        cf.b_floor = d < 0.0f ? 1.0f + 0.7f * d : 1.0f;   /* (under 50 what stays of it less too: a rounder body) */
    }
    {   /* the bass's LENGTH: 0 a quarter of the world's, 50 the world's, 100 as long as a note can be (0.95) */
        int v = par[P_BASS_LEN];
        cf.b_len = v <= 50 ? fm_exp2f((float)(v - 50) / 25.0f) : 1.0f + (0.95f / w->gate - 1.0f) * (float)(v - 50) / 50.0f;
    }
    cf.o_len = fm_exp2f((float)(par[P_PERC_OPEN] - 50) / 25.0f);   /* x0.25 .. x4 */
    line_drive(par[P_LINE_DRIVE], &cf.l_wet, &cf.l_k, &cf.l_g);
    {   /* LINE 2 SOUND, B's from A's (50: as A's): TONE x0.42 .. x2.4; MOD (its own) 1..59 a swing on a beat's
         * divisions (1/8, 1/8T, 1/16, 1/16T, 1/32), deeper as it turns, 60..100 from 1/32's rate up two octaves (20 ..
         * 80 Hz at 150 bpm), the level swung too, more: a buzz; DRIVE: LINE's, 0 100 less .. 100 100 more */
        static const uint8_t DIV[5] = {2, 3, 4, 6, 8};
        int t = par[P_LB_TONE], mo = par[P_LB_MOD], d = par[P_LB_DRIVE];
        float beat = (float)TPB * s.tick_len;
        cf.lb_tone = t == 50 ? 1.0f : fm_exp2f((float)(t - 50) / 40.0f);
        cf.lb_dep = cf.lb_am = 0.0f;
        cf.lb_sync = 0;
        if (mo > 0 && mo < 60) {
            cf.lb_inc = (float)DIV[(mo - 1) * 5 / 59] / beat;
            cf.lb_dep = 0.3f + 0.7f * (float)mo / 59.0f;
            cf.lb_sync = 1;
        } else if (mo >= 60) {
            cf.lb_inc = 8.0f / beat * fm_exp2f(2.0f * (float)(mo - 60) / 40.0f);
            cf.lb_dep = 1.0f;
            cf.lb_am = 0.15f + 0.6f * (float)(mo - 60) / 40.0f;
        }
        line_drive(clampi(par[P_LINE_DRIVE] + 2 * (d - 50), 0, 100), &cf.lb_wet, &cf.lb_k, &cf.lb_g);
    }
    {   /* MOTION: 0.0125 .. 0.05 Hz (50) .. 0.8 Hz; past 50 the sway deeper and opening and closing it too */
        int v = par[P_ATMOS_MOTION];
        cf.a_rate = 0.05f * fm_exp2f((float)(v - 50) / (v <= 50 ? 25.0f : 12.5f)) / PS_SR;
        cf.a_more = v > 50 ? (float)(v - 50) / 50.0f : 0.0f;
    }
    fx_block(s.tick_len);
}

static void tempo(const world_t *w)
{
    mods(w);
    s.tick_len = PS_SR * 60.0f / m.bpm / (float)TPB;
    s.k_len = w->kick_len * s.tick_len * 6.0f / PS_SR;   /* the world's (not a knob's: up to the bass is all it has) */
    {   /* DRIVE: of the type's, half (0) to three times (100); 50 as it is */
        int v = par[P_KICK_DRIVE];
        cf.k_drive = v == 50 ? 1.0f : fm_exp2f((float)(v - 50) / 50.0f * (v < 50 ? 1.0f : 1.585f));
    }
    if (s.k_len > 0.98f * s.tick_len * 4.0f / PS_SR)   /* never into the bass's first note (a triplet's, the soonest) */
        s.k_len = 0.98f * s.tick_len * 4.0f / PS_SR;
    coefs(w);
}

#if ROCKET_R10
/* FM1010010: the melody's two tracks bent (MELODY's BUBBLE 1 and 2: left FOLD, swelling on a two-bar LFO; right BUBBLE,
 * a resonant band sweeping on an LFO that quickens as it goes up, a bar .. a sixteenth; quickly in, slowly out), and its
 * resting (AGE: out over seconds, back in ~0.6 s, never a jump) */
static float rx_a[2], rx_b[2], rx_ls, rx_phs, rx_ph[2], rx_fc[2], rx_st[2][2][2], rx_lp[2], rx_age;
/* ACID: the melody through a 303's resonant low-pass, its cutoff on a broken line (a new point each 8th .. bar, now and
 * then jumping to it; the four bars' points the same each time round), or steps, or a saw */
static float rx_acid, rx_afc, rx_aq, rx_lfo, rx_ast[2][2];
static float rx_pt(uint32_t i) { uint32_t h = (i * 0x9E3779B1u) ^ 0x5A17u; h ^= h >> 15; h *= 0x2C1B3C6Du; h ^= h >> 12; return (float)(h & 1023u) / 1023.0f; }
static void rx_acid_ctrl(void)         /* (rx_ctrl's: every 32 samples) */
{
    static const uint8_t SEG[8] = {12, 24, 48, 96, 12, 24, 96, 192};   /* (ticks a point: BROKEN 1/8 1/4 1/2 1 BAR, STEPS
                                                                         * 1/8 1/4, SAW 1 2 BARS) */
    int lf = par[P_R10_LFO] & 7, seg = SEG[lf];
    uint32_t t = s.tick, i = t / (uint32_t)seg, n = 4u * TPBAR / (uint32_t)seg, a = i % (n ? n : 1u), b = (a + 1u) % (n ? n : 1u);
    float fr = (float)(t % (uint32_t)seg) / (float)seg, v, p0 = rx_pt(a), p1 = rx_pt(b), cut, hz, ac = (float)par[P_R10_ACID] / 100.0f;
    if (lf < 4)                        /* BROKEN: a ramp to the next point, or (a third of them) a jump to it */
        v = rx_pt(a + 977u) < 0.33f ? (fr < 0.15f ? p0 : p1) : p0 + (p1 - p0) * fr;
    else if (lf < 6)                   /* STEPS */
        v = p0;
    else                               /* SAW: down each time */
        v = 1.0f - fr;
    rx_lfo += (v - rx_lfo) * 0.25f;
    rx_acid += (ac - rx_acid) * 0.02f;
    cut = fm_clampf((float)par[P_R10_CUT] / 100.0f + (float)par[P_R10_DEPTH] / 100.0f * (rx_lfo - 0.5f), 0.0f, 1.0f);
    hz = 160.0f * fm_exp2f(6.2f * cut);   /* (160 Hz .. ~12 kHz) */
    rx_afc = fm_minf(2.0f * fm_sin_turns(0.5f * hz / PS_SR), 0.85f);
    rx_aq = 1.25f - 1.05f * rx_acid;   /* (the resonance rising with ACID) */
}
static float rx_acid_f(int ch, float x)
{
    float *st = rx_ast[ch], hp, y;
    if (rx_acid < 0.003f)
        return x;
    hp = x - st[0] - rx_aq * st[1];
    st[1] += rx_afc * hp;
    st[1] = st[1] / (1.0f + 0.15f * fm_fabsf(st[1]));   /* (its peak driven, never running away) */
    st[0] += rx_afc * st[1];
    y = st[0] * (1.0f + 0.8f * rx_acid);
    y = y / (1.0f + 0.4f * fm_fabsf(y));
    return x + (y - x) * rx_acid;
}
static volatile float rx_age_to;
void ps_r10_age(float a) { rx_age_to = a; }
static void rx_ctrl(void)              /* every 32 samples */
{
    static uint32_t n;
    float up = 0.0157f, dn = 0.00044f, tl;   /* (~40 ms, ~1.5 s) */
    int k;
    if (n++ % 32u)
        return;
    tl = fm_maxf(s.tick_len, 1.0f);
    if ((rx_phs += 32.0f / (tl * (float)TPBAR * 2.0f)) >= 1.0f)
        rx_phs -= 1.0f;
    rx_ls = 0.6f + 0.4f * fm_sin_turns(rx_phs);
    for (k = 0; k < 2; k++) {
        int v = par[k ? P_R10_BUBB : P_R10_BUBA];
        float ta = v < 50 ? (float)(50 - v) / 50.0f : 0.0f, tb = v > 50 ? (float)(v - 50) / 50.0f : 0.0f, hz;
        rx_a[k] += (ta - rx_a[k]) * (ta > rx_a[k] ? up : dn);
        rx_b[k] += (tb - rx_b[k]) * (tb > rx_b[k] ? up : dn);
        if ((rx_ph[k] += 32.0f / (tl * (float)TPBAR * fm_exp2f(-4.0f * tb))) >= 1.0f)
            rx_ph[k] -= 1.0f;
        hz = 300.0f * fm_exp2f(3.8f * (0.5f + 0.5f * fm_sin_turns(rx_ph[k] + 0.37f * (float)k)));   /* (300 Hz .. ~4.2 kHz) */
        rx_fc[k] = fm_minf(6.2831853f * hz / PS_SR, 0.7f);
    }
    rx_acid_ctrl();
    {
        float t = par[P_R10_AGE] ? rx_age_to : 0.0f;
        rx_age += (t - rx_age) * (t > rx_age ? 0.00064f : 0.0012f);
    }
}
static float rx_bend(int k, int ch, float x)
{
    float a = rx_a[k], b = rx_b[k];
    if (a > 0.003f) {                  /* FOLD: into a triangle fold, the level kept */
        float g = 1.0f + 5.0f * a * rx_ls, y = x * g + 1.0f, f;
        y -= 4.0f * (float)(int32_t)(y * 0.25f + (y < 0.0f ? -1.0f : 0.0f));
        f = (y > 2.0f ? 4.0f - y : y) - 1.0f;
        x += (f * (1.0f - 0.25f * a) - x) * fm_minf(1.0f, 2.0f * a);
    }
    if (b > 0.003f) {                  /* BUBBLE: a Chamberlin band-pass, resonant, swept */
        float *st = rx_st[k][ch], hp = x - st[0] - 0.2f * st[1];
        st[1] += rx_fc[k] * hp;
        st[0] += rx_fc[k] * st[1];
        st[1] = fm_clampf(st[1], -4.0f, 4.0f);
        x = x * (1.0f - 0.7f * b) + 1.7f * b * st[1];
    }
    return x;
}
#endif
void ps_render(float *outl, float *outr, uint32_t n)
{
    const world_t *w = &W[world];
    const float *abl, *abr, *abw;      /* this block's atmos (made a block ago) */
    const float *ebl, *ebr;            /* the events', the last block's (made then) */
    float dt = 1.0f / PS_SR;
    /* the levels: targets, the gains gliding to them sample by sample (a knob turned quickly does not zip) */
#if ROCKET_HITIGER
#ifndef HT_BASSG
#define HT_BASSG 1.8f                  /* (the bass's weight against the kick, as in the track) */
#endif
    float tg[NG] = {0.85f * (float)par[P_KICK_LEVEL] / 80.0f, HT_BASSG * 0.55f * (float)par[P_BASS_LEVEL] / 80.0f,
#else
    float tg[NG] = {0.85f * (float)par[P_KICK_LEVEL] / 80.0f, 0.55f * (float)par[P_BASS_LEVEL] / 80.0f,
#endif
#if ROCKET_HITIGER   /* (the synths and the percussion up front, as in the track) */
#ifndef HT_SYNG
#define HT_SYNG 1.5f
#endif
                    HT_SYNG * (float)par[P_PERC_LEVEL] / 80.0f, 0.4f * HT_SYNG * (float)par[P_EV_LEVEL] / 80.0f,   /* (EVENTS: half) */
                    0.82f * HT_SYNG * (float)par[P_LINE_LEVEL] / 70.0f,   /* (what squeals, a touch softer) */
#elif ROCKET_R10   /* (the events quieter) */
                    (float)par[P_PERC_LEVEL] / 80.0f, 0.275f * (float)par[P_EV_LEVEL] / 80.0f, (float)par[P_LINE_LEVEL] / 70.0f,   /* (EVENTS: half) */
#else   /* (the events, the samples: half, from the start) */
                    (float)par[P_PERC_LEVEL] / 80.0f, 0.5f * (float)par[P_EV_LEVEL] / 80.0f, (float)par[P_LINE_LEVEL] / 70.0f,
#endif
                    (float)par[P_EV_ECHO] / 50.0f, 0.7f * (float)par[P_ECHO_LEVEL] / 50.0f};
    float *g = s.g, kick_g, bass_g, perc_g, ev_g, line_g, send_g, ret_g;
    float pk[NPART] = {0};             /* the parts' peaks this block (the meters) */
    float perc_send = 0.4f * (float)par[P_PERC_SEND] / 100.0f, line_send = (float)par[P_LINE_SEND] / 50.0f;
    float fb = (float)par[P_ECHO_FB] / 100.0f, tone = 0.12f + 0.46f * (float)par[P_ECHO_TONE] / 100.0f;
    uint32_t i;
    static float fx_send;              /* what the effects sent to the echo (the next frame takes it) */
    float hp_to, hp_g;                 /* FILTER's cutoff, the block's target (0: none); its share now */
    int lp_on;                         /* SINK's low-pass, the block's */
    if (n > ATM_N) {                   /* (a longer block: in pieces of the atmos's buffers' length) */
        ps_render(outl, outr, ATM_N);
        ps_render(outl + ATM_N, outr + ATM_N, n - ATM_N);
        return;
    }
    if (want_play != playing || restart_n != restart_seen) {
        restart_seen = restart_n;
        playing = want_play;
        s.tick = 0;
        s.next = 0.0f;
        enter(SEC_MAIN, 0);            /* from the top: the groove, the phrases from bar 0, the cues forgotten */
        s.origin = s.last_drop = 0;
        s.cue_seen = cue_n;
        s.drop_seen = drop_n;
        s.build_seen = build_n;
        s.drops = 0;                   /* (the intro again: the events quiet its first bars) */
        s.builds = 0;
        s.out = s.pat = s.fill_beat = s.gap = 0;   /* (a GAP cued or sounding: forgotten) */
        fx.gap_req = 0;
        s.trip_at = 255;
        s.turn = 0;
        s.kf = KF_NONE;
        ev.pending = 0;                /* (keys pressed while resting are not thrown in a heap) */
        take.n = take.arm = take.rec = 0;   /* (the keys' loop gone) */
#if ROCKET_HITIGER
        ht_take_n = 0;
#endif
        stage = 0;
        ag_reset();
    }
    while (cmd_r != cmd_w) {           /* the keys, the effects, the parts */
        uint32_t c = cmd_q[cmd_r % CMD_N];
        cmd_r++;
        cmd_do(c);
    }
    ag_drain();
    tempo(w);
    if (!playing) {                    /* resting: no STUTTER's repeat going on */
        fx.auto_slice = fx.auto_buf = fx.auto_dub = fx.auto_gate = 0;
        if (fx.cur.id == FX_AUTO || (fx.cur.id >= 0 && fx.buf_want < 0))
            fx.buf_on = 0;
    }
    if (dub_on()) {                    /* DUB: the echo longer and darker (its time stretching: below); FREEZE: it
                                        * takes in the music for one echo's time, then keeps it (below) */
        fb = 0.9f;
        tone = fx_on(FX_DUB) ? 0.16f : fm_maxf(tone, 0.4f);   /* (an ending's throw: not so dark) */
    }
    if (fx_on(FX_FREEZE)) {
        fb = 1.0f;
        tone = 1.0f;
        send_g = 0.0f;
    }
    flush_states();
    {   /* FILTER's high-pass, its cutoff now: 30 Hz rising to ~680 Hz through the build; its breath and after, down */
        uint32_t tk = s.tick ? s.tick - 1u : 0u;
        hp_to = s.sec == SEC_BUILD && s.bk == PS_BUILD_FILTER && !build_breath(tk / TPB % 4u)
              ? 30.0f * fm_exp2f(4.5f * build_progress()) : 0.0f;
        lp_on = s.sec == SEC_BUILD && s.bk == PS_BUILD_SINK && !build_breath(tk / TPB % 4u);
    }
    if (!playing)                      /* stopped: the kit at once */
        kit_step();
    {   /* the second core's pieces (core2_job): this block's atmos and the last block's B from their buffers; the
         * first piece, to the first tick, handed over */
        uint32_t tick = s.tick, t0 = n;
        float nx = s.next;
        if (atm_have != n) {           /* (the first block, or one of another length: this one's atmos here, now; B
                                        * none) */
            uint32_t c;
            atm_snap(w, tick, nx);
            atmos_range(atm_rd, 0u, n);
            for (c = 0; c < 2u; c++)
                for (i = 0; i < ATM_N; i++)
                    ev_buf[atm_rd][c][i] = 0.0f;
            c2_check(atm_rd, n);
        }
        if (playing)                   /* the ticks this block will count: its first, and where the next begins */
            for (i = 0; i < n; i++) {
                if (nx <= 0.0f) {
                    if (t0 == n)
                        t0 = i;
                    tick++;
                    nx += s.tick_len;
                }
                nx -= 1.0f;
            }
        atm_snap(w, tick, nx);
        ev_sp = (float)par[P_EV_SPREAD] / 50.0f;
        abl = atm_buf[atm_rd][0], abr = atm_buf[atm_rd][1], abw = atm_buf[atm_rd][2];
        ebl = ev_buf[atm_rd][0], ebr = ev_buf[atm_rd][1];
        if (t0 > 0u)
            c2_go(0u, t0);
    }
    for (i = 0; i < n; i++) {
        {
            int k;
            for (k = 0; k < NG; k++)
                g[k] += (tg[k] - g[k]) * 0.002f;
            kick_g = g[0], bass_g = g[1], perc_g = g[2], ev_g = g[3], line_g = g[4], send_g = g[5], ret_g = g[6];
        }
        if (playing) {
            if (s.next <= 0.0f) {                  /* a tick begins on this sample */
#if ROCKET_PUMA
                if (s.tick % TPBAR == 0u && puma_wait) {   /* the staged world's build: as the melody may end */
                    static uint32_t waited;
                    if (s.sec == SEC_BUILD || puma_cut_ok() || ++waited > 32u) {
                        if (s.sec != SEC_BUILD)
                            build_n++;
                        puma_wait = 0;
                        waited = 0;
                    }
                }
#endif
                if (s.tick % TPBAR == 0u && stage && (drop_next() || stage >> 31)) {   /* AUTO PLAY's next world and
                                                                                        * root, together, and two turns
                                                                                        * of the kit */
                    uint32_t st = stage;
                    want_world = (int)((st & 255u) - 1u);
                    if (!(st >> 30 & 1u))      /* (PUMA's own staging leaves the root to the song) */
                        auto_root = (int)(st >> 8 & 255u);
                    stage = 0;
                    kit.fwd_seen -= 2u;
                    tempo(w);
                }
                if (s.tick % TPBAR == 0u && want_world != world) {   /* a world changes as a bar begins */
                    world = want_world;
                    w = &W[world];
                    tempo(w);
                }
                if (s.tick % TPBAR == 0u)          /* the kit, as a bar begins */
                    kit_step();
                s.drift = 0.5f - 0.5f * fm_cosf((float)(s.tick % (16u * TPBAR)) / (float)(16u * TPBAR) * 6.2831853f);
                step(w);
                s.tick++;
                ps_ui.tick = s.tick;
                s.next += s.tick_len;
                s.next -= 1.0f;
                {   /* the second core's next piece: from here to the next tick (or the block's end) */
                    uint32_t e;
                    float x = s.next;
                    for (e = i + 1u; e < n; e++) {
                        if (x <= 0.0f)
                            break;
                        x -= 1.0f;
                    }
                    c2_go(i, e);
                }
            } else
                s.next -= 1.0f;
        }
        {
            float s_kick = kick(dt), s_bass = bass(w, dt), c, l = 0.0f, r = 0.0f, el = 0.0f, er = 0.0f, send, xl, xr;
            float al = 0.0f, ar = 0.0f, ll = 0.0f, lr = 0.0f, n = noise(), *pg = s.part_g, ml, mr;
            float dt_e = fm_minf(s.tick_len * (float)ECHO_TICKS[par[P_ECHO_TIME] & 3], (float)(ECHO_N - 2u)), ef;
            uint32_t d;
            int k;
            for (k = 0; k < NPART; k++)        /* the parts' gains glide to their mutes (~3 ms) */
                pg[k] += (((fx.muted | fx.out | fx.auto_out) >> k & 1u ? 0.0f : 1.0f) - pg[k]) * 0.008f;
            s.hp_hz += (hp_to - s.hp_hz) * 0.001f;   /* ~23 ms */
            hp_g = fm_clampf((s.hp_hz - 10.0f) / 30.0f, 0.0f, 1.0f);   /* (in and out by degrees: no step) */
            if (s.hp_hz > 10.0f) {     /* FILTER: the bass thinned from under (a Chamberlin's high, 12 dB an octave) */
                float f = 6.2831853f * s.hp_hz / PS_SR, hi = s_bass - s.hp_b[0] - s.hp_b[1];
                s.hp_b[1] += f * hi;
                s.hp_b[0] += f * s.hp_b[1];
                s_bass += (hi - s_bass) * hp_g;
            } else
                s.hp_b[0] = s.hp_b[1] = 0.0f;
#if ROCKET_HITIGER
            s_kick = bd(0, 0, s_kick);      /* (BEND: the kick's, the bass's) */
            s_bass = bd(1, 0, s_bass);
#endif
            c = kick_g * pg[PART_KICK] * s_kick + bass_g * pg[PART_BASS] * s_bass;
            perc(w, dt, &l, &r);
            if (cf.p_lp < 1.0f) {      /* TONE under 50: darker */
                s.p_lp[0] += (l - s.p_lp[0]) * cf.p_lp;
                s.p_lp[1] += (r - s.p_lp[1]) * cf.p_lp;
                l = s.p_lp[0];
                r = s.p_lp[1];
            } else
                s.p_lp[0] = s.p_lp[1] = 0.0f;
            l *= pg[PART_PERC];
            r *= pg[PART_PERC];
            el = ebl[i];                   /* the events: a block late, from the second core */
            er = ebr[i];
#if ROCKET_HITIGER
            l = bd(4, 0, l), r = bd(4, 1, r);   /* (BEND: the percussion's, the events') */
            el = bd(5, 0, el), er = bd(5, 1, er);
#endif
            send = 0.5f * (el + er) * ev_g * send_g * pg[PART_EVENTS] + perc_g * (l + r) * perc_send;
            el *= pg[PART_EVENTS];
            er *= pg[PART_EVENTS];
#if ROCKET_HITIGER
            {   /* AGE: the events resting, into the echo, fading */
                float ag = 1.0f - 0.85f * ht_ages[3];
                send += 0.6f * (el + er) * ev_g * ht_ages[3];
                el *= ag;
                er *= ag;
            }
#endif
            {   /* the line: softer in a break, and more of it into the echo */
                float lg = line_g * pg[PART_LINE] * (s.sec == SEC_BREAK ? 0.6f : 1.0f);
#if ROCKET_R10
                float bl0 = 0.0f, br0 = 0.0f;
                rx_ctrl();
#endif
                send += ln_render(w, dt, &ll, &lr) * lg * (s.sec == SEC_MAIN ? 0.5f : 1.2f) * line_send;
#if ROCKET_R10
                ll = rx_bend(0, 0, ll), lr = rx_bend(0, 1, lr);   /* (LINE: its bubble) */
#endif
                if (LNB.t >= 0.0f) {   /* B (LINE 2) */
                    ln_par_t bp;
                    bp.wet = cf.lb_wet, bp.k = cf.lb_k, bp.g = cf.lb_g;
                    bp.dep = cf.lb_dep, bp.inc = cf.lb_inc, bp.am = cf.lb_am;
    #if ROCKET_HITIGER   /* (LINE 2's level riding the story's slow wave) */
                send += lb_render(&bp, (float)par[P_LB_LEVEL] / 70.0f * fm_clampf(1.0f + 0.9f * (float)par[P_ST_DEPTH] / 100.0f *
                                  (ht_story_cv - 0.5f), 0.2f, 1.6f), dt, &ll, &lr) * lg *
#elif ROCKET_R10   /* (LINE 2 apart, its own bubble) */
                send += lb_render(&bp, (float)par[P_LB_LEVEL] / 70.0f, dt, &bl0, &br0) * lg *
#else
                send += lb_render(&bp, (float)par[P_LB_LEVEL] / 70.0f, dt, &ll, &lr) * lg *
#endif
                            (s.sec == SEC_MAIN ? 0.5f : 1.2f) * line_send;
                }
#if ROCKET_R10
                ll += rx_bend(1, 0, bl0);
                lr += rx_bend(1, 1, br0);
                ll = rx_acid_f(0, ll);         /* (ACID: the 303's filter on its broken line) */
                lr = rx_acid_f(1, lr);
                rx_lp[0] += (ll - rx_lp[0]) * 0.55f;   /* (the melody's top softened: no squeal, ~6 kHz) */
                rx_lp[1] += (lr - rx_lp[1]) * 0.55f;
                ll = rx_lp[0] * 0.8f;
                lr = rx_lp[1] * 0.8f;
                send += 0.6f * (ll + lr) * lg * rx_age;   /* (AGE: resting, into the echo, fading) */
                ll *= 1.0f - 0.85f * rx_age;
                lr *= 1.0f - 0.85f * rx_age;
#endif
                ll *= lg;
                lr *= lg;
#if ROCKET_HITIGER
                ll = bd(7, 0, ll), lr = bd(7, 1, lr);   /* (BEND: the line's, LINE 2's) */
#endif
            }
#if ROCKET_HITIGER
            {   /* ACID's riff and the keys' synth on the line's track, the shouts on the percussion's */
                float al = 0.0f, ar = 0.0f, pl = 0.0f, pr = 0.0f, lv, ag;
                int inst = par[P_PL_INST];
                ag = 1.0f - 0.85f * ht_ages[2];   /* (the line, and LINE 2, resting: into the echo, fading) */
                send += 0.6f * (ll + lr) * ht_ages[2];
                ll *= ag;
                lr *= ag;
                hs_ctrl();
                hs_render(&hs_riff, fm_clampf((float)par[P_AC_CUT] / 100.0f + ht_xy_cut + 0.4f * (float)par[P_ST_DEPTH] / 100.0f *
                                              (ht_story_cv - 0.3f), 0.0f, 1.0f),
                          (float)par[P_AC_RES] / 100.0f, 0.55f, 1.0f, &al, &ar);
                al = bd(3, 0, al), ar = bd(3, 1, ar);
                lv = (float)par[P_AC_LEVEL] / 100.0f * 0.45f * pg[PART_LINE];   /* (a touch softer: it squeals) */
                send += 0.5f * (al + ar) * lv * (0.15f + 0.85f * (float)par[P_AC_SPLASH] / 100.0f + 1.5f * ht_ages[1]);
                lv *= 1.0f - 0.85f * ht_ages[1];
                ll += al * lv;
                lr += ar * lv;
                hs_render(&hs_play, fm_clampf((float)par[P_SY_CUT] / 100.0f + ht_xy_cut, 0.0f, 1.0f),
                          (float)par[P_SY_RES] / 100.0f, inst == 3 ? 0.0f : inst == 2 ? 0.45f : 0.85f, ht_xy_bend, &pl, &pr);
                pl = bd(2, 0, pl), pr = bd(2, 1, pr);
                lv = (float)par[P_PL_LEVEL] / 100.0f * 0.42f;   /* (the lead a touch softer) */
                send += 0.25f * (pl + pr) * lv * (1.0f + 4.0f * ht_ages[0]);
                lv *= 1.0f - 0.85f * ht_ages[0];
                ll += pl * lv;
                lr += pr * lv;
            }
#endif
            {   /* the meters: each part's peak as heard (the percussion's before the riser joins it) */
                float a = pg[PART_ATMOS];
                pk[PART_KICK] = fm_maxf(pk[PART_KICK], fm_fabsf(kick_g * pg[PART_KICK] * s_kick));
                pk[PART_BASS] = fm_maxf(pk[PART_BASS], fm_fabsf(bass_g * pg[PART_BASS] * s_bass));
                pk[PART_PERC] = fm_maxf(pk[PART_PERC], perc_g * fm_maxf(fm_fabsf(l), fm_fabsf(r)));
                pk[PART_EVENTS] = fm_maxf(pk[PART_EVENTS], ev_g * fm_maxf(fm_fabsf(el), fm_fabsf(er)));
                pk[PART_LINE] = fm_maxf(pk[PART_LINE], fm_maxf(fm_fabsf(ll), fm_fabsf(lr)));
                send += perc_g * riser(n, &l, &r) * 0.5f + abw[i] * a;
#if ROCKET_HITIGER
                a *= 1.0f - 0.85f * ht_ages[4];   /* (AGE: the atmos resting, fading, washing into the echo) */
                send += abw[i] * a * 2.0f * ht_ages[4];
#endif
                al = abl[i] * a;
                ar = abr[i] * a;
#if ROCKET_HITIGER
                al = bd(6, 0, al), ar = bd(6, 1, ar);   /* (BEND: the atmos's) */
#endif
                pk[PART_ATMOS] = fm_maxf(pk[PART_ATMOS], fm_maxf(fm_fabsf(al), fm_fabsf(ar)));
            }
            if (s.echo_d < 1.0f)
                s.echo_d = dt_e;
            {   /* the echo's kind, by degrees (~45 ms) */
                int ek = echo_kind;
                s.e_route += ((ek == PS_ECHO_STRAIGHT ? 1.0f : 0.0f) - s.e_route) * 0.0005f;
                s.e_smear += ((ek == PS_ECHO_SMEAR ? 1.0f : 0.0f) - s.e_smear) * 0.0005f;
                s.e_tape += ((ek == PS_ECHO_TAPE ? 1.0f : 0.0f) - s.e_tape) * 0.0005f;
            }
            if (s.e_tape > 0.0005f) {  /* TAPE: wow (0.6 Hz) and flutter (6.3 Hz), ~0.5 % and ~0.15 % */
                if ((s.e_wow += 0.6f / PS_SR) >= 1.0f)
                    s.e_wow -= 1.0f;
                if ((s.e_flut += 6.3f / PS_SR) >= 1.0f)
                    s.e_flut -= 1.0f;
                dt_e = fm_minf(dt_e * (1.0f + s.e_tape * (0.005f * fm_sin_turns(s.e_wow) + 0.0015f * fm_sin_turns(s.e_flut))),
                               (float)(ECHO_N - 2u));
            }
            if (dub_on()) {            /* DUB: half again as long over ~2 s, wavering ~0.9 % at 0.7 Hz */
                if ((s.dub_ph += 0.7f / PS_SR) >= 1.0f)
                    s.dub_ph -= 1.0f;
                dt_e = fm_minf(dt_e * 1.5f * (1.0f + 0.009f * fm_sin_turns(s.dub_ph)), (float)(ECHO_N - 2u));
                s.echo_d += (dt_e - s.echo_d) * 0.00002f;
            } else
                s.echo_d += (dt_e - s.echo_d) * 0.0002f;   /* ~0.1 s: a new time a short tape-like slide, no jump (DUB
                                                            * let go: springing back) */
            d = (uint32_t)s.echo_d;
            ef = s.echo_d - (float)d;
            {   /* between two samples */
                uint32_t a0 = (echo_w - d) % ECHO_N, a1 = (echo_w - d - 1u) % ECHO_N;
                xl = ((float)echo_buf[0][a0] + ((float)echo_buf[0][a1] - (float)echo_buf[0][a0]) * ef) * (1.0f / 32768.0f);
                xr = ((float)echo_buf[1][a0] + ((float)echo_buf[1][a1] - (float)echo_buf[1][a0]) * ef) * (1.0f / 32768.0f);
            }
            if (fb < 1.0f)
#if ROCKET_HITIGER
                send = hp2(&echo_hp, (send + fx_send) * ht_xy_send, HP150);   /* (the XY's throws) */
#else
                send = hp2(&echo_hp, send + fx_send, HP150);   /* nothing under 150 Hz into the echo */
#endif
            else
                send = 0.0f;
            {   /* PING-PONG: into the left the right's and the send, into the right the left's; STRAIGHT: each its own,
                 * the send into both. TAPE darker, driven a little; SMEAR blurred */
                float rt = s.e_route, tn = tone * (1.0f - 0.35f * s.e_tape), wl, wr;
                s.e_lp[0] += ((xr + (xl - xr) * rt) * fb + send * (0.5f - 0.15f * rt) - s.e_lp[0]) * tn;
                s.e_lp[1] += ((xl + (xr - xl) * rt) * fb + send * 0.35f * rt - s.e_lp[1]) * tn;
                wl = s.e_lp[0];
                wr = s.e_lp[1];
                if (s.e_smear > 0.0005f) {
                    wl += (smear(0, wl) - wl) * s.e_smear;
                    wr += (smear(1, wr) - wr) * s.e_smear;
                }
                if (s.e_tape > 0.0005f) {
                    float g = 1.0f + 0.5f * s.e_tape;
                    wl = soft(wl * g) / g;
                    wr = soft(wr * g) / g;
                }
                if (fx_on(FX_FREEZE)) {   /* FREEZE: for one echo's time what is above the kick and the
                                                    * bass (the sample before's) taken in, both sides as they are,
                                                    * its ends ~2 ms slopes (the loop's seam: no click); then the echo
                                                    * as it is, again and again */
                    if (s.frz_t < s.echo_d) {
                        float win = fm_clampf(fm_minf(s.frz_t, s.echo_d - s.frz_t) / 88.0f, 0.0f, 1.0f);
                        wl = s.e_lp[0] = s.up[0] * win;
                        wr = s.e_lp[1] = s.up[1] * win;
                    } else {
                        wl = s.e_lp[0] = xl;
                        wr = s.e_lp[1] = xr;
                    }
                    s.frz_t += 1.0f;
                } else
                    s.frz_t = 0.0f;
                echo_buf[0][echo_w % ECHO_N] = (int16_t)(soft(wl) * 32767.0f);   /* (a throw rounded, not cut) */
                echo_buf[1][echo_w % ECHO_N] = (int16_t)(soft(wr) * 32767.0f);
            }
            echo_w++;
            ml = perc_g * l + ev_g * el + ll + al;     /* above the kick and the bass: WASH and DUB take it */
            mr = perc_g * r + ev_g * er + lr + ar;
            if (s.hp_hz > 10.0f) {     /* FILTER: the rest thinned from under too */
                float f = 6.2831853f * s.hp_hz / PS_SR, hl = ml - s.hp_u[0][0] - s.hp_u[0][1],
                      hr = mr - s.hp_u[1][0] - s.hp_u[1][1];
                s.hp_u[0][1] += f * hl;
                s.hp_u[0][0] += f * s.hp_u[0][1];
                s.hp_u[1][1] += f * hr;
                s.hp_u[1][0] += f * s.hp_u[1][1];
                ml += (hl - ml) * hp_g;
                mr += (hr - mr) * hp_g;
            } else
                s.hp_u[0][0] = s.hp_u[0][1] = s.hp_u[1][0] = s.hp_u[1][1] = 0.0f;
            s.lp_g += ((lp_on ? 1.0f : 0.0f) - s.lp_g) * 0.0005f;   /* ~45 ms */
            if (s.lp_g > 0.0005f) {    /* SINK: the rest closing from above (a Chamberlin's low, a little peak) */
                float f = cf.lp_f;
                s.lp_u[0][0] += f * s.lp_u[0][1];
                s.lp_u[0][1] += f * (ml - s.lp_u[0][0] - 0.7f * s.lp_u[0][1]);
                s.lp_u[1][0] += f * s.lp_u[1][1];
                s.lp_u[1][1] += f * (mr - s.lp_u[1][0] - 0.7f * s.lp_u[1][1]);
                ml += (s.lp_u[0][0] - ml) * s.lp_g;
                mr += (s.lp_u[1][0] - mr) * s.lp_g;
            } else
                s.lp_u[0][0] = s.lp_u[0][1] = s.lp_u[1][0] = s.lp_u[1][1] = 0.0f;
            s.up[0] = ml;              /* (FREEZE takes it in) */
            s.up[1] = mr;
            {   /* FREEZE: the return lifted (fx.c) */
                float rg = fm_maxf(ret_g, fx.ret_lift);
                outl[i] = c + ml + rg * xl;
                outr[i] = c + mr + rg * xr;
            }
            fx_send = fx_render(s.tick_len, &outl[i], &outr[i], ml, mr, n);
            {   /* the master: trimmed (the groove's peaks near 0.88), a limiter over 0.89 (at once down, back in
                 * ~90 ms, the two sides together), and a soft clip for what still gets past */
                float ol, orr, pk;
                s.gap_g += ((s.gap ? 0.0f : 1.0f) - s.gap_g) * 0.012f;   /* GAP: all of it out, ~2 ms slopes */
                ol = outl[i] * MASTER_TRIM * s.gap_g;
                orr = outr[i] * MASTER_TRIM * s.gap_g;
#if ROCKET_HITIGER
                ht_master(&ol, &orr);
                ht_xy(&ol, &orr);
#endif
                pk = fm_maxf(fm_fabsf(ol), fm_fabsf(orr));
                if (pk * s.lim > 0.89f)
                    s.lim = 0.89f / pk;
                else
                    s.lim += (1.0f - s.lim) * 0.00025f;
                outl[i] = soft(ol * s.lim);
                outr[i] = soft(orr * s.lim);
            }
        }
    }
    {   /* the meters (the UI reads them): a peak held, falling back ~20 dB in 0.3 s */
        static float held[NPART];
        float fall = fm_expf(-(float)n / (0.13f * PS_SR));
        int k;
        for (k = 0; k < NPART; k++) {
            held[k] = fm_maxf(pk[k], held[k] * fall);
            if (held[k] < 0.0005f)
                held[k] = 0.0f;
            ps_ui.meter[k] = (uint8_t)(held[k] >= 1.0f ? 255.0f : held[k] * 255.0f);
        }
    }
    c2_wait();                         /* the last piece */
    c2_check(atm_rd ^ 1u, n);
    atm_rd ^= 1u;
    atm_have = n;
}
