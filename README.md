# ROCKET TIGER

Український генеративний псай-транс для M-VAVE FM-1 на основі [RhinoTiger](https://github.com/hacha/rhinotiger) (hacha, GPL-3.0).
Ukrainian generative psytrance for the M-VAVE FM-1, built on hacha's RhinoTiger.

![ROCKET TIGER](docs/rocket-logo.png) ![VERTEP](docs/rocket-vertep.png)

- **Заставка:** вишиванка з восьмикутною зіркою (хрестиком, кольори біжать назовні), «ТИ / ГР» синім і жовтим, смуга ROCKET TIGER.
- **Тема UA:** увесь екран у синьому й жовтому (GLOBAL → Theme; за замовчуванням).
- **Вісім українських світів:** POLISSIA, CHORNOZEM, KHOLODNYI YAR, VERTEP, DNIPRO, TRYPILLIA, ZHAR-PTYTSIA, HOPAK — лінія й риф ходять українським дорійським ладом, гармонічним мінором або фригійським домінантним.
- **Пісні як риф:** риф стає першим тактом пісні шістнадцятими. VERTEP (60 % фраз): «Щедрик», «Нова радість стала», «Коляд, коляд, колядниця», «Щедрівочка»; ZHAR-PTYTSIA (35 %): «Щедрик», «Ой сивая та й зозуленька», «Подоляночка»; POLISSIA (30 %): «Подоляночка», «Ой сивая»; HOPAK (30 %): «Колядниця», «Нова радість».
- **ROCKET PUMA:** той самий двигун грає пісні, написані в композиторі FM1 Pocket: кожна пісня прив'язана до світу (аранжування: звук, темп, грув) і звучить як лінія, як риф (перший такт) або по черзі. Для початку вісім українських пісень, по одній на світ. Збирається разом з TIGER (`tools/make_puma.py` → `rocket_puma-1.N.fwsc`).
- Власна ідентичність пакета (`FM-1_3802…`), файли `rocket_tiger-1.N.fwsc`; збірка `.github/workflows/rocket.yml` → реліз `build-N`.
- Генератори: `tools/ornament.py` (вишиванка), `tools/ua_logo.py` (літери). Тести хоста: `./test.sh` (усі проходять).

Сайт проєкту: https://fm1.efc.com.ua/

---

# RhinoTiger（犀虎）

![RhinoTiger](app/docs/img/screen-logo.png)

A generative psytrance firmware for the M-VAVE FM-1, from dark psy to hi-tech. It plays by itself; you steer it.

A kick, a rolling FM bass, percussion, a repeating line, one-shot sounds and a held atmosphere play on a grid of
sixteenths, in eight worlds. You steer with four macro knobs and a mix with mutes; the keys throw one-shot sounds into the
music, or play sixteen effects over it; AUTO PLAY plays a whole set by itself. The manual:
[app/docs/MANUAL.md](app/docs/MANUAL.md) (日本語: [app/docs/MANUAL.ja.md](app/docs/MANUAL.ja.md)); the site, to try it in
the browser and install it: https://hacha.github.io/rhinotiger/

It reads nothing another firmware saved (projects, presets, samples), and that may not be there when you go back to
it: back it up first.

## Controls

| Control | Does |
|---|---|
| SELECT | turns through the 16 pages, MAIN to GLOBAL |
| HOME | MAIN: the four macros Energy, Detail, Dark, Drift; again: GROOVE (Tempo, Root, Fills, Sit out) |
| SEQ | BREAK (Breaks, Length, Gap, Morph); again: BUILD (type, ending, length); again: AUTO (AUTO PLAY, Minutes, Seed, Perform) |
| SEL | KICK (Tune, Drive, Punch, Decay); again: BASS (Bite, Decay, Length, Drive) |
| ENV | PERC (Hats, Open, Clap, Tone); again: EVENTS (Density, Runs, Pitch, Spread) |
| LFO | LINE (Bite, Decay, Length, Drive); again: LINE SEQ (on AUTO: Riff, Swap, Density, Mutate; the sparse line and the riff have knobs of their own); again: LINE 2 (Mode, Level, Octave, Density); again: ATMOS (Colour, Air, Motion, Depth). Held on LINE, LINE SEQ or LINE 2: the phrase is drawn anew |
| EDIT | MIX: a part's Level, Send and Mute |
| FX | ECHO (Feedback, Tone, Time, Level); the keys play the effects |
| GLO | GLOBAL (Lights, Theme, CPU); SAVE here keeps everything, held: the defaults |
| PRESETS | the world, from the next bar |
| ALGORITHM | the type of the page's part (on MAIN: the kit; on ECHO: the kind of echo) |
| K1..K4 | the four knobs of the page shown |
| PLAY | plays or rests |
| SAVE | on GLOBAL: keeps everything; elsewhere: calls a break |
| ARP | calls a build, then the drop |
| REC | takes what the keys throw into a loop of up to four bars, from the next bar; held: clears it |
| OCT- / OCT+ | the octave of the keys' sounds, from one down to two up |
| Keys | the 16 white keys throw one sound each; a black key held with one turns it into a rhythm (eighths, triplets, climb, fall, scatter...), or, the three at the right end, plays it once: rising to the next bar (RISER), sinking (DOWN), drawn out (LONG) |
| Keys on ECHO | the white keys are sixteen effects while held (repeats, filters, wash, dub, freeze, reverse, tape, riser, stairs, gate); the black keys mute the six parts, fill, half time, gap, kick and bass out, all back |

Every button glows dim; the one whose page shows is lit.

The eight worlds, picked with PRESETS:

- SWAMP RADIO (145): low and muffled, a soft stuttering bass, a loud atmosphere.
- UNDER THE ROOTS (148): deep and long, a thick low bass, a dark swell.
- COLD SIGNAL (152): cold dark psy, hard short sixteenths, a short line creeping in semitones. The one it starts in.
- RUBBER CIRCUS (156): bouncing, a talking line, gurgles, bars of triplets.
- BLACK UNDERTOW (160): heavy, a distorted bass, a long dragging line, big breaks.
- COPPER NERVE (168): tight, a short metallic repeat, staircases, a ride on the eighths.
- GLASS INSECTS (176): bright hi-tech, clean sixteenths, a bright metallic line, staircases flying left and right.
- CHROME SWARM (186): fast and fine, the densest world, almost no atmosphere in the groove, breaks of only four bars.

## Build

```sh
git submodule update --init --recursive
./build.sh --host                     # host simulator (a C compiler is enough)
./test.sh                             # the host simulator, every script in app/tests (or: ./test.sh basic)
./build.sh --web                      # browser emulator (Emscripten)
./serve.sh [port]                     # serve it on http://localhost:8000/
./site.sh X.Y PKG [--push]            # the site (app/build/site) from a release's package; --push: to gh-pages
./build.sh                            # device package (JieLi toolchain + AC79 SDK)
./install.sh                          # device package, then installed over USB-MIDI (--no-build: as built)
```

## Docs for maintainers

- [docs/autoplay-spec.ja.md](docs/autoplay-spec.ja.md): the AUTO PLAY specification (Japanese).
- [LICENSING.md](LICENSING.md): what is under which licence.

## Licence

GPL-3.0-only (see LICENSE). Built on [fm1-base](https://github.com/charlesvestal/fm1-base) (MPL-2.0) and
felucca-bsp. See LICENSING.md.
