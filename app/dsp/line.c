/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 hacha */
/* RhinoTiger's line (psy.c includes this; its world, rnd(), note_hz(), m and s): a repeating phrase of two bars of
 * sixteenths over the bass, a two-operator FM voice, mono; and a second voice, B, that shares the phrase with it
 * (LINE 2: below, before ln_step).
 *
 * The phrase: 32 steps, each on or not (leaning to the beat's offbeat sixteenths, Density), its note (a walk in the
 * Phrygian scale over the world's register, as far up as Range lets it, or a semitone's creep: the world's, and Dark
 * more), an accent, a slide to the next (Slide: how many). Every 4 bars Mutate (and Drift) rewrites a few steps; a drop
 * draws it anew, and LFO held on a LINE page (from the next bar). Density, Range and Slide are heard at once: a step
 * keeps its draws and is read against them as it plays. It comes in after the intro, and as each phrase (8 bars)
 * begins it plays or rests by the world's presence. In a break it stays, softer.
 *
 * Or a riff (STYLE, ALGORITHM on LINE SEQ: AUTO, SPARSE, RIFF), with LINE SEQ's knobs its own (Density, Mutate, Jump,
 * Hold): a cell of 3 to 8 sixteenths over and over, end to end (one of 5 or 7 rolls across the bars), near all of
 * them on (Density: how many of the cell's rest); a pedal note and the notes jumping off it, the jumps moving with
 * each half bar's step of a melody; every 4 bars Mutate moves a step of the melody or a jump's note (its rhythm
 * stays). Jump: low, more of the pedal, near jumps (the octave, a second, the fifth), the melody narrow; high, fewer
 * pedals, wider jumps (an octave and more), some of them down, more accents, a 32nd's double now and then at a
 * cell's end. Hold: now and then a note held, an eighth (or a dotted one), over the step after it, among the
 * sixteenths (where in the two bars: the phrase's, not the cell's; the jumps the more; a slide out of one now and
 * then): 0 none; 50 a sixth of the jumps, half that of the pedals; 100 seven of ten of the jumps, half of the pedals (about half of the notes), the cell going on under them as it was. Its tone
 * breathes over 16 bars (the modulation opening and closing), the jumps brighter than the pedal. AUTO: the line or
 * the riff each phrase (8 bars), never both, with LINE SEQ's knobs its own (Riff: how often the riff; Swap: how
 * often a phrase turns to the other; Density and Mutate: both's, less or more), whichever plays.
 *
 * The voice: the modulation falls from the accent's height to the world's floor (Bite: both higher or lower; Decay:
 * the fall slower or quicker; a wah in some worlds: it swings with the note); the pitch glides on a slide; the note's length is Length's share of its step. Over 150 Hz only: a low
 * line's growl is its harmonics, the sub stays the kick's and the bass's. Drive: a layer under it, more as it rises,
 * driven harder: the same modulation an octave down, its carrier fed back (a saw's edge, squelching) and leaning
 * into a tanh, cut under a little over half the note (its own fundamental gone, the note's pitch stays the voice's;
 * what is left, its body); the two as loud as the voice alone.
 *
 * Its types (ALGORITHM on the LINE page), each from the world's voice, taken at a note's start:
 *   ACID   the world's own
 *   GLASS  an inharmonic modulator, softer, its modulation falling slowly: a struck glass
 *   GROWL  the modulator an octave under, deeper, swinging, driven: a throat
 *   REED   the modulator on a whole ratio, its modulation held: a buzz that does not fall
 *   BEND   each note falling into its pitch from a fifth or so over it, in ~40 ms (a slide's notes too): rubber
 *   CRUSH  the world's voice held in steps (about 8 kHz) and its level in few steps, brighter: a broken machine
 *   PLUCK  the level falling as it strikes (Decay: how fast), the modulation falling quicker, harder: a plucked
 *          string, each note its own
 *   YOI    the modulation swelling in over the note's first third, then falling slowly: a voice saying "yoi"
 *   TWIN   a saw's lead (the modulator on the note, deep and held: not the world's squelch), on two carriers
 *          ~10 cents under and over the note, one leaning left, one right: beating, wide; its notes a little longer */

#define LN_STEPS 32u
#define LN_GAIN_GLASS 0.72f           /* the types' levels, matched to ACID's by ear-equal RMS (tools: a render each) */
#define LN_GAIN_GROWL 1.0f
#define LN_GAIN_REED 0.87f
#define LN_GAIN_BEND 1.0f
#define LN_GAIN_CRUSH 0.8f
#define LN_GAIN_PLUCK 1.2f
#define LN_GAIN_YOI 1.0f
#define LN_GAIN_TWIN 1.4f
#define LN_TWIN 1.0058f                /* TWIN: its carriers' spread (~10 cents a side), */
#define LN_TWIN_W 0.35f                /* its side's width */
typedef struct {                       /* a voice: A the line's own, B its answer */
    float t, gate;                     /* seconds since the note (< 0: silent), its length */
    float amp;                         /* the level, following the envelope (a new note over an old: no step) */
    float cph, mph, inc, inc_to;       /* carrier and modulator phase (turns), the step, gliding to */
    float idx, idx_k, idx_floor;       /* the modulation now, its fall a sample, its floor */
    float idx_s;                       /* the modulation heard: following idx (a new note's height, no step) */
    float wah_ph;
    float ratio, wah, drive, gain;     /* the note's type, taken at its start (drive 0: none) */
    float bend;                        /* BEND: octaves over the note now, falling to none */
    uint8_t crush, hc;                 /* CRUSH: on; its samples counted */
    float hx;                          /* (the sample held) */
    float pk, pk_k;                    /* PLUCK: the level's fall now (1: none), its step a sample */
    float rise, rise_k;                /* YOI: the modulation's swell now, 0..1, its step a sample (0: none) */
    float c2, slp;                     /* TWIN: the second carrier's phase; the side's (the two's difference) low-pass, */
    hp2_t shp[2];                      /* its low cut */
    uint8_t twin;
    float lp;
    float pan, pan_to;                 /* left and right now, gliding to the note's (over a sounding note: no step) */
    hp2_t hp[2];                       /* over 150 Hz, 24 dB an octave: under it the kick's and the bass's */
    float dc, dm, dfb, dlp, dhp_a;     /* DRIVE's layer (A): its carrier's and modulator's phases, the carrier fed
                                        * back, its low-pass, its low cut's coefficient (the note's) */
    hp2_t dhp[2];
    uint8_t b;                         /* B (LINE 2 SOUND's Mod and Drive; A: LINE's Drive) */
    uint8_t dry;                       /* this note without DRIVE's layer (B, struck lighter on two cores) */
} ln_voice_t;
typedef struct {                       /* how a voice's note is played: of the world's, the knobs' */
    float bite, ms_k, gate_k;          /* the modulation's height; its fall's time; the gate, of a step's */
    float hold, bright;                /* steps more (a riff's held note); the modulation's breath (1: none) */
    float step_s, dark;                /* a step's seconds, the macro's Dark: as it strikes (B's strike: taken on the
                                        * second core, these from the first) */
} ln_feel_t;
typedef struct {                       /* a voice's DRIVE and B's MOD, a block's (A's: cf.l_*; B's: cf.lb_*) */
    float wet, k, g;                   /* DRIVE: its layer's share, its shaper's gain, the level kept */
    float dep, inc, am;                /* MOD: its swing's depth (0: none), its step, the level's (B only) */
} ln_par_t;
static int lb_two(void);               /* the second core running (psy.c): the lighter render keeps B, without its
                                        * DRIVE's layer */
