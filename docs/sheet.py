import sys
from PIL import Image, ImageDraw
fs = sys.argv[2:]; out = sys.argv[1]
n = len(fs); cols = 4; rows = (n + cols - 1) // cols
im = Image.new('RGB', (cols * 320, rows * 250), 'white'); d = ImageDraw.Draw(im)
for i, f in enumerate(fs):
    x, y = i % cols * 320, i // cols * 250
    im.paste(Image.open(f).convert('RGB').resize((320, 240)), (x, y)); d.text((x + 4, y + 238), f.split('/')[-1], fill='black')
im.save(out)
