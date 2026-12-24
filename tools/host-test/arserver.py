#!/usr/bin/env python3
"""Host-test stand-in for the Android text engine used for Arabic (same protocol as ZeldaActivity.renderText/wrapText).
Reads requests on stdin, answers on stdout. Needs Pillow with raqm for Arabic shaping and right-to-left order."""
import sys, struct
from PIL import Image, ImageDraw, ImageFont, features

FONT = '/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf'
fonts = {}
def font(px):
    if px not in fonts: fonts[px] = ImageFont.truetype(FONT, px)
    return fonts[px]
KW = dict(direction='rtl', language='ar') if features.check('raqm') else {}

def measure(text, px):
    return font(px).getlength(text, **KW)

def render(text, px):
    w = int(measure(text, px)) + 5
    h = px + 6
    im = Image.new('RGBA', (w, h), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    base = (w - 2, 14)
    for dx in (-1, 0, 1):
        for dy in (-1, 0, 1):
            if dx or dy: d.text((base[0] + dx, base[1] + dy), text, font=font(px), fill=(0, 0, 112, 255), anchor='rs', **KW)
    d.text(base, text, font=font(px), fill=(248, 248, 248, 255), anchor='rs', **KW)
    out = bytearray()
    for (r, g, b, a) in im.getdata():
        out += struct.pack('<I', (a << 24) | (r << 16) | (g << 8) | b)
    return w, h, bytes(out)

def wrap(text, maxw, px):
    starts = []; pos = 0
    for para in text.split('\n'):
        words = para.split(' ')
        line_start = pos; cur = ''
        starts.append(pos)
        idx = pos
        for wd in words:
            trial = (cur + ' ' + wd) if cur else wd
            if cur and measure(trial, px) > maxw:
                starts.append(idx)           # this word starts a new line
                cur = wd
            else:
                cur = trial
            idx += len(wd) + 1
        pos += len(para) + 1
    return starts

inp = sys.stdin.buffer; out = sys.stdout.buffer
while True:
    line = inp.readline()
    if not line: break
    parts = line.decode('utf-8').rstrip('\n').split('\t')
    text = parts[-1].replace('\\n', '\n').replace('\\t', '\t')
    if parts[0] == 'R':
        w, h, data = render(text, int(parts[1]))
        out.write(struct.pack('<ii', w, h) + data)
    else:
        offs = wrap(text, int(parts[1]), int(parts[2]))
        out.write(struct.pack('<i', len(offs)) + b''.join(struct.pack('<i', o) for o in offs))
    out.flush()
