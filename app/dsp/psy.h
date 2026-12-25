/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 hacha */
/* RhinoTiger's engine: the kick and the rolling FM bass sharing the grid, the percussion over them, and the events.
 *
 * STATUS: a sketch. Eight worlds; the kick, the bass (a sixteenth roll, K-B-B-B), the percussion, the line, the events and
 * the atmos, with the parameters the pages turn (four to a page) and the main page's four macros; the sections (a break,
 * its build, the drop), cued or on their own.
 *
 * Threads: ps_render() runs in the audio interrupt. The UI writes the parameters (single halfwords) and posts the
 * keys to a queue the render drains as a block begins; what the render counts for the screen (ps_ui) only the UI
 * reads. Float only, no libm: fastmath.h. */
#pragma once
#include <stdint.h>
#include "puma_cfg.h"

#define PS_SR 44100.0f

#define PS_NWORLD 8
const char *ps_world_name(int w);
void ps_init(void);
void ps_world(int w);                  /* from the next bar */
void ps_play(int on);
void ps_restart(void);                 /* from the top now (a MIDI start while playing) */
void ps_ext_bpm(float bpm);            /* a MIDI clock's tempo over the world's (0: none) */
int ps_playing(void);
int ps_bar(void);                      /* bars since PLAY (the screen, the host's checks) */
void ps_render(float *l, float *r, uint32_t n);   /* stereo, about -1..1 */

/* the parameters (the pages show them four at a time; app.c lays them out). New ones go at the end: a test's
 * "param N" keeps its meaning */
