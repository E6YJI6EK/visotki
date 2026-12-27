#!/usr/bin/env python3
"""Build the common rendering resources. WAV cuts use the supplied local clip only."""
from pathlib import Path
import math
import subprocess
import wave

import numpy as np
from PIL import Image, ImageDraw, ImageFont

root = Path(__file__).resolve().parents[1]
out = root / "Visotki/Assets/Visotki/Resources/Height"
core = root / "Native/core"
(out / "Audio").mkdir(exist_ok=True, parents=True)

def typeface():
    font = ImageFont.truetype(str(root / "tools/InterVariable.ttf"), 58)
    font.set_variation_by_axes([20, 630])
    alphabet = (''.join(chr(x) for x in range(32, 127)) +
                ''.join(chr(x) for x in range(0x410, 0x450)) + 'Ёё№«»–—…·°×−↑↓→←')
    mask = Image.new("L", (1536, 1024))
    draw = ImageDraw.Draw(mask)
    x = y = 4
    rows = []
    for c in alphabet:
        x0, y0, x1, y1 = font.getbbox(c, anchor="ls")
        w, h = x1 - x0 + 8, y1 - y0 + 8
        if x + w >= mask.width:
            x, y = 4, y + 78
        assert y + h < mask.height
        draw.text((x - x0 + 4, y - y0 + 4), c, font=font, anchor="ls", fill=255)
        rows.append(f"{{{ord(c)},{x},{y},{w},{h},{x0-4},{y0-4},{font.getlength(c):.3f}f}}")
        x += w + 4
    (out / "letters.bytes").write_bytes(mask.tobytes())
    (core / "glyphs.inc").write_text(",\n".join(rows)+"\n")

def textures():
    # A periodic multi-channel noise tile for concrete, wood, brushed metal and sky.
    n = 512
    rng = np.random.default_rng(4137)
    def noise(w, h):
        g = rng.normal(0, 1, (h, w))
        u = np.arange(n)*w/n
        v = (np.arange(n)*h/n)[:, None]
        i, j = u.astype('int32'), v.astype('int32')
        tx, ty = u-i, v-j
        tx, ty = tx*tx*(3-2*tx), ty*ty*(3-2*ty)
        return (g[j,i]*(1-tx) + g[j,(i+1)%w]*tx)*(1-ty) + (g[(j+1)%h,i]*(1-tx)+g[(j+1)%h,(i+1)%w]*tx)*ty
    fbm = sum(noise(2**i,2**i)*(.61**(i-2)) for i in range(2,10))
    grain = noise(512,512)
    u, v = np.meshgrid(np.arange(n)/n, np.arange(n)/n)
    concrete = sum(noise(2**i,2**i)*.16 for i in range(2,10)) + grain*.4
    rings = 53*v + noise(4,5)*.8+noise(10,21)*.16
    wood = .22*noise(4,56)+.24*noise(12,284)+.22*grain+.16*np.sin(2*math.pi*rings)
    for x,y in [(.21,.22),(.47,.52),(.75,.77),(.82,.18)]:
        r = np.sqrt(((u-x)*21)**2+((v-y)*35)**2)
        wood -= np.exp(-r*r*1.6)*2 + .4*np.cos(r*13)*np.exp(-.32*r*r)
    brush = noise(16, 512)*.7+grain*.25+noise(70, 18)*.14
    pixels = np.dstack([.51+concrete*.19,.55+wood*.22,.50+brush*.15,.48+fbm*.18])
    (out / "materials.bytes").write_bytes(np.clip(pixels*255,0,255).astype('uint8').tobytes())

def audio():
    clip=next(root.glob("*.mp4"))
    raw = subprocess.check_output(["ffmpeg","-v","error","-i",str(clip),"-vn","-ac","1","-ar","24000","-f","s16le","-"])
    data = np.frombuffer(raw, '<i2').astype('float32')
    cuts = [
      ('rescue',.29,5.93),('fire',73.41,78.55),('tower',111.85,120.17),
      ('toolbox',157.18,164.95),('repair',182.51,185.85),('ladder',337.97,346.36),
      ('scaffold',443.55,448.86),('radio',55.67,58.56),('done',329.03,332.40),
      ('escaped',106.93,110.72),('lost',505.55,508.34),('snap',31.59,32.01),
      ('grab',45.48,45.98),('reel',7.29,8.52),('slide',225.0,225.78),
      ('drill',431.01,432.60),('impact',494.02,495.20),('fall',489.21,490.17),
      ('open',181.99,182.5),('rung',210.02,210.61),('gate',137.27,137.67)
    ]
    for name, a,b in cuts:
        part=data[round(a*24000):round(b*24000)].copy()
        size = min(210, len(part)//4)
        part[:size] *= np.linspace(0,1,size)
        part[-size:] *= np.linspace(1,0,size)
        part *= min(8, 26200/max(1,np.abs(part).max()))
        with wave.open(str(out / "Audio" / (name+".wav")), "wb") as w:
            w.setparams((1,2,24000,0,'NONE',''))
            w.writeframes(part.astype('<i2').tobytes())
    (core/"sounds.inc").write_text("".join(f'SOUND({name})\n' for name,_,_ in cuts))

if __name__=="__main__":
    typeface()
    textures()
    audio()

