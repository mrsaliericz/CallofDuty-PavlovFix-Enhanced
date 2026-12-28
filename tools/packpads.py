"""Build the local controller font overlay from an installed copy of CoD."""
import struct
import sys
import zipfile
from pathlib import Path

atlases = [
    ("buttons.raw", "fonts/dsense.tga", [16,17,18,19,24,25,26,27,28,29,30,31,14,15,127]),
    ("xbox.raw", "fonts/xbpad.tga", [20,21,22,23,1,2,3,4,5,6,7,8]),
]


def patch_font(data):
    font = bytearray(data)
    size = round(struct.unpack_from("<i", font, 65 * 80)[0] * 1.38)
    pitch = (size + 3) & ~3
    # Align icons with the midpoint of the two surrounding square brackets.
    center = sum(struct.unpack_from("<f", font, k * 80 + 8)[0]
                 - struct.unpack_from("<i", font, k * 80 + 24)[0] / 2
                 for k in (91, 93)) / 2
    for _, texture, keys in atlases:
        for i, key in enumerate(keys):
            x, y = i % 4 / 4, i // 4 / 4
            struct.pack_into("<ii3fii4fi32s", font, key * 80, size, pitch,
                             center + size / 2, 0., size + 1., size, size,
                             x, y, x + .25, y + .25, 0, texture.encode("ascii"))
    return font


if __name__ == "__main__":
    with zipfile.ZipFile(sys.argv[1]) as game:
        fonts = [n for n in game.namelist()
                 if n.startswith("fonts/fontImage_") and n.endswith(".dat")]
        if not fonts:
            raise ValueError("Expected the original Main/pak5.pk3")
        with zipfile.ZipFile("zzz_DualSense.pk3", "x", zipfile.ZIP_DEFLATED) as out:
            for filename, texture, _ in atlases:
                raw = Path(filename).read_bytes()
                if len(raw) != 512 * 512 * 4:
                    raise ValueError(filename)
                out.writestr(texture, struct.pack("<BBB9xHHBB", 0, 0, 2, 512, 512, 32, 40) + raw)
            for name in fonts:
                out.writestr(name, patch_font(game.read(name)))
