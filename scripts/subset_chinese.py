"""Build the two bundled Traditional Chinese fonts from upstream variable TTFs."""

import argparse
from pathlib import Path

from fontTools import subset
from fontTools.ttLib import TTFont
from fontTools.varLib.instancer import instantiateVariableFont


# [Use of AI] Codex helped prepare the offline font subsets and bilingual display fonts.
def build(source, destination, text, label, weight, parser):
    font = TTFont(source)
    # Check coverage before subsetting so an upstream font change fails with clear code points.
    missing = set(text) - {chr(codepoint) for codepoint in font.getBestCmap()}
    if missing:
        missing_text = " ".join(f"U+{ord(char):04X}" for char in sorted(missing))
        parser.error(f"{source.name} lacks glyphs {missing_text}")
    # Freeze the variable font at the chosen weight before stripping unused glyphs.
    font = instantiateVariableFont(font, {"wght": weight}, inplace=True)
    family = f"Hiss Run {label} TC"
    postscript = family.replace(" ", "") + "-Regular"
    names = {
        1: family, 2: "Regular", 3: f"{family} 1.0",
        4: family, 6: postscript, 16: family, 17: "Regular"
    }
    for name_id, value in names.items():
        font["name"].removeNames(nameID=name_id)
        font["name"].setName(value, name_id, 3, 1, 0x409)

    options = subset.Options()
    # Keep the family names and license metadata in the smaller font.
    options.name_IDs = [0, 1, 2, 3, 4, 5, 6, 13, 14, 16, 17]
    compiler = subset.Subsetter(options=options)
    compiler.populate(text=text)
    compiler.subset(font)
    if not {ord(char) for char in text} <= set(font.getBestCmap()):
        parser.error(f"{destination.name} lost characters during subsetting")
    font.save(destination)


# [Self-authored] Campaign work also included updating the Traditional Chinese font subset alongside the interface text.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("text", type=Path, help="Path to NotoSansTC[wght].ttf")
    parser.add_argument("display", type=Path, help="Path to NotoSerifTC[wght].ttf")
    args = parser.parse_args()
    root = Path(__file__).resolve().parents[1]
    # Include printable ASCII and scan the C sources for the non-ASCII characters used by the game.
    glyphs = {chr(codepoint) for codepoint in range(32, 127)}
    for file in sorted((root / "src").glob("*.c")):
        glyphs.update(char for char in file.read_text(encoding="utf-8") if ord(char) > 127 and not char.isspace())
    assets = root / "assets"
    text = "".join(sorted(glyphs))
    build(args.text, assets / "HissRunTextTC.ttf", text, "Text", 560, parser)
    build(args.display, assets / "HissRunDisplayTC.ttf", text, "Display", 800, parser)
    # The runtime reads this same character list when it loads the two fonts.
    (assets / "chinese-glyphs.txt").write_text(text, encoding="utf-8")
    print(f"Bundled {len(text)} glyphs in both Traditional Chinese faces.")


if __name__ == "__main__":
    main()