#define GRIT_BIAS 0.4f                 /* DRIVE's layer's tanh's lean, */
#define GRIT_BIAS0 0.379949f           /* tanh(GRIT_BIAS): its rest taken off */
#define GRIT_N 512u                    /* the layer's tanh as a table (no exp2, no divide a sample): -4.5 .. 4.5, its */
#define GRIT_X 4.5f                    /* inputs' range (x4 and the lean: -3.6 .. 4.4), linear between (3e-5 off) */
static float grit_t[GRIT_N + 1u];
static void grit_init(void)
{
    uint32_t i;
    for (i = 0; i <= GRIT_N; i++)
        grit_t[i] = fm_tanhf(-GRIT_X + 2.0f * GRIT_X * (float)i / (float)GRIT_N) - GRIT_BIAS0;
}
static float grit(float x)             /* tanh(x) - GRIT_BIAS0 */
{
    float u = (x + GRIT_X) * ((float)GRIT_N / (2.0f * GRIT_X)), f;
    uint32_t i;
    if (u <= 0.0f)
        return grit_t[0];
    if (u >= (float)GRIT_N)
        return grit_t[GRIT_N];
    i = (uint32_t)u;
    f = u - (float)i;
    return grit_t[i] + f * (grit_t[i + 1u] - grit_t[i]);
}
#define LN_DOWN 0.5f                   /* DRIVE's layer: an octave under the note, */
#define LN_DCUT 0.55f                  /* cut under a little over half the note (its own fundamental mostly gone: the
                                        * note's pitch stays; what is left, the body) */
#define LN_DLEVEL 2.2f
static struct {
    int8_t note[LN_STEPS];             /* semitones over the register, as drawn (ln_note: as heard) */
    uint16_t r_on[LN_STEPS];           /* 0..999: on while under Density's share (ln_on) */
    uint8_t r_slide[LN_STEPS];         /* 0..99: a slide while under Slide's share (ln_slide) */
    uint8_t acc[LN_STEPS];
    uint8_t playing;                   /* this phrase it plays */
    uint32_t drawn;                    /* phrases drawn whole (the host's checks) */
    /* B, the answer: its own draws, from its own dice (the music's stay as they were) */
    uint16_t b_on[LN_STEPS];           /* 0..999: on while under its share (lb_on) */
    uint8_t b_var[LN_STEPS];           /* 0..99: its note, A's or another (lb_note) */
    uint32_t b_rng;
    uint8_t b_type;                    /* its type (LINE 2's ALGORITHM): 0 SAME (A's), then the line's types */
    uint8_t auto_mode, auto_last;      /* AUTO: this phrase's way, the one before */
    uint32_t rb;                       /* the bar since the last drop (ANSWER 2, 4: whose turn) */
    uint32_t b_hits;                   /* its notes so far (the host's checks) */
    /* the riff: its cell, from its own dice (the music's stay as they were) */
    uint8_t rf_len, rf_off;            /* the cell's steps (3..8); where this phrase's step 0 falls in it (end to end) */
    uint8_t rf_folk;                   /* ROCKET TIGER: this riff is a song's cell (FOLK[rf_folk - 1]), 0 none */
    uint8_t rf_rp[8], rf_rj[8];        /* 0..99: the pedal while under Range's share; which jump (rf_note) */
    uint8_t rf_rd[8], rf_ra[8], rf_rr[8];   /* 0..99: down, an accent, a double (Range's shares) */
    uint8_t rf_lead;                   /* the step that jumps however low Range is (the cell no pedal alone) */
    uint16_t rf_on[8];                 /* 0..999: on while under Density's share */
    uint8_t rf_slide[8];               /* 0..99 */
    int8_t rf_shape[4];                /* each half bar's step of the melody: degrees the jumps move */
    uint32_t rf_rng;
    uint8_t rf_rh[LN_STEPS], rf_hl[LN_STEPS];   /* each step of the phrase: 0..99, held while under Hold's share;
                                                 * how long (2, now and then 3) */
    uint8_t style, auto_style;         /* STYLE (AUTO, SPARSE, RIFF); AUTO's this phrase */
    float b_g;                         /* its level, gliding (LINE 2's) */
    float b_mod_ph;                    /* LINE 2 SOUND's MOD: its swing's phase (turns) */
    ln_voice_t v[2];                   /* A, B */
} ln;
#define LNA (ln.v[0])
#define LNB (ln.v[1])

static const int8_t PHRYGIAN[7] = {0, 1, 3, 5, 7, 8, 10};

static int ln_scale_note(int deg)      /* a degree (any whole number) of the world's scale (ROCKET TIGER: the Ukrainian
                                        * ones; else Phrygian), in semitones */
{
    const int8_t *sc = W[world].scale ? W[world].scale : PHRYGIAN;
#if ROCKET_PUMA
    if (puma_song_for(world))          /* (PUMA: the song's scale) */
        sc = puma_scale(puma_song_for(world));
#endif
    int o = deg >= 0 ? deg / 7 : -((6 - deg) / 7);
    return o * 12 + sc[deg - o * 7];
}

static int ln_range(const world_t *w)  /* how far the notes go up (Range: none .. twice the world's) */
{
    return (int)w->line_range * par[P_LINE_RANGE] / 50;
}

/* Density, Range and Slide (and Energy and Dark's share) act at once: a step keeps its draws, and whether it sounds,
 * how high, whether it slides is read against them as it plays */
static int ln_top(const world_t *w)    /* the highest note now: Range, Dark over it */
{
    return ln_range(w) + (m.dark > 0.0f ? (int)(6.0f * m.dark) : 0);
}

enum { LS_AUTO, LS_SPARSE, LS_RIFF, LS_N };
static const char *const LS_NAME[LS_N] = {"AUTO", "SPARSE", "RIFF"};
static int ln_style_now(void) { return ln.style == LS_AUTO ? ln.auto_style : ln.style; }   /* (AUTO: this phrase's) */
static int ln_riff(void) { return ln_style_now() == LS_RIFF; }
static float ln_par(int p, int ap)     /* the line's or the riff's Density or Mutate; on AUTO moved by AUTO's (50: none) */
{
    int v = par[p];
    if (ln.style == LS_AUTO) {
        v += par[ap] - 50;
        v = v < 0 ? 0 : v > 100 ? 100 : v;
    }
    return (float)v;
}
static uint32_t rf_k(uint32_t i) { return (i + ln.rf_off) % ln.rf_len; }   /* step i's in the cell */
static float rf_jump(void) { return (float)par[P_RF_JUMP] / 100.0f; }   /* Jump: how it jumps */
static int rf_ped(uint32_t k)          /* the cell's step k is the pedal (Range 0: 65 of 100, 50: 45, 100: 25) */
{
    return k == 0u || (k != ln.rf_lead && (float)ln.rf_rp[k] < 65.0f - 40.0f * rf_jump());
}
static int rf_acc(uint32_t k) { return k == 0u || (float)ln.rf_ra[k] < 10.0f + 30.0f * rf_jump(); }
static int rf_double(uint32_t k)       /* a 32nd's double: Jump over 50, in the cell's last third (a sixteenth's) */
{
    float j = rf_jump();
    uint32_t last = ln.rf_len / 3u ? ln.rf_len / 3u : 1u;
    return j > 0.5f && k >= ln.rf_len - last && (float)ln.rf_rr[k] < (j - 0.5f) * 60.0f;
}
static int rf_cell_on(uint32_t k)      /* the cell's step k on (Density: at 50 near all, a rest or so a cell; 100 all) */
{
    return (float)ln.rf_on[k] < 1000.0f * fm_minf(0.92f * ln_par(P_RF_DENSITY, P_LA_DENSITY) / 50.0f, 1.0f);
}
static int rf_holds(uint32_t i)        /* the phrase's step i held. Hold's share of the jumps: up to 50 slowly (50: 17
                                        * of 100), then faster, to 70 at 100; a pedal's half of it up to 50, then
                                        * closing on it, seven tenths at 100 (49 of 100) */
{
    float h = (float)par[P_RF_HOLD] / 100.0f, up = h > 0.5f ? 2.0f * (h - 0.5f) : 0.0f,
          j = h <= 0.5f ? 35.0f * h : 17.5f + 52.5f * up;
    return (float)ln.rf_rh[i] < j * (rf_ped(rf_k(i)) ? 0.5f + 0.2f * up : 1.0f);
}
static int rf_lay(uint32_t i, uint32_t *start, uint32_t *len)   /* the riff's step i: a note begins (1), or not (a rest,
                                                                 * or a held note's: start, len); from the phrase's
                                                                 * first step, a held note over the steps after it */
{
    uint32_t q = 0;
    *start = i;
    *len = 0;
    while (q <= i) {
        uint32_t k = rf_k(q), l;
        if (!rf_cell_on(k)) {
            q++;
            continue;
        }
        l = rf_holds(q) ? (ln.rf_hl[q] < 30u ? 3u : 2u) : 1u;
        if (l > LN_STEPS - q)
            l = LN_STEPS - q;
        if (i < q + l) {
            *start = q;
            *len = l;
            return q == i;
        }
        q += l;
    }
    return 0;
}