enum { P_ENERGY, P_DETAIL, P_DARK, P_DRIFT,                  /* MAIN: the macros */
       P_TEMPO, P_ROOT, P_FILLS, P_SITOUT,                   /* GROOVE: the world's tempo and root moved; fills; parts sitting out */
       P_KICK_LEVEL, P_KICK_TUNE, P_KICK_DRIVE, P_KICK_PUNCH, /* KICK */
       P_BASS_LEVEL, P_BASS_BITE, P_BASS_LEN, P_BASS_DRIVE,  /* BASS */
       P_PERC_LEVEL, P_HATS, P_HAT_TONE, P_CLAP,             /* PERC */
       P_EV_LEVEL, P_EV_DENSITY, P_EV_RUNS, P_EV_ECHO,       /* EVENTS */
       P_ECHO_LEVEL, P_ECHO_FB, P_ECHO_TONE, P_ECHO_TIME,    /* ECHO */
       P_ATMOS_LEVEL, P_ATMOS_COLOUR, P_ATMOS_AIR, P_ATMOS_WASH,   /* ATMOS */
       P_LINE_LEVEL, P_LINE_DENSITY, P_LINE_LEN, P_LINE_MUTATE,   /* LINE */
       P_BREAKS, P_BREAK_LEN, P_BUILD_LEN, P_GAP,            /* BREAK, BUILD: how often a break comes on its own (0: only
                                                              * cued), its bars, its build's, the bars after a drop */
       P_LINE_RANGE, P_LINE_SLIDE, P_LINE_BITE, P_LINE_DECAY,  /* LINE: how far its notes go, how many slide (its
                                                              * pattern page); its modulation's height, its fall */
       P_PERC_SEND, P_LINE_SEND,                             /* MIX: the percussion's, the line's into the echo (the
                                                              * events' is P_EV_ECHO, the atmos's P_ATMOS_WASH) */
       P_KICK_DECAY, P_BASS_DECAY, P_PERC_OPEN, P_LINE_DRIVE, /* the sounds' pages, where their levels were: the kick's
                                                              * body, how fast the bass's bite closes (its brightness
                                                              * once), the open hat's length, the line driven (0: clean) */
       P_EV_PITCH, P_EV_SPREAD, P_ATMOS_MOTION, P_ATMOS_DEPTH,   /* the events' semitones (-12..12) and how far apart
                                                              * left and right; the atmos's sway, how fast and how deep */
       P_MORPH,                                              /* BREAK's K4: how often the kit changes on its own (a
                                                              * drop's, a long groove's 32-bar block's) */
       P_LB_MODE, P_LB_LEVEL, P_LB_OCT, P_LB_DENSITY,        /* LINE 2: the line's second voice, B, and how it shares
                                                              * the phrase with the first (line.c: OFF, AUTO, FILL,
                                                              * ANSWER half a bar, a bar, 2, 4, CANON); its level, its octave
                                                              * (-1 under A's, 0 A's, 1 over), how many of its notes */
       P_RF_DENSITY, P_RF_MUTATE, P_RF_JUMP, P_RF_HOLD,      /* LINE SEQ on a riff (STYLE): its own Density, Mutate;
                                                              * how it jumps, now and then a note held */
       P_LB_TONE, P_LB_DECAY, P_LB_MOD, P_LB_DRIVE,          /* LINE 2 SOUND: B's from A's (50: as A's): its tone
                                                              * (darker, brighter), its fall and length (shorter,
                                                              * longer), a modulation swinging it (its own: 0 none;
                                                              * low, a wobble on the beat's divisions; high, fast, a
                                                              * buzz), LINE's Drive less or more */
       P_LA_RIFF, P_LA_SWAP, P_LA_DENSITY, P_LA_MUTATE,      /* LINE SEQ on AUTO (STYLE): how often the riff, how
                                                              * often a phrase turns to the other; the line's and the
                                                              * riff's Density and Mutate, less or more (50: as theirs) */
#if ROCKET_HITIGER
       P_HT_PROG, P_HT_TURN, P_HT_OCT, P_HT_STAB,            /* HITIGER: the roots' progression (OFF, E-F#-F, E-G-A, E-D-C,
                                                              * CHROMA), the bass turning on the beats (a semitone up
                                                              * before the kick; over 50, a melody of its own), its
                                                              * octave (LOW, HIGH, by the phrases), the stab before the
                                                              * kick (each beat's last sixteenth) */
       P_AC_LEVEL, P_AC_CUT, P_AC_RES, P_AC_SPLASH,          /* ACID: the acid voice's level, its filter's cutoff and
                                                              * resonance, its splash (how many notes, accents, octave
                                                              * jumps, the echo) */
       P_PL_INST, P_PL_PRESET, P_PL_GLIDE, P_PL_LEVEL,       /* PLAY: what the keys play (EVENTS, LEAD, ACID, ZAP, BASS: the
                                                              * track's key, VOICE: the shouts), the synth's preset, the
                                                              * glide, the keys' synth's level */
       P_SY_WAVE, P_SY_DETUNE, P_SY_FOLD, P_SY_DRIVE,        /* OSC (each a pair either side of the middle): WAVE (left a
                                                              * sub octave in, right FM), DETUNE (left the three saws spread, right spread and breathing on the LFO),
                                                              * FOLD (left the wave folded, right hard sync), DRIVE (left
                                                              * driven, right crushed) */
       P_SY_CUT, P_SY_RES, P_SY_ENV, P_SY_DECAY,             /* FILTER: the keys' synth's cutoff, resonance, ENV (left the
                                                              * filter's envelope, right the pitch's: a zap), the decay */
       P_BD_KICK, P_BD_BASS, P_BD_SYN, P_BD_ACID,            /* BEND 1: each a pair either side of the middle: left FOLD
                                                              * (the wave folded, swelling on a slow LFO), right BUBBLE
                                                              * (a resonant band on an LFO quickening as it goes up) */
       P_XY_X, P_XY_Y, P_XY_MODE, P_XY_AMT,                  /* XY: the pad (the phone's, or these knobs): X, Y, its mode
                                                              * (FILTER, QUAD, PITCH, BUILD), how much */
       P_ST_AGE, P_ST_DEPTH, P_ST_ARC, P_ST_MELODY,          /* STORY: AGE (a part whose knobs rest this many bars sinks
                                                              * into its echo and fades; a turn brings it back: OFF, 16,
                                                              * 32, 64), the long story's DEPTH, its ARC (16 .. 128 bars: up to a peak, down),
                                                              * MELODY (how much the riff takes from the pattern's) */
       P_BD_PERC, P_BD_EV, P_BD_ATMOS, P_BD_LINE,            /* BEND 2: the same for the percussion, the events, the
                                                              * atmos, the line (and LINE 2) */
#endif
#if ROCKET_R10
       P_R10_SPLIT, P_R10_BUBA, P_R10_BUBB, P_R10_AGE,       /* MELODY: SPLIT (the song on LINE alone; by turns, two bars
                                                              * each; high notes on LINE 2; doubled an octave down), the
                                                              * two tracks' BUBBLE (left FOLD, right BUBBLE), AGE (the
                                                              * melody resting this many bars sinks into its echo) */
       P_R10_ACID, P_R10_CUT, P_R10_LFO, P_R10_DEPTH,        /* ACID: the melody through a 303's resonant low-pass (how
                                                              * much, the resonance with it), its cutoff, the LFO moving
                                                              * it (BROKEN: a broken line, a point an 8th .. a bar; STEPS;
                                                              * SAW; in a four-bar pattern), how far */
#endif
       P_NPARAMS };
