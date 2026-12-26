/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 hacha
 * Started from fm1-base's template app (charlesvestal/fm1-base, template/app.c, MPL-2.0, by Charles Vestal) and
 * rewritten; a few of its idioms remain (the settings' defaults, app_say(), the keys' edges). The pages, the rule
 * over the knobs and the knob strip follow PaperLagoon's (after HYP-1's). */
/* RhinoTiger on fm1-base: the app's unity build (compiled into fm1-base's, after the platform: gfx.c and
 * announce.c are in scope), the glue to the engine (dsp/psy.c, its own -O2 unit) and the screen.
 *
 * Pages, as HYP-1's: SELECT turns through all of them, a button jumps to its own (again: the next of its own) and is
 * lit while one of its pages shows; the rule over the knobs says which page, and where it is among them. Every button
 * but PLAY and REC is a page's. HOME the groove as a whole, SEQ its phases; SEL, ENV and LFO the sounds, whatever
 * their names (the low end; the struck, the thrown and the air; the line), a part's pattern its second page; EDIT the mix. The
 * parts' levels and sends are MIX's only.
 *   1 MAIN (HOME)            the macros: K1..K4 Energy, Detail, Dark, Drift
 *   2 GROOVE (HOME again)    K1..K4 Tempo (the world's, moved), Root, Fills (how often), Sit out (how often a part
 *                            rests a phrase)
 *   3 BREAK (SEQ)            the breaks: K1..K3 Breaks (how often one comes on its own; 0: only when cued), Length (its
 *                            bars: the world's, 4..32), Gap (bars after a drop before one comes on its own); K4 Morph
 *                            (how often the kit changes on its own: at a drop, or a long groove's 32-bar block)
 *   4 BUILD (SEQ again)      the builds: K1 Type (AUTO, or one held), K2 Ending (their last bar's: AUTO, or one held),
 *                            K3 Length (2, 4, 8 bars)
 *   5 AUTO (SEQ, a third)    AUTO PLAY (auto.h), a set played as a DJ would: K1 on or off, K2 its minutes (30, 60, 90,
 *                            endless), K3 its seed (0: a random one each time), K4 how much it plays the effects, the parts
 *                            and the keys (hands.h)
 *   6 KICK (SEL)             K1..K4 Tune, Drive, Punch, Decay (its body: short and tight, or long and full)
 *   7 BASS (SEL again)       K1..K4 Bite, Decay (how fast the bite closes), Length, Drive (as LINE's)
 *   8 PERC (ENV)             K1..K4 Hats, Open (the open hat's length), Clap, Tone (all of it brighter, darker)
 *   9 EVENTS (ENV again)     K1..K4 Density, Runs, Pitch (semitones), Spread (0 the middle; up, wider, and each
 *                            crossing to the other side)
 *  10 ATMOS (ENV, a third)   K1..K4 Colour, Air, Motion (its sway's speed; past the middle the sway also opens and
 *                            closes it, more), Depth (how far)
 *  11 LINE (LFO)             K1..K4 Bite (the modulation's height), Decay (its fall), Length, Drive
 *  12 LINE SEQ (LFO again)   K1..K4 Density, Mutate, Range (how far the notes go up), Slide (how many); ALGORITHM
 *                            its style (AUTO: each phrase one; SPARSE: the phrase as it was; RIFF: a short cell over
 *                            and over, line.c). On a riff (RIFF, or AUTO's phrase of one) the knobs are its own:
 *                            K1..K4 Density, Mutate, Jump (how far its notes jump), Hold (now and then a note held);
 *                            on AUTO its own, whichever plays: K1..K4 Riff (how often the riff), Swap (how often a
 *                            phrase turns to the other), Density and Mutate (both's, less or more)
 *  13 LINE 2 (LFO, a third)  the line's second voice, B: K1 Mode (how it shares the phrase: OFF, AUTO, FILL, ANSWER
 *                            1/2, ANSWER 1, ANSWER 2, ANSWER 4, CANON), K2 its Level, K3 its Octave (-1 one under A's,
 *                            +0 A's, +1 one over), K4 its Density;
 *                            ALGORITHM its type (A's FM voice: SAME, A's type; or ACID .. TWIN, the line's)
 *  14 LINE 2 SOUND (LFO, a fourth)  B's sound, moved from A's (50: as A's): K1..K4 Tone (darker, brighter), Decay
 *                            (its fall and its notes shorter, longer), Mod (its own: 0 none; low, its modulation
 *                            swinging on the beat's divisions, a wobble; high, fast, its level too, a buzz), Drive
 *                            (LINE's, less, more); ALGORITHM its type, as on LINE 2
 *                            On any LINE page LFO acts as it is let go (tapped: the next); held, the line's
 *                            phrase drawn anew from the next bar
 *  15 MIX (EDIT)             K1 the track (the six parts, as the pages), K2 its level, K3 its send into the echo
 *                            (the kick and the bass: none, not shown), K4 its mute (right on, left off); a strip a
 *                            track, its meter, its level and its send
 *  16 ECHO (FX)              K1..K4 Feedback, Tone, Time, Level (the return)
 *  17 GLOBAL (GLO)           K1..K2 Lights (the buttons' glow), Theme (the screen's colours and how they move: NEON,
 *                            ACID, INFRA, ICE, MONO); K3 shows the audio's load (CPU); K4 none; SAVE here keeps
 *                            it all (tapped: as it is let go); held 1.5 s, every knob of every page back where it
 *                            began (the world's own sound: the knobs move from it), not kept until SAVE (SAVE lit);
 *                            the world, the lights and the theme stay
 * PRESETS: the world, from the next bar (the header's name changes, white a moment; no message over the BPM). PLAY:
 * play or rest. ALGORITHM: the type of the page's part (the bass's: a drop chooses another on its own); on LINE 2 the line's second voice's; on GROOVE the bass's shape, on ECHO the echo's kind; on MAIN the kit (forward: one part or a few of
 * those heard another type as the next bar begins, more turns more parts, and the groove another shape for four
 * bars, GROOVE's staying; back: the kit before); on GLOBAL none. OCT- / OCT+: the keys' events an octave down or up (-1..+2; both lit away from 0). REC tapped:
 * the keys' throws taken into a loop from the next bar, four bars at most (blinking on the eighths till then, on the
 * beats while it takes, the rule counting its bars; a key a sixteenth early begins it; tapped again: armed, not;
 * taking, it ends with that bar, the loop as long as its bars), then it loops, lit; held: the loop gone.
 * SAVE and ARP, side by side, the sections (but on GLOBAL, where SAVE keeps the settings): SAVE down, a break from
 * the next bar (in a break or a build: nothing); ARP up, a build from the next bar (from the groove or a break), the
 * drop after it (in a build: the drop at the next bar); ARP held, the drop at the next bar. SAVE lit in a break, ARP
 * quick in a build; either lit while its cue waits.
 * The keys play no notes: each throws an event into the music on the next sixteenth (dsp/events.c); the screen
 * names it at once. On ECHO (FX) they are the performance instead (dsp/fx.c), and the screen
 * shows them: the white keys a grid of sixteen effects, four rows of four (REPEAT, FILTER, SPACE, MOTION; each row's
 * first key glows, the glow's high there), each while held; the black keys the parts, F#3 G#3 A#3 C#4 D#4 F#4 muted
 * (tapped, again: back; lit while sounding: KICK, BASS, PERC, EVENTS, ATMOS, LINE, the sounds' pages' order), G#4 a
 * fill on the next beat, A#4 half time while held (the kick on 1 and 3, the bass's roll in eighths), C#5 a gap (the
 * last beat to come of a bar silent: before a drop), D#5 the kick and the bass out while held (a break), F#5 every
 * part back. A key does what it did when pressed until let go. */
#include "fastmath.h"
#include "psy.h"
#include "puma_cfg.h"                     /* (ROCKET: TIGER or PUMA) */
#include "logo.h"
#include "face.h"

#define SET_MAGIC 0x45544852u            /* "RHTE": the settings record (2: the atmos's four; 3: the line's, 8 worlds;
                                          * 4: PHASE's four, the breaks' switch gone into BREAKS; 5: MIX's TOP; 6: the
                                          * percussion's and the line's sends, TOP gone; 7: the sounds' new eight; 8:
                                          * BREAK's MORPH, the last; 9: AUTO's two, after the parameters: a 7's and an
                                          * 8's taken, what they lack at its default; A: PERFORM, the last: a 9's too;
                                          * B: LINE 2's four parameters, AUTO's three after them: an A's taken too;
                                          * C: the riff's four: a B's taken too; D: LINE 2 SOUND's four: a C's
                                          * taken too; E: LINE SEQ AUTO's four: a D's taken too) */
#define SET_MAGICD 0x44544852u           /* "RHTD" */
#define P_NPARAMS_D P_LA_RIFF            /* the parameters a D's record holds */
#define SET_MAGICC 0x43544852u           /* "RHTC" */
#define P_NPARAMS_C P_LB_TONE            /* the parameters a C's record holds */
#define SET_MAGICB 0x42544852u           /* "RHTB" */
#define P_NPARAMS_B P_RF_DENSITY         /* the parameters a B's record holds */
#define SET_MAGICA 0x41544852u           /* "RHTA" */
#define P_NPARAMS_A P_LB_MODE            /* the parameters an A's record holds (a 9's, an 8's; a 7's one fewer) */
#define SET_MAGIC7 0x37544852u           /* "RHT7" */
#define SET_MAGIC8 0x38544852u           /* "RHT8" */
#define SET_MAGIC9 0x39544852u           /* "RHT9" */
typedef struct {
    uint32_t magic;
    uint8_t world;
    uint8_t lights;                      /* the buttons' glow: 0 off, 1 low, 2 high */
    uint8_t theme;                       /* THEME (the screen's colours and their movement) */
    uint8_t flags;                       /* SET_MIDI (no longer read) */
    int16_t par[P_NPARAMS];
    uint8_t auto_len, auto_set;          /* AUTO PLAY's: 30, 60, 90 minutes, without end; its seed (0: a random one) */
    uint8_t auto_perf;                   /* its hands, how much (0..100) */
} settings_t;
static settings_t set;
#define SET_MIDI 2u                      /* v1.0's MIDI IN (GLOBAL's K4): MIDI in always on now; a save with it
                                          * still read */
static uint8_t set_dirty;                /* changed since the last save: SAVE is lit */
#define NTHEME 6                         /* THEME's (the screen's): UA, NEON, ACID, INFRA, ICE, MONO */
static void theme_apply(void);
static const char *theme_name(int t);


/* ------------------------------------------------------------------ audio --- */
static float eng_l[APP_BLOCK], eng_r[APP_BLOCK];
static float gain_now;                   /* glides to MASTER: no step at a block's edge */
static volatile float au_fade = 1.0f;    /* AUTO PLAY's set ending (auto.h) */

static volatile uint8_t boot_hold;       /* at boot, till the logo goes (or PLAY or MIDI's start, stop or continue):
                                         * the engine held, silent, so the play begins whole as the logo leaves */
static volatile uint32_t cpu_peak;       /* the render's longest block these 3 seconds so far, % of its time */
static uint32_t cpu_peak_shown, cpu_peak_at;   /* (the last 3 seconds', shown; when they began) */
static volatile uint32_t shed_n;         /* how often it went lighter since the start */
void app_render(int32_t *lr, uint32_t n, uint32_t master_q12)
{
    uint32_t i, t0 = plat_ticks24(), pc;
    float gain = au_fade * (float)master_q12 / 4096.0f * 8388000.0f;   /* MASTER, read once a block: the engine's 1.0 (its
                                                                * limit) is full scale at the top */
    if (boot_hold) {                         /* the logo: silence, the engine not yet begun (it starts as it went) */
        for (i = 0; i < 2u * n; i++)
            lr[i] = 0;
        return;
    }
    ps_render(eng_l, eng_r, n);
    for (i = 0; i < n; i++) {
        gain_now += (gain - gain_now) * 0.004f;                  /* ~5 ms: turning MASTER does not click */
        lr[2 * i] = (int32_t)(eng_l[i] * gain_now);
        lr[2 * i + 1] = (int32_t)(eng_r[i] * gain_now);
    }
    pc = (plat_ticks24() - t0) * 441u / (n * 2400u);   /* (ticks of 24 MHz, of n frames' at 44.1 kHz) */
#ifdef PLAT_HOST
    pc = plat_cpu_pct();                 /* (the host's clock is the simulation's: its own reading) */
#endif
    if (pc > cpu_peak)
        cpu_peak = pc;
}

void app_panic(void) { ps_play(0); }

static volatile uint32_t shed_at;        /* the render last over its time (plat_ms; 0: not lately) */
void app_overload(void)                  /* the render over 90 % of its time: lighter, for 8 seconds after the last */
{
    if (!shed_at)
        shed_n++;
    ps_shed(1);
    shed_at = plat_ms() | 1u;
}

/* --------------------------------------------------------------- settings --- */
static void settings_defaults(void)
{
    int p;
    set.magic = SET_MAGIC;
#if ROCKET_PUMA
    set.world = 0;                       /* (PUMA: the first song first: the anthem) */
#else
    set.world = 2;                       /* COLD SIGNAL */
#endif
    set.lights = 1;
    set.flags = 0;
#if ROCKET_HITIGER || ROCKET_R10
    set.theme = 2;                       /* ACID (FM1010010) */
#else
    set.theme = 0;                       /* UA (ROCKET TIGER) */
#endif
    for (p = 0; p < P_NPARAMS; p++)
        set.par[p] = ps_param(p)->def;
    set.auto_len = 1;                    /* AUTO: 60 minutes, a random seed */
    set.auto_set = 0;
    set.auto_perf = 50;
}

static void settings_apply(void)
{
    int p;
    for (p = 0; p < P_NPARAMS; p++)
        ps_set(p, set.par[p]);
    ps_world(set.world);
    theme_apply();
}

void app_init(void)
{
    int p, ok;
    ps_init();
    if (plat_cpu2_set(1) == 0)           /* the second core (only now, at power-on): the atmos renders there */
        ps_cores(plat_cpu2_run, plat_cpu2_wait, plat_cpu2_on);
    {   /* (a D's: without LINE SEQ AUTO's four; a C's: without LINE 2 SOUND's four too; a B's: without the riff's four too, AUTO's three after its parameters; an A's: without LINE 2's four too; a 9's: without PERFORM too; an 8's:
         * without AUTO's two too; a 7's: without MORPH too, the last parameter) */
        int n = plat_store_load(OBJ_SETTINGS, &set, sizeof set);
        uint32_t end8 = (uint32_t)((char *)&set.par[P_NPARAMS_A] - (char *)&set), end7 = end8 - (uint32_t)sizeof set.par[0];
        int old7 = n == (int)((end7 + 3u) & ~3u) && set.magic == SET_MAGIC7,
            old8 = n == (int)((end8 + 3u) & ~3u) && set.magic == SET_MAGIC8,
            old9 = n == (int)((end8 + 2u + 3u) & ~3u) && set.magic == SET_MAGIC9,
            oldA = n == (int)((end8 + 3u + 3u) & ~3u) && set.magic == SET_MAGICA;
        uint32_t endB = (uint32_t)((char *)&set.par[P_NPARAMS_B] - (char *)&set),
                 endC = (uint32_t)((char *)&set.par[P_NPARAMS_C] - (char *)&set),
                 endD = (uint32_t)((char *)&set.par[P_NPARAMS_D] - (char *)&set);
        int oldB = n == (int)((endB + 3u + 3u) & ~3u) && set.magic == SET_MAGICB,
            oldC = n == (int)((endC + 3u + 3u) & ~3u) && set.magic == SET_MAGICC,
            oldD = n == (int)((endD + 3u + 3u) & ~3u) && set.magic == SET_MAGICD;
        ok = old7 || old8 || old9 || oldA || oldB || oldC || oldD || (n == (int)sizeof set && set.magic == SET_MAGIC);
        if (old7 || old8 || old9 || oldA || oldB || oldC || oldD) {   /* AUTO's (what there is of them) where they are now,
                                                               * the new parameters' defaults (LINE 2's, the riff's,
                                                               * LINE 2 SOUND's, LINE SEQ AUTO's) */
            uint32_t end = oldD ? endD : oldC ? endC : oldB ? endB : end8;
            for (p = 0; p < 3; p++)          /* (no memmove on the device; apart, the new place after the old) */
                (&set.auto_len)[p] = ((uint8_t *)&set)[end + (uint32_t)p];
            for (p = oldD ? P_NPARAMS_D : oldC ? P_NPARAMS_C : oldB ? P_NPARAMS_B : P_NPARAMS_A; p < P_NPARAMS; p++)
                set.par[p] = ps_param(p)->def;
            set.magic = SET_MAGIC;
        }
        if (old7)
            set.par[P_MORPH] = ps_param(P_MORPH)->def;
        if (old7 || old8) {
            set.auto_len = 1;
            set.auto_set = 0;
        }
        if (old7 || old8 || old9) {
            set.magic = SET_MAGIC;
            set.auto_perf = 50;
        }
    }
    ok = ok && set.world < PS_NWORLD && set.lights <= 2u && set.theme < NTHEME &&
         (set.flags & ~SET_MIDI) == 0u && set.auto_len < 4u && set.auto_set <= 99u && set.auto_perf <= 100u;
    for (p = 0; ok && p < P_NPARAMS; p++)
        ok = set.par[p] >= ps_param(p)->lo && set.par[p] <= ps_param(p)->hi;
    if (!ok)
        settings_defaults();
    settings_apply();
    boot_hold = 1;                           /* (the boot's waits and the logo in silence: app_frame lets it go) */
}

/* ------------------------------------------------------------------ pages --- */
/* the pages in the panel's order: HOME the whole (MAIN, GROOVE); SEQ the sections (BREAK, BUILD) and AUTO PLAY (AUTO); the top row's middle three the sounds (SEL the
 * kick and the bass, ENV the percussion, the events and the atmos, LFO the line's four); EDIT the mix; FX the echo; GLO the global.
 * A button with two or three pages steps through them */