static int ln_on(const world_t *w, uint32_t i)   /* step i sounds (more Density: the steps nearest it come in) */
{
    static const float WEIGHT[4] = {0.25f, 0.85f, 1.0f, 0.8f};   /* in the beat: on the kick, then the offbeats */
    float dens;
    if (ln_riff()) {                   /* a note begins: the cell's on, not under a held note */
        uint32_t st, len;
        return rf_lay(i, &st, &len);
    }
    dens = w->line_dens * ln_par(P_LINE_DENSITY, P_LA_DENSITY) / 50.0f * (1.0f + 0.4f * m.energy);
    return (float)ln.r_on[i] < 1000.0f * dens * WEIGHT[i % 4u];
}

static int rf_top(const world_t *w) { return (int)w->line_range + (m.dark > 0.0f ? (int)(6.0f * m.dark) : 0); }
static int rf_fold(const world_t *w, int n)   /* under a riff's top (the world's: Range is how it jumps) */
{
    int top = rf_top(w);
    while (n > top && n - 12 >= -2)
        n -= 12;
    return n > top ? top : n;
}
#if ROCKET_PUMA
static const puma_song_t *puma_song(void) { return puma_song_for(world); }   /* this world's song, if one */
static uint32_t puma_len(const puma_song_t *ps)
{
    uint32_t l = (uint32_t)ps->len_lo | (uint32_t)ps->len_hi << 8;
    return l > PUMA_STEPS ? PUMA_STEPS : l;
}
static uint8_t puma_lead;              /* this phrase the song is the line */
static int puma_cut_ok(void)           /* the bar about to begin: may the song's melody be broken off there? Its end, or a
                                        * bar the composer marked (||); always, if the line is not singing it */
{
    const puma_song_t *ps = puma_song();
    uint32_t l, bars, mb;
    if (!ps || !puma_lead || !ln.playing)
        return 1;
    l = puma_len(ps);
    bars = (l + 15u) / 16u;
    if (bars <= 1u)
        return 1;
    mb = (ln.rb + 1u) % bars;
    return mb == 0u || (ps->res[0] && mb == ps->res[0]) || (ps->res[1] && mb == ps->res[1]);
}
#endif
static int ln_jump_note(const world_t *w, uint32_t rj, uint32_t rd, int shape)   /* a jump off the pedal (Jump: how
                                                   * far; a jump's octave over the riff's top) */
{
    static const int8_t DEG[12] = {0, 1, 4, 3, 2, 6, 5, -1, 1, -2, 4, 0}, OCT[12] = {1, 0, 0, 0, 0, 0, 0, 0, 1, 0, 1, 2};
    float j = rf_jump(), sh = (float)shape * (0.4f + 1.2f * j);
    int c, n, top = rf_top(w);
    c = (int)rj * (4 + (int)(j * 8.0f + 0.5f)) / 100;   /* (the near ones first: Range lets the wider in) */
    n = ln_scale_note(DEG[c] + (int)(sh + (sh >= 0.0f ? 0.5f : -0.5f)));
    while (n > top && n - 12 >= -2)
        n -= 12;
    n = (n > top ? top : n) + 12 * OCT[c];
    if (OCT[c] == 0 && n > 0 && n - 12 >= -5 && (float)rd < (j - 0.5f) * 120.0f)   /* (some down, over 50) */
        n -= 12;
    return n;
}
static int rf_note(const world_t *w, uint32_t i)   /* the riff's step i: the pedal, or a jump off it */
{
    uint32_t k = rf_k(i);
#if ROCKET_PUMA
    if (ln.rf_folk == 255u) {          /* (PUMA: the song's first bar; a rest or a tie: its note before) */
        const puma_song_t *ps = puma_song();
        int j = (int)(k % ln.rf_len), n = PUMA_REST;
        while (ps && j >= 0 && ((n = ps->n[j]) == PUMA_REST || n == PUMA_TIE))
            j--;
        return (n == PUMA_REST || n == PUMA_TIE ? 0 : n) + ((i >= LN_STEPS / 2u && ln.rf_shape[3] > 1) ? 12 : 0);
    }
#endif
    if (ln.rf_folk)                    /* (an octave up in the second half of the phrase, now and then) */
        return FOLK[ln.rf_folk - 1u].n[k % FOLK[ln.rf_folk - 1u].len] + ((i >= LN_STEPS / 2u && ln.rf_shape[3] > 1) ? 12 : 0);
    return rf_ped(k) ? 0 : ln_jump_note(w, ln.rf_rj[k], ln.rf_rd[k], ln.rf_shape[i / 8u]);
}
static int ln_note(const world_t *w, uint32_t i)   /* step i's note under the top now: over it an octave down (or
                                                    * more) where that stays in, else the top */
{
    int n = ln.note[i], top = ln_top(w);
    if (ln_riff())
        return rf_note(w, i);
    while (n > top && n - 12 >= -2)
        n -= 12;
    return n > top ? top : n;
}
static int ln_acc(uint32_t i) { return ln_riff() ? rf_acc(rf_k(i)) : ln.acc[i]; }

static int ln_slide(const world_t *w, uint32_t i)
{
    if (ln_riff()) {                   /* (out of a held note only, as many as the world's line) */
        uint32_t st, len;
        return rf_lay(i, &st, &len) && len >= 2u && (int)ln.rf_slide[rf_k(i)] < (int)w->line_slide;
    }
    return (int)ln.r_slide[i] < (int)w->line_slide * par[P_LINE_SLIDE] / 50;
}