#if ROCKET_HITIGER
void ps_ht_note(int note, int vel, int on);   /* the keys' (and MIDI's) note to what PLAY plays (MIDI's note number) */
const int8_t *ps_ht_preset(int k);            /* a preset's OSC and FILTER values, eight (WAVE .. DECAY) */
void ps_ht_xy_touch(int on);                  /* the phone's finger on the pad (its tail after) */
void ps_ht_chapter(void);                     /* the story's next chapter (LFO held on ACID, STORY) */
void ps_ht_age(int group, float a);           /* AGE: a group's resting (0 .. 1): the keys' synth, ACID, LINE, EVENTS, ATMOS */
int ps_ht_story(void);                        /* the story's chapter (0..3) and its bar in it: chapter * 1000 + bar */
#endif
#if ROCKET_R10
void ps_r10_age(float a);              /* FM1010010: the melody resting (0 .. 1) */
#endif
typedef struct {
    const char *name;
    int16_t lo, hi, def;
} ps_param_t;
const ps_param_t *ps_param(int p);
void ps_set(int p, int v);
int ps_get(int p);
int ps_bpm(void);                      /* the tempo now (the world's, moved) */
int ps_root(void);                     /* the root now, MIDI note of the bass */
/* AUTO PLAY (app/auto.h): a tempo and a root of its own over the worlds' and the knobs' (0: theirs), and a world and a
 * root taken together as the next drop's bar begins, with two turns of the kit */
void ps_auto_bpm(float bpm);
void ps_auto_root(int note);
void ps_stage(int world, int root);    /* (world < 0: none after all) */
void ps_stage_bar(int world, int root);   /* the same as the next bar begins, a drop or not */
/* and its hands (hands.c): things from a tick to a tick (since PLAY; t1 not in it) beside the player's own: an effect
 * (id: the grid's), parts out (id: 1 << PART_*), half time, a fill (t0 a beat), a gap (t0 a bar's last beat; both a beat long), a throw
 * (id: a white key's sound 0..15, semi over the root's nearest, bite x100), a motif (id: ps_auto_motif's) over and
 * over. A section's change ends them, but PS_AG_BREAK's as a break begins, and PS_AG_DROP's that begin with a drop. */
enum { PS_AG_FX, PS_AG_OUT, PS_AG_HALF, PS_AG_FILL, PS_AG_GAP, PS_AG_THROW, PS_AG_MOTIF, PS_AG_N };
enum { PS_AG_BREAK = 1, PS_AG_DROP = 2 };   /* flag */
typedef struct {
    uint8_t kind, id, flag, bite;
    int8_t semi;
    uint32_t t0, t1;
} ps_ag_t;
void ps_auto_do(const ps_ag_t *g);
void ps_auto_clear(uint32_t kinds);    /* those of some kinds (1 << PS_AG_*) over, now */
void ps_auto_back(int part);           /* a part out of theirs back, now */
#define PS_MOTIF_N 32
typedef struct {
    uint8_t n;
    uint16_t len;                      /* ticks, over and over */
    struct {
        uint16_t pos;                  /* its tick */
        uint8_t snd, bite;
        int8_t semi;
    } e[PS_MOTIF_N];
} ps_motif_t;
ps_motif_t *ps_auto_motif(int *id);    /* one to fill (the last one handed out goes on) */
int ps_world_now(void);                /* the world chosen (the next bar's, if it changes) */
int ps_world_bpm(int w);               /* a world's own */
int ps_world_root(int w);
const char *ps_echo_time_name(int v);  /* P_ECHO_TIME's values */
const char *ps_phase_name(int p, int v);   /* P_BREAKS .. P_GAP's values as the screen says them */

