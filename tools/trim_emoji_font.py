# /// script
# requires-python = ">=3.10"
# dependencies = ["fonttools==4.60.1", "freetype-py==2.5.1"]
# ///
"""Shrink the variable Noto Emoji font to what the cluster uses.

The upstream file carries every weight from 300 to 700 plus layout tables LVGL
never reads; the cluster draws only the default weight. Every codepoint is kept,
and the result is compared bitmap-for-bitmap against the input at the two sizes
emoji_font.c creates, so a lossy trim fails instead of shipping.

    uv run tools/trim_emoji_font.py NotoEmoji-wght.ttf firmware/main/assets/emoji.ttf
"""

import os
import sys
import tempfile

import freetype
from fontTools import subset
from fontTools.ttLib import TTFont
from fontTools.varLib import instancer

SIZES_PX = (26, 33)  # emoji_font_init()
LICENSE_NAME_IDS = [0, 13, 14]  # the OFL requires the notices to stay in the file


def trim(src, dst):
    font = TTFont(src)
    if "fvar" not in font:
        sys.exit(f"{src}: not a variable font (already trimmed?)")
    codepoints = sorted(font.getBestCmap())
    location = {axis.axisTag: axis.defaultValue for axis in font["fvar"].axes}
    # Setting the overlap flag makes FreeType oversample, which changes every glyph.
    font = instancer.instantiateVariableFont(
        font, location, overlap=instancer.OverlapMode.KEEP_AND_DONT_SET_FLAGS
    )
    options = subset.Options()
    options.layout_features = []
    options.hinting = False
    options.glyph_names = False
    options.name_IDs = LICENSE_NAME_IDS
    subsetter = subset.Subsetter(options)
    subsetter.populate(unicodes=codepoints)
    subsetter.subset(font)
    font.save(dst)
    return codepoints


def render(face, codepoint):
    face.load_char(chr(codepoint), freetype.FT_LOAD_RENDER | freetype.FT_LOAD_NO_AUTOHINT)
    glyph = face.glyph
    bitmap = glyph.bitmap
    return (bitmap.width, bitmap.rows, bytes(bitmap.buffer), glyph.advance.x,
            glyph.bitmap_left, glyph.bitmap_top)


def mismatches(src, dst, codepoints):
    before, after = freetype.Face(src), freetype.Face(dst)
    bad = 0
    for px in SIZES_PX:
        before.set_pixel_sizes(0, px)
        after.set_pixel_sizes(0, px)
        bad += sum(render(before, cp) != render(after, cp) for cp in codepoints)
    return bad


def main():
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    src, dst = sys.argv[1:]
    fd, tmp = tempfile.mkstemp(suffix=".ttf", dir=os.path.dirname(os.path.abspath(dst)))
    os.close(fd)
    try:
        codepoints = trim(src, tmp)
        bad = mismatches(src, tmp, codepoints)
        if bad:
            sys.exit(f"{bad} glyph renders differ from {src}; not writing {dst}")
        before = os.path.getsize(src)
        os.chmod(tmp, 0o644)
        os.replace(tmp, dst)
    finally:
        if os.path.exists(tmp):
            os.unlink(tmp)
    print(f"{len(codepoints)} codepoints identical at {SIZES_PX} px: "
          f"{before} -> {os.path.getsize(dst)} bytes")


if __name__ == "__main__":
    main()
