#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""ROCKET PUMA from ROCKET TIGER: a copy of app/ as puma/ with ROCKET_PUMA 1 (dsp/puma_cfg.h), its own identity
(fm1.toml: rocket_puma-X.Y.fwsc, FM-1_3806...), ПУ over МА on the splash, and the songs block (dsp/puma_songs.h) that FM1
Pocket's composer rewrites in the built package: by default eight songs, one for each world, from tools/puma_songs.txt.

  python3 tools/make_puma.py && python3 base/tools/build.py puma --release X.Y     (puma/build/rocket_puma-X.Y.fwsc)
  python3 tools/make_puma.py hitiger && python3 base/tools/build.py hitiger --release X.Y   (ROCKET HITIGER: 200 BPM hi-tech)
"""
import re, shutil, struct, subprocess, sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SONGS, STEPS, REST, TIE = 8, 256, -128, 127
SCALES = {'minor': 0, 'major': 1, 'harmonic': 2, 'dorian': 3, 'phrygian': 4}
BPM = 150
VARIANTS = {   # (the songs, the folder, the build's name, its identity, its splash, its words, the tempo)
    'puma': dict(songs='puma_songs.txt', dst='puma', name='ROCKET_PUMA', prefix='FM-1_3806', usb='ROCKET PUMA FM-1',
                 logo=('ПУ', 'МА'), hitiger=0, r10=0, bpm=150,
                 tagline="ROCKET PUMA: ROCKET TIGER playing your own songs, written in FM1 Pocket's composer",
                 description="ROCKET PUMA: ROCKET TIGER's generative psytrance playing the songs written in FM1 Pocket's composer: each one bound to a world (its arrangement) and played as the line, as the riff, or both by turns. Eight Ukrainian songs to start with."),
    'hitiger': dict(songs='hitiger_songs.txt', dst='hitiger', name='FM1010010', prefix='FM-1_3808', usb='FM1010010',
                    logo=('ХАЙ', 'ТАЙ'), hitiger=0, r10=1, bpm=200,
                    tagline='FM1010010 (R in binary): a hi-tech psytrance synth for live sets, 200 BPM, from ROCKET TIGER',
                    description="FM1010010: ROCKET PUMA at 200 BPM, hi-tech: its bass and kick, eight patterns from one track, the melody on two tracks (by turns, high and low, or doubled), each bubbling on an LFO or folded (MELODY page), the events quieter and rarer, the melody alone sinking into its echo when its knobs rest. FM1 Pocket's composer writes the melodies."),
}
MAGIC = b'RKPUMA-SONGS-001'
WORLDS = ['POLISSIA', 'CHORNOZEM', 'KHOLODNYI YAR', 'VERTEP', 'DNIPRO', 'TRYPILLIA', 'ZHAR-PTYTSIA', 'HOPAK']
MODES = {'LEAD': 0, 'RIFF': 1, 'BOTH': 2}
NAMES = {'C': 0, 'D': 2, 'E': 4, 'F': 5, 'G': 7, 'A': 9, 'B': 11}


def midi(tok):
    m = re.fullmatch(r'([A-G])(#|b)?(-?\d)', tok)
    n = NAMES[m.group(1)] + (1 if m.group(2) == '#' else -1 if m.group(2) == 'b' else 0)
    return n + 12 * (int(m.group(3)) + 1)


def expand(text):  # ( ... )xN repeats
    while True:
        m = re.search(r'\(([^()]*)\)x(\d+)', text)
        if not m:
            return text
        text = text[:m.start()] + ' '.join([m.group(1)] * int(m.group(2))) + text[m.end():]


def parse(path):
    songs, cur, key = [], None, None
    for line in path.read_text(encoding='utf-8').splitlines():
        line = '' if line.lstrip().startswith('#') else line.rstrip()
        if line.strip() == '[song]':
            cur = {'melody': ''}
            songs.append(cur)
            continue
        if cur is None or not line.strip():
            continue
        m = re.match(r'^(\w+)\s*=\s*(.*)$', line.strip())
        if m:
            key = m.group(1)
            cur[key] = m.group(2)
        elif key == 'melody':
            cur['melody'] += ' ' + line.strip()
    out = []
    for s in songs:
        tonic_name, mode = s['key'].split()
        tonic = NAMES[tonic_name[0]] + (1 if tonic_name[1:] == '#' else -1 if tonic_name[1:] == 'b' else 0)
        ref = tonic                                  # (the steps from the song's tonic; the firmware takes its key)
        steps, marks = [], []
        for tok in expand(s['melody']).replace('||', ' BRK ').replace('|', ' ').split():
            if tok == 'BRK':               # (a bar where the song may be broken off: a verse's end, the chorus)
                b = (len(steps) + 15) // 16
                if 0 < b < 256 and b not in marks and len(marks) < 2:
                    marks.append(b)
                continue
            if tok.startswith('[M:'):
                continue
            note, dur = tok.split('/')
            d = int(dur)
            if note == 'R':
                steps += [REST] * d
                continue
            n = midi(note) - 60 - ref
            while n < -5:
                n += 12
            while n > 19:
                n -= 12
            steps += [n] + [TIE] * (d - 1)
        out.append({'name': s['name'], 'world': WORLDS.index(s['world']), 'mode': MODES[s['mode']], 'steps': steps[:STEPS],
                    'key': tonic % 12, 'scale': SCALES[mode], 'marks': marks + [0] * (2 - len(marks))})
    return out


def block(songs, bpm=BPM):
    b = MAGIC + struct.pack('<BBBB', len(songs), bpm, 0, 0)
    for k in range(SONGS):
        if k < len(songs):
            s = songs[k]
            st = s['steps'] + [REST] * (STEPS - len(s['steps']))
            b += s['name'].encode('ascii')[:15].ljust(16, b'\0') + struct.pack('<BBBBBBBB', s['world'], s['mode'], len(s['steps']) & 255, len(s['steps']) >> 8, s['key'], s['scale'], *s.get('marks', [0, 0]))
            b += struct.pack('<%db' % STEPS, *st)
        else:
            b += b'\0' * (16 + 8 + STEPS)
    return b


def main():
    v = VARIANTS[sys.argv[1] if len(sys.argv) > 1 else 'puma']
    songs = parse(ROOT / 'tools' / v['songs'])
    blk = block(songs, v['bpm'])
    dst = ROOT / v['dst']
    if dst.exists():
        shutil.rmtree(dst)
    shutil.copytree(ROOT / 'app', dst, ignore=shutil.ignore_patterns('build'))
    (dst / 'dsp' / 'puma_cfg.h').write_text('/* SPDX-License-Identifier: GPL-3.0-only */\n/* %s (tools/make_puma.py) */\n#define ROCKET_PUMA 1\n#define ROCKET_HITIGER %d\n#define ROCKET_R10 %d\n' % (v['name'], v['hitiger'], v.get('r10', 0)))
    rows = ',\n'.join('    ' + ', '.join('0x%02x' % c for c in blk[i:i + 24]) for i in range(0, len(blk), 24))
    (dst / 'dsp' / 'puma_songs.h').write_text(
        '/* Generated by tools/make_puma.py from tools/%s: the songs FM1 Pocket\'s composer replaces in the\n' % v['songs'] +
        ' * built package (behind the marker RKPUMA-SONGS-001). Not to be edited by hand. */\n'
        '_Static_assert(sizeof(puma_block_t) == %du, "the songs block\'s layout");\n' % len(blk) +
        'static const union { uint8_t b[%d]; puma_block_t p; } PUMA_RAW __attribute__((used, aligned(4))) = {{\n' % len(blk) + rows + '\n}};\n'
        '#define PUMA_BLOCK (PUMA_RAW.p)\n')
    t = (dst / 'fm1.toml').read_text()
    for a, b in [('name = "ROCKET_TIGER"', 'name = "%s"' % v['name']), ('id_prefix = "FM-1_3802"', 'id_prefix = "%s"' % v['prefix']),
                 ('usb_product = "ROCKET TIGER FM-1"', 'usb_product = "%s"' % v['usb'])]:
        assert a in t, a
        t = t.replace(a, b)
    t = re.sub(r'^tagline = .*$', lambda m: 'tagline = "%s"' % v['tagline'].replace('"', "'"), t, flags=re.M)
    t = re.sub(r'^description = .*$', lambda m: 'description = "%s"' % v['description'].replace('"', "'"), t, flags=re.M)
    t = t.replace('screenshot = "app/docs/img/screen-logo.png"', 'screenshot = "docs/img/screen-logo.png"')
    (dst / 'fm1.toml').write_text(t)
    subprocess.run([sys.executable, str(ROOT / 'tools' / 'ua_logo.py'), '-', v['logo'][0], v['logo'][1], str(dst / 'logo.h')], check=True)
    print('%s/: %d songs (%s), the block %d B, %d BPM' % (v['dst'], len(songs), ', '.join(s['name'] for s in songs), len(blk), v['bpm']))


if __name__ == '__main__':
    main()