static void lb_draw_step(uint32_t i);
static void ln_draw_step(const world_t *w, uint32_t i)   /* step i anew (its note as high as Range and Dark could
                                                          * let it: ln_note brings it under them as they are) */
{
    int prev = ln.note[(i + LN_STEPS - 1u) % LN_STEPS], range = 2 * (int)w->line_range + 6;
    int chrom = clampi((int)w->line_chrom + (int)(40.0f * m.dark), 0, 100), n;
    ln.r_on[i] = (uint16_t)(rnd() % 1000u);
    if ((int)(rnd() % 100u) < chrom)   /* a semitone's creep from the step before */
        n = prev + ((rnd() & 1u) ? 1 : -1);
    else {                             /* a step or two along the scale, or back to the root */
        int r = (int)(rnd() % 10u);
        n = r < 2 ? 0 : ln_scale_note((int)(rnd() % 5u) - 2 + (r < 6 ? 0 : (int)(rnd() % 3u)));
        if (rnd() % 3u == 0u)
            n = prev + (n - prev) / 2;
    }
    ln.note[i] = (int8_t)clampi(n, -2, range);
    ln.acc[i] = rnd() % 100u < 25u;
    ln.r_slide[i] = (uint8_t)(rnd() % 100u);
    lb_draw_step(i);
}

static uint32_t rf_rnd(void)
{
    ln.rf_rng ^= ln.rf_rng << 13;
    ln.rf_rng ^= ln.rf_rng >> 17;
    ln.rf_rng ^= ln.rf_rng << 5;
    return ln.rf_rng;
}
static void rf_pitch(uint32_t k)       /* the cell's step k's pitch draws (Range reads them as it plays) */
{
    ln.rf_rp[k] = (uint8_t)(rf_rnd() % 100u);
    ln.rf_rj[k] = (uint8_t)(rf_rnd() % 100u);
    ln.rf_rd[k] = (uint8_t)(rf_rnd() % 100u);
}
static void rf_find_lead(void)         /* the step most like a jump: it jumps however low Range is */
{
    uint32_t k;
    ln.rf_lead = 1;
    for (k = 2; k < ln.rf_len; k++)
        if (ln.rf_rp[k] > ln.rf_rp[ln.rf_lead])
            ln.rf_lead = (uint8_t)k;
}
static int8_t rf_shape_of(uint32_t r)   /* a step of the melody, from a die */
{
    static const int8_t SH[7] = {-2, -1, 0, 1, 1, 2, 3};
    return SH[r % 7u];
}
static int8_t rf_shape_step(void) { return rf_shape_of(rf_rnd()); }
static void rf_draw(void)              /* the riff anew: its cell, its rhythm, its melody */
{
    static const uint8_t LEN[6] = {3, 4, 5, 6, 7, 8}, CHANCE[6] = {15, 20, 15, 15, 10, 25};
    uint32_t k, r = rf_rnd() % 100u;
    ln.rf_len = 8;
    ln.rf_off = 0;
    for (k = 0; k < 6u; k++) {
        if (r < CHANCE[k]) {
            ln.rf_len = LEN[k];
            break;
        }
        r -= CHANCE[k];
    }
    for (k = 0; k < 8u; k++) {
        rf_pitch(k);
        ln.rf_on[k] = k == 0u ? 0 : (uint16_t)(rf_rnd() % 850u);
        ln.rf_ra[k] = (uint8_t)(rf_rnd() % 100u);
        ln.rf_rr[k] = (uint8_t)(rf_rnd() % 100u);
        ln.rf_slide[k] = (uint8_t)(rf_rnd() % 100u);
    }
    if (ln.rf_len >= 4u && rf_rnd() % 100u < (ln.rf_len >= 6u ? 60u : 30u))   /* a rest in the cell, now and then (one
                                                                              * at most: near all on) */
        ln.rf_on[1u + rf_rnd() % (ln.rf_len - 1u)] = (uint16_t)(930u + rf_rnd() % 70u);
    rf_find_lead();
    ln.rf_shape[0] = 0;
    for (k = 1; k < 4u; k++)
        ln.rf_shape[k] = rf_shape_step();
    ln.rf_folk = 0;
    for (k = 0; k < LN_STEPS; k++) {
        ln.rf_rh[k] = (uint8_t)(rf_rnd() % 100u);
        ln.rf_hl[k] = (uint8_t)(rf_rnd() % 100u);
    }
}
static void rf_mutate(void)            /* every 4 bars: the melody moves a step, or a jump's note (Mutate: how many;
                                        * any Mutate, one at least; its rhythm stays) */
{
    float mu = ln_par(P_RF_MUTATE, P_LA_MUTATE);
    int n = (int)(mu / 100.0f * 3.0f * (0.5f + m.drift) + (float)(rf_rnd() % 100u) / 100.0f), k;
    if (mu > 0.0f && n < 1)
        n = 1;
    for (k = 0; k < n; k++)
        if (rf_rnd() % 100u < 60u) {
            uint32_t h = rf_rnd() % 4u;
            int8_t was = ln.rf_shape[h];
            while (ln.rf_shape[h] == was)
                ln.rf_shape[h] = rf_shape_step();
        } else {
            rf_pitch(1u + rf_rnd() % (ln.rf_len - 1u));
            rf_find_lead();
        }
}
static void rf_folk_roll(void)         /* ROCKET TIGER: each phrase, in a folk world, maybe one of its songs' cells (its
                                        * notes always on); out of it, a riff of its own again */
{
    static uint32_t fr = 0x5EDC1Bu;      /* (its own dice: the riff's and the music's stay as they were) */
    uint32_t k, on, song = 0, n = 0;
#if ROCKET_PUMA
    const puma_song_t *ps = puma_song();
    puma_lead = 0;
    if (ps) {                          /* PUMA: the world's song decides: its first bar as the riff, or the song as the
                                        * line (BOTH: by turns, 8 bars each) */
        static uint8_t turn;
        int riff = ps->mode == PUMA_RIFF || (ps->mode == PUMA_BOTH && (turn++ & 1u));
        puma_lead = (uint8_t)!riff;
        if (!riff) {
            if (ln.rf_folk) { ln.rf_folk = 0; rf_draw(); }
            return;
        }
        if (ln.rf_folk != 255u) {
            uint32_t l = puma_len(ps);
            ln.rf_folk = 255u;
            ln.rf_len = (uint8_t)(l < 8u ? (l ? l : 1u) : 8u);
            ln.rf_off = 0;
            for (k = 0; k < 8u; k++)
                ln.rf_on[k] = 0;
        }
        return;
    }
#endif
    fr ^= fr << 13, fr ^= fr >> 17, fr ^= fr << 5;
    on = W[world].folk && fr % 100u < W[world].folk;
    if (on) {                          /* which of the world's songs: one of them at random (the one playing stays a
                                        * phrase more, now and then) */
        for (k = 0; k < FOLK_N; k++)
            n += (W[world].songs >> k) & 1u;
        fr ^= fr << 13, fr ^= fr >> 17, fr ^= fr << 5;
        if (ln.rf_folk && (W[world].songs >> (ln.rf_folk - 1u) & 1u) && fr % 3u == 0u)
            return;
        for (k = 0, n = n ? fr % n : 0u; k < FOLK_N; k++)
            if ((W[world].songs >> k) & 1u) {
                if (n == 0u) { song = k + 1u; break; }
                n--;
            }
    }
    if (song == ln.rf_folk)
        return;
    if (!song) {
        ln.rf_folk = 0;
        rf_draw();
        return;
    }
    ln.rf_folk = (uint8_t)song;
    ln.rf_len = FOLK[song - 1u].len;
    ln.rf_off = 0;
    for (k = 0; k < 8u; k++)
        ln.rf_on[k] = 0;
}
static void ln_style_choose(uint32_t rb)   /* AUTO: this phrase the line or the riff. A drop: the riff by RIFF (50:
                                            * 65 of 100, 77 up all); after, SWAP's share of the phrases turn to the
                                            * other, leaning by RIFF (50: always; up, the riff kept more, the line
                                            * left more; 100, 0: one only) */
{
    uint32_t r = rf_rnd() % 100u;
    float riff = (float)par[P_LA_RIFF];
    if (rb == 0u)
        ln.auto_style = (float)r < riff * 1.3f ? LS_RIFF : LS_SPARSE;
    else if ((int)r < par[P_LA_SWAP]) {
        float go = (ln.auto_style == LS_RIFF ? 100.0f - riff : riff) / 50.0f;   /* (to the other: 0..1, capped) */
        if (go >= 1.0f || (float)(rf_rnd() % 100u) < 100.0f * go)   /* (always: no draw) */
            ln.auto_style = ln.auto_style == LS_RIFF ? LS_SPARSE : LS_RIFF;
    }
}

