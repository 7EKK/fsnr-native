#!/usr/bin/env python3
"""Generate the project's own placeholder app art (no game assets): Android launcher icons, Vita LiveArea."""
import os
from PIL import Image, ImageDraw, ImageFont
ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
FONT = '/usr/share/fonts/liberation-serif-fonts/LiberationSerif-Bold.ttf'

def art(w, h, title=True, sub=True):
    im = Image.new('RGB', (w, h)); d = ImageDraw.Draw(im)
    for y in range(h):                                   # night-sky gradient
        t = y / max(1, h - 1); d.line([(0, y), (w, y)], fill=(int(8 + 14 * t), int(14 + 30 * t), int(40 + 70 * t)))
    s = min(w, h)
    d.line([(w * 0.18, h * 0.92), (w * 0.86, h * 0.06)], fill=(170, 18, 30), width=max(2, s // 28))   # red slash
    if title:
        f = ImageFont.truetype(FONT, int(s * 0.34)); txt = 'FSN'
        bw = d.textlength(txt, font=f)
        d.text(((w - bw) / 2, h * 0.5 - s * 0.24), txt, font=f, fill=(238, 238, 245), stroke_width=max(1, s // 90), stroke_fill=(60, 0, 8))
    if sub:
        f2 = ImageFont.truetype(FONT, max(9, int(s * 0.085))); t2 = 'native port'
        bw = d.textlength(t2, font=f2); d.text(((w - bw) / 2, h * 0.5 + s * 0.15), t2, font=f2, fill=(200, 210, 235))
    return im

for name, px in [('mdpi', 48), ('hdpi', 72), ('xhdpi', 96), ('xxhdpi', 144), ('xxxhdpi', 192)]:
    art(px, px, sub=px >= 96).save(f'{ROOT}/android/app/src/main/res/mipmap-{name}/ic_launcher.png')
v = f'{ROOT}/engine/vita/sce_sys'
q = lambda im: im.quantize(256, method=Image.Quantize.MEDIANCUT)   # LiveArea wants 8-bit palette PNGs
q(art(128, 128)).save(f'{v}/icon0.png')
q(art(840, 500)).save(f'{v}/livearea/contents/bg.png')
q(art(280, 158)).save(f'{v}/livearea/contents/startup.png')
