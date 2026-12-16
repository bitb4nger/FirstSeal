import sys, glob, os
from PIL import Image
d = sys.argv[1]; files = sorted(glob.glob(f'{d}/*.pbm'), key=os.path.getmtime)
ims = []
for f in files:
    im = Image.open(f).convert('L').point(lambda v: 255 - v).resize((384, 192), Image.NEAREST)
    ims.append((os.path.basename(f)[:-4], im))
cols = 3; rows = (len(ims) + cols - 1) // cols
sheet = Image.new('L', (cols * 394, rows * 212), 80)
from PIL import ImageDraw
dr = ImageDraw.Draw(sheet)
for i, (n, im) in enumerate(ims):
    x, y = (i % cols) * 394 + 5, (i // cols) * 212 + 15
    sheet.paste(im, (x, y)); dr.text((x, y - 12), n, fill=255)
sheet.save(f'{d}/sheet.png')
print(len(ims), 'shots')
