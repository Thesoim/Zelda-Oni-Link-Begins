#!/usr/bin/env python3
"""Builds the language tables (data/lang/ru.tsv, data/lang/ar.tsv) from translations/p*.py.
Keys are the exact English strings of the original sources. Usage: build_lang.py <engine dir> <out dir>"""
import sys, re, os, importlib.util, glob

ENGINE, OUT = sys.argv[1], sys.argv[2]

def load(path):
    spec = importlib.util.spec_from_file_location(os.path.basename(path)[:-3], path)
    m = importlib.util.module_from_spec(spec); spec.loader.exec_module(m); return m

# --- all dialogue literals of Texte.cpp, in source order (the translation parts are indexed on this list)
s = open(os.path.join(ENGINE, 'Texte.cpp'), 'rb').read().decode('latin-1')
s = re.sub(r'//[^\n]*', '', s)
keys, seen = [], set()
for m in re.finditer(r'"((?:\\.|[^"\\])*)"', s):
    l = m.group(1)
    if not re.search(r'[A-Za-z]{2,}', l) or l.startswith('data/') or l.endswith(('.png', '.h')) or l in seen: continue
    seen.add(l); keys.append(l)

here = os.path.dirname(os.path.abspath(__file__))
idx = {}; named = {}
for p in sorted(glob.glob(os.path.join(here, 'translations', 'p*.py'))):
    m = load(p)
    if hasattr(m, 'D'): idx.update(m.D)
    if hasattr(m, 'E'): named.update(m.E)
table = {}
for i, k in enumerate(keys):
    if i not in idx: raise SystemExit('missing translation for index %d: %r' % (i, k))
    table[k] = idx[i]
table.update(named)

RU_OK = set("АБВГДЕЁЖЗИЙКЛМНОПРСТУФХЦЧШЩЪЫЬЭЮЯабвгдеёжзийклмнопрстуфхцчшщъыьэюя"
            "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyzùè0123456789 !?.,-:()'%/+=<>*@")
def norm_ru(t):
    for a, b in (('—', '-'), ('–', '-'), ('«', '"'), ('»', '"'), ('…', '...'), ('"', "'"), ('ù', 'u'), ('è', 'e')):
        t = t.replace(a, b)
    return t

os.makedirs(OUT, exist_ok=True)
bad = 0
with open(os.path.join(OUT, 'ru.tsv'), 'w', encoding='utf-8', newline='\n') as ru, \
     open(os.path.join(OUT, 'ar.tsv'), 'w', encoding='utf-8', newline='\n') as ar:
    for k, (r, a) in table.items():
        k8 = k.encode('latin-1').decode('latin-1')          # keep the byte-for-byte key (latin-1 -> utf-8 on disk)
        r = norm_ru(r)
        for ch in r:
            if ch not in RU_OK:
                print('RU char not in font:', repr(ch), 'in', r[:50]); bad += 1
        assert '\t' not in k and '\n' not in k
        ru.write(k8 + '\t' + r + '\n')
        ar.write(k8 + '\t' + a + '\n')
print('entries:', len(table), '| bad:', bad)
