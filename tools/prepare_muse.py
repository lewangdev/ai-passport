#!/usr/bin/env python3
"""Extract the user-supplied video screen, not an AI-generated substitute.

Requires ffmpeg and Pillow. Regeneration is explicit; normal builds use the
checked-in packed asset. Coordinates are in the 800px-wide inspection frame.
"""
import hashlib
import json
from pathlib import Path
import struct
import subprocess
from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parents[1]
W, H, FPS = 216, 228, 20


def main():
    source = ROOT / 'assets/video/muse.mp4'
    out = ROOT / 'assets/images/muse'
    out.mkdir(parents=True, exist_ok=True)
    raw = subprocess.check_output([
        'ffmpeg', '-v', 'error', '-i', str(source), '-vf',
        'fps=20,scale=800:1000,crop=360:380:220:210,scale=216:228',
        '-f', 'rawvideo', '-pix_fmt', 'rgb24', '-'])
    size = W * H * 3
    assert len(raw) % size == 0
    frames = [Image.frombytes('RGB', (W, H), raw[i:i+size])
              for i in range(0, len(raw), size)]
    # Cut away the product enclosure. Do not invent pixels hidden by its lens.
    mask = Image.new('L', (W, H))
    draw = ImageDraw.Draw(mask)
    points = [(280,210),(520,210),(566,255),(578,315),(578,490),
              (557,550),(520,578),(280,578),(240,557),(222,505),
              (222,300),(237,253)]
    draw.polygon([(round((x-220)*.6), round((y-210)*.6))
                  for x,y in points], fill=255)
    draw.ellipse((94,0,122,27), fill=0)
    frames = [Image.composite(f, Image.new('RGB', (W,H)), mask) for f in frames]
    samples = Image.new('RGB', (W, H * len(frames[::5])))
    for i, f in enumerate(frames[::5]):
        samples.paste(f, (0, i*H))
    palette = samples.quantize(colors=256, method=Image.Quantize.MEDIANCUT)
    indexed = [f.quantize(palette=palette, dither=Image.Dither.NONE) for f in frames]
    colors = palette.getpalette()[:768]
    rgb565 = [((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3)
              for r,g,b in zip(colors[::3],colors[1::3],colors[2::3])]
    payload = struct.pack('<4sHHHH', b'MUSE', W,H,len(frames),FPS)
    payload += struct.pack('<256H', *rgb565)
    payload += b''.join(f.tobytes() for f in indexed)
    (out / 'animation.muse').write_bytes(payload)
    (out / 'manifest.json').write_text(json.dumps({
        'source_sha256': hashlib.sha256(source.read_bytes()).hexdigest(),
        'asset_sha256': hashlib.sha256(payload).hexdigest(),
        'width':W, 'height':H, 'frames':len(frames), 'fps':FPS,
        'bytes':len(payload), 'format':'MUSE header + RGB565 palette + I8 frames',
        'source_audio':False, 'license':'User supplied; redistribution rights unverified'
    }, indent=2)+'\n')
    sheet = Image.new('RGB',(W*5,H*2))
    for i in range(10):
        sheet.paste(indexed[min(i*10,len(indexed)-1)].convert('RGB'), ((i%5)*W,(i//5)*H))
    sheet.save(out / 'contact.png')
    indexed[50].convert('RGB').save(out / 'preview.png')
    print(f'{len(frames)} frames, {len(payload)} bytes, {W}x{H} at {FPS} fps')


if __name__ == '__main__':
    main()