/* the sections: the groove (MAIN), a break (the kick and the bass out, the atmos up), its build (BUILD's bars: a roll
 * and a rising noise), then the drop: everything back on a bar's first beat, a crash, and the bass a shade other than
 * before. A cue acts as the next bar begins: PS_CUE_BREAK (from the groove), PS_CUE_BUILD (from the groove or a break:
 * the build, then the drop), PS_CUE_DROP (the drop now). On their own, now and then (Drift and BREAKS), a break comes
 * as a 32-bar block begins, GAP bars after the last drop at least; it lasts BREAK bars (or the world's), its build
 * BUILD. */
enum { SEC_MAIN, SEC_BREAK, SEC_BUILD };
enum { PS_CUE_BREAK = 1, PS_CUE_DROP, PS_CUE_BUILD };
/* a build's kind (K1 on the BUILD page; AUTO: each build one of them, by the world's leaning, not the last
 * one again): ROLL (the kick and the bass out, a clap rolling quarters, eighths, sixteenths), KICK (the kick rolling
 * so, rising an octave; the bass out), FILTER (the kick on, the perc in from its second quarter, the bass from its
 * half; the rest and the bass thinned from under, the hats harder), TRIPLET (a clap rolling quarters, eighth and
 * sixteenth triplets, rising), STUTTER (the groove on, repeated: a quarter of it, an eighth, a sixteenth, a 32nd),
 * POLY (the kick on dotted eighths against the bar, closing to dotted sixteenths, then sixteenths; the clap on 2 and
 * 4), SINK (the other way: a clap rolling sixteenths, eighths, quarters, falling, the rest closing from above, the
 * riser falling), FAKE (a ROLL, then a drop for a beat, cut short: a bar of the clap's sixteenths, then the drop),
 * HALF (the groove in half time: the kick on 1 and 3, the clap on 3), ACID (the kick out, the bass alone on every
 * sixteenth, an octave up every third, its bite opening and screaming, the hats on the offbeats), STAIRS (the groove
 * on, the bass, the line, the atmos a minor third higher each quarter of it), GATE (the groove on, all of it cut:
 * quarters, eighths, sixteenths, 32nds, the first half of each heard). Each its riser. Taken as the build begins. */
enum { PS_BUILD_AUTO, PS_BUILD_ROLL, PS_BUILD_KICK, PS_BUILD_FILTER, PS_BUILD_TRIP, PS_BUILD_STUTTER, PS_BUILD_POLY,
       PS_BUILD_SINK, PS_BUILD_FAKE, PS_BUILD_HALF, PS_BUILD_ACID, PS_BUILD_STAIRS, PS_BUILD_GATE, PS_NBUILD };
void ps_build_kind(int k);
/* a build's ending (K2 on the BUILD page; AUTO: each build one of them, not the last one again), its
 * last bar (FAKE: before its false drop): BREATH (its last beat silent), RUSH (none: the roll twice as fast through its
 * last beat), VOID (its last bar silent but the riser, its last beat all silent; a 2-bar build: its last two beats),
 * TAPE (the music slowing to a stop over its last two beats), REVERSE (its last beat the one before, backwards), ECHO
 * (its third beat thrown into the echo, its last silent but the echo), PICKUP (its last beat silent but its last
 * sixteenth: the kick and the bass). Taken as the build begins. */
enum { PS_END_AUTO, PS_END_BREATH, PS_END_RUSH, PS_END_VOID, PS_END_TAPE, PS_END_REVERSE, PS_END_ECHO, PS_END_PICKUP,
       PS_NEND };
void ps_build_end(int k);
int ps_build_end_now(void);            /* the one chosen (AUTO or another) */
const char *ps_end_name(int k);
/* the bass's shape (ALGORITHM on GROOVE): AUTO (the world's: K-B-B-B, now and then a gallop, an offbeat, a bar of
 * triplets), or one held: K-B-B-B, GALLOP, OFFBEAT (from the next bar, no triplets) */
enum { PS_SHAPE_AUTO, PS_SHAPE_ROLL, PS_SHAPE_GALLOP, PS_SHAPE_OFF, PS_NSHAPE };
void ps_bass_shape(int k);
int ps_bass_shape_now(void);
const char *ps_bass_shape_name(int k);
/* the echo's kind (ALGORITHM on ECHO): PING-PONG (left, right, in turn), STRAIGHT (both at once, in the middle), TAPE
 * (wavering, darker, a little driven), SMEAR (each repeat blurred more, towards a reverb). Changed by degrees. */