#if ROCKET_HITIGER   /* (HITIGER: its page after GROOVE, ACID after LINE 2 SOUND, each in its button's turn) */
enum { PG_MAIN, PG_GROOVE, PG_HITIGER, PG_BREAK, PG_BUILD, PG_AUTO, PG_KICK, PG_BASS, PG_PLAY, PG_OSC, PG_FILT, PG_BEND1, PG_PERC,
       PG_EVENTS, PG_ATMOS, PG_BEND2, PG_LINE, PG_LINE_SEQ, PG_LINE_B, PG_LINE_BS, PG_ACID, PG_STORY, PG_MIX, PG_ECHO, PG_XY,
       PG_GLOBAL, NPAGE };
static const char *const PAGE_NAME[NPAGE] = {"MAIN", "GROOVE", "HITIGER", "BREAK", "BUILD", "AUTO", "KICK", "BASS", "PLAY",
                                             "OSC", "FILTER", "BEND 1", "PERC", "EVENTS", "ATMOS", "BEND 2", "LINE", "LINE SEQ", "LINE 2",
                                             "LINE 2 SOUND", "ACID", "STORY", "MIX", "ECHO", "XY", "GLOBAL"};
/* (SEL: the kick, the bass, the keys' synth: PLAY, OSC, FILTER; BEND 1 and 2 the instruments' waves bent; ENV: the percussion's; FX: the echo, the XY) */
static const uint8_t PAGE_BTN[NPAGE] = {B_HOME, B_HOME, B_HOME, B_SEQ, B_SEQ, B_SEQ, B_SEL, B_SEL, B_SEL, B_SEL, B_SEL, B_SEL, B_ENV,
                                        B_ENV, B_ENV, B_ENV, B_LFO, B_LFO, B_LFO, B_LFO, B_LFO, B_LFO, B_EDIT, B_FX, B_FX, B_GLO};
#elif ROCKET_R10   /* (FM1010010: MELODY after LINE 2 SOUND, on LFO) */
enum { PG_MAIN, PG_GROOVE, PG_BREAK, PG_BUILD, PG_AUTO, PG_KICK, PG_BASS, PG_PERC, PG_EVENTS, PG_ATMOS, PG_LINE, PG_LINE_SEQ,
       PG_LINE_B, PG_LINE_BS, PG_MELODY, PG_ACID, PG_MIX, PG_ECHO, PG_GLOBAL, NPAGE };
static const char *const PAGE_NAME[NPAGE] = {"MAIN", "GROOVE", "BREAK", "BUILD", "AUTO", "KICK", "BASS", "PERC", "EVENTS", "ATMOS",
                                             "LINE", "LINE SEQ", "LINE 2", "LINE 2 SOUND", "MELODY", "ACID", "MIX", "ECHO", "GLOBAL"};
static const uint8_t PAGE_BTN[NPAGE] = {B_HOME, B_HOME, B_SEQ, B_SEQ, B_SEQ, B_SEL, B_SEL, B_ENV, B_ENV, B_ENV, B_LFO, B_LFO, B_LFO, B_LFO,
                                        B_LFO, B_LFO, B_EDIT, B_FX, B_GLO};
#else
enum { PG_MAIN, PG_GROOVE, PG_BREAK, PG_BUILD, PG_AUTO, PG_KICK, PG_BASS, PG_PERC, PG_EVENTS, PG_ATMOS, PG_LINE, PG_LINE_SEQ,
       PG_LINE_B, PG_LINE_BS, PG_MIX, PG_ECHO, PG_GLOBAL, NPAGE };
static const char *const PAGE_NAME[NPAGE] = {"MAIN", "GROOVE", "BREAK", "BUILD", "AUTO", "KICK", "BASS", "PERC", "EVENTS", "ATMOS",
                                             "LINE", "LINE SEQ", "LINE 2", "LINE 2 SOUND", "MIX", "ECHO", "GLOBAL"};
static const uint8_t PAGE_BTN[NPAGE] = {B_HOME, B_HOME, B_SEQ, B_SEQ, B_SEQ, B_SEL, B_SEL, B_ENV, B_ENV, B_ENV, B_LFO, B_LFO, B_LFO, B_LFO, B_EDIT,
                                        B_FX, B_GLO};
#endif
/* MIX's tracks: the parts (PART_*), each its level, its send into the echo (-1: none, the kick's and the bass's low
 * end kept out of it) and its mute */
#define NTRACK NPART
/* (in the sounds' pages' order: the events, the atmos, then the line) */
static const int8_t TRACK_PART[NTRACK] = {PART_KICK, PART_BASS, PART_PERC, PART_EVENTS, PART_ATMOS, PART_LINE};
static const char *const TRACK_NAME[NTRACK] = {"KICK", "BASS", "PERC", "EVENTS", "ATMOS", "LINE"};
static const int8_t TRACK_LEVEL[NTRACK] = {P_KICK_LEVEL, P_BASS_LEVEL, P_PERC_LEVEL, P_EV_LEVEL, P_ATMOS_LEVEL,
                                           P_LINE_LEVEL};
static const int8_t TRACK_SEND[NTRACK] = {-1, -1, P_PERC_SEND, P_EV_ECHO, P_ATMOS_WASH, P_LINE_SEND};
static uint8_t mix_track;                /* MIX's K1: the track K2 and K3 act on */
/* the performance's keys (ECHO), and the parts muted (ECHO's black keys, MIX's K4) */
enum { ROLE_EVENT, ROLE_FX, ROLE_BLACK, ROLE_HT };
static struct {
    uint8_t role[NKEYS];                 /* what a key does, as it was pressed */
    uint8_t htnote[NKEYS];               /* (HITIGER) the note a key struck the synth with */
    int8_t htoct;                        /* (HITIGER) the synth's octave on the keys: -4 .. +5, ten octaves */
    uint8_t touch, quad_rep;             /* (HITIGER) the phone's finger on the XY pad; QUAD's repeat on */
    uint16_t fx_held;
    uint8_t muted;                       /* as the UI asked (the engine's is ps_ui.muted) */
} pf;
#if ROCKET_HITIGER
static void ht_preset_apply(int k);
static void ht_age_ui(void);
static uint32_t ht_touched[5];
#endif
/* a page's knobs: K1..K4's parameters (P_*; -1 none) */
static int page_par(int p, int k)
{
    static const int8_t PAR[NPAGE][4] = {
        {P_ENERGY, P_DETAIL, P_DARK, P_DRIFT},
        {P_TEMPO, P_ROOT, P_FILLS, P_SITOUT},
#if ROCKET_HITIGER
        {P_HT_PROG, P_HT_TURN, P_HT_OCT, P_HT_STAB},     /* HITIGER: the roots, the bass's turns, its octave, the stab */
#endif
        {P_BREAKS, P_BREAK_LEN, P_GAP, P_MORPH},         /* BREAK: the breaks, and the kit changing on its own */
        {-1, -1, P_BUILD_LEN, -1},                       /* BUILD: K1 the builds' type, K2 their ending, K3 their bars */
        {-1, -1, -1, -1},                                /* AUTO: K1 on, K2 the set's minutes, K3 its seed, K4 PERFORM */
        {P_KICK_TUNE, P_KICK_DRIVE, P_KICK_PUNCH, P_KICK_DECAY},   /* (the levels and the sends: MIX's) */
        {P_BASS_BITE, P_BASS_DECAY, P_BASS_LEN, P_BASS_DRIVE},   /* (as LINE's) */
#if ROCKET_HITIGER
        {P_PL_INST, P_PL_PRESET, P_PL_GLIDE, P_PL_LEVEL},   /* PLAY: what the keys play, the preset, glide, level */
        {P_SY_WAVE, P_SY_DETUNE, P_SY_FOLD, P_SY_DRIVE},   /* OSC: each a pair either side of the middle */
        {P_SY_CUT, P_SY_RES, P_SY_ENV, P_SY_DECAY},        /* FILTER */
        {P_BD_KICK, P_BD_BASS, P_BD_SYN, P_BD_ACID},       /* BEND 1: each a pair: left FOLD, right BUBBLE (on the LFO) */
#endif
        {P_HATS, P_PERC_OPEN, P_CLAP, P_HAT_TONE},   /* (TONE: all of it, the clap's too) */
        {P_EV_DENSITY, P_EV_RUNS, P_EV_PITCH, P_EV_SPREAD},
        {P_ATMOS_COLOUR, P_ATMOS_AIR, P_ATMOS_MOTION, P_ATMOS_DEPTH},
#if ROCKET_HITIGER
        {P_BD_PERC, P_BD_EV, P_BD_ATMOS, P_BD_LINE},       /* BEND 2: the percussion's, the events', the atmos's, the line's */
#endif
        {P_LINE_BITE, P_LINE_DECAY, P_LINE_LEN, P_LINE_DRIVE},
        {P_LINE_DENSITY, P_LINE_MUTATE, P_LINE_RANGE, P_LINE_SLIDE},
        {P_LB_MODE, P_LB_LEVEL, P_LB_OCT, P_LB_DENSITY},   /* LINE 2: the line's second voice */
        {P_LB_TONE, P_LB_DECAY, P_LB_MOD, P_LB_DRIVE},   /* LINE 2 SOUND: its sound */
#if ROCKET_R10
        {P_R10_SPLIT, P_R10_BUBA, P_R10_BUBB, P_R10_AGE},   /* MELODY: the song on two tracks, each's bubble, the resting */
        {P_R10_ACID, P_R10_CUT, P_R10_LFO, P_R10_DEPTH},   /* ACID: the 303 filter, its cutoff, its LFO (broken), how far */
#endif
#if ROCKET_HITIGER
        {P_AC_LEVEL, P_AC_CUT, P_AC_RES, P_AC_SPLASH},   /* ACID: the acid voice */
        {P_ST_AGE, P_ST_DEPTH, P_ST_ARC, P_ST_MELODY},   /* STORY: the resting parts' fading, the long story */
#endif
        {-1, -1, -1, -1},                                /* MIX: K1 the track, K2 its level, K3 its send, K4 its mute */
        {P_ECHO_FB, P_ECHO_TONE, P_ECHO_TIME, P_ECHO_LEVEL},
#if ROCKET_HITIGER
        {P_XY_X, P_XY_Y, P_XY_MODE, P_XY_AMT},           /* XY: the pad on the knobs (the phone's when it is there) */
#endif
        {-1, -1, -1, -1},
    };
    static const int8_t RIFF[4] = {P_RF_DENSITY, P_RF_MUTATE, P_RF_JUMP, P_RF_HOLD};   /* LINE SEQ on a riff */
    static const int8_t AUTO[4] = {P_LA_RIFF, P_LA_SWAP, P_LA_DENSITY, P_LA_MUTATE};  /* LINE SEQ on AUTO */
    if (p == PG_MIX)
        return k == 1 ? TRACK_LEVEL[mix_track % NTRACK] : k == 2 ? TRACK_SEND[mix_track % NTRACK] : -1;
    if (p == PG_LINE_SEQ && ps_line_style_now() == 0)   /* (AUTO: its own, whichever plays) */
        return AUTO[k & 3];
    if (p == PG_LINE_SEQ && ps_line_riff_now())
        return RIFF[k & 3];
    return PAR[clamp(p, 0, NPAGE - 1)][k & 3];
}
static const char *const LANE_NAME[NLANE] = {"KICK", "BASS", "PERC", "LINE", "EVENTS"};
static int page_lane(int p)              /* the lane a page acts on (the screen brightens it), or -1 */
{
    return p == PG_KICK ? LANE_KICK : p == PG_BASS ? LANE_BASS : p == PG_PERC ? LANE_PERC : p == PG_EVENTS ? LANE_EVENTS
         : p >= PG_LINE && p <= PG_LINE_BS ? LANE_LINE : -1;
}

static struct {
    char msg[2][32];
    uint32_t msg_until;
    uint32_t world_until;                /* PRESETS turned: the header's name white till (0: none) */
    uint32_t keys, btn;
    uint32_t klit;                       /* the keys lit (the host's checks) */
    uint32_t touched_at;                 /* the hand's latest touch (a key, a button, a knob) */
    uint32_t au_at;                      /* AUTO PLAY's latest effect (or half time, fill, gap, the kick or the bass out) */
    uint32_t au_since;                   /* its effects on the screen switched on or off, the last time */
    uint32_t au_flips;                   /* ... and how many times (the host's checks) */
    uint32_t au_tap[NPART];              /* a part out or back by AUTO PLAY: when its key's light began (if au_tapped) */
    uint32_t au_tapped;                  /* the parts whose key is lit so (bits) */
    uint8_t au_gone;                     /* its effects on the screen have gone off once (the first time is not held back) */
    uint8_t au_out;                      /* its parts out, as last seen */
    uint8_t au_show;                     /* its effects on the screen: the grid's picture, whatever the page */
    uint32_t turned_at[4];               /* each knob's last turn (the strip lights it) */
    uint32_t last_draw;
    uint32_t seen[NHIT];                 /* the engine's counts as last drawn */
    uint32_t struck_at[NLANE];           /* each lane's last note (the playhead's step flares) */
    uint32_t thrown_at;                  /* a key's event named on the screen since (0: none) */
    uint32_t arp_at;                     /* ARP pressed at (tapped: a build, or in one the drop; held: the drop) */
    uint8_t arp_held;                    /* ARP held long enough: the drop cued */
    uint32_t rec_at;                     /* REC pressed at (tapped: a take from the next bar; held: the loop gone) */
    uint8_t rec_held;                    /* REC held long enough: the loop gone */
    uint32_t lfo_at;                     /* LFO pressed on a LINE page at (tapped: the next page; held: a phrase anew) */
    uint8_t lfo_wait;                    /* LFO down on a LINE page, neither yet */
    uint32_t save_at;                    /* SAVE pressed on GLOBAL at (tapped: saved; held: the knobs' defaults) */
    uint8_t save_wait;                   /* SAVE down on GLOBAL, neither yet */
    uint8_t kits_seen;                   /* the engine's kits as last said */
    float meter_s[NPART];                /* the mix's meters as drawn (falling back) */
    uint8_t msg_kit;                     /* the message a kit's: its words its parts' types, in their hues (the parts) */
    int8_t thrown_type;
    uint8_t page;
    uint8_t redraw;
    int8_t oct;                          /* the keys' events' octave (OCT- / OCT+) */
    uint32_t logo_until;                 /* the logo stays until (the keys and knobs already work) */
    uint32_t logo_at;                    /* the logo began (its layers come one by one: LOGO_STEP) */
    uint8_t logo_layers;                 /* its layers drawn (LOGO_FACE ...) */
} ui;
static int page_part(int p)              /* the part a page shows (PART_*), or -1 */
{
    switch (p) {
    case PG_KICK: return PART_KICK;
    case PG_BASS: return PART_BASS;
    case PG_PERC: return PART_PERC;
    case PG_LINE:
    case PG_LINE_SEQ:
    case PG_LINE_B:
    case PG_LINE_BS: return PART_LINE;
    case PG_EVENTS: return PART_EVENTS;
    case PG_ATMOS: return PART_ATMOS;
    default: return -1;
    }
}
static int algo_part(void)              /* ALGORITHM's part: the page's; on MIX, the track's (-1: none) */
{
    return ui.page == PG_MIX ? TRACK_PART[mix_track % NTRACK] : page_part(ui.page);
}

static int grid_mode(void) { return ui.page == PG_ECHO; }   /* the keys the performance's */

/* s copied into d (cap bytes with the terminator); returns the length written */
static uint32_t str_put(char *d, uint32_t cap, const char *s)
{
    uint32_t k = 0;
    if (!cap)
        return 0;
    for (; s && s[k] && k + 1 < cap; k++)
        d[k] = s[k];
    d[k] = 0;
    return k;
}

/* a whole number in decimal, a minus sign when below zero (b: 12 bytes). 32-bit only */
static void int_text(int32_t v, char *b)
{
    char t[10];
    uint32_t x = v < 0 ? 0u - (uint32_t)v : (uint32_t)v;
    int n = 0;
    if (v < 0)
        *b++ = '-';
    do {
        t[n++] = (char)('0' + x % 10u);
        x /= 10u;
    } while (x);
    while (n)
        *b++ = t[--n];
    *b = 0;
}