static void ln_draw(const world_t *w)
{
    uint32_t i;
    ln.drawn++;
    for (i = 0; i < LN_STEPS; i++)
        ln_draw_step(w, i);
    rf_draw();
}

/* B, the answer (LINE 2's MODE): how it and A share the phrase. Its way, at each step i of the 32 (phrase-aligned):
 *   FILL     B where A rests (a hocket): A's last note, its octave, or A's next
 *   ANSWER½  half a bar each: A calls in the first half (and rests in the second), B answers it in the second, A's
 *            rhythm and notes half a bar on, a few notes changed; ANSWER1 the same a bar each
 *   ANSWER2  longer: A plays the phrase's two bars, then rests two while B answers them on the same steps (A's from
 *            two bars before), a few notes changed; ANSWER4 four bars each (A the phrase twice, B twice), in time with
 *            the 8 bars from the last drop
 *   CANON    B after A by a dotted eighth, all of it (both sound)
 *   AUTO     one of them each phrase (8 bars), seldom the same twice
 * A reads B's way as it plays, and B reads A's steps as they play (Density, Range, Mutate act on both at once). */
enum { LB_OFF, LB_AUTO, LB_FILL, LB_ANS_H, LB_ANS_B, LB_ANS_2, LB_ANS_4, LB_CANON, LB_NMODE };
#define LB_CANON_STEPS 3u
#define LN_PAN_A (-0.3f)               /* with B: A left, B right */
#define LN_PAN_B 0.3f
static uint32_t lb_rnd(void)
{
    ln.b_rng ^= ln.b_rng << 13;
    ln.b_rng ^= ln.b_rng >> 17;
    ln.b_rng ^= ln.b_rng << 5;
    return ln.b_rng;
}
static int lb_mode(void)               /* B's way now (AUTO: this phrase's) */
{
    int k = par[P_LB_MODE];
    return k == LB_AUTO ? ln.auto_mode : k > LB_OFF && k < LB_NMODE ? k : LB_OFF;
}
static int lb_window(int mode, uint32_t i)   /* step i is B's turn (ANSWER: A rests there; 2, 4: in this bar) */
{
    return (mode == LB_ANS_H && (i & 8u)) || (mode == LB_ANS_B && (i & 16u)) || (mode == LB_ANS_2 && (ln.rb & 2u))
           || (mode == LB_ANS_4 && (ln.rb & 4u));
}
static int ln_a_on(const world_t *w, uint32_t i)   /* step i of A sounds, as B's way lets it */
{
    return ln_on(w, i) && !lb_window(lb_mode(), i);
}
static uint32_t lb_from(int mode, uint32_t i)   /* the step of A that B's step i follows */
{
    return mode == LB_ANS_H ? i - 8u : mode == LB_ANS_B ? i - 16u : mode == LB_CANON ? (i + LN_STEPS - LB_CANON_STEPS) % LN_STEPS : i;
}
static int lb_on(const world_t *w, uint32_t i)   /* step i of B sounds (Density on LINE 2: 50, all it follows) */
{
    static const float WEIGHT[4] = {0.5f, 1.0f, 0.9f, 1.0f};
    int mode = lb_mode();
    float d = (float)par[P_LB_DENSITY] / 50.0f, r = (float)ln.b_on[i];
    if (mode == LB_OFF)
        return 0;
    if (mode == LB_FILL)               /* where A rests, some of them */
        return !ln_a_on(w, i) && r < 1000.0f * 0.55f * d * WEIGHT[i % 4u];
    if (!lb_window(mode, i) && mode != LB_CANON)   /* (A's turn) */
        return 0;
    if (ln_on(w, lb_from(mode, i)))    /* A's note it follows: under 50 fewer of them; over, more between them */
        return r < 1000.0f * fm_minf(d, 1.0f);
    return r < 1000.0f * fm_maxf(d - 1.0f, 0.0f) * 0.35f * WEIGHT[i % 4u];
}
static int lb_near(const world_t *w, uint32_t i, int dir, int *n)   /* A's note nearest step i in its phrase (heard
                                                                     * or not: in a long ANSWER, B's turn, A rests
                                                                     * all of it), before it (dir -1) or after (1);
                                                                     * 0: none */
{
    uint32_t k;
    for (k = 1; k < LN_STEPS; k++) {
        uint32_t j = (i + LN_STEPS + (uint32_t)dir * k) % LN_STEPS;
        if (ln_on(w, j)) {
            *n = ln_note(w, j);
            return 1;
        }
    }
    return 0;
}
static int lb_note(const world_t *w, uint32_t i)   /* step i's note of B (LINE 2's Octave over it) */
{
    int mode = lb_mode(), v = ln.b_var[i], n = 0;
    uint32_t j = lb_from(mode, i);
    if (mode != LB_FILL && ln_on(w, j)) {   /* A's, now and then the one before it, or the root */
        n = ln_note(w, j);
        if (v >= 70 && v < 85)
            lb_near(w, j, -1, &n);
        else if (v >= 85)
            n = 0;
    } else {                           /* between A's: its last, an octave over it, or its next */
        lb_near(w, i, -1, &n);
        if (v >= 50 && v < 75)
            n += 12;
        else if (v >= 75)
            lb_near(w, i, 1, &n);
    }
    return n + 12 * par[P_LB_OCT];
}
static int lb_acc(const world_t *w, int mode, uint32_t i)   /* A's accent where it follows A, else its own */
{
    uint32_t j = lb_from(mode, i);
    return mode == LB_FILL || !ln_on(w, j) ? ln.b_var[i] % 4u == 0u : ln_acc(j);
}
static void lb_draw_step(uint32_t i)
{
    ln.b_on[i] = (uint16_t)(lb_rnd() % 1000u);
    ln.b_var[i] = (uint8_t)(lb_rnd() % 100u);
}
#define LB_AUTO_OFF 50u               /* AUTO: B resting a phrase, of 100 */
static const uint8_t LB_WAY[6] = {LB_FILL, LB_ANS_H, LB_ANS_B, LB_ANS_2, LB_ANS_4, LB_CANON},
                     LB_CHANCE[6] = {20, 10, 20, 20, 15, 15};   /* (when it plays) */
static int lb_draw_way(int lo, int hi, int not)   /* one of LB_WAY[lo..hi), by LB_CHANCE, not the one at not */
{
    int k, sum = 0, r;
    for (k = lo; k < hi; k++)
        sum += k == not ? 0 : LB_CHANCE[k];
    r = (int)(lb_rnd() % (uint32_t)sum);
    for (k = lo; k < hi; k++)
        if (k != not && (r -= LB_CHANCE[k]) < 0)
            break;
    return k < hi ? k : hi - 1;
}
static void lb_choose(void)            /* AUTO: this phrase's way (not the last again, mostly), or a rest */
{
    int lo = ln_riff() ? 1 : 0, hi = ln_riff() ? 5 : 6, k, m = LB_OFF;   /* over a riff: answers (A rests near none,
                                                                         * so no FILL; two riffs at once, too many) */
    if (lb_rnd() % 100u >= LB_AUTO_OFF) {
        k = lb_draw_way(lo, hi, -1);
        if (LB_WAY[k] == ln.auto_last && lb_rnd() % 100u < 70u)
            k = lb_draw_way(lo, hi, k);
        m = LB_WAY[k];
    }
    ln.auto_mode = ln.auto_last = (uint8_t)m;
}