enum { PS_ECHO_PING, PS_ECHO_STRAIGHT, PS_ECHO_TAPE, PS_ECHO_SMEAR, PS_NECHO };
void ps_echo_kind(int k);
int ps_echo_kind_now(void);
const char *ps_echo_kind_name(int k);
int ps_build_kind_now(void);           /* the one chosen (AUTO or another) */
const char *ps_build_name(int k);
void ps_cue(int how);
int ps_section(void);
void ps_shed(int on);                  /* lighter (the render near its time): the atmos one note, the events half their
                                        * voices, no FLANGE */
int ps_shedding(void);
/* the second core's calls (plat_cpu2_run, plat_cpu2_wait, plat_cpu2_on), once it runs (app_init): the atmos renders
 * there a block ahead, the events a block behind (5.8 ms: the keys' throws too), and the lighter render keeps B
 * (LINE 2, without its DRIVE's layer) while it runs. Not given (0, the tools): all on the one */
void ps_cores(int (*run)(void (*fn)(uint32_t), uint32_t arg), int (*wait)(void), int (*on)(void));

/* the bass's colour (its type: PS_NTYPE at most), chosen now (most drops choose another on their own) */
#define PS_NCOLOUR PS_NTYPE
void ps_colour(int c);
int ps_colour_now(void);
/* each part's type (ALGORITHM on its page, or on MIX its track's): a few sounds of it (ps_ntypes, up to PS_NTYPE), 0
 * the world's own. A type takes from a part's next note. The bass's are its colours. */
#define PS_NTYPE 9
void ps_type(int part, int t);
int ps_type_now(int part);
int ps_ntypes(int part);
const char *ps_type_name(int part, int t);
void ps_line_new(void);                /* the line's phrase drawn anew as the next bar begins */
/* the line's second voice, B (LINE 2): its type (ALGORITHM on LINE 2: SAME, A's, then the line's types; PS_NLBTYPE of
 * them), and its MODE's names */
