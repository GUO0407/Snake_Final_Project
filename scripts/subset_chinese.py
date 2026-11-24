"""Build the bundled Chinese font from an upstream Noto Sans TC variable TTF."""

import argparse
from pathlib import Path

from fontTools import subset
from fontTools.ttLib import TTFont
from fontTools.varLib.instancer import instantiateVariableFont


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path, help="Path to NotoSansTC[wght].ttf")
    args = parser.parse_args()
    root = Path(__file__).resolve().parents[1]
    glyphs = {chr(codepoint) for codepoint in range(32, 127)}
    for path in sorted((root / "src").glob("*.c")):
        glyphs.update(char for char in path.read_text(encoding="utf-8") if ord(char) > 127 and not char.isspace())

    font = TTFont(args.source)
    missing = glyphs - {chr(codepoint) for codepoint in font.getBestCmap()}
    if missing:
        missing_text = " ".join(f"U+{ord(char):04X}" for char in sorted(missing))
        parser.error(f"The source font lacks glyphs {missing_text}")
    font = instantiateVariableFont(font, {"wght": 500}, inplace=True)
    names = {
        1: "Signal Coil TC", 2: "Medium", 3: "Signal Coil TC Medium 1.0",
        4: "Signal Coil TC Medium", 6: "SignalCoilTC-Medium",
        16: "Signal Coil TC", 17: "Medium"
    }
    for name_id, text in names.items():
        font["name"].removeNames(nameID=name_id)
        font["name"].setName(text, name_id, 3, 1, 0x409)

    options = subset.Options()
    options.name_IDs = [0, 1, 2, 3, 4, 5, 6, 13, 14, 16, 17]
    compiler = subset.Subsetter(options=options)
    text = "".join(sorted(glyphs))
    compiler.populate(text=text)
    compiler.subset(font)
    assets = root / "assets"
    font.save(assets / "SignalCoilTC.ttf")
    (assets / "chinese-glyphs.txt").write_text(text, encoding="utf-8")
    print(f"Bundled {len(text)} glyphs.")


if __name__ == "__main__":
    main()