/* a note of a voice: its pitch (Hz over the rate), its accent, a glide from the note sounding, its gate a slide's */
static void ln_feel(ln_feel_t *fe)     /* A's: LINE's Bite, Decay, Length (50: the world's, as it was) */
{
    float d = (float)par[P_LINE_DECAY];
    fe->bite = (float)par[P_LINE_BITE] / 50.0f;
    fe->ms_k = d >= 50.0f ? 1.0f + (d - 50.0f) / 12.5f : 0.25f + 0.75f * d / 50.0f;   /* x0.25 .. x5 */
    fe->gate_k = 0.4f + 1.2f * (float)par[P_LINE_LEN] / 100.0f;
    fe->hold = 0.0f;
    fe->bright = 1.0f;
    fe->step_s = s.tick_len * 6.0f / PS_SR;
    fe->dark = m.dark;
}
static void ln_strike(const world_t *w, ln_voice_t *v, int type, float f, int acc, int glide_ok, int slides, float pan,
                      const ln_feel_t *fe)
{
    float step_s = fe->step_s;
    int sounding = v->t >= 0.0f, glide = glide_ok && sounding;
    float bite = fe->bite, ms = w->line_ms * fe->ms_k;
    v->inc_to = f;
    v->dhp_a = fm_expf(-6.2831853f * fm_maxf(LN_DCUT * f * PS_SR, 150.0f) / PS_SR);
    if (!glide) {
        v->inc = f;
        if (!sounding)                 /* from silence: from the same place; over a sounding note: on from where it is */
            v->cph = v->mph = v->dc = v->dm = 0.0f, v->c2 = 0.25f;   /* (TWIN's second a quarter on: neither
                                        * all middle nor all side as it strikes) */
    }
    v->t = 0.0f;
    v->gate = step_s * (slides ? 1.05f : w->line_gate * fe->gate_k);
    v->idx = w->line_index * (acc ? 1.5f : 1.0f) * (1.0f + 0.4f * fe->dark) * bite;
    v->idx_floor = w->line_index * 0.15f * bite;
    v->idx_k = fm_expf(-1000.0f / (ms * PS_SR));
    v->ratio = w->line_ratio;
    v->wah = w->line_wah;
    v->drive = 0.0f;
    v->gain = 1.0f;
    v->bend = 0.0f;
    v->crush = 0;
    v->pk = v->pk_k = v->rise = 1.0f;
    v->rise_k = 0.0f;
    v->twin = 0;
    switch (type) {
    case 1:                            /* GLASS */
        v->ratio = w->line_ratio + 2.41f;
        v->idx *= 0.6f;
        v->idx_floor *= 0.3f;
        v->idx_k = fm_expf(-1000.0f / (fm_maxf(4.0f * ms, 150.0f) * PS_SR));
        v->wah = 0.0f;
        v->gain = LN_GAIN_GLASS;
        break;
    case 2:                            /* GROWL */
        v->ratio = 0.5f;
        v->idx *= 1.5f;
        v->idx_floor *= 2.5f;
        v->wah = fm_maxf(w->line_wah, 0.6f);
        v->drive = 2.5f;
        v->gain = LN_GAIN_GROWL;
        break;
    case 3:                            /* REED */
        v->ratio = (float)(int)(w->line_ratio + 0.5f);
        v->idx *= 0.75f;
        v->idx_floor = v->idx * 0.7f;
        v->wah = 0.0f;
        v->gain = LN_GAIN_REED;
        break;
    case 4:                            /* BEND */
        v->bend = 0.55f;
        v->idx *= 1.1f;
        v->gain = LN_GAIN_BEND;
        break;
    case 5:                            /* CRUSH */
        v->crush = 1;
        v->idx *= 1.2f;
        v->wah = 0.0f;
        v->gain = LN_GAIN_CRUSH;
        break;
    case 6:                            /* PLUCK */
        v->idx *= 1.3f;
        v->idx_floor *= 0.5f;
        v->idx_k = fm_expf(-1000.0f / (0.5f * ms * PS_SR));
        v->pk_k = fm_expf(-1000.0f / (fm_clampf(1.2f * ms, 40.0f, 400.0f) * PS_SR));
        v->wah = 0.0f;
        v->gate *= 1.5f;
        v->gain = LN_GAIN_PLUCK;
        break;
    case 7:                            /* YOI */
        v->idx *= 1.4f;
        v->idx_k = fm_expf(-1000.0f / (fm_maxf(3.0f * ms, 150.0f) * PS_SR));
        v->rise = 0.0f;
        v->rise_k = 1.0f - fm_expf(-1.0f / (fm_maxf(0.35f * v->gate, 0.015f) * PS_SR));
        v->wah = 0.0f;
        v->gain = LN_GAIN_YOI;
        break;
    case 8:                            /* TWIN: a saw's lead, held (not the world's squelch), a little longer */
        v->twin = 1;
        v->ratio = 1.0f;
        v->idx = 2.0f * (acc ? 1.2f : 1.0f) * (1.0f + 0.4f * fe->dark) * bite;
        v->idx_floor = 0.85f * v->idx;
        v->idx_k = fm_expf(-1000.0f / (fm_maxf(8.0f * ms, 400.0f) * PS_SR));
        v->wah = 0.0f;
        v->gate *= 1.3f;
        v->gain = LN_GAIN_TWIN;
        break;
    }
    v->gate += step_s * fe->hold;      /* (a riff's held note; else none) */
    v->idx *= fe->bright;              /* (the riff's breath; else 1) */
    v->idx_floor *= fe->bright;
    v->pan_to = pan;
    if (!sounding)
        v->pan = v->pan_to;
}

static int rf_held_not(uint32_t i)     /* the riff's note at step i a sixteenth (a double's: not a held note) */
{
    uint32_t st, len;
    return rf_lay(i, &st, &len) && len == 1u;
}

static float ln_breath(uint32_t rb, uint32_t pos16)   /* a riff's breath: the modulation opening over 8 bars, closing
                                                       * over 8 */
{
    float ph = (float)((rb % 16u) * 16u + pos16 % 16u) / 256.0f, open = ph < 0.5f ? 2.0f * ph : 2.0f - 2.0f * ph;
    return 0.55f + 0.9f * open;
}
static void ln_a_strike(const world_t *w, uint32_t i, int mode, uint32_t rb, uint32_t pos16, int again)
{                                      /* A's note at step i (again: a riff's 32nd double, no glide) */
    float f = note_hz(m.root + s.lift + w->line_oct + ln_note(w, i)) / PS_SR;
    uint32_t prev = (i + LN_STEPS - 1u) % LN_STEPS;
    ln_feel_t fe;
    ln_feel(&fe);
    if (ln_riff()) {                   /* its breath; a jump's brighter than the pedal, more as Jump rises; a held
                                        * note's length; the glide out of the held note before */
        uint32_t st, len;
        fe.bright = ln_breath(rb, pos16) * (!rf_ped(rf_k(i)) ? 1.0f + 0.25f * rf_jump() : 1.0f);
        if (rf_lay(i, &st, &len) && len >= 2u && !again)
            fe.hold = (float)(len - 1u);
        rf_lay(prev, &prev, &len);
    }
    ln_strike(w, &LNA, s.type[PART_LINE], f, ln_acc(i), !again && ln_slide(w, prev),
              !again && ln_slide(w, i), mode == LB_OFF ? ((i % 2u) ? 0.15f : -0.15f) : LN_PAN_A, &fe);
    ps_ui.hits[HIT_LINE]++;
}

