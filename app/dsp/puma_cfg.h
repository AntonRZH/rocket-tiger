/* SPDX-License-Identifier: GPL-3.0-only */
/* ROCKET: 0 builds ROCKET TIGER; tools/make_puma.py writes 1 here in its copy of app/ for ROCKET PUMA (the user's songs,
 * from FM1 Pocket's composer) */
#define ROCKET_PUMA 0
/* ROCKET HITIGER (tools/make_puma.py hitiger): ROCKET PUMA's songs block, one tempo, and the hi-tech engine's own: the bass
 * turning on every beat, the roots' progressions, the stab before the kick, the break keeping the bass, the kick's fills,
 * the acid voice. 1 in its copy */
#ifndef ROCKET_HITIGER
#define ROCKET_HITIGER 0
#endif
/* FM1010010 (tools/make_puma.py hitiger): ROCKET PUMA as it is (its bass and kick), the melody on two tracks (LINE and
 * LINE 2 by turns, high and low, or doubled), each bubbling (a resonant band on an LFO) or folded, a touch softer; the
 * events quieter and rarer; the melody alone sinking into its echo when its knobs rest. 1 in its copy */
#ifndef ROCKET_R10
#define ROCKET_R10 0
#endif