#define PS_NLBTYPE 10
void ps_line_b_type(int t);
int ps_line_b_type_now(void);
const char *ps_line_b_type_name(int t);
#define PS_NLBMODE 8
const char *ps_lb_mode_name(int v);
#define PS_NLSTYLE 3                   /* the line's style (LINE SEQ's ALGORITHM): AUTO (each phrase one), SPARSE (its
                                        * phrase as it was), RIFF (a short cell over and over, line.c: LINE SEQ's knobs then its own) */
void ps_line_style(int v);
int ps_line_style_now(void);
int ps_line_riff_now(void);            /* the line a riff now (RIFF, or AUTO's this phrase): LINE SEQ's knobs its own */
const char *ps_line_style_name(int v);
/* the kit (ALGORITHM on MAIN): turns forward, another type for one part or a few of those heard, as the next bar
 * begins (the turns of a bar together: more, more parts, up to three); the groove one of them (another shape for four
 * bars, GROOVE's staying); back, the kit before (up to eight). ps_ui.kit_parts: bit
 * PS_KIT_GROOVE the groove */
#define PS_KIT_GROOVE 6
void ps_kit(int turns);
void ps_octave(int o);                 /* the keys' events an octave or two up or down (-1..2) */

/* the performance (fx.c): the white keys' grid of sixteen effects, each while held (from the next sixteenth where it
 * takes the music's time), and the parts: muted (a black key tapped, again: back), out while a black key is held, and
 * a fill on the next beat */
#define PS_NFX 16
void ps_fx(int id, int on);
const char *ps_fx_name(int id);
enum { PART_KICK, PART_BASS, PART_PERC, PART_LINE, PART_EVENTS, PART_ATMOS, NPART };
void ps_mute(int part);                /* muted, or back */
void ps_out(int part, int on);         /* out while held */
void ps_fill(void);
void ps_half(int on);                  /* while held (1 .. 0): the kick on 1 and 3, the bass's roll in eighths */
void ps_gap(void);                     /* the last beat to come of a bar (this bar's, or the next's if it has begun)
                                        * silent, all of it */

/* the keys throw events (events.c): key 0..26 (F3..G5), down 1 (value: velocity), 0 up, 2 pressure (value 0..127). A
 * white key is a sound; a black key held, a rhythm for the white keys held with it */
void ps_key(int k, int down, int value);
int ps_stat(int which);                /* 0 events begun, 1 thrown and remembered (up to 8), 2 the latest thrown's type,
                                        * 3 the line's phrases drawn whole; its 32 steps as heard now: 4 on, 5 the
                                        * highest note (over the register), 6 sliding; 7 the parts out
                                        * while a black key is held (1 << PART_*); 8 GAP sounding (1), cued
                                        * (2), HALF held (4); AUTO PLAY's hands: 9 its effects (1 << the grid's), 10 its
                                        * parts out, 11 half time (1), a fill (2), a gap (4) of its now, 12 its throws so
                                        * far, 13 the white keys' sounds it throws just now, 1 << 0..15, 14 its ride of the atmos's level, x100 (its parts out, 10:
                                        * the atmos too while that is under half); the line's second voice (LINE 2):
                                        * 15 its steps on now (of the 32), 16 its way now (AUTO's chosen: 0 OFF, 2
                                        * FILL, 3 ANSWER half a bar, 4 a bar, 5 two, 6 four, 7 CANON), 17 its notes so far, 18 the
                                        * steps both voices sound on now, 19 A's steps on as B's way lets them; 20 the
                                        * line a riff now (LINE SEQ's STYLE), 21 its steps on jumping off the pedal, 22
                                        * its steps on doubled (32nds), 23 its style now (1 SPARSE, 2 RIFF), 24 the riff's
                                        * held notes; 30 the events sounding drawn out (LONG's) */
const char *ps_event_name(int type);
int ps_rhythm(void);                   /* the black key held whose rhythm the white keys throw on (-1: none) */
void ps_rec(int on);                   /* REC: tapped (1), a take of the keys from the next bar, four bars at most (again
                                        * while armed: not; while taking: it ends with that bar), then it loops so long;
                                        * held (0), the loop gone */
int ps_take(void);                     /* the throws in the keys' loop (0: none) */
int ps_rec_state(void);                /* 0, 1 armed (the next bar), 2 taking */
int ps_rec_bar(int *of);               /* taking: its bar (1..), of its bars (4, or fewer once REC ends it) */
const char *ps_rhythm_name(int k);

/* for the screen: the bar now, lane by lane, as it will play (the parts are generated: this is the engine's plan for
 * the bar, not a record). out[i] for each step: 0 none, else 1..3 its weight (soft, middle, strong); for the line, 1 +
 * its note over the register + 2 (so a height). Returns the steps: 16 sixteenths, or 24 (the bass in triplets) */
enum { LANE_KICK, LANE_BASS, LANE_PERC, LANE_LINE, LANE_EVENTS, NLANE };
int ps_lane(int lane, uint8_t out[24]);
int ps_line_range(void);               /* the line's highest note over its register (the screen's scale) */

/* for the screen: what struck, counted (the UI sees a count move), and where the music is */
enum { HIT_KICK, HIT_BASS, HIT_PERC, HIT_EVENT, HIT_THROW, HIT_LINE, NHIT };
typedef struct {
    volatile uint32_t hits[NHIT];
    volatile uint32_t tick;            /* ticks since PLAY (24 a beat) */
    volatile int8_t thrown_type;       /* the latest thrown event's type (-1 none) */
    volatile int8_t sitting_out;       /* the part sitting out this phrase: 0 none, 1 hats, 2 open hat, 3 clap, 4 ride */
    volatile int8_t section;           /* SEC_* */
    volatile int8_t cued;              /* a cue waiting for the next bar: 0 none, else PS_CUE_* */
    volatile uint8_t sec_bar;          /* bars into the section (the groove: into its phrase, 0..7) */
    volatile uint8_t sec_len;          /* a build's bars (else 0) */
    volatile int8_t build_kind;        /* the build's kind, the latest's (PS_BUILD_*, 0 none yet) */
    volatile int8_t build_end;         /* its ending, the latest's (PS_END_*, 0 none yet) */
    volatile uint8_t drops;            /* drops so far (wraps) */
    volatile uint8_t muted;            /* the parts muted (1 << PART_*) */
    volatile uint8_t kits;             /* kits taken (wraps; back too) */
    volatile uint8_t kit_parts;        /* the parts the latest changed (1 << PART_*) */
    volatile uint8_t kit_depth;        /* kits to go back to */
    volatile int8_t kit_shape;         /* the kit's shape over GROOVE's now (PS_SHAPE_*; AUTO: none) */
    volatile uint8_t meter[NPART];     /* each part's peak as heard (its level; muted: none), held and falling back
                                        * ~20 dB in 0.3 s; 255 full scale */
} ps_ui_t;
extern ps_ui_t ps_ui;
#define PS_TPB 24u