static void lb_strike(const world_t *w, int note, int acc, int glide_ok, int slides, float bright);
/* a tick: rb the bar since the last drop, the step in the phrase */
static void ln_step(const world_t *w, uint32_t t, uint32_t bar, uint32_t rb, uint32_t pos16)
{
    uint32_t i = pos16 % LN_STEPS;
    int mode;
    ln.rb = rb;
    if (t == 0u && cf.lb_sync)         /* (B's swing on the beat's divisions: from shut, each beat) */
        ln.b_mod_ph = 0.0f;
    if (t % 6u) {                      /* half a step on: a riff's double (a 32nd) */
        if (t % 6u == 3u && ln.playing && !build_breath(s.tick / TPB % 4u) && ln_a_on(w, i)
            && ln_riff() && rf_double(rf_k(i)) && rf_held_not(i))
            ln_a_strike(w, i, lb_mode(), rb, pos16, 1);
        return;
    }
    if (pos16 % 16u == 0u && t == 0u) {
        if ((rb == 0u && pos16 == 0u) || line_new) {
            ln_draw(w);                /* the start, a drop, LFO held: anew */
            line_new = 0;
        } else {
            if (i == 0u)               /* (the riff's cell end to end: on from where the last phrase left it) */
                ln.rf_off = (uint8_t)((ln.rf_off + LN_STEPS) % ln.rf_len);
            if (rb % 4u == 0u) {       /* every 4 bars: Mutate rewrites a few */
                int k, n = (int)(ln_par(P_LINE_MUTATE, P_LA_MUTATE) / 100.0f * 6.0f * (0.5f + m.drift)
                                 + (float)(rnd() % 100u) / 100.0f);
                for (k = 0; k < n; k++)
                    ln_draw_step(w, rnd() % LN_STEPS);
                rf_mutate();
            }
        }
        if (rb % 8u == 0u) {           /* a phrase: plays or rests, by the world's presence (more likely after a rest;
                                        * where it is half or more, surely as the intro ends) */
            float p = w->line + (ln.playing ? 0.0f : 0.3f * w->line);
            rf_folk_roll();
            ln_style_choose(rb);
            if (ln.rf_folk && (ln.style == LS_AUTO || ln.rf_folk == 255u))   /* ROCKET TIGER: a song's phrase is the riff's */
                ln.auto_style = LS_RIFF;
            if (ln_riff())             /* (a riff: the main line, seldom resting) */
                p = fm_maxf(p, 0.75f);
            ln.playing = bar >= 16u && ((bar < 24u && w->line >= 0.5f) || (float)(rnd() % 100u) < 100.0f * p);
            if (par[P_LB_MODE] == LB_AUTO)   /* (B's dice: the music's stay as they were) */
                lb_choose();
        }
    }
#if ROCKET_PUMA
    if (puma_lead) {                   /* PUMA: the song as the line, from the last drop, on its sixteenths */
        const puma_song_t *ps = puma_song();
        if (ps && bar >= 8u && !build_breath(s.tick / TPB % 4u)) {
            uint32_t l = puma_len(ps), k = l ? (rb * 16u + pos16 % 16u) % l : 0u, h = 0;
            int n = l ? ps->n[k] : PUMA_REST;
            if (n != PUMA_REST && n != PUMA_TIE) {
                ln_feel_t fe;
                while (h + 1u < l && ps->n[(k + h + 1u) % l] == PUMA_TIE)
                    h++;
                ln_feel(&fe);
                fe.hold = (float)h;
                while (n > 24)
                    n -= 12;
#if ROCKET_R10
                {   /* FM1010010's SPLIT: the song on LINE alone; by turns, two bars each (LINE 2 answering); its high
                     * notes on LINE 2; or LINE 2 doubling it an octave down */
                    int sp = par[P_R10_SPLIT], b = sp == 1 ? (int)(rb / 2u % 2u) : sp == 2 ? n >= 7 : 0;
                    if (b)
                        lb_strike(w, n, k % 4u == 0u, 0, 0, 1.0f);
                    else
                        ln_strike(w, &LNA, s.type[PART_LINE], note_hz(m.root + s.lift + w->line_oct + n) / PS_SR,
                                  k % 4u == 0u, 0, 0, LN_PAN_A, &fe);
                    if (sp == 3)
                        lb_strike(w, n - 12, 0, 0, 0, 0.6f);
                }
#else
                ln_strike(w, &LNA, s.type[PART_LINE], note_hz(m.root + s.lift + w->line_oct + n) / PS_SR,
                          k % 4u == 0u, 0, 0, LN_PAN_A, &fe);
#endif
                ps_ui.hits[HIT_LINE]++;
            }
        }
        return;
    }
#endif
    if (!ln.playing || build_breath(s.tick / TPB % 4u))
        return;
    mode = lb_mode();
    if (ln_a_on(w, i))
        ln_a_strike(w, i, mode, rb, pos16, 0);
    if (mode != LB_OFF && !(shed && !lb_two()) && lb_on(w, i)) {   /* B (lighter, on one core: none) */
        uint32_t j = lb_from(mode, i);
        int follows = mode != LB_FILL && ln_on(w, j);
        lb_strike(w, lb_note(w, i), lb_acc(w, mode, i), follows && ln_slide(w, (j + LN_STEPS - 1u) % LN_STEPS),
                  follows && ln_slide(w, j), ln_riff() ? ln_breath(rb, pos16) : 1.0f);
        ln.b_hits++;
    }
}