static void note_text(int note, char *b)  /* "F#" */
{
    static const char *const N[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    str_put(b, 4, N[((note % 12) + 12) % 12]);
}

void app_say(const char *a, const char *b)
{
    char line[50];
    uint32_t k;
    str_put(ui.msg[0], sizeof ui.msg[0], a);
    str_put(ui.msg[1], sizeof ui.msg[1], b);
    ui.msg_kit = 0;
    ui.msg_until = plat_ms() + 1300u;
    ui.redraw = 1;
    if (!ann_on())
        return;
    k = str_put(line, sizeof line, ui.msg[0]);
    if (ui.msg[1][0] && k + 1 < sizeof line) {
        line[k++] = ' ';
        str_put(line + k, sizeof line - k, ui.msg[1]);
    }
    ann_say(line, 0, ANN_NOW);
}

/* a page: the rule shows it (its name, and where it is among the pages); a screen reader hears "name n of m" */
static void page_go(int p)
{
    char t[32];
    uint32_t k;
    p = clamp(p, 0, NPAGE - 1);
    if (p == ui.page)
        return;
    ui.page = (uint8_t)p;
    ui.redraw = 1;
    if (!ann_on())
        return;
    k = str_put(t, sizeof t, PAGE_NAME[p]);
    k += str_put(t + k, sizeof t - k, " ");
    int_text(p + 1, t + k);
    k += 1;
    k += str_put(t + k, sizeof t - k, " of ");
    int_text(NPAGE, t + k);
    ann_say(t, 0, ANN_NOW);
}

static void page_button(int b)           /* a page's button: its first page, or (on one of its pages) the next */
{
    int p, first = -1;
    for (p = 0; p < NPAGE; p++)
        if (PAGE_BTN[p] == b && first < 0)
            first = p;
    if (first < 0)
        return;
    p = ui.page + 1;
    page_go(PAGE_BTN[ui.page] == b && p < NPAGE && PAGE_BTN[p] == b ? p : first);
}

#ifdef PLAT_HOST
static uint8_t host_auto_log;            /* "autolog on" */
static uint8_t host_jitter, host_skew;   /* "jitter on": a millisecond more, on every other frame (odd and even ms both) */
#endif
/* the ms for what is stamped and aged in the same frame; the host's can be jittered */
static uint32_t app_ms(void)
{
#ifdef PLAT_HOST
    return plat_ms() + host_skew;
#else
    return plat_ms();
#endif
}
#include "auto.h"                        /* AUTO PLAY */

/* the knobs of a page: K1..K4's names, values and positions ("": none) */
static const char *knob_name(int page, int k)
{
    if (page == PG_GLOBAL)
        return k == 0 ? "LIGHTS" : k == 1 ? "THEME" : k == 2 ? (plat_cpu2_on() ? "2 CORES" : "1 CORE") : "LIGHTER";   /* (one
                                                         * core: the second given up, or never started) */
    if (page == PG_BUILD)
        return k == 0 ? "TYPE" : k == 1 ? "ENDING" : k == 2 ? "LENGTH" : "";
    if (page == PG_AUTO)
        return k == 0 ? "AUTO PLAY" : k == 1 ? "MINUTES" : k == 2 ? "SEED" : "PERFORM";
    if (page == PG_MIX)
        return k == 0 ? "TRACK" : k == 1 ? "LEVEL" : k == 2 ? (TRACK_SEND[mix_track % NTRACK] < 0 ? "" : "SEND")
             : "MUTE";                   /* (no send: no SEND) */
    return page_par(page, k) < 0 ? "" : ps_param(page_par(page, k))->name;
}

static void par_text(int p, int v, char *t)   /* a parameter's value as the screen says it */
{
    static const char *const FILLS[5] = {"OFF", "32", "16", "8", "4"};
    if (p == P_TEMPO)
        int_text(ps_bpm(), t);
    else if (p == P_ROOT)
        note_text(ps_root(), t);
    else if (p == P_FILLS)
        str_put(t, 12, FILLS[clamp(v, 0, 4)]);
    else if (p == P_ECHO_TIME)
        str_put(t, 12, ps_echo_time_name(v));
    else if (p == P_LB_MODE)
        str_put(t, 12, ps_lb_mode_name(v));
    else if (p == P_LB_OCT)
        str_put(t, 12, v > 0 ? "+1 OCT" : v < 0 ? "-1 OCT" : "+0 OCT");
#if ROCKET_HITIGER
    else if (p == P_HT_PROG) {
        static const char *const PR[5] = {"OFF", "E-F#-F", "E-G-A", "E-D-C", "CHROMA"};
        str_put(t, 12, PR[clamp(v, 0, 4)]);
    } else if (p == P_HT_OCT) {
        static const char *const OC[3] = {"LOW", "HIGH", "PHRASE"};
        str_put(t, 12, OC[clamp(v, 0, 2)]);
    } else if (p == P_PL_INST) {
        static const char *const IN[5] = {"EVENTS", "LEAD", "ACID", "ZAP", "BASS KEY"};
        str_put(t, 12, IN[clamp(v, 0, 4)]);
    } else if (p == P_PL_PRESET) {
        static const char *const PRE[8] = {"SUPERSAW", "ACID 303", "FM LASER", "GROWL", "ZAP DOWN", "BELL", "SQUELCH", "HOOVER"};
        str_put(t, 12, PRE[clamp(v, 0, 7)]);
    } else if (p == P_BD_KICK || p == P_BD_BASS || p == P_BD_SYN || p == P_BD_ACID || p == P_BD_PERC || p == P_BD_EV ||
               p == P_BD_ATMOS || p == P_BD_LINE) {   /* BEND: FOLD 40 .. CLEAN .. BUBBLE 40 */
        int a = v < 50 ? (50 - v) * 2 : (v - 50) * 2;
        uint32_t n = v == 50 ? str_put(t, 12, "CLEAN") : str_put(t, 12, v < 50 ? "FOLD " : "BUBBLE ");
        if (v != 50) {
            if (a >= 100)
                t[n++] = '1';
            if (a >= 10)
                t[n++] = (char)('0' + a / 10 % 10);
            t[n++] = (char)('0' + a % 10);
            t[n] = 0;
        }
    } else if (p == P_ST_AGE) {
        static const char *const AG[4] = {"OFF", "16 BARS", "32 BARS", "64 BARS"};
        str_put(t, 12, AG[clamp(v, 0, 3)]);
    } else if (p == P_ST_ARC) {
        static const char *const AR[4] = {"16 BARS", "32 BARS", "64 BARS", "128 BARS"};
        str_put(t, 12, AR[clamp(v, 0, 3)]);
    } else if (p == P_XY_MODE) {
        static const char *const XM[4] = {"FILTER", "QUAD", "PITCH", "BUILD"};
        str_put(t, 12, XM[clamp(v, 0, 3)]);
    } else if (p == P_SY_WAVE || p == P_SY_FOLD || p == P_SY_DRIVE || p == P_SY_ENV || p == P_SY_DETUNE) {
        static const char *const L[5] = {"SUB ", "FOLD ", "DRIVE ", "FILT ", "SPREAD "},
                                 *const R[5] = {"FM ", "SYNC ", "CRUSH ", "ZAP ", "BREATHE "};
        int i = p == P_SY_WAVE ? 0 : p == P_SY_FOLD ? 1 : p == P_SY_DRIVE ? 2 : p == P_SY_ENV ? 3 : 4, a = v < 50 ? (50 - v) * 2 : (v - 50) * 2;
        uint32_t n = v == 50 ? str_put(t, 12, "CLEAN") : str_put(t, 12, v < 50 ? L[i] : R[i]);
        if (v != 50) {
            if (a >= 100)
                t[n++] = '1';
            if (a >= 10)
                t[n++] = (char)('0' + a / 10 % 10);
            t[n++] = (char)('0' + a % 10);
            t[n] = 0;
        }
    }
#endif
#if ROCKET_R10
    else if (p == P_R10_SPLIT) {
        static const char *const SP[4] = {"LINE ONLY", "TURNS", "HIGH LOW", "DOUBLE"};
        str_put(t, 12, SP[clamp(v, 0, 3)]);
    } else if (p == P_R10_LFO) {
        static const char *const LF[8] = {"BROKEN 1/8", "BROKEN 1/4", "BROKEN 1/2", "BROKEN BAR", "STEPS 1/8", "STEPS 1/4",
                                          "SAW BAR", "SAW 2 BARS"};
        str_put(t, 12, LF[clamp(v, 0, 7)]);
    } else if (p == P_R10_AGE) {
        static const char *const AG[4] = {"OFF", "16 BARS", "32 BARS", "64 BARS"};
        str_put(t, 12, AG[clamp(v, 0, 3)]);
    } else if (p == P_R10_BUBA || p == P_R10_BUBB) {   /* FOLD 40 .. CLEAN .. BUBBLE 40 */
        int a = v < 50 ? (50 - v) * 2 : (v - 50) * 2;
        uint32_t n = v == 50 ? str_put(t, 12, "CLEAN") : str_put(t, 12, v < 50 ? "FOLD " : "BUBBLE ");
        if (v != 50) {
            if (a >= 100)
                t[n++] = '1';
            if (a >= 10)
                t[n++] = (char)('0' + a / 10 % 10);
            t[n++] = (char)('0' + a % 10);
            t[n] = 0;
        }
    }
#endif
    else if (p >= P_BREAKS && p <= P_GAP && ps_phase_name(p, v))
        str_put(t, 12, ps_phase_name(p, v));
    else if ((p == P_KICK_TUNE || p == P_EV_PITCH) && v > 0) {
        t[0] = '+';
        int_text(v, t + 1);
    } else
        int_text(v, t);
}

static void knob_value(int page, int k, char *t, int32_t *pos, int32_t *span)   /* text, and where in its range */
{
    if (page == PG_GLOBAL) {
        static const char *const LIGHTS[3] = {"OFF", "LOW", "HIGH"};
        *t = 0;
        *pos = 0;
        *span = 0;
        if (k == 0) {
            str_put(t, 12, LIGHTS[set.lights]);
            *pos = set.lights;
            *span = 2;
        } else if (k == 1) {
            str_put(t, 12, theme_name(set.theme));
            *pos = set.theme;
            *span = NTHEME - 1;
        } else if (k == 2) {             /* the audio's load, of its budget (the device's), and the render's longest
                                          * block in the last 3 seconds (read only) */
            uint32_t c = plat_cpu_pct(), pk = cpu_peak_shown;
            uint32_t k = 0;
            int_text((int32_t)c, t);
            while (t[k])
                k++;
            t[k++] = '/';
            int_text((int32_t)pk, t + k);
            while (t[k])
                k++;
            str_put(t + k, 4, ps_shedding() ? "%!" : "%");   /* (!: lighter, the render was near its time) */
            *pos = (int32_t)(c > 100u ? 100u : c);
            *span = 100;
        } else {                         /* how often it went lighter since the start (read only) */
            int_text((int32_t)shed_n, t);
        }
        return;
    }
    if (page == PG_BUILD && k < 2) {     /* the builds' type, their ending (AUTO, or one held) */
        str_put(t, 12, k == 0 ? ps_build_name(ps_build_kind_now()) : ps_end_name(ps_build_end_now()));
        *pos = k == 0 ? ps_build_kind_now() : ps_build_end_now();
        *span = k == 0 ? PS_NBUILD - 1 : PS_NEND - 1;
        return;
    }
    if (page == PG_AUTO && k == 3) {     /* its hands */
        int_text(set.auto_perf, t);
        *pos = set.auto_perf;
        *span = 100;
        return;
    }
    if (page == PG_AUTO && k < 3) {      /* AUTO PLAY: on, how long, which set (on: the one that plays) */
        static const char *const LEN[AU_NLEN] = {"30", "60", "90", "ENDLESS"};
        int n = au.on ? au.nset : set.auto_set, l = au.on ? au.len : set.auto_len;
        if (k == 0)
            str_put(t, 12, au.on ? "ON" : "OFF");
        else if (k == 1)
            str_put(t, 12, LEN[l]);
        else if (n)
            int_text(n, t);
        else
            str_put(t, 12, "RANDOM");
        *pos = k == 0 ? au.on : k == 1 ? l : n;
        *span = k == 0 ? 1 : k == 1 ? AU_NLEN - 1 : 99;
        return;
    }
    if (page == PG_MIX && k == 0) {      /* the track */
        str_put(t, 12, TRACK_NAME[mix_track % NTRACK]);
        *pos = mix_track;
        *span = NTRACK - 1;
        return;
    }
    if (page == PG_MIX && k == 3) {      /* its mute */
        int mu = pf.muted >> TRACK_PART[mix_track % NTRACK] & 1u;
        str_put(t, 12, mu ? "ON" : "OFF");
        *pos = mu;
        *span = 1;
        return;
    }
    {
        int p = page_par(page, k);
        const ps_param_t *d;
        if (p < 0) {
            *t = 0;
            *pos = *span = 0;
            return;
        }
        d = ps_param(p);
        par_text(p, ps_get(p), t);       /* (AUTO PLAY's, while it holds it) */
        *pos = ps_get(p) - d->lo;
        *span = d->hi - d->lo;
    }
}

#ifdef PLAT_HOST
static uint8_t host_knobs_live;          /* "knobs live": the knobs' speed as the device's (else fixed) */
int app_host_cmd(const char *cmd, const char *a, const char *b, const char *c, const char *d)
{
    (void)b, (void)c, (void)d;
    if (!strcmp(cmd, "par") && a && b) {   /* "par N V": parameter N (psy.h P_*) set to V, as a turn would */
        int p = atoi(a), v = atoi(b);
        if (p < 0 || p >= P_NPARAMS)
            return 0;
        set.par[p] = (int16_t)clamp(v, ps_param(p)->lo, ps_param(p)->hi);
        ps_set(p, set.par[p]);
        return 1;
    }
    if (!strcmp(cmd, "autolog")) {       /* AUTO PLAY, a line a bar (a probe's) */
        host_auto_log = !strcmp(a, "on");
        return 1;
    }
    if (!strcmp(cmd, "jitter")) {        /* the frames' ms odd and even by turns (an age is never a wrapped one) */
        host_jitter = !strcmp(a, "on");
        host_skew = 0;
        return 1;
    }
    if (!strcmp(cmd, "oldset")) {        /* the settings saved as an older version's (D, C, B, A, 9, 8, 7): a reboot takes
                                          * them */
        settings_t o = set;
        int v7 = !strcmp(a, "7"), vB = !strcmp(a, "B"), vC = !strcmp(a, "C"), vD = !strcmp(a, "D"), k;
        uint32_t end = (uint32_t)((char *)&o.par[vD ? P_NPARAMS_D : vC ? P_NPARAMS_C : vB ? P_NPARAMS_B : P_NPARAMS_A - v7]
                                  - (char *)&o);
        for (k = 0; k < 3; k++)              /* (AUTO's, after the parameters it had) */
            ((uint8_t *)&o)[end + (uint32_t)k] = (&o.auto_len)[k];
        o.magic = v7 ? SET_MAGIC7 : SET_MAGIC8;
        if (!strcmp(a, "9")) {
            o.magic = SET_MAGIC9;
            end += 2u;
        }
        if (!strcmp(a, "A") || vB || vC || vD) {
            o.magic = vD ? SET_MAGICD : vC ? SET_MAGICC : vB ? SET_MAGICB : SET_MAGICA;
            end += 3u;
        }
        plat_store_save(OBJ_SETTINGS, &o, (end + 3u) & ~3u);
        return 1;
    }
    if (strcmp(cmd, "knobs"))
        return 0;
    host_knobs_live = !strcmp(a, "live");
    return 1;
}
#endif

/* a detent's step on a wide knob (0..100, FEEDBACK's 0..90): one, faster as it turns faster (two a detent under 80 ms
 * apart, four under 35) */
static int knob_step(uint32_t since, int32_t d, int range)
{
    uint32_t per = (since > 250u ? 250u : since) / (uint32_t)(d < 0 ? -d : d);
    int step = per < 35u ? 4 : per < 80u ? 2 : 1;
#ifdef PLAT_HOST
    if (!host_knobs_live)                /* (the scripts' default: as they were, two a detent on 0..100) */
        step = range >= 100 ? 2 : 1;
    else if (plat_host_exact)            /* (live, a script's spin: one a detent) */
        step = 1;
#endif
    (void)range;
    return step;
}

#if ROCKET_HITIGER
/* AGE: when each group's knobs (or the synth's keys) were last touched; resting past AGE's bars, it sinks and fades */
static uint32_t ht_touched[5];
static void ht_touch_page(int page)
{
    int g = page == PG_PLAY || page == PG_OSC || page == PG_FILT || page == PG_BEND1 ? 0 : page == PG_ACID ? 1
          : page >= PG_LINE && page <= PG_LINE_BS ? 2 : page == PG_EVENTS ? 3 : page == PG_ATMOS ? 4 : -1;
    if (g >= 0)
        ht_touched[g] = plat_ms();
}
static void ht_age_ui(void)
{
    static uint32_t last;
    uint32_t now = plat_ms(), bar_ms = (uint32_t)(240000 / (ps_bpm() > 60 ? ps_bpm() : 200)), rest;
    int g, age = set.par[P_ST_AGE];
    if (now - last < 100u)
        return;
    last = now;
    rest = age ? 16u << (age - 1) : 0u;
    for (g = 0; g < 5; g++) {
        float bars = (float)(now - ht_touched[g]) / (float)bar_ms, a = age ? (bars - (float)rest) / 16.0f : 0.0f;
        if (!ps_playing())
            ht_touched[g] = now;       /* (resting: no age) */
        ps_ht_age(g, a < 0.0f ? 0.0f : a > 1.0f ? 1.0f : a);
    }
}
static void ht_preset_apply(int k)       /* a preset: OSC's and FILTER's eight knobs set */
{
    static const uint8_t P[8] = {P_SY_WAVE, P_SY_DETUNE, P_SY_FOLD, P_SY_DRIVE, P_SY_CUT, P_SY_RES, P_SY_ENV, P_SY_DECAY};
    const int8_t *v = ps_ht_preset(k);
    int i;
    for (i = 0; i < 8; i++) {
        set.par[P[i]] = v[i];
        ps_set(P[i], v[i]);
    }
}
static const char *const HT_PRE_NAME[8] = {"SUPERSAW", "ACID 303", "FM LASER", "GROWL", "ZAP DOWN", "BELL", "SQUELCH", "HOOVER"};
#endif
#if ROCKET_R10
/* FM1010010's AGE: the melody's knobs (LINE's four pages, MELODY) resting past AGE's bars: it sinks into its echo */
static uint32_t rx_touched;
static void rx_age_ui(void)
{
    static uint32_t last;
    uint32_t now = plat_ms(), bar_ms = (uint32_t)(240000 / (ps_bpm() > 60 ? ps_bpm() : 200)), rest;
    int age = set.par[P_R10_AGE];
    float bars, a;
    if (now - last < 100u)
        return;
    last = now;
    if (!ps_playing() || !rx_touched)
        rx_touched = now;              /* (stopped: no age) */
    rest = age ? 16u << (age - 1) : 0u;
    bars = (float)(now - rx_touched) / (float)bar_ms;
    a = age ? (bars - (float)rest) / 16.0f : 0.0f;
    ps_r10_age(a < 0.0f ? 0.0f : a > 1.0f ? 1.0f : a);
}
#endif
static void knob_turn(int k, int32_t d)
{
    int page = ui.page;
    char t[16];
    int32_t pos, span;
    uint32_t since = plat_ms() - ui.turned_at[k];   /* (since its last detent: how fast it turns) */
    if (page == PG_GLOBAL && k >= 2)     /* (CPU, LIGHTER: read only, not lit by a turn) */
        return;
    ui.turned_at[k] = plat_ms();
    ui.redraw = 1;
#if ROCKET_HITIGER
    ht_touch_page(page);
#endif
#if ROCKET_R10
    if ((page >= PG_LINE && page <= PG_LINE_BS) || page == PG_MELODY || page == PG_ACID)
        rx_touched = plat_ms();
#endif
    if (page == PG_GLOBAL) {
        if (k == 0)
            set.lights = (uint8_t)clamp(set.lights + d, 0, 2);
        else if (k == 1) {
            set.theme = (uint8_t)clamp(set.theme + d, 0, NTHEME - 1);
            theme_apply();
        } else
            return;
    } else if (page == PG_BUILD && k < 2) {   /* the builds' type (K1), their ending (K2): AUTO at the left */
        int32_t c;
        if (k == 0) {
            c = clamp(ps_build_kind_now() + d, 0, PS_NBUILD - 1);
            if (c == ps_build_kind_now())
                return;
            ps_build_kind((int)c);
        } else if (k == 1) {
            c = clamp(ps_build_end_now() + d, 0, PS_NEND - 1);
            if (c == ps_build_end_now())
                return;
            ps_build_end((int)c);
        }
        knob_value(page, k, t, &pos, &span);
        app_say(knob_name(page, k), t);
        return;
    } else if (page == PG_AUTO) {        /* AUTO PLAY: on, off; its minutes and its seed, while off */
        if (k == 0) {
            if ((d > 0) == au.on)
                return;
            if (d > 0)
                au_start();
            else
                au_stop(ps_playing());       /* (resting: all the hand's again) */
            app_say("AUTO PLAY", !au.on ? "OFF" : ps_playing() ? "ON" : "PLAY: BEGIN");
            return;
        }
        if (au.on && k < 3) {
            app_say("AUTO PLAY", "IS ON");
            return;
        }
        if (k == 3) {
            set.auto_perf = (uint8_t)clamp(set.auto_perf + knob_step(since, d, 100) * d, 0, 100);
            if (!set.auto_perf)
                hd_clear(255u);
        } else if (k == 1)
            set.auto_len = (uint8_t)clamp(set.auto_len + d, 0, AU_NLEN - 1);
        else
            set.auto_set = (uint8_t)clamp(set.auto_set + d, 0, 99);
    } else if (page == PG_MIX && k == 0) {   /* the track */
        int32_t tr = clamp(mix_track + d, 0, NTRACK - 1);
        if (tr == mix_track)
            return;
        mix_track = (uint8_t)tr;
        knob_value(page, k, t, &pos, &span);
        app_say("TRACK", t);
        return;
    } else if (page == PG_MIX && k == 3) {   /* its mute: right on, left off (the same as ECHO's black keys) */
        int tr = mix_track % NTRACK, pt = TRACK_PART[tr], mu = pf.muted >> pt & 1u;
        if ((d > 0) == mu)
            return;
        hd_hand_part(pt);
        ps_mute(pt);
        pf.muted ^= (uint8_t)(1u << pt);
        app_say(TRACK_NAME[tr], mu ? "BACK" : "MUTED");
        return;
    } else {
        int p = page_par(page, k);
        const ps_param_t *pi = ps_param(p < 0 ? 0 : p);
        int step = 1;                    /* one a detent; the wide ones (0..100, FEEDBACK's 0..90) faster as they turn
                                          * faster: two a detent under 80 ms apart, four under 35 */
        int32_t v;
        if (pi->hi - pi->lo >= 50)
            step = knob_step(since, d, pi->hi - pi->lo);
        if (p < 0)
            return;
        if (au_owns(p)) {                /* AUTO PLAY's: the hand's a while, the settings as they were */
            if (!au_turn(p, step * d))
                return;
            knob_value(page, k, t, &pos, &span);
            app_say(knob_name(page, k), t);
            return;
        }
        v = clamp(set.par[p] + step * d, pi->lo, pi->hi);
        if (v == set.par[p])
            return;
        set.par[p] = (int16_t)v;
        ps_set(p, (int)v);
        if (p == P_ATMOS_LEVEL)
            hd_hand_part(PART_ATMOS);    /* (its fader the hand's) */
#if ROCKET_HITIGER
        if (p == P_PL_PRESET)
            ht_preset_apply((int)v);
#endif
    }
    set_dirty = 1;
    knob_value(page, k, t, &pos, &span);
    if (page == PG_MIX) {                /* "KICK  LEVEL 64" */
        char v[24];
        uint32_t n = str_put(v, sizeof v, knob_name(page, k));
        n += str_put(v + n, sizeof v - n, " ");
        str_put(v + n, sizeof v - n, t);
        app_say(TRACK_NAME[mix_track % NTRACK], v);
    } else
        app_say(knob_name(page, k), t);
}

static void world_step(int32_t d)
{
    int w = (int)(((int32_t)ps_world_now() + d % PS_NWORLD + PS_NWORLD) % PS_NWORLD);
    if (!au.on) {                        /* (AUTO PLAY: this chapter's, the settings as they were) */
        set.world = (uint8_t)w;
        set_dirty = 1;
    }
    ps_world(w);
    ui.msg_until = 0;                    /* no message: the header's own name changes, white a moment, the BPM stays */
    ui.world_until = plat_ms() + 400u;
    ui.redraw = 1;
    if (ann_on()) {
        char line[50];
        uint32_t k = str_put(line, sizeof line, "WORLD ");
        str_put(line + k, sizeof line - k, ps_world_name(ps_world_now()));
        ann_say(line, 0, ANN_NOW);
    }
}

static void save(void)
{
    if (plat_store_save(OBJ_SETTINGS, &set, sizeof set) == 0) {
        set_dirty = 0;
        app_say("SAVED", "");
    } else {
        app_say("SAVE", "FAILED");
    }
}

static void knobs_default(void)          /* every page's knobs where they began (not kept: SAVE lit) */
{
    int p;
    for (p = 0; p < P_NPARAMS; p++) {
        set.par[p] = ps_param(p)->def;
        ps_set(p, set.par[p]);
    }
    set.auto_len = 1;
    set.auto_set = 0;
    set.auto_perf = 50;
    if (au.on)                           /* (AUTO PLAY's as the set has them) */
        au_push();
    set_dirty = 1;
    app_say("DEFAULTS", "SAVE: KEEP IT");
}

/* ------------------------------------------------------------ performance --- */
/* the keys as the performance: key k (0: F3) white (0..15 its place in the grid) or black (0..10) */
static int key_black(int k) { int pc = (k + 5) % 12; return pc == 1 || pc == 3 || pc == 6 || pc == 8 || pc == 10; }
static int key_place(int k)              /* its place among the white keys, or among the black */
{
    int i, n = 0;
    for (i = 0; i < k; i++)
        n += key_black(i) == key_black(k);
    return n;
}
enum { BK_MUTE0 = 0, BK_FILL = 6, BK_HALF, BK_GAP, BK_NOLOW, BK_ALL, NBK };
static const char *const PART_NAME[NPART] = {"KICK", "BASS", "PERC", "LINE", "EVENTS", "ATMOS"};
/* the mute keys' parts, in the sounds' pages' order (the events, the atmos, then the line) */
static const int8_t BK_PART[BK_FILL] = {PART_KICK, PART_BASS, PART_PERC, PART_EVENTS, PART_ATMOS, PART_LINE};
static const char *const FX_ROW[4] = {"REPEAT", "FILTER", "SPACE", "MOTION"};


static int grid_mode(void);

static void key_down(int k, int vel)
{
#if ROCKET_HITIGER
    if (!grid_mode() && set.par[P_PL_INST] >= 1) {   /* PLAY: the keys the synth's (or the track's key) */
        int n = clamp(53 + k + 12 * pf.htoct, 0, 127);
        pf.role[k] = ROLE_HT;
        pf.htnote[k] = (uint8_t)n;
        ht_touched[0] = plat_ms();
        ps_ht_note(n, vel, 1);
        return;
    }
#endif
    if (!grid_mode()) {
        pf.role[k] = ROLE_EVENT;
        hd_hand_key();
        ps_key(k, 1, vel);
        return;
    }
    if (!key_black(k)) {
        int id = key_place(k);
        pf.role[k] = ROLE_FX;
        pf.fx_held |= (uint16_t)(1u << id);
        hd_hand_fx();
        ps_fx(id, 1);
        app_say(FX_ROW[id / 4], ps_fx_name(id));
        return;
    }
    pf.role[k] = ROLE_BLACK;
    {
        int b = key_place(k), p;
        if (b < BK_FILL) {
            p = BK_PART[b];
            int out = (ps_stat(10) >> p & 1) && !(pf.muted >> p & 1u);   /* (out by AUTO PLAY: back, not muted) */
            hd_hand_part(p);
            if (out) {
                app_say(PART_NAME[p], "BACK");
                return;
            }
            ps_mute(p);
            pf.muted ^= (uint8_t)(1u << p);
            app_say(PART_NAME[p], pf.muted >> p & 1u ? "MUTED" : "BACK");
        } else if (b == BK_FILL) {
            hd_hand_fx();
            ps_fill();
            app_say("FILL", "NEXT BEAT");
        } else if (b == BK_HALF) {       /* half time while held */
            hd_hand_fx();
            ps_half(1);
            app_say("HALF", "TIME");
        } else if (b == BK_GAP) {        /* the bar's last beat silent */
            hd_hand_fx();
            ps_gap();
            app_say("GAP", "LAST BEAT");
        } else if (b == BK_NOLOW) {      /* the kick and the bass out together: a break while held */
            hd_hand_fx();
            ps_out(PART_KICK, 1);
            ps_out(PART_BASS, 1);
            app_say("KICK+BASS", "OUT");
        } else if (b == BK_ALL) {
            for (p = 0; p < NPART; p++) {
                if ((pf.muted | (unsigned)ps_stat(10)) >> p & 1u || (p == PART_ATMOS && ps_stat(14) < 100))
                    hd_hand_part(p);
                if (pf.muted >> p & 1u)
                    ps_mute(p);
            }
            pf.muted = 0;
            app_say("ALL", "BACK");
        }
    }
}

static void key_up(int k)
{
#if ROCKET_HITIGER
    if (pf.role[k] == ROLE_HT) {
        ps_ht_note(pf.htnote[k], 0, 0);
        return;
    }
#endif
    if (pf.role[k] == ROLE_EVENT)
        ps_key(k, 0, 0);
    else if (pf.role[k] == ROLE_FX) {
        int id = key_place(k);
        pf.fx_held &= (uint16_t)~(1u << id);
        ps_fx(id, 0);
    } else {
        int b = key_place(k);
        if (b == BK_HALF)
            ps_half(0);
        if (b == BK_NOLOW) {
            ps_out(PART_KICK, 0);
            ps_out(PART_BASS, 0);
        }
    }
}

/* ------------------------------------------------------------------- midi --- */
/* MIDI in (always), from USB and the TRS jack: a note throws an event as its key
 * would (folded by octaves into the keys' F3..G5); start, continue and stop play and rest (start from the top); a
 * clock's tempo is followed (its beats' length, smoothed) until the clock stops for half a second */
/* FM1 Pocket's MIXER, on MIDI channel 16 (any build): 20..25 the tracks' levels (KICK BASS PERC EVENTS ATMOS LINE), 26
 * LINE 2's; 30..35 their mutes (64 and up muted); 40..45 their sends into the echo (the ones that have one); 50..53 the
 * echo's level, feedback, tone, time; 60 the tempo moved (-20 .. +20 BPM) */
static void mix_par(int p, int v)
{
    const ps_param_t *pi = ps_param(p);
    int val = clamp(pi->lo + (v * (pi->hi - pi->lo + 1)) / 128, pi->lo, pi->hi);
    if (set.par[p] == val)
        return;
    set.par[p] = (int16_t)val;
    ps_set(p, val);
}
static void mix_cc(int cc, int v)
{
    static const int8_t ECHO[4] = {P_ECHO_LEVEL, P_ECHO_FB, P_ECHO_TONE, P_ECHO_TIME};
    if (cc >= 20 && cc < 20 + NTRACK)
        mix_par(TRACK_LEVEL[cc - 20], v);
    else if (cc == 26)
        mix_par(P_LB_LEVEL, v);
    else if (cc >= 30 && cc < 30 + NTRACK) {
        int pt = TRACK_PART[cc - 30], mu = pf.muted >> pt & 1u;
        if ((v >= 64) != mu) {
            ps_mute(pt);
            pf.muted ^= (uint8_t)(1u << pt);
        }
    } else if (cc >= 40 && cc < 40 + NTRACK && TRACK_SEND[cc - 40] >= 0)
        mix_par(TRACK_SEND[cc - 40], v);
    else if (cc >= 50 && cc < 54)
        mix_par(ECHO[cc - 50], v);
    else if (cc == 60)
        mix_par(P_TEMPO, v);
}
#if ROCKET_HITIGER
/* the phone's controllers (FM1 Pocket's profile for HITIGER): 12 X, 13 Y, 14 the XY's mode, 15 the finger on it; 74 and
 * 71 the keys' synth's cutoff and resonance, 1 its WAVE (FM to the right), 73 its ENV; 16 and 17 ACID's cutoff and
 * resonance; 18 what the keys play, 19 the preset; 20 the synth's BEND */
static void ht_cc(int cc, int v)
{
    static const struct { uint8_t cc, p; } MAP[] = {{12, P_XY_X}, {13, P_XY_Y}, {14, P_XY_MODE}, {74, P_SY_CUT}, {71, P_SY_RES},
        {1, P_SY_WAVE}, {73, P_SY_ENV}, {16, P_AC_CUT}, {17, P_AC_RES}, {18, P_PL_INST}, {19, P_PL_PRESET}, {20, P_BD_SYN}};
    unsigned i;
    if (cc == 15) {
        pf.touch = v > 0;
        ps_ht_xy_touch(v > 0);
        return;
    }
    for (i = 0; i < sizeof MAP / sizeof MAP[0]; i++)
        if (MAP[i].cc == cc) {
            const ps_param_t *pi = ps_param(MAP[i].p);
            int val = cc == 1 ? 50 + v * 50 / 127 : pi->lo + (v * (pi->hi - pi->lo + 1)) / 128;
            val = clamp(val, pi->lo, pi->hi);
            if (set.par[MAP[i].p] == val)
                return;
            set.par[MAP[i].p] = (int16_t)val;
            ps_set(MAP[i].p, val);
            if (MAP[i].p == P_PL_PRESET)
                ht_preset_apply(val);
            ui.redraw = 1;
            return;
        }
}
static void ht_xy_ui(void)               /* QUAD's top left: the 1/8 repeat on while the finger (or AMOUNT) is there */
{
    int on = set.par[P_XY_MODE] == 1 && (pf.touch || set.par[P_XY_AMT] > 50) && set.par[P_XY_X] < 40 && set.par[P_XY_Y] > 60;
    if (on != pf.quad_rep) {
        pf.quad_rep = (uint8_t)on;
        ps_fx(2, on);                    /* (the 1/8 repeat: the REPEAT row's third) */
    }
}
#endif
static struct {
    uint32_t down;                       /* the keys a note holds */
    uint32_t last_t24, beat_t24;         /* the last clock's time; a beat's length (t24 ticks, smoothed) */
    uint32_t last_ms;
    uint8_t clocks;
} md;

static void midi_poll(void)
{
    uint32_t pkt;
    int port;
    int took = 0;
    while (took++ < 48 && plat_midi_in(&pkt, &port)) {   /* (at most 48 a pass: the rest wait, the queue keeps room) */
        uint32_t st = pkt >> 8 & 0xFFu, d1 = pkt >> 16 & 0x7Fu, d2 = pkt >> 24 & 0x7Fu;
        if (st == 0xF8u) {               /* a clock: 24 a beat */
#ifdef PLAT_HOST
            uint32_t t = plat_ms() * 1000u * PLAT_TICKS_PER_US;   /* (the host's t24 is its real clock, not the script's) */
#else
            uint32_t t = plat_midi_in_t24();   /* as it landed (fm1.toml midi_stamp) */
#endif
            if (md.clocks && t - md.last_t24 < PLAT_TICKS_PER_US * 100000u) {   /* (a tenth of a second apart: anew) */
                uint32_t beat = (t - md.last_t24) * 24u;
                md.beat_t24 = md.beat_t24 ? (uint32_t)((int32_t)md.beat_t24 + ((int32_t)(beat - md.beat_t24) >> 4)) : beat;
                if (md.clocks >= 24u) {
                    float bpm = 60.0f * 1e6f * (float)PLAT_TICKS_PER_US / (float)md.beat_t24;
                    ps_ext_bpm(bpm < 125.0f ? 125.0f : bpm > 220.0f ? 220.0f : bpm);   /* (the buffers' range) */
                }
            } else
                md.clocks = 0;
            if (md.clocks < 255u)
                md.clocks++;
            md.last_t24 = t;
            md.last_ms = plat_ms();
        } else if (st == 0xFAu) {        /* start: from the top */
            boot_hold = 0;
            if (ps_playing())
                ps_restart();
            ps_play(1);
        } else if (st == 0xFBu) {        /* continue */
            boot_hold = 0;
            ps_play(1);
        } else if (st == 0xFCu) {        /* stop */
            boot_hold = 0;
            ps_play(0);
        } else if (st == 0xBFu) {        /* channel 16: FM1 Pocket's MIXER */
            mix_cc((int)d1, (int)d2);
#if ROCKET_HITIGER
        } else if ((st & 0xF0u) == 0xB0u) {   /* a controller: the phone's XY pad and knobs */
            ht_cc((int)d1, (int)d2);
        } else if ((st & 0xE0u) == 0x80u && set.par[P_PL_INST] >= 1) {   /* a note: the synth's, all ten octaves */
            ps_ht_note((int)d1, (int)d2, (st & 0xF0u) == 0x90u && d2);
#endif
        } else if ((st & 0xE0u) == 0x80u) {   /* a note on or off, any channel */
            int k = (int)d1 - 53;
            while (k < 0)
                k += 12;
            while (k >= (int)NKEYS)
                k -= 12;
            if ((st & 0xF0u) == 0x90u && d2) {
                md.down |= 1u << k;
                hd_hand_key();
                ps_key(k, 1, (int)d2);
            } else if (md.down >> k & 1u) {
                md.down &= ~(1u << k);
                if (!(ui.keys >> k & 1u))
                    ps_key(k, 0, 0);
            }
        }
    }
    if (md.clocks && plat_ms() - md.last_ms > 500u) {   /* the clock stopped: the world's tempo again */
        md.clocks = 0;
        md.beat_t24 = 0;
        ps_ext_bpm(0.0f);
    }
}

/* AUTO PLAY's hands as the keys they would press: its effects and throws the white keys, its half time, fill, gap and
 * the kick and the bass out together the black keys of ECHO's; a part out or back, a tap of its key */
static uint32_t au_keys(void)
{
    uint32_t now = app_ms(), w = (uint32_t)(ps_stat(9) | ps_stat(13)), m = 0, b = 0, k;
    int doing = ps_stat(11), out = ps_stat(10), low = 1 << PART_KICK | 1 << PART_BASS, i;
    for (i = 0; i < PART_ATMOS; i++)     /* (the atmos: a fader's ride, no tap) */
        if ((out ^ ui.au_out) >> i & 1 && !(low >> i & 1 && ((out & low) == low || (ui.au_out & low) == low))) {
            ui.au_tap[i] = now;
            ui.au_tapped |= 1u << i;
        }
    ui.au_out = (uint8_t)out;
    for (i = 0; i < BK_FILL; i++)
        if (ui.au_tapped >> BK_PART[i] & 1u) {
            if ((int32_t)(now - ui.au_tap[BK_PART[i]]) < 150)
                b |= 1u << i;
            else
                ui.au_tapped &= ~(1u << BK_PART[i]);
        }
    b |= (doing & 1 ? 1u << BK_HALF : 0u) | (doing & 2 ? 1u << BK_FILL : 0u) | (doing & 4 ? 1u << BK_GAP : 0u) |
         ((out & low) == low ? 1u << BK_NOLOW : 0u);
    for (k = 0; k < NKEYS; k++)
        if ((key_black((int)k) ? b : w) >> key_place((int)k) & 1u)
            m |= 1u << k;
    return m;
}
/* its effects on the screen: the grid in the lanes' place, the page and its knobs as they are. On when one is at it (and
 * the hand has not been for three seconds, and not the ECHO page), after three seconds off at the least (the first time at
 * once); then three seconds on at the least, and till two seconds after the last effect. Off at once when the hand
 * touches, AUTO PLAY is off, or the page is ECHO's. (The ages as signed: a stamp a millisecond ahead is no wrapped one.) */
static void au_see(void)
{
    uint32_t now = app_ms();
    int on = ps_stat(9) || ps_stat(11) || (ps_stat(10) & (1 << PART_KICK | 1 << PART_BASS));
    int touched = (int32_t)(now - ui.touched_at) < 3000, since = (int32_t)(now - ui.au_since);
    uint8_t show = ui.au_show;
    if (au.on && on)
        ui.au_at = now;
    if (show) {
        if (!au.on || touched || grid_mode() || (since >= 3000 && (int32_t)(now - ui.au_at) >= 2000))
            show = 0;
    } else if (au.on && on && !touched && !grid_mode() && (!ui.au_gone || since >= 3000)) {
        show = 1;
    }
    if (show != ui.au_show) {
        ui.au_show = show;
        ui.au_since = now;
        ui.au_flips++;
        if (!show)
            ui.au_gone = 1;
        ui.redraw = 1;
    }
}

/* ------------------------------------------------------------------ input --- */
static void input(void)
{
    uint32_t keys, btn = plat_buttons(), k, down, up;
    int32_t e;
    touch_poll();                            /* the sensed keys' presses, velocities and pressure */
    midi_poll();
#if ROCKET_HITIGER
    ht_xy_ui();
    ht_age_ui();
#endif
#if ROCKET_R10
    rx_age_ui();
#endif
    keys = touch_keys();
    down = btn & ~ui.btn;
    up = ui.btn & ~btn;
    for (k = 0; k < NKEYS; k++) {            /* the keys throw events, or play the performance (key 0 is F3) */
        uint32_t bit = 1u << k;
        if ((keys & bit) && !(ui.keys & bit))
            key_down((int)k, touch_vel(k));
        else if (!(keys & bit) && (ui.keys & bit))
            key_up((int)k);
        else if ((keys & bit) && pf.role[k] == ROLE_EVENT)
            ps_key((int)k, 2, touch_pressure(k));
    }
    if ((down & 1u << B_PLAY) && boot_hold) {   /* the logo still up: PLAY begins it now */
        boot_hold = 0;
        app_say("PLAYING", "");
    } else if (down & 1u << B_PLAY) {
        ps_play(!ps_playing());
        app_say(ps_playing() ? "RESTING" : "PLAYING", "");   /* (it changes as the next block starts) */
    }
    if ((down & 1u << B_SAVE) && ui.page == PG_GLOBAL) {   /* GLOBAL: tapped, saved; held, the defaults */
        ui.save_at = plat_ms();
        ui.save_wait = 1;
    } else if ((down & 1u << B_SAVE) && ps_playing()) {   /* SAVE elsewhere: down, a break */
        int sec = ps_section();
        if (sec == SEC_MAIN) {
            ps_cue(PS_CUE_BREAK);
            app_say("BREAK", "NEXT BAR");
        } else
            app_say(sec == SEC_BREAK ? "IN A BREAK" : "BUILDING", "ARP: UP");
    }
    if (ui.save_wait && (btn & 1u << B_SAVE) && plat_ms() - ui.save_at >= 1500u) {
        ui.save_wait = 0;
        knobs_default();
    } else if (ui.save_wait && !(btn & 1u << B_SAVE)) {
        ui.save_wait = 0;
        if (ui.page == PG_GLOBAL)
            save();
    }
    if (down & 1u << B_ARP) {                /* ARP: up, a build and the drop */
        ui.arp_at = plat_ms();
        ui.arp_held = 0;
    }
    if (ps_playing()) {
        if ((btn & 1u << B_ARP) && !ui.arp_held && plat_ms() - ui.arp_at >= 500u) {
            ui.arp_held = 1;
            ps_cue(PS_CUE_DROP);
            app_say("DROP", "NEXT BAR");
        } else if ((up & 1u << B_ARP) && !ui.arp_held) {
            int build = ps_section() != SEC_BUILD;
            ps_cue(build ? PS_CUE_BUILD : PS_CUE_DROP);
            app_say(build ? "BUILD" : "DROP", "NEXT BAR");
        }
    }
    if (down & 1u << B_REC) {                /* the keys' loop: tapped, two bars from the next bar; held, gone */
        ui.rec_at = plat_ms();
        ui.rec_held = 0;
    }
    if ((btn & 1u << B_REC) && !ui.rec_held && plat_ms() - ui.rec_at >= 500u) {
        ui.rec_held = 1;
        ps_rec(0);
        app_say("REC", "CLEARED");
    } else if ((up & 1u << B_REC) && !ui.rec_held) {
        int st = ps_rec_state(), of, b = ps_rec_bar(&of);
        char t[8] = "1 BAR";
        hd_hand_key();
        ps_rec(1);
        if (st == 2 && b > 1) {              /* taking: it ends with this bar, a loop of its bars */
            t[0] = (char)('0' + (b < of ? b : of));
            memcpy(t + 1, " BARS", 6);
        }
        app_say("REC", st == 2 ? t : st == 1 ? "OFF" : "NEXT BAR");
    }
#if ROCKET_HITIGER
    if ((down & 1u << B_LFO) && (ui.page == PG_ACID || ui.page == PG_STORY)) {   /* LFO on ACID, STORY: tap or hold */
        ui.lfo_at = plat_ms();
        ui.lfo_wait = 2;
        down &= ~(1u << B_LFO);
    }
    if (ui.lfo_wait == 2 && (btn & 1u << B_LFO) && plat_ms() - ui.lfo_at >= 500u) {   /* held: the story's next chapter */
        ui.lfo_wait = 0;
        ps_ht_chapter();
        app_say("STORY", "NEXT CHAPTER");
    } else if (ui.lfo_wait == 2 && (up & 1u << B_LFO)) {
        ui.lfo_wait = 0;
        page_button(B_LFO);
    }
#endif
    if ((down & 1u << B_LFO) && ui.page >= PG_LINE && ui.page <= PG_LINE_BS) {   /* LFO on LINE: tap or hold */
        ui.lfo_at = plat_ms();
        ui.lfo_wait = 1;
        down &= ~(1u << B_LFO);
    }
    if (ui.lfo_wait && (btn & 1u << B_LFO) && plat_ms() - ui.lfo_at >= 500u) {   /* held: the phrase anew */
        ui.lfo_wait = 0;
        ps_line_new();
        app_say("NEW PHRASE", "NEXT BAR");
    } else if (ui.lfo_wait && (up & 1u << B_LFO)) {   /* tapped: the next page */
        ui.lfo_wait = 0;
        page_button(B_LFO);
    }
    for (k = 0; k < NB; k++)                 /* the pages' buttons */
        if (down >> k & 1u)
            page_button((int)k);
    if ((e = plat_enc(EN_SELECT)) != 0) {
        page_go((int)ui.page + (int)e);
        ui.touched_at = app_ms();
    }
    if ((e = plat_enc(EN_PRESET)) != 0) {
        world_step(e);
        ui.touched_at = app_ms();
    }
    if ((e = plat_enc(EN_ALGO)) != 0)
        ui.touched_at = app_ms();
    if (e != 0 && ui.page == PG_GROOVE) {   /* GROOVE: the bass's shape */
        int c = (ps_bass_shape_now() + (int)e % PS_NSHAPE + PS_NSHAPE) % PS_NSHAPE;
        ps_bass_shape(c);
        app_say("BASS", ps_bass_shape_name(c));
    } else if (e != 0 && ui.page == PG_ECHO) {     /* ECHO: the echo's kind */
        int c = (ps_echo_kind_now() + (int)e % PS_NECHO + PS_NECHO) % PS_NECHO;
        ps_echo_kind(c);
        app_say("ECHO", ps_echo_kind_name(c));
    } else if (e != 0 && ui.page == PG_LINE_SEQ) { /* LINE SEQ: the line's style (its type: on LINE) */
        int n = PS_NLSTYLE, c = (ps_line_style_now() + (int)e % n + n) % n;
        ps_line_style(c);
        app_say("STYLE", ps_line_style_name(c));
    } else if (e != 0 && (ui.page == PG_LINE_B || ui.page == PG_LINE_BS)) {   /* LINE 2, its SOUND: B's type */
        int n = PS_NLBTYPE, c = (ps_line_b_type_now() + (int)e % n + n) % n;
        ps_line_b_type(c);
        app_say("LINE 2", ps_line_b_type_name(c));
#if ROCKET_HITIGER
    } else if (e != 0 && (ui.page == PG_PLAY || ui.page == PG_OSC || ui.page == PG_FILT)) {   /* the synth's: its preset */
        int c = (set.par[P_PL_PRESET] + (int)e % 8 + 8) % 8;
        set.par[P_PL_PRESET] = (int16_t)c;
        ps_set(P_PL_PRESET, c);
        ht_preset_apply(c);
        set_dirty = 1;
        app_say("PRESET", HT_PRE_NAME[c]);
#endif
    } else if (e != 0 && algo_part() >= 0) {      /* a part's page: its type */
        int part = algo_part(), n = ps_ntypes(part);
        if (n > 1) {
            int c = (ps_type_now(part) + (int)e % n + n) % n;
            ps_type(part, c);
            app_say(PART_NAME[part], ps_type_name(part, c));
        } else
            app_say(PART_NAME[part], "ONE TYPE");
    } else if (e != 0 && ui.page == PG_MAIN) {     /* MAIN: the kit (forward: another; back: the one before) */
        ps_kit((int)e);
        app_say(e > 0 ? "KIT" : ps_ui.kit_depth ? "KIT BACK" : "KIT", e > 0 || ps_ui.kit_depth ? "NEXT BAR" : "NONE BEFORE");
    } else if (e != 0)                             /* GLOBAL: none */
        app_say("NO ALGO", "");
#if ROCKET_HITIGER
    if ((down & (1u << B_OCTDN | 1u << B_OCTUP)) && set.par[P_PL_INST] >= 1) {   /* the synth's: ten octaves */
        char t[4];
        pf.htoct = (int8_t)clamp(pf.htoct + (down & 1u << B_OCTUP ? 1 : 0) - (down & 1u << B_OCTDN ? 1 : 0), -4, 5);
        t[0] = pf.htoct < 0 ? '-' : '+';
        t[1] = (char)('0' + (pf.htoct < 0 ? -pf.htoct : pf.htoct));
        t[2] = 0;
        app_say("SYNTH OCTAVE", pf.htoct ? t : "0");
    } else
#endif
    if (down & (1u << B_OCTDN | 1u << B_OCTUP)) {
        char t[4];
        ui.oct = (int8_t)clamp(ui.oct + (down & 1u << B_OCTUP ? 1 : 0) - (down & 1u << B_OCTDN ? 1 : 0), -1, 2);
        ps_octave(ui.oct);
        t[0] = ui.oct < 0 ? '-' : '+';
        t[1] = (char)('0' + (ui.oct < 0 ? -ui.oct : ui.oct));
        t[2] = 0;
        app_say("OCTAVE", ui.oct ? t : "0");
    }
    for (k = 0; k < 4; k++)
        if ((e = plat_enc((int)(EN_K1 + k))) != 0) {
            knob_turn((int)k, e);
            ui.touched_at = app_ms();
        }
    if (keys | btn | ui.keys | ui.btn)
        ui.touched_at = app_ms();
    if (keys != ui.keys || btn != ui.btn)
        ui.redraw = 1;
    ui.keys = keys;
    ui.btn = btn;
    {   /* lit: the page's button, PLAY playing, SAVE unsaved; dim: the buttons that have a page or a use */
        uint32_t tick = ps_ui.tick, sec = (uint32_t)ps_ui.section;
        int cued = ps_ui.cued, save_lit = ui.page == PG_GLOBAL ? set_dirty : sec == SEC_BREAK || cued == PS_CUE_BREAK,
            arp_lit = cued == PS_CUE_BUILD || cued == PS_CUE_DROP ? 1
                      : sec == SEC_BUILD ? tick % PS_TPB < PS_TPB / 2u : 0;   /* a build: on the beats */
        uint32_t lit = btn | 1u << PAGE_BTN[ui.page] | (save_lit ? 1u << B_SAVE : 0u) | (arp_lit ? 1u << B_ARP : 0u) |
                       (ps_playing() ? 1u << B_PLAY : 0u) |
                       (ui.oct < 0 ? 1u << B_OCTDN : 0u) | (ps_rec_state() == 1 ? tick % (PS_TPB / 2u) < PS_TPB / 4u   /* REC: armed, on the eighths; */
                        : ps_rec_state() == 2 ? tick % PS_TPB < PS_TPB / 2u            /* taking, on the beats; */
                        : ps_take() != 0) * (1u << B_REC) |                             /* a loop, lit */
                       (ui.oct > 0 ? 1u << B_OCTUP : 0u);
        uint32_t dim = 1u << B_HOME | 1u << B_SEL | 1u << B_ENV | 1u << B_LFO | 1u << B_EDIT | 1u << B_FX | 1u << B_GLO |
                       1u << B_SEQ | 1u << B_REC | 1u << B_SAVE | 1u << B_ARP | 1u << B_PLAY | 1u << B_OCTDN | 1u << B_OCTUP, klit = keys, kdim = 0;
        int glow = set.lights;
        if (grid_mode()) {                   /* the grid: each row's first key glows (the glow's high: it marks the
                                              * rows), a sounding part's key is lit (muted: dark) */
            for (k = 0; k < NKEYS; k++) {
                int pl = key_place((int)k);
                if (!key_black((int)k) && pl % 4 == 0)
                    kdim |= 1u << k;
                if (key_black((int)k) && pl < BK_FILL && !((ps_ui.muted | (unsigned)ps_stat(10)) >> BK_PART[pl] & 1u))
                    klit |= 1u << k;
            }
            if (glow)
                glow = 2;
        }
        klit |= au_keys();                   /* (those AUTO PLAY plays) */
        if (ui.au_show)
            lit |= 1u << B_FX;
        ui.klit = klit;
        plat_lights(lit, klit, dim, kdim, glow);
    }
}

void app_input_only(void) { input(); }

/* ----------------------------------------------------------------- screen --- */
/* The colours: psychedelic on black. Each part its own neon hue; the hues sway together over 32 bars, shade a little
 * from step to step along a bar, sink (less saturated) in a break, turn faster and faster through a build and jump
 * half way round at a drop, coming back over two bars. Hues are 0..1535 (six sextants of 256). */
#define HUE_FULL 1536
enum { HUE_MAGENTA = 1365, HUE_VIOLET = 1173, HUE_BLUE = 981, HUE_CYAN = 789, HUE_ACID = 405, HUE_GOLD = 162 };
static const int16_t LANE_HUE[NLANE] = {HUE_MAGENTA, HUE_VIOLET, HUE_CYAN, HUE_ACID, HUE_GOLD};
static const int16_t PART_HUE[NPART] = {HUE_MAGENTA, HUE_VIOLET, HUE_CYAN, HUE_ACID, HUE_GOLD, HUE_BLUE};

/* THEME: the hues gathered round one (spread < 256: the circle folded, a part's hue still its own place in it), their
 * saturation, and how they move (the sway's depth and its bars, a build's turning, a drop's jump, a pulse on each
 * beat, a break's saturation); the screen's two theme steps (gfx.c PALETTES) with them.
 *   NEON   all the hues, as they were
 *   ACID   yellow to green, quick: swaying fast and wide, a jolt on each beat
 *   INFRA  red to magenta, heavy: slow, a drop's jump twice as far
 *   ICE    cyan to blue, pale and still: slow and shallow, a build hardly turning
 *   MONO   no hue: white and greys */
typedef struct {
    const char *name;
    int16_t center;                      /* the hue they gather round */
    int16_t spread;                      /* 256: as they are; less: folded into center +- 384 * spread / 256 */
    uint8_t sat;                         /* of the saturation, /255 */
    uint16_t sway;                       /* the sway's depth (% of NEON's) */
    uint8_t bars;                        /* its period (bars) */
    uint8_t spin, jump;                  /* a build's turning, a drop's jump (%) */
    uint8_t pulse;                       /* a jolt on each beat (hue, falling through the beat) */
    uint8_t brk;                         /* a break's saturation */
    uint8_t pal;                         /* gfx.c PALETTES */
} theme_t;
static const theme_t THEME[NTHEME] = {
    {"UA", 0, 2, 255, 100, 32, 100, 120, 0, 130, 2},   /* ROCKET TIGER: blue and yellow (spread 2: the two) */
    {"NEON", 0, 256, 255, 100, 32, 100, 100, 0, 130, 1},
    {"ACID", 330, 145, 255, 260, 8, 150, 120, 70, 190, 0},
    {"INFRA", 1490, 100, 255, 120, 16, 100, 200, 0, 110, 3},
    {"ICE", 880, 85, 185, 50, 64, 40, 40, 0, 90, 2},
    {"MONO", 0, 256, 0, 0, 32, 0, 0, 0, 0, 4},
};
static const char *theme_name(int t) { return THEME[clamp(t, 0, NTHEME - 1)].name; }
static void theme_apply(void) { palette_set(THEME[set.theme % NTHEME].pal); }

static uint16_t hsv_lift(int32_t h, int32_t sat, int32_t v, int32_t lo);
static uint16_t hsv(int32_t h, int32_t sat, int32_t v) { return hsv_lift(h, sat, v, 0); }

/* hsv, and if the colour is darker than lo (luma 0..255: blue and violet are, at full value) mixed toward white until
 * it is not: text in any hue stays legible on black */
static uint8_t hsv_raw;                  /* ROCKET TIGER: the logo's colours as they are, no THEME */
static uint16_t hsv_lift(int32_t h, int32_t sat, int32_t v, int32_t lo)
{
    const theme_t *th = &THEME[hsv_raw ? 1 : set.theme % NTHEME];
    int32_t f, p, q, t, r, g, b;
    h %= HUE_FULL;
    if (h < 0)
        h += HUE_FULL;
    if (th->spread == 2) {               /* UA: each hue to blue or to yellow (its half of the circle), shaded a little */
        int32_t x = (h + 408) % HUE_FULL;
        x = x > HUE_FULL / 2 ? x - HUE_FULL / 2 : HUE_FULL / 2 - x;   /* 0..768 */
        h = x < 384 ? 930 + x / 5 : 200 + (x - 384) / 8;
    } else if (th->spread < 256) {       /* THEME: folded round its hue (the fold's phase: the parts far apart) */
        int32_t x = (h + 408) % HUE_FULL;
        x = x > HUE_FULL / 2 ? x - HUE_FULL / 2 : HUE_FULL / 2 - x;   /* 0..768, no seam */
        h = (th->center + (x - HUE_FULL / 4) * th->spread / 256 + HUE_FULL) % HUE_FULL;
    }
    sat = sat * th->sat / 255;
    f = h & 255;
    p = v * (255 - sat) / 255;
    q = v * (255 - sat * f / 255) / 255;
    t = v * (255 - sat * (255 - f) / 255) / 255;
    switch (h >> 8) {
    case 0: r = v, g = t, b = p; break;
    case 1: r = q, g = v, b = p; break;
    case 2: r = p, g = v, b = t; break;
    case 3: r = p, g = q, b = v; break;
    case 4: r = t, g = p, b = v; break;
    default: r = v, g = p, b = q; break;
    }
    {
        int32_t y = (54 * r + 183 * g + 19 * b) >> 8;   /* Rec. 709 luma */
        if (y < lo) {                    /* c + (255 - c) * k, k = (lo - y) / (255 - y) */
            int32_t k = (lo - y) * 256 / (255 - y);
            r += (255 - r) * k >> 8;
            g += (255 - g) * k >> 8;
            b += (255 - b) * k >> 8;
        }
    }
    return RGB(r, g, b);
}

static struct {
    int32_t shift;                       /* the hues' movement now */
    int32_t sat;                         /* their saturation now */
    uint8_t drops_seen;
    uint32_t drop_tick;                  /* the last drop's tick (its jump fades from there) */
} hue;

static void hue_update(void)             /* once a frame: the sway, the section's colour (THEME's measures) */
{
    const theme_t *th = &THEME[set.theme % NTHEME];
    uint32_t tick = ps_ui.tick, bar = 4u * PS_TPB, per = (uint32_t)th->bars * bar;
    int32_t sh = (int32_t)(1.1f * (float)th->sway * fm_sin_turns((float)(tick % per) / (float)per));
    if (th->pulse && ps_playing()) {     /* a jolt on each beat */
        float u = 1.0f - (float)(tick % PS_TPB) / (float)PS_TPB;
        sh += (int32_t)((float)th->pulse * u * u);
    }
    if (ps_ui.drops != hue.drops_seen) {
        hue.drops_seen = ps_ui.drops;
        hue.drop_tick = tick;
    }
    if (ps_ui.section == SEC_BUILD) {    /* turning, faster and faster */
        float p = ((float)ps_ui.sec_bar + (float)(tick % bar) / (float)bar) / (float)(ps_ui.sec_len ? ps_ui.sec_len : 4u);
        sh += (int32_t)(0.02f * (float)th->spin * HUE_FULL * p * p);
    }
    if (hue.drops_seen && tick - hue.drop_tick < 2u * bar) {   /* the drop: half way round, back over two bars */
        float k = 1.0f - (float)(tick - hue.drop_tick) / (float)(2u * bar);
        sh += (int32_t)(0.005f * (float)th->jump * HUE_FULL * k * k);
    }
    hue.shift = sh;
    hue.sat = ps_ui.section == SEC_BREAK ? th->brk : 225;
}

static uint16_t part_col(int32_t base, int32_t v) { return hsv(base + hue.shift, hue.sat, v); }
static uint16_t part_txt(int32_t base, int32_t v)   /* a label in its part's colour, lifted to read on black */
{
    return hsv_lift(base + hue.shift, hue.sat, v, v * 120 / 255);
}

/* a text, each character its own hue, from h on by dh */
static int32_t text_rainbow(int32_t x, int32_t y, const felucca_font_t *f, const char *t, int32_t h, int32_t dh, int32_t sat,
                            int32_t v)
{
    char c[2] = {0, 0};
    for (; *t; t++) {
        c[0] = *t;
        x = cv_text(x, y, f, c, hsv_lift(h, sat, v, v * 110 / 255));
        h += dh;
    }
    return x;
}

#define C_LOW 0xF904u                        /* (the battery running low: red, whatever the theme) */
/* the battery, standing at the header's right end (10 px in, as the world's name from the left; its foot on the
 * beat lamp's, row 19): three cells from the bottom up in the values' colour, the last one red, none a red case; a USB
 * host's power the tip lit. Not read (the emulator), nothing: then the tempo and the lamp keep the right end */
static void draw_battery(int b)
{
    const int x = 222, y = 6;
    const uint16_t c = b == 0 ? C_LOW : C_GRAY;
    int i;
    if (b < 0)
        return;
    cv_rect(x + 2, y, 4, 2, b == 4 ? C_HI : c);   /* (the tip) */
    cv_rect(x, y + 2, 8, 1, c);              /* (the case) */
    cv_rect(x, y + 13, 8, 1, c);
    cv_rect(x, y + 2, 1, 12, c);
    cv_rect(x + 7, y + 2, 1, 12, c);
    for (i = 0; i < (b == 4 ? 3 : b); i++)
        cv_rect(x + 2, y + 10 - i * 3, 4, 2, b == 1 ? C_LOW : C_HI);
}

static void draw_header(uint32_t now)
{
    char t[12];
    int32_t x;
    const int bat = plat_battery();
    const int32_t r = bat >= 0 ? 216 : 230;  /* (the right end left to the rest: the battery's gap before it) */
    cv_begin(240, 32, C_BLACK);
    draw_battery(bat);
    if (now < ui.msg_until) {                /* a message over the header */
        int big = 18 + text_w(&FONT_B, ui.msg[0]) + text_w(&FONT_B, ui.msg[1]) <= r;
        int32_t y = big ? 6 : 9;
        const felucca_font_t *f = big ? &FONT_B : &FONT_XS;
        x = cv_text(10, y, f, ui.msg[0], C_WHITE);
        if (ui.msg_kit) {                    /* a kit's: each word in its part's hue (the groove's the bass's) */
            char wd[32];
            const char *c = ui.msg[1];
            uint32_t p = 0, k;
            x += 8;
            while (*c) {
                for (k = 0; c[k] && c[k] != ' ' && k + 1 < sizeof wd; k++)
                    wd[k] = c[k];
                wd[k] = 0;
                while (p <= PS_KIT_GROOVE && !(ui.msg_kit >> p & 1u))
                    p++;
                x = cv_text(x, y, f, wd, part_txt(PART_HUE[p < NPART ? p : PART_BASS], 255)) + text_w(f, " ");
                p++;
                c += k;
                while (*c == ' ')
                    c++;
            }
        } else
            cv_text(x + 8, y, f, ui.msg[1], C_HI);
    } else {
        uint32_t tick = ps_ui.tick, beat = tick / PS_TPB % 4u;
        if (now < ui.world_until)            /* just turned to */
            cv_text(10, 6, &FONT_B, ps_world_name(ps_world_now()), C_WHITE);
        else if (ps_playing()) {             /* the world's name, a rainbow drifting with the hues and flowing to the
                                              * right with the beat: a sextant a beat, most of it as the beat lands */
            float f = (float)(tick % PS_TPB) / (float)PS_TPB, e = 1.0f - (1.0f - f) * (1.0f - f) * (1.0f - f);
            int32_t flow = (int32_t)(((float)(tick / PS_TPB % 6u) + e) * (float)(HUE_FULL / 6));   /* (round in six) */
            text_rainbow(10, 6, &FONT_B, ps_world_name(ps_world_now()), HUE_MAGENTA + hue.shift - flow, -70, 150, 255);
        }
        else
            cv_text(10, 6, &FONT_B, ps_world_name(ps_world_now()), C_GRAY);
        int_text(ps_bpm(), t);
        x = r - text_w(&FONT_B, t) - 14;
        cv_text(x, 6, &FONT_B, t, C_WHITE);
        if (ps_playing())                    /* the beat: a lamp, its hue a step round each beat, white on the bar's */
            cv_rect(r - 8, 12, 8, 8, tick % PS_TPB < 6u ? (beat == 0u ? C_WHITE : part_col(LANE_HUE[beat + 1u], 255))
                                                      : part_col(LANE_HUE[beat + 1u], 60));
    }
    cv_blit(0, 0);
}

/* what struck: a key's event named at once, a lane's step flaring as it sounds */
static void marks_update(void)
{
    static const uint8_t LANE_OF[NHIT] = {LANE_KICK, LANE_BASS, LANE_PERC, LANE_EVENTS, LANE_EVENTS, LANE_LINE};
    uint32_t h, now = plat_ms();
    if (ps_ui.kits != ui.kits_seen) {       /* a kit taken: the types it changed to, each in its part's hue (a
                                             * reader hears the parts too) */
        char t[32], said[64];
        uint32_t k = 0, n = 0, p, mask = ps_ui.kit_parts;
        ui.kits_seen = ps_ui.kits;
        n = str_put(said, sizeof said, "KIT");
        for (p = 0; p <= PS_KIT_GROOVE; p++)
            if (mask >> p & 1u) {
                const char *nm = p == PS_KIT_GROOVE ? ps_bass_shape_name(ps_ui.kit_shape != PS_SHAPE_AUTO
                                                                         ? ps_ui.kit_shape : ps_bass_shape_now())
                                                    : ps_type_name((int)p, ps_type_now((int)p));
                if (k && k + 1 < sizeof t)
                    t[k++] = ' ';
                k += str_put(t + k, sizeof t - k, nm);
                n += str_put(said + n, sizeof said - n, " ");
                n += str_put(said + n, sizeof said - n, p == PS_KIT_GROOVE ? "GROOVE" : PART_NAME[p]);
                n += str_put(said + n, sizeof said - n, " ");
                n += str_put(said + n, sizeof said - n, nm);
            }
        t[k < sizeof t ? k : sizeof t - 1] = 0;
        str_put(ui.msg[0], sizeof ui.msg[0], "KIT");
        str_put(ui.msg[1], sizeof ui.msg[1], t);
        ui.msg_kit = (uint8_t)mask;
        ui.msg_until = plat_ms() + 1300u;
        ui.redraw = 1;
        if (ann_on())
            ann_say(said, 0, ANN_NOW);
    }
    if (ps_ui.hits[HIT_THROW] != ui.seen[HIT_THROW]) {
        ui.thrown_type = ps_ui.thrown_type;
        ui.thrown_at = now;
    }
    for (h = 0; h < NHIT; h++) {
        uint32_t c = ps_ui.hits[h];
        if (c != ui.seen[h]) {
            ui.seen[h] = c;
            ui.struck_at[LANE_OF[h]] = now;
        }
    }
}

/* the performance: the grid's sixteen (held: lit) and the parts (muted: dark) */
static void draw_grid(void)
{
    int32_t r, c, i;
    cv_begin(240, 148, C_BLACK);
    for (r = 0; r < 4; r++) {
        int32_t y = 6 + r * 24;
        cv_text(8, y + 4, &FONT_XS, FX_ROW[r], part_txt(LANE_HUE[r], 220));
        for (c = 0; c < 4; c++) {
            int id = (int)(r * 4 + c), on = (pf.fx_held | (unsigned)ps_stat(9)) >> id & 1u;   /* (or AUTO PLAY's) */
            int32_t x = 56 + c * 46, tw = text_w(&FONT_XS, ps_fx_name(id));
            cv_rect(x, y, 44, 18, part_col(LANE_HUE[r] + c * 40, on ? 255 : c == 0 ? 105 : 60));
            cv_text(x + (44 - tw) / 2, y + 4, &FONT_XS, ps_fx_name(id), on ? C_BLACK : C_WHITE);
        }
    }
    for (i = 0, c = 8; i < BK_FILL; i++) {   /* the parts, in the black keys' order (c: x) */
        int pt = BK_PART[i], mu = ps_ui.muted >> pt & 1u;
        int32_t tw = text_w(&FONT_XS, PART_NAME[pt]);
        cv_text(c, 106, &FONT_XS, PART_NAME[pt], mu || (ps_stat(10) >> pt & 1) ? C_LINE : part_txt(PART_HUE[pt], 240));
        if (mu)
            cv_rect(c, 110, tw, 1, C_GRAY);
        c += tw + 10;
    }
    {   /* the other black keys, lit while they work (the hand's or AUTO PLAY's) */
        static const char *const T[9] = {"BLACK: MUTE  ", "FILL", " ", "HALF", " ", "GAP", "  ", "OUT", "  ALL"};
        int st = ps_stat(8), doing = ps_stat(11), low = 1 << PART_KICK | 1 << PART_BASS,
            on[9] = {0, doing & 2, 0, (st & 4) | (doing & 1), 0, st & 3, 0, ps_stat(7) || (ps_stat(10) & low) == low, 0};
        for (i = 0, c = 8; i < 9; i++) {
            cv_text(c, 126, &FONT_XS, T[i], on[i] ? C_WHITE : C_DIM);
            c += text_w(&FONT_XS, T[i]);
        }
    }
    cv_blit(0, 32);
}

/* the mix: a strip a part, its meter lit in segments up its hue as it sounds (its peak, -36..0 dB), beside it its
 * level's slot and cap, under its name its send (a short bar; the kick and the bass none). The track K1 chose framed
 * and brighter, a muted part dark */
static void draw_mix(uint32_t now)
{
    int32_t i, j;
    int sel = mix_track % NTRACK, lit = (ui.turned_at[1] && now - ui.turned_at[1] < 600u) ||
                                        (ui.turned_at[2] && now - ui.turned_at[2] < 600u);
    cv_begin(240, 148, C_BLACK);
    for (i = 0; i < NTRACK; i++) {
        int pt = TRACK_PART[i];
        int32_t x = 11 + i * 38, y0 = 8, h = 96, hue = PART_HUE[pt], cap, lit_n;
        int mu = ps_ui.muted >> pt & 1u, f = i == sel, sp = TRACK_SEND[i];
        int32_t v = f ? 255 : 150;           /* the chosen brighter */
        float m = (float)ps_ui.meter[pt] / 255.0f, db;
        ui.meter_s[i] = fm_maxf(m, ui.meter_s[i] * 0.9f);   /* (the engine's held; a little more here) */
        db = ui.meter_s[i] > 0.0001f ? 6.0206f * fm_log2f(ui.meter_s[i]) : -99.0f;
        lit_n = mu ? 0 : clamp((int32_t)((db + 36.0f) / 36.0f * 23.0f + 0.5f), 0, 23);
        if (f) {                             /* the chosen: framed */
            cv_rect(x - 3, y0 - 4, 31, 1, C_HI);
            cv_rect(x - 3, 134, 31, 1, C_HI);
            cv_rect(x - 3, y0 - 4, 1, 131, C_HI);
            cv_rect(x + 27, y0 - 4, 1, 131, C_HI);
        }
        for (j = 0; j < 23; j++)             /* the meter: 23 segments, the hue turning up them */
            cv_rect(x, y0 + h - 4 - j * 4, 12, 3,
                    j < lit_n ? part_col(hue + j * 10, j >= 21 ? 255 : v * 9 / 10)
                              : mu ? C_BLACK : part_col(hue + j * 10, f ? 40 : 26));
        cv_rect(x + 18, y0, 2, h, mu ? C_LINE : part_col(hue, f ? 90 : 55));   /* the level's slot, its cap */
        cap = clamp(set.par[TRACK_LEVEL[i]], 0, 100);
        if (TRACK_PART[i] == PART_ATMOS)
            cap = cap * ps_stat(14) / 100;   /* (as AUTO PLAY rides it) */
        cap = y0 + h - 2 - cap * (h - 4) / 100;
        cv_rect(x + 14, cap, 10, 3, f && lit ? C_WHITE : mu ? C_GRAY : part_txt(hue, v));
        {
            static const char *const SHORT[NTRACK] = {"KICK", "BASS", "PERC", "EVT", "ATM", "LINE"};
            const char *nm = SHORT[i];       /* (a strip's width) */
            int32_t tw = text_w(&FONT_XS, nm);
            cv_text(x + 12 - tw / 2, 110, &FONT_XS, nm, mu ? C_LINE : f ? C_WHITE : part_txt(hue, 190));
            if (mu)
                cv_rect(x + 12 - tw / 2, 114, tw, 1, C_GRAY);
        }
        if (sp >= 0) {                       /* the send: a short bar under the name */
            int32_t len = set.par[sp] * 24 / 100;
            cv_rect(x, 126, 24, 2, C_LINE);
            if (len > 0)
                cv_rect(x, 126, len, 2, mu ? C_GRAY : part_col(hue + 60, f ? 255 : 170));
        }
    }
    cv_blit(0, 32);
}

/* the lanes: the bar now as the engine will play it (ps_lane), a step a cell in fours (the beats): a note a block,
 * its height its weight (the line: its pitch, a bar of a piano roll), a rest a dot on the line. The step playing is
 * white, a moment brighter as it sounds; the rest of the bar stays as it is (no trail). The page's lane amber, the
 * others grey, a muted one dark */
static void draw_lanes(uint32_t now)
{
    uint32_t tick = ps_ui.tick ? ps_ui.tick - 1u : 0u;
    int32_t i, range = ps_line_range();
    int focus = page_lane(ui.page), shed_now = ps_shedding(), b_gone = shed_now && !plat_cpu2_on();   /* (B kept
                                                         * lighter on two cores: the events render on the second) */
    uint8_t st[24];
    static const int8_t ROW_LANE[NLANE] = {LANE_KICK, LANE_BASS, LANE_PERC, LANE_EVENTS, LANE_LINE};   /* (as the
                                                                                                  * sounds' pages) */
    int32_t row;
    cv_begin(240, 148, C_BLACK);
    for (row = 0; row < NLANE; row++) {
        int32_t lane = ROW_LANE[row], y = 4 + row * 21, base = y + 15, n = ps_lane((int)lane, st), per = n / 4;
        int f = lane == focus, muted = ps_ui.muted >> lane & 1u;   /* (the lanes in the parts' order) */
        int32_t cur = ps_playing() ? (int32_t)(n == 24 ? tick / 4u % 24u : tick / 6u % 16u) : -1;
        int flare = now - ui.struck_at[lane] < 90u;
        int32_t v = f ? 255 : 210;           /* the page's lane brightest */
        cv_text(8, y + 3, &FONT_XS, LANE_NAME[lane], muted ? C_LINE : part_txt(LANE_HUE[lane], f ? 255 : 210));
        for (i = 0; i < n; i++) {
            int32_t x = 62 + i * (n == 24 ? 20 : 30) / 3 + i / per * 2, w = n == 24 ? 5 : 8;
            int here = i == cur;
            /* along the bar the hue shades on, a little each step */
            uint16_t c = here ? (muted ? C_GRAY : C_WHITE) : muted ? C_LINE : part_col(LANE_HUE[lane] + i * 96 / per, v);
            if (!st[i]) {
                cv_rect(x, base - 1, w, 1, here ? C_GRAY : muted ? C_LINE : part_col(LANE_HUE[lane] + i * 96 / per, 55));
            } else if (lane == LANE_LINE) {  /* (B's, where A rests: dimmer, thinner; lighter, grey: not heard) */
                int b = st[i] >> 7, h = ((st[i] & 0x7F) - 1) * 11 / (range > 0 ? range : 1);
                cv_rect(x, base - 3 - (h > 11 ? 11 : h), w, b ? 2 : 3,
                        b && (!here || b_gone) ? (muted || b_gone ? C_LINE : part_col(LANE_HUE[lane] + i * 96 / per, f ? 150 : 110)) : c);
            } else {
                int32_t h = st[i] == 1 ? 5 : st[i] == 2 ? 9 : 13;
                if (here && flare && !muted)
                    h += 2;
                cv_rect(x, base - h, w, h, c);
            }
        }
    }
    {   /* the phrase's eight bars; in a break, its bars (eight shown, then counting on); in a build, its bars */
        int sec = ps_ui.section, sb = ps_ui.sec_bar, nb = sec == SEC_BUILD && ps_ui.sec_len ? ps_ui.sec_len : 8,
            inph = sec == SEC_BREAK ? sb % 8 : sb;
        static const char *const SEC_NAME[3] = {"PHRASE", "BREAK", "BUILD"};
        cv_text(8, 112, &FONT_XS, SEC_NAME[clamp(sec, 0, 2)], sec == SEC_MAIN ? C_GRAY : C_WHITE);
        for (i = 0; i < nb; i++) {           /* a bar a hue round the circle; the one playing lit, the rest faint */
            int now_bar = i == inph && ps_playing();
            cv_rect(62 + i * (168 / nb), now_bar ? 114 : 116, 168 / nb - 4, now_bar ? 6 : 3,
                    hsv(HUE_MAGENTA + hue.shift - i * HUE_FULL / nb, hue.sat, now_bar ? 255 : 70));
        }
        if (ps_ui.cued)                      /* a cue waiting for the next bar */
            cv_text(8, 126, &FONT_XS, ps_ui.cued == PS_CUE_DROP ? "DROP >" : ps_ui.cued == PS_CUE_BUILD ? "BUILD >" : "BREAK >",
                    C_WHITE);
        if (shed_now)                        /* lighter: the render near its time, some of the rest not heard (on one
                                              * core LINE 2 too) */
            cv_text(ps_ui.cued ? 62 : 8, 126, &FONT_XS, "LIGHTER", C_HI);
    }
    {   /* a key's event, named at the right; the rhythm a black key holds, named left of it */
        int32_t xr = 236;
        if (ui.thrown_at && now - ui.thrown_at < 900u && ui.thrown_type >= 0) {
            const char *n = ps_event_name(ui.thrown_type);
            int32_t w = text_w(&FONT_B, n);
            cv_rect(xr - w - 12, 126, w + 8, 20, C_LINE);
            cv_text(xr - w - 8, 128, &FONT_B, n, C_WHITE);
            xr -= w + 16;
        }
        if (ps_rhythm() >= 0 && !grid_mode()) {
            const char *n = ps_rhythm_name(ps_rhythm());
            int32_t w = text_w(&FONT_B, n);
            cv_rect(xr - w - 12, 126, w + 8, 20, C_LINE);
            cv_text(xr - w - 8, 128, &FONT_B, n, part_txt(LANE_HUE[LANE_EVENTS], 255));
        }
    }
    cv_blit(0, 32);
}

/* the rule over the knobs (after HYP-1's): at its left what needs saying (GLOBAL with something unsaved: SAVE keeps
 * it), else on a part's page its type (ALGORITHM chooses it; MAIN's kit: nothing here, what it changed a moment
 * over the header as it lands); at its right the page's name, then a short bar a page,
 * the one shown lit, its button's other pages a little brighter */
static void draw_rule(void)
{
    const char *ctx = 0, *name = PAGE_NAME[ui.page];
    static char rec_t[16];
    int32_t xd = 231 - NPAGE * 5, xt = xd - 6 - text_w(&FONT_XS, name), xs = 0, i;
    int au_rule = 0;
    if (ps_rec_state() == 1)
        ctx = "REC: NEXT BAR";
    else if (ps_rec_state() == 2) {          /* taking: its bar, of its bars */
        int of, b = ps_rec_bar(&of);
        memcpy(rec_t, "REC: BAR 1/4", 13);
        rec_t[9] = (char)('0' + (b > 9 ? 9 : b));
        rec_t[11] = (char)('0' + of);
        ctx = rec_t;
    }
    else if (ui.page == PG_GLOBAL && set_dirty)
        ctx = "SAVE: KEEP IT";
    else if (au.on && (ui.page == PG_MAIN || ui.page == PG_BREAK || ui.page == PG_AUTO))
        ctx = au_text(), au_rule = 1;
    if (ctx)
        xs = cv_text(6, 0, &FONT_XS, ctx, C_AMB) + 6;
    if (au_rule && ps_playing() && !au.closing)   /* (the time's room as wide as it grows: the bar stays put) */
        xs = 6 + text_w(&FONT_XS, au.len == AU_LEN_ENDLESS ? "0:00:00" : "00:00") + 6;
    else if (ui.page == PG_BUILD && ps_ui.section == SEC_BUILD && ps_ui.build_kind > 0) {   /* in a build: this
                                                                                              * one's type and ending */
        xs = cv_text(6, 0, &FONT_XS, "NOW", C_GRAY) + 6;
        xs = cv_text(xs, 0, &FONT_XS, ps_build_name(ps_ui.build_kind), C_HI) + 6;
        xs = cv_text(xs, 0, &FONT_XS, ps_end_name(ps_ui.build_end), C_HI) + 6;
    } else if (ui.page == PG_GROOVE || ui.page == PG_ECHO) {   /* the bass's shape; the echo's kind */
        xs = 6;
        xs = cv_text(xs, 0, &FONT_XS, ui.page == PG_GROOVE ? ps_bass_shape_name(ps_bass_shape_now())
                                                           : ps_echo_kind_name(ps_echo_kind_now()), C_HI) + 6;
    } else if (((ui.page >= PG_KICK && ui.page <= PG_LINE_BS) || ui.page == PG_MIX) && ps_ntypes(algo_part()) > 1) {
        /* a part's page, or MIX's track: its type */
        int part = algo_part();
        xs = 6;
        xs = cv_text(xs, 0, &FONT_XS, ui.page == PG_LINE_B || ui.page == PG_LINE_BS ? ps_line_b_type_name(ps_line_b_type_now())
                                      : ui.page == PG_LINE_SEQ ? ps_line_style_name(ps_line_style_now())
                                                               : ps_type_name(part, ps_type_now(part)),
                     part_txt(PART_HUE[part], 255)) + 6;
        if (ui.page == PG_LINE_SEQ && ps_line_style_now() == 0)   /* AUTO: the one this phrase plays */
            xs = cv_text(xs, 0, &FONT_XS, ps_line_riff_now() ? "> RIFF" : "> SPARSE", C_GRAY) + 6;
    }
    if (au_rule && xt - 6 > xs) {         /* AUTO PLAY's: the line a bar, lit as far as the set has come, a mark at each
                                          * chapter's end */
        float ends[AU_NCH];
        int ne, w = xt - 6 - xs, lit = (int)(au_progress(ends, &ne) * (float)w + 0.5f);
        cv_rect(xs, 5, w, 1, C_LINE);
        if (lit > 0)
            cv_rect(xs, 4, lit, 3, C_AMB);
        for (i = 0; i < ne; i++) {
            int x = xs + (int)(ends[i] * (float)w + 0.5f);
            if (x > xs && x < xs + w - 1)
                cv_rect(x, 3, 1, 5, x < xs + lit ? C_BLACK : C_GRAY);
        }
    } else if (xt - 6 > xs)
        cv_rect(xs, 5, xt - 6 - xs, 1, C_LINE);
    cv_text(xt, 0, &FONT_XS, name, C_HI);
    for (i = 0; i < NPAGE; i++) {
        int cur = i == (int32_t)ui.page, group = PAGE_BTN[i] == PAGE_BTN[ui.page];
        cv_rect(xd + i * 5, cur ? 2 : 3, 3, cur ? 7 : 5, cur ? C_HI : group ? C_GRAY : C_LINE);
    }
}

static void draw_knobs(uint32_t now)
{
    char t[16];
    int32_t i;
    int page = ui.page;
    cv_begin(240, 60, C_BLACK);
    draw_rule();
    for (i = 0; i < 4; i++) {
        int32_t x = 6 + i * 59, w = 52, pos, span;
        int lit = ui.turned_at[i] && now - ui.turned_at[i] < 600u;
        const char *name = knob_name(page, (int)i);
        if (!name[0])
            continue;
        knob_value(page, (int)i, t, &pos, &span);
        cv_text(x, 14, &FONT_XS, name, lit ? C_WHITE : C_GRAY);
        if (text_w(&FONT_B, t) <= w)         /* (a long name: the narrower; longer still, smaller: ANSWER 1/2) */
            cv_text(x, 29, &FONT_B, t, lit ? C_WHITE : C_HI);
        else if (text_w(&FONT_S, t) <= w || text_w(&FONT_XS, t) <= w)
            cv_text(x, 29, text_w(&FONT_S, t) <= w ? &FONT_S : &FONT_XS, t, lit ? C_WHITE : C_HI);
        else
            cv_text(x, 32, &FONT_T, t, lit ? C_WHITE : C_HI);
        cv_rect(x, 51, w, 2, C_LINE);
        if (span > 0) {                      /* the value: a run of hues, from the knob's own */
            int32_t len = w * pos / span, j;
            for (j = 0; j < len; j += 4)
                cv_rect(x + j, 51, len - j < 4 ? len - j : 4, 2,
                        lit ? C_WHITE : hsv(LANE_HUE[i] + hue.shift + j * 12, hue.sat, 255));
        }
    }
    cv_blit(0, 180);
}

static void draw(void)
{
    uint32_t now = plat_ms();
    draw_header(now);
    if (ui.au_show)
        draw_grid();
    else if (ui.page == PG_MIX)
        draw_mix(now);
    else if (grid_mode())
        draw_grid();
    else
        draw_lanes(now);
    draw_knobs(now);
}

/* the logo: the rhino-tiger's face behind (face.h: its bands of colour turning outward, a band a sixteenth at the
 * tempo, each step landing quick and settling; its eyes gold, its whiskers white; the rest dimmer once the characters are on), 犀
 * over 虎 large on it (logo.h: LOGO_PX square, their edges smooth, a dark ring round them, a rainbow downwards: magenta
 * to acid green), and across the middle a band, RHINOTIGER in it. At boot they come one by one, LOGO_STEP ms apart
 * (the face alone, then the characters on it, then the band), and all of them stay LOGO_HOLD ms. Drawn in two parts
 * (the canvas holds 240 x 144): rows 0..103, 104..239 (the band whole in the second) */
#define LOGO_X (120 - LOGO_PX / 2)
#define LOGO_Y(ch) ((240 - 2 * LOGO_PX - 4) / 2 + (ch) * (LOGO_PX + 4))
#define LOGO_BAND 106                    /* the band's top; 28 rows */
enum { LOGO_FACE = 1, LOGO_CHARS = 2, LOGO_NAME = 4, LOGO_ALL = 7 };
#define LOGO_STEP 500u
#define LOGO_HOLD 1400u
static void cv_mix(int32_t x, int32_t y, uint16_t c, uint32_t a)   /* c over what is there, a of 15 */
{
    uint32_t i, o, r, g, b;
    y += cv_oy;
    if (!a || (uint32_t)x >= cv_w || y < cv_y0 || y >= cv_y1)
        return;
    i = (uint32_t)y * cv_w + (uint32_t)x;
    o = swap16(cv_px[i]);
    r = ((o >> 11) * (15u - a) + (uint32_t)(c >> 11) * a) / 15u;
    g = (((o >> 5) & 63u) * (15u - a) + ((uint32_t)(c >> 5) & 63u) * a) / 15u;
    b = ((o & 31u) * (15u - a) + ((uint32_t)c & 31u) * a) / 15u;
    cv_px[i] = swap16(r << 11 | g << 5 | b);
}
static void draw_logo(uint32_t layers, uint32_t ms)   /* ms: since the logo began */
{
    static const int32_t PART[3] = {0, 104, 240};
    static uint16_t lut[256];
    int32_t pt, y, x;
    hsv_raw = 1;
    if (layers & LOGO_FACE) {                /* the face's colours now: a band's hue, less the flow; its levels */
        uint32_t e16 = ms * ps_bpm() * 4u, n = e16 / 60000u;   /* (sixteenths gone by, and how far into this one) */
        float f = (float)(e16 % 60000u) / 60000.0f, e = 1.0f - (1.0f - f) * (1.0f - f) * (1.0f - f);
        int32_t flow = (int32_t)(((float)(n % FACE_TURN) + e) * (float)HUE_FULL / (float)FACE_TURN);
        int32_t dim = layers & LOGO_CHARS ? 13 : 17, b, l;
#if ROCKET_HITIGER || ROCKET_R10
        static const int16_t UA_HUE[3] = {1280, 420, 820};   /* FM1010010: acid magenta, acid green, cyan */
#else
        static const int16_t UA_HUE[3] = {0, 232, 968};   /* ROCKET TIGER: the embroidery's red, yellow, blue */
#endif
        uint32_t step = (uint32_t)(flow * FACE_TURN / HUE_FULL);   /* (the colours step outward a band a sixteenth) */
        for (b = 0; b < 16; b++)
            for (l = 0; l < 16; l++)
                lut[b << 4 | l] = !l ? RGB(0, 0, 0)
                                : b == 15 ? hsv(HUE_GOLD, 200, l * 17)   /* (the gold: never dimmed) */
                                : b == 14 ? hsv(0, 235, l * (dim + 2))   /* (the star's outline: red) */
                                : hsv(UA_HUE[((uint32_t)b + FACE_TURN * 3u - step % (FACE_TURN * 3u)) % 3u], 225, l * dim);
    }
    for (pt = 0; pt < 2; pt++) {
        int32_t y0 = PART[pt], h = PART[pt + 1] - y0;
        cv_begin(240, (uint32_t)h, RGB(0, 0, 0));
        if (layers & LOGO_FACE)
            for (y = 0; y < h; y++) {
                const uint8_t *row = FACE + (uint32_t)(y0 + y) * FACE_W;
                for (x = 0; x < 240; x++)
                    if (row[x])
                        cv_pset(x, y, lut[row[x]]);
            }
        if (layers & LOGO_CHARS) {           /* the characters: their ring, then them, over what is there */
            uint32_t i = 0, n = 0, v = 0, p, row = 0xFFFFFFFFu;
            uint16_t col = 0;
            for (p = 0; p < 2u * LOGO_PX * LOGO_PX; p++) {
                uint32_t c2, q, dy, dx;
                int32_t sy;
                if (!n) {
                    v = LOGO_RLE[i];
                    n = LOGO_RLE[i + 1];
                    i += 2;
                }
                n--;
                if (!v)
                    continue;
                c2 = p / (LOGO_PX * LOGO_PX);
                q = p % (LOGO_PX * LOGO_PX);
                dy = q / LOGO_PX;
                dx = q % LOGO_PX;
                sy = LOGO_Y((int32_t)c2) + (int32_t)dy - y0;
                if (sy < 0 || sy >= h)
                    continue;
                if (c2 * LOGO_PX + dy != row) {   /* a row's hue */
                    row = c2 * LOGO_PX + dy;
                    col = c2 ? hsv(208 + (int32_t)dy / 6, 255, 255)   /* ROCKET TIGER: ТИ blue over ГР yellow */
                             : hsv_lift(HUE_BLUE - 30 + (int32_t)dy / 4, 235, 255, 90);
                }
                cv_mix(LOGO_X + (int32_t)dx, sy, RGB(0, 0, 0), v & 15u);
                cv_mix(LOGO_X + (int32_t)dx, sy, col, v >> 4);
            }
        }
        if (pt == 1 && (layers & LOGO_NAME)) {   /* the band: black, a rainbow's edge above and below, the name in it */
#if ROCKET_HITIGER || ROCKET_R10   /* FM1010010 (R in binary after FM1): FM1 white, the code in acid, magenta to green */
            int32_t by = LOGO_BAND - y0, tw = text_w(&FONT_M, "FM1010010");
            cv_rect(0, by, 240, 28, RGB(0, 0, 0));
            cv_rect(0, by, 240, 2, hsv(1280, 255, 255));
            cv_rect(0, by + 26, 240, 2, hsv(420, 255, 255));
            x = text_rainbow((240 - tw) / 2, by + 3, &FONT_M, "FM1", 0, 0, 0, 255);
            text_rainbow(x, by + 3, &FONT_M, "010010", 1280, -150, 255, 255);
#else
            int32_t by = LOGO_BAND - y0, tw = text_w(&FONT_M, ROCKET_PUMA ? "ROCKET PUMA" : "ROCKET TIGER");   /* blue over yellow */
            cv_rect(0, by, 240, 28, RGB(0, 0, 0));
            cv_rect(0, by, 240, 2, hsv(HUE_BLUE - 20, 255, 255));
            cv_rect(0, by + 26, 240, 2, hsv(220, 255, 255));
            x = text_rainbow((240 - tw) / 2, by + 3, &FONT_M, "ROCKET ", HUE_BLUE - 40, 0, 200, 255);
            text_rainbow(x, by + 3, &FONT_M, ROCKET_PUMA ? "PUMA" : "TIGER", 224, 0, 255, 255);
#endif
        }
        cv_blit(0, (uint32_t)y0);
    }
    hsv_raw = 0;
}

#ifdef APP_SPLASH
static uint8_t splashed;                 /* the device's splash showed the face already (through the boot's waits) */
void app_splash(void)
{
    draw_logo(LOGO_FACE, 0);
    splashed = 1;
}
#endif

void app_ui_init(void)
{
    uint32_t skip = 0;
#ifdef APP_SPLASH
    if (splashed) {                          /* the face stood through the boot (half a second or more): on with the next */
        splashed = 0;
        skip = LOGO_STEP;
    }
#endif
#if ROCKET_HITIGER || ROCKET_R10
    ui.logo_layers = skip ? LOGO_FACE | LOGO_NAME : LOGO_FACE;   /* (FM1010010: no big letters, the name's band) */
#elif ROCKET_PUMA
    ui.logo_layers = LOGO_FACE;              /* (PUMA: the ornament alone, no name) */
#else
    ui.logo_layers = skip ? LOGO_FACE | LOGO_CHARS : LOGO_FACE;
#endif
    draw_logo(ui.logo_layers, skip);         /* (the host: no splash, the face first here) */
    ui.logo_at = plat_ms() - skip;
    ui.last_draw = plat_ms();
    ui.logo_until = ui.logo_at + 2u * LOGO_STEP + LOGO_HOLD;
    ui.thrown_type = -1;
    ui.redraw = 1;
}

void app_frame(void)
{
    uint32_t now = plat_ms();
#ifdef PLAT_HOST
    if (host_jitter)
        host_skew ^= 1u;
#endif
    input();
    au_tick();
    au_see();
    ann_tick(now);
    marks_update();
    hue_update();
    if (ui.msg_until && now >= ui.msg_until) {
        ui.msg_until = 0;
        ui.redraw = 1;
    }
    {   /* lighter, or not, or once more: shown at once (LIGHTER under the lanes, GLOBAL's K3 and K4) */
        static uint32_t shown;
        uint32_t st = shed_n << 2 | (uint32_t)plat_cpu2_on() << 1 | (uint32_t)ps_shedding();   /* (and one core: 1 CORE) */
        if (st != shown) {
            shown = st;
            ui.redraw = 1;
        }
    }
    if (now - cpu_peak_at >= 3000u) {    /* CPU's peak: the last 3 seconds' */
        cpu_peak_at = now;
        cpu_peak_shown = cpu_peak;
        cpu_peak = 0;
        if (ui.page == PG_GLOBAL)
            ui.redraw = 1;
    }
    if (ui.world_until && now >= ui.world_until) {
        ui.world_until = 0;
        ui.redraw = 1;
    }
    uint32_t shed = shed_at;             /* (the interrupt sets it, maybe after this frame began: ages as signed) */
    if (shed && (int32_t)(plat_ms() - shed) > 8000) {   /* lighter no more */
        if (shed_at == shed) {
            shed_at = 0;
            ps_shed(0);
        }
    }
    if (ui.logo_until) {                     /* the logo, a moment more: its layers one by one */
        if ((int32_t)(now - ui.logo_until) < 0) {
            uint32_t el = now - ui.logo_at,
#if ROCKET_HITIGER || ROCKET_R10
                     want = el >= LOGO_STEP ? LOGO_FACE | LOGO_NAME : LOGO_FACE;
#elif ROCKET_PUMA
                     want = LOGO_FACE;
#else
                     want = el >= 2u * LOGO_STEP ? LOGO_ALL : el >= LOGO_STEP ? LOGO_FACE | LOGO_CHARS : LOGO_FACE;
#endif
            if (want != ui.logo_layers || now - ui.last_draw >= 33u) {   /* (its colours turning: ~30 a second) */
                ui.logo_layers = (uint8_t)want;
                ui.last_draw = now;
                draw_logo(want, el);
            }
            return;
        }
        ui.logo_until = 0;
        boot_hold = 0;                       /* the logo whole and gone: the play begins */
        lcd_fill(0, 0, 240, 240, C_BLACK);
        ui.redraw = 1;
    }
    if (ui.redraw || now - ui.last_draw >= 33u) {   /* the lanes move: about 30 frames a second */
        ui.redraw = 0;
        ui.last_draw = now;
        draw();
    }
}

#ifdef PLAT_HOST
int app_expect(const char *what, int *got)
{
    if (!strcmp(what, "world"))
        *got = ps_world_now();
    else if (!strcmp(what, "page"))          /* 0 MAIN .. 8 EVENTS, 9 ATMOS, 10 LINE .. 13 LINE 2 SOUND, 14 MIX, 15 ECHO, 16 GLOBAL (PG_*) */
        *got = ui.page;
    else if (!strcmp(what, "bar"))           /* bars since PLAY */
        *got = ps_bar();
    else if (!strcmp(what, "playing"))
        *got = ps_playing();
    else if (!strcmp(what, "held"))          /* the boot's logo: the engine held, silent */
        *got = boot_hold;
    else if (!strcmp(what, "dirty"))
        *got = set_dirty;
    else if (!strcmp(what, "section"))       /* 0 the groove, 1 a break, 2 a build */
        *got = ps_section();
    else if (!strcmp(what, "drops"))
        *got = ps_ui.drops;
    else if (!strcmp(what, "colour"))        /* the bass's colour, 0..3 */
        *got = ps_colour_now();
    else if (!strcmp(what, "line_type"))     /* the line's type, 0.. (ps_ntypes) */
        *got = ps_type_now(PART_LINE);
    else if (!strcmp(what, "line_style"))    /* LINE SEQ's ALGORITHM: 0 AUTO, 1 SPARSE, 2 RIFF */
        *got = ps_line_style_now();
    else if (!strcmp(what, "line_riff"))     /* the line a riff now */
        *got = ps_stat(20);
    else if (!strcmp(what, "style_now"))     /* the line's style now (AUTO's chosen: 1 SPARSE, 2 RIFF) */
        *got = ps_stat(23);
    else if (!strcmp(what, "riff_holds"))    /* the riff's held notes (whether it plays or not) */
        *got = ps_stat(24);
    else if (!strcmp(what, "riff_jumps"))    /* the riff's steps on jumping off the pedal (whether it plays or not) */
        *got = ps_stat(21);
    else if (!strcmp(what, "riff_doubles"))  /* its steps on doubled, 32nds */
        *got = ps_stat(22);
    else if (!strcmp(what, "lb_type"))       /* the line's second voice's (LINE 2's ALGORITHM) */
        *got = ps_line_b_type_now();
    else if (!strcmp(what, "lb_on"))         /* its steps on now, of the 32 */
        *got = ps_stat(15);
    else if (!strcmp(what, "lb_mode"))       /* its way now (AUTO's chosen: 0 OFF, 2 FILL, 3 ANSWER 1/2, 4 ANSWER 1, 5 ANSWER 2, 6 ANSWER 4, 7 CANON) */
        *got = ps_stat(16);
    else if (!strcmp(what, "lb_notes"))      /* its notes so far */
        *got = ps_stat(17);
    else if (!strcmp(what, "lb_both"))       /* the steps both voices sound on now */
        *got = ps_stat(18);
    else if (!strcmp(what, "la_on"))         /* the line's first voice's steps on now, as the second's way lets them */
        *got = ps_stat(19);
    else if (!strcmp(what, "events_type"))   /* the events' type, 0.. (ps_ntypes) */
        *got = ps_type_now(PART_EVENTS);
    else if (!strcmp(what, "atmos_type"))    /* the atmos's type, 0.. (ps_ntypes) */
        *got = ps_type_now(PART_ATMOS);
    else if (!strcmp(what, "perc_type"))     /* the percussion's type, 0.. (ps_ntypes) */
        *got = ps_type_now(PART_PERC);
    else if (!strcmp(what, "kick_type"))     /* the kick's type, 0.. (ps_ntypes) */
        *got = ps_type_now(PART_KICK);
    else if (!strcmp(what, "rhythm"))        /* the black key held whose rhythm leads (-1: none) */
        *got = ps_rhythm();
    else if (!strcmp(what, "throws"))        /* the keys' throws so far */
        *got = (int)ps_ui.hits[HIT_THROW];
    else if (!strcmp(what, "auto"))          /* breaks on their own (BREAKS above 0) */
        *got = set.par[P_BREAKS] > 0;
    else if (!strcmp(what, "build"))         /* the latest build's kind (PS_BUILD_*; 0 none yet) */
        *got = ps_ui.build_kind;
    else if (!strcmp(what, "shape"))         /* the bass's shape held (GROOVE's ALGORITHM; 0 AUTO) */
        *got = ps_bass_shape_now();
    else if (!strcmp(what, "echo_kind"))     /* the echo's kind (ECHO's ALGORITHM) */
        *got = ps_echo_kind_now();
    else if (!strcmp(what, "buildset"))      /* the type BUILD's K1 chose (0 AUTO) */
        *got = ps_build_kind_now();
    else if (!strcmp(what, "end"))           /* the latest build's ending (PS_END_*; 0 none yet) */
        *got = ps_ui.build_end;
    else if (!strcmp(what, "endset"))        /* the ending BUILD's K2 chose (0 AUTO) */
        *got = ps_build_end_now();
    else if (!strcmp(what, "take"))          /* the throws in the keys' loop */
        *got = ps_take();
    else if (!strcmp(what, "rec"))           /* REC: 0, 1 armed (the next bar), 2 taking */
        *got = ps_rec_state();
    else if (!strcmp(what, "autoplay"))      /* AUTO PLAY on */
        *got = au.on;
    else if (!strcmp(what, "chapter"))       /* its chapter, 0.. */
        *got = au.cur;
    else if (!strcmp(what, "auto_len"))      /* AUTO PLAY's minutes as the settings keep them, 0..3 */
        *got = set.auto_len;
    else if (!strcmp(what, "chapters"))
        *got = au.nch;
    else if (!strcmp(what, "hd_fx"))         /* its hands: its effects, its parts out, its throws so far */
        *got = ps_stat(9);
    else if (!strcmp(what, "hd_out"))
        *got = ps_stat(10);
    else if (!strcmp(what, "hd_throws"))
        *got = ps_stat(12);
    else if (!strcmp(what, "hd_do"))         /* half time (1), a fill (2), a gap (4) of its */
        *got = ps_stat(11);
    else if (!strcmp(what, "keys_lit"))      /* the keys lit, 1 << 0..26 */
        *got = (int)ui.klit;
    else if (!strcmp(what, "au_show"))       /* AUTO PLAY's effects on the screen */
        *got = ui.au_show;
    else if (!strcmp(what, "au_flips"))      /* ... and how many times that has switched */
        *got = (int)ui.au_flips;
    else if (!strcmp(what, "atm_ride"))      /* its ride of the atmos's level, x100 (100: none) */
        *got = ps_stat(14);
    else if (!strcmp(what, "perform"))
        *got = set.auto_perf;
    else if (!strcmp(what, "au_min"))        /* its minutes */
        *got = (int)(au.total + au.min);
    else if (!strcmp(what, "root"))
        *got = ps_root();
    else if (!strcmp(what, "setworld"))      /* the world as the settings keep it */
        *got = set.world;
    else if (!strcmp(what, "lines"))         /* the line's notes so far */
        *got = (int)ps_ui.hits[HIT_LINE];
    else if (!strcmp(what, "gap"))           /* GAP: 1 its beat silent now, 2 cued */
        *got = ps_stat(8) & 3;
    else if (!strcmp(what, "half"))          /* HALF held (the engine's) */
        *got = ps_stat(8) >> 2 & 1;
    else if (!strcmp(what, "kick_steps")) {  /* the kick's steps in the bar now (the lanes' plan) */
        uint8_t st[24];
        int n = ps_lane(LANE_KICK, st), k, c = 0;
        for (k = 0; k < n; k++)
            c += st[k] != 0;
        *got = c;
    } else if (!strcmp(what, "out"))           /* the parts out while a black key is held, 1 << PART_* (the engine's) */
        *got = ps_stat(7);
    else if (!strcmp(what, "muted"))         /* the parts muted, 1 << PART_* (the engine's) */
        *got = ps_ui.muted;
    else if (!strcmp(what, "fx"))            /* the grid's effects held, 1 << id */
        *got = pf.fx_held;
    else if (!strcmp(what, "lights"))
        *got = set.lights;
    else if (!strcmp(what, "bpm"))
        *got = ps_bpm();
    else if (!strcmp(what, "events"))        /* events begun */
        *got = ps_stat(0);
    else if (!strcmp(what, "thrown"))        /* thrown by the keys and remembered (up to 8) */
        *got = ps_stat(1);
    else if (!strcmp(what, "ev_long"))       /* the events sounding drawn out (LONG's, RISER's, DOWN's) */
        *got = ps_stat(30);
    else if (!strcmp(what, "thrown_type"))
        *got = ps_stat(2);
    else if (!strncmp(what, "meter", 5))     /* meterN: part N's peak, held (psy.h), 0..255 */
        *got = ps_ui.meter[atoi(what + 5) % NPART];
    else if (!strcmp(what, "track"))         /* MIX's track (K1): 0..5 (KICK BASS PERC EVENTS ATMOS LINE) */
        *got = mix_track;
    else if (!strcmp(what, "kits"))          /* kits taken (MAIN's ALGORITHM) */
        *got = ps_ui.kits;
    else if (!strcmp(what, "kit_parts"))     /* the parts the latest changed, 1 << PART_* */
        *got = ps_ui.kit_parts;
    else if (!strcmp(what, "kit_shape"))     /* the kit's shape over AUTO's now (0: none) */
        *got = ps_ui.kit_shape;
    else if (!strcmp(what, "kit_n")) {       /* how many parts the latest changed */
        uint32_t m = ps_ui.kit_parts;
        *got = 0;
        for (; m; m &= m - 1u)
            ++*got;
    } else if (!strcmp(what, "bass_type"))     /* the bass's type (its colour), 0..3 */
        *got = ps_type_now(PART_BASS);
    else if (!strcmp(what, "phrases"))       /* the line's phrases drawn whole */
        *got = ps_stat(3);
    else if (!strcmp(what, "line_on"))       /* the line's steps on now, of 32 */
        *got = ps_stat(4);
    else if (!strcmp(what, "line_top"))      /* its highest note now, over the register */
        *got = ps_stat(5);
    else if (!strcmp(what, "line_slides"))   /* its steps sliding now */
        *got = ps_stat(6);
    else if (!strncmp(what, "param", 5))     /* paramN: parameter N (psy.h P_*) as the app keeps it */
        *got = set.par[atoi(what + 5) % P_NPARAMS];
    else if (!strncmp(what, "engine", 6))    /* engineN: as the engine has it */
        *got = ps_get(atoi(what + 6));
    else
        return 0;
    return 1;
}
#endif
