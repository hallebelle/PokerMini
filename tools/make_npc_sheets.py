#!/usr/bin/env python3
"""v13.48: cuts the five customer sheets (tools/npc_src, 576 x 576 = 4 x 2 characters of 3 x 4 frames of 48 x 72)
into 40 single-character walking sheets assets/npc_00.png .. npc_39.png (144 x 288, same layout as player.png: rows down, left, right, up).
Order: 0-7 indoors female, 8-15 indoors male, 16-23 outdoors female, 24-31 outdoors male, 32-39 party female."""
from PIL import Image
import os
here = os.path.dirname(os.path.abspath(__file__))
src = ["indoors_f", "indoors_m", "outdoors_f", "outdoors_m", "party_f"]
n = 0
for s in src:
    im = Image.open(os.path.join(here, "npc_src", s + ".png")).convert("RGBA")
    for c in range(8):
        cx, cy = c % 4, c // 4
        im.crop((cx * 144, cy * 288, cx * 144 + 144, cy * 288 + 288)).save(os.path.join(here, "..", "assets", "npc_%02d.png" % n))
        n += 1
print(n, "sheets written")