static float ln_voice(ln_voice_t *v, const ln_par_t *p, float dt, float *l, float *r)   /* a voice's sample into l,
                                                                                      * r; returns it (the send) */
{
    float env, x, mo, idx, sw = 0.0f, sd = 0.0f;
    const float wet = v->dry ? 0.0f : p->wet;
    if (v->t < 0.0f)
        return 0.0f;
    if (v->t < v->gate)
        env = 1.0f;
    else {
        env = 1.0f - (v->t - v->gate) * (1.0f / 0.006f);
        if (env <= 0.0f && v->amp < 0.001f) {
            v->t = -1.0f;
            v->amp = 0.0f;
            return 0.0f;
        }
        if (env < 0.0f)
            env = 0.0f;
    }
    if (v->pk_k < 1.0f) {              /* PLUCK: the level falling from the strike (through the slope: no step on a
                                        * new note over it); gone, the note ends */
        env *= v->pk;
        v->pk *= v->pk_k;
        if (v->pk < 0.0005f && v->amp < 0.001f) {
            v->t = -1.0f;
            v->amp = 0.0f;
            return 0.0f;
        }
    }
    v->amp += (env - v->amp) * 0.03f;  /* ~0.75 ms: the attack, and a retrigger's dip, as slopes */
    env = v->amp;
    v->inc += (v->inc_to - v->inc) * 0.004f;   /* a slide: ~5 ms */
    v->idx = v->idx_floor + (v->idx - v->idx_floor) * v->idx_k;
    idx = v->idx;
    if (v->rise_k > 0.0f) {            /* YOI: swelling in */
        v->rise += (1.0f - v->rise) * v->rise_k;
        idx *= v->rise;
    }
    v->idx_s += (idx - v->idx_s) * (v->drive > 0.0f || v->rise_k > 0.0f ? 0.012f : 0.05f);   /* ~0.45 ms (GROWL,
                                     * deeper, and YOI, its swell started anew over a sounding note: ~2 ms; a deep
                                     * index moving fast sweeps the phase: a click) */
    idx = v->idx_s;
    if (v->wah > 0.0f) {               /* the wah: the modulation swinging with the note */
        if ((v->wah_ph += 7.0f * dt) >= 1.0f)
            v->wah_ph -= 1.0f;
        idx *= 1.0f - v->wah * (0.5f + 0.5f * fm_sin_turns(v->wah_ph));
    }
    if (p->dep > 0.0f) {               /* B: LINE 2 SOUND's MOD, the modulation swung (shut at 0, open at half) */
        sw = -fm_sin_turns(ln.b_mod_ph + 0.25f);
        idx *= fm_exp2f(1.5f * p->dep * sw);
        if ((ln.b_mod_ph += p->inc) >= 1.0f)
            ln.b_mod_ph -= 1.0f;
    }
    mo = fm_sin_turns(v->mph);
    x = fm_sin_turns(v->cph + idx * mo * 0.159155f);
    if (v->twin) {                     /* TWIN: the two, their middle and their side */
        float b = fm_sin_turns(v->c2 + idx * mo * 0.159155f);
        sd = 0.5f * (x - b) * env;
        x = 0.5f * (x + b);
    }
    x *= env;
    {
        float inc = v->inc;
        if (v->bend > 0.0005f) {       /* BEND: falling into the note (~40 ms) */
            inc *= fm_exp2f(v->bend);
            v->bend *= 0.99943f;
        }
        if (v->twin) {                 /* (~10 cents over; the first as far under) */
            if ((v->c2 += inc * LN_TWIN) >= 1.0f)
                v->c2 -= 1.0f;
            if ((v->cph += inc * (2.0f - LN_TWIN)) >= 1.0f)
                v->cph -= 1.0f;
        } else if ((v->cph += inc) >= 1.0f)
            v->cph -= 1.0f;
        if ((v->mph += inc * v->ratio) >= 1.0f)
            v->mph -= 1.0f;
    }
    if (v->crush) {                    /* CRUSH: held five samples, its level in 12 steps a side */
        if (v->hc++ % 5u == 0u)
            v->hx = (float)(int)(x * 12.0f + (x < 0.0f ? -0.5f : 0.5f)) * (1.0f / 12.0f);
        x = v->hx;
    }
    if (v->drive > 0.0f)               /* (GROWL) */
        x = tanh_l(x * v->drive) * (1.0f / 0.987f);
    v->t += dt;
    if (wet > 0.0f) {                  /* DRIVE: a squelch under the note, heard with it (the type's voice a little
                                        * under it), the two kept as loud as the voice alone */
        float di = v->inc * LN_DOWN, d;
        d = fm_sin_turns(v->dc + 2.0f * idx * fm_sin_turns(v->dm) * 0.159155f + 0.22f * v->dfb);
        v->dfb = 0.5f * (v->dfb + d);  /* (fed back, its last two averaged: a saw's edge) */
        if ((v->dc += di) >= 1.0f)
            v->dc -= 1.0f;
        if ((v->dm += di) >= 1.0f)
            v->dm -= 1.0f;
        d = grit(d * p->k + GRIT_BIAS);   /* leaning: its evens, a rasp */
        v->dlp += (d * env - v->dlp) * 0.85f;
        d = hp2(&v->dhp[1], hp2(&v->dhp[0], v->dlp, v->dhp_a), v->dhp_a) * LN_DLEVEL * wet;
        v->lp += (x - v->lp) * 0.6f;
        x = (hp2(&v->hp[1], hp2(&v->hp[0], v->lp, HP150), HP150) * (1.0f - 0.3f * wet) + d) * 0.22f
            * p->g * v->gain;
    } else {
        v->lp += (x - v->lp) * 0.6f;
        x = hp2(&v->hp[1], hp2(&v->hp[0], v->lp, HP150), HP150) * 0.22f * v->gain;
    }
    if (v->twin || v->slp > 1e-6f || v->slp < -1e-6f) {   /* TWIN's side: filtered as the middle, at its level
                                        * (none of DRIVE's); after it, over another type's note, dying away */
        v->slp += (sd - v->slp) * 0.6f;
        sd = hp2(&v->shp[1], hp2(&v->shp[0], v->slp, HP150), HP150) * 0.22f * v->gain * LN_TWIN_W
             * (wet > 0.0f ? (1.0f - 0.3f * wet) * p->g : 1.0f);
    }
    if (p->am > 0.0f) {                /* B: MOD, fast: the level swung too */
        x *= 1.0f - p->am * (0.5f + 0.5f * sw);
        sd *= 1.0f - p->am * (0.5f + 0.5f * sw);
    }
    v->pan += (v->pan_to - v->pan) * 0.003f;   /* ~8 ms */
    *l += x * (1.0f - v->pan) + sd;
    *r += x * (1.0f + v->pan) - sd;
    return x;
}
static float ln_render(const world_t *w, float dt, float *l, float *r)   /* A; returns the send */
{
    ln_par_t p;
    (void)w;
    p.wet = cf.l_wet, p.k = cf.l_k, p.g = cf.l_g;
    p.dep = p.inc = p.am = 0.0f;
    return ln_voice(&LNA, &p, dt, l, r);
}
/* B's voice (ALGORITHM on LINE 2 or LINE 2 SOUND): A's, the line's FM, its type SAME (A's) or one of the line's;
 * LINE's Bite, Decay, Length and Drive on it as on A, LINE 2 SOUND's moving it from them (Tone: the modulation's
 * height, x0.42 .. x2.4; Decay: its fall x0.25 .. x4, and the gate, half .. ~2.8x; Drive: LINE's, less or more, 50 as
 * it; Mod its own: the modulation swung, on the beat's divisions or past them fast, its level too), a riff's breath
 * too, none of its held notes (its pitch, its accent and its slides A's, as B's way has them) */
static void lb_strike(const world_t *w, int note, int acc, int glide_ok, int slides, float bright)
{
    ln_feel_t fe;
    int ty = ln.b_type ? ln.b_type - 1 : s.type[PART_LINE], d = par[P_LB_DECAY];
    float f = note_hz(m.root + s.lift + w->line_oct + note) / PS_SR;
    ln_feel(&fe);
    fe.bite *= cf.lb_tone;
    if (d != 50) {
        float dk = fm_exp2f((float)(d - 50) / 25.0f);
        fe.ms_k *= dk;
        fe.gate_k *= d > 50 ? 1.0f + 0.6f * (dk - 1.0f) : 0.5f + 0.5f * (float)d / 50.0f;
    }
    fe.bright = bright;
    LNB.b = 1;
    ln_strike(w, &LNB, ty, f, acc, glide_ok, slides, LN_PAN_B, &fe);
    LNB.dry = shed;                    /* (lighter, two cores: B on, its layer not) */
}
static float lb_render(const ln_par_t *p, float level, float dt, float *l, float *r)   /* B at LINE 2's level (level:
                                                                                         * its target, gliding);
                                                                                         * returns the send */
{
    float bl = 0.0f, br = 0.0f, x;
    ln.b_g += (level - ln.b_g) * 0.002f;
    x = ln_voice(&LNB, p, dt, &bl, &br) * ln.b_g;
    *l += bl * ln.b_g;
    *r += br * ln.b_g;
    return x;
}
