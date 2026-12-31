#!/usr/bin/env python3
"""The eight worlds' numbers as app/dsp/psy.c has them, in GROOVE's order (psy.c's GR[]), for FM1 Pocket's GROOVE tab:
   python3 tools/groove_defaults.py > ../fm1_pocket/web/groove_worlds.json"""
import json, re, sys, pathlib
src = (pathlib.Path(__file__).resolve().parent.parent / 'app' / 'dsp' / 'psy.c').read_text()
body = src[src.index('static world_t W[PS_NWORLD] = {'):]
body = body[:body.index('\n};\n')]
body = re.sub(r'/\*.*?\*/', '', body, flags=re.S)
folk = re.search(r'enum \{ (F_[A-Z_, ]+), FOLK_N \}', src).group(1).replace(' ', '').split(',')
gr = src[src.index('static const gf_t GR[] = {'):]
gr = gr[:gr.index('};')]
fields = []
for m in re.finditer(r'GF\((\w+), GT_(\w+)\)|GFA\((\w+), (\d+)\)', gr):
    fields.append((m.group(1), m.group(2)) if m.group(1) else ('%s[%s]' % (m.group(3), m.group(4)), 'U8'))
SCALE = {'0': 0, 'SC_UA_DORIAN': 1, 'SC_HARM_MINOR': 2, 'SC_PHRYG_DOM': 3}
worlds = []
for blk in re.findall(r'\{(\.name = .*?)\}\s*,?\s*(?=\{\.name|\Z)', body, flags=re.S):
    w = {}
    for m in re.finditer(r'\.(\w+)\s*=\s*(\{[^}]*\}|[^,]+?(?:\([^)]*\)[^,]*)*)\s*(?:,|$)', blk):
        k, v = m.group(1), m.group(2).strip()
        w[k] = v
    out = {'name': w['name'].strip('"'), 'v': []}
    for f, t in fields:
        if '[' in f:
            a, i = f[:-1].split('[')
            arr = [int(x) for x in w.get(a, '{}').strip('{}').split(',') if x.strip()]
            val = arr[int(i)] if int(i) < len(arr) else 0
        else:
            v = w.get(f, '0')
            if t == 'SCALE': val = SCALE[v]
            elif f == 'songs': val = sum(1 << folk.index(x) for x in re.findall(r'FB\((\w+)\)', v))
            else:
                x = float(v.rstrip('f'))
                val = round(x * 100) if t == 'F100' else round(x)
        out['v'].append(val)
    worlds.append(out)
assert len(worlds) == 8, len(worlds)
json.dump({'fields': [[f, t] for f, t in fields], 'folk': folk, 'worlds': worlds}, sys.stdout, ensure_ascii=False)
