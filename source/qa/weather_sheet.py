# Contact sheet of weather preview frames on a desktop-like background.
# python3 qa/weather_sheet.py /tmp/sky out.png "kind season seconds moon residents" ...
import subprocess, sys
from PIL import Image, ImageDraw

tool, out, specs = sys.argv[1], sys.argv[2], sys.argv[3:]
tiles = []
for spec in specs:
    k, s, t, m, p = spec.split()
    raw = subprocess.run([tool, k, s, t, '1', m, p], capture_output=True, check=True).stdout
    img = Image.frombytes('RGBA', (720, 260), raw)
    bg = Image.new('RGBA', (720, 280), (40, 58, 92, 255))
    bg.alpha_composite(img, (0, 20))
    ImageDraw.Draw(bg).text((8, 4), spec, fill=(255, 255, 255, 255))
    tiles.append(bg)
cols = 2
rows = (len(tiles) + cols - 1) // cols
sheet = Image.new('RGBA', (720 * cols, 280 * rows))
for i, t in enumerate(tiles):
    sheet.paste(t, ((i % cols) * 720, (i // cols) * 280))
sheet.convert('RGB').save(out)
