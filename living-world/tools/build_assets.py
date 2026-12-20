"""
Living World - asset pipeline.

Turns the downloaded "Cozy" asset packs into a single consistent sprite set:
  * buildings/props  -> 2x iso, 4 facades (NE/NW/SE/SW), cropped + quantized
  * cars             -> 8 directions, cropped + quantized
  * characters       -> 8 directions, quantized into hair/skin/shirt/pants regions
  * tiles            -> procedurally generated ground/road in the Cozy style

Everything lands in living-world/assets/ and a manifest.json describing the
result, which the game loads at runtime.

Run:  python tools/build_assets.py
"""
import json
import os
import shutil
from collections import Counter, OrderedDict

from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(os.path.dirname(ROOT), "_assets")
OUT = os.path.join(ROOT, "assets")

# Where the downloaded packs were extracted.
VILLAGE = os.path.join(SRC, "cozy-isometric", "cozy-isometric-village-sprites", "png", "2x", "iso")
CARS = os.path.join(SRC, "cozy-cars-spri", "cozy-cars-sprites", "png", "2x", "iso")
CHARS = os.path.join(SRC, "character-spri", "character-sprites-8-directions-teen", "png", "2x", "iso", "teen")

# The Cozy packs are anti-aliased renders, not true pixel art. Quantizing to a
# small palette is what makes them read as pixel art and, more importantly,
# makes the colour regions (hair/skin/shirt/pants) separable for recolouring.
BUILDING_COLORS = 24
CAR_COLORS = 16
CHAR_COLORS = 14


def quantize(img, colors):
    """Reduce to a fixed palette while preserving alpha."""
    rgb = img.convert("RGB")
    q = rgb.quantize(colors=colors, method=Image.MEDIANCUT)
    pal = q.getpalette()
    out = Image.new("RGBA", img.size)
    src = list(img.getdata())
    idx = list(q.getdata())
    px = out.load()
    for i, (a, b) in enumerate(zip(src, idx)):
        x, y = i % img.width, i // img.width
        if a[3] == 0:
            continue
        px[x, y] = (pal[b * 3], pal[b * 3 + 1], pal[b * 3 + 2], a[3])
    return out


def trim(img):
    """Crop to the opaque bounding box."""
    bbox = img.getbbox()
    if not bbox:
        return img, (0, 0)
    return img.crop(bbox), bbox


def save(img, path):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    img.save(path, optimize=True)


# --------------------------------------------------------------------------
# Buildings & props
# --------------------------------------------------------------------------
# Each Cozy building is drawn from one of four isometric facades (NE/NW/SE/SW)
# plus an optional top-down view. Which facade to use depends on where the
# building sits relative to the camera, so the game picks per-building.
def build_buildings():
    manifest = OrderedDict()
    if not os.path.isdir(VILLAGE):
        print("  ! village pack missing, skipping")
        return manifest

    for fn in sorted(os.listdir(VILLAGE)):
        if not fn.endswith(".png"):
            continue
        name = fn[:-4]
        # cottage-house_iso_NE -> (cottage-house, NE)
        stem = name[: -len("_iso_NE")] if name.endswith("_iso_NE") else None
        if stem is None:
            continue
        for dir_name in ("NE", "NW", "SE", "SW"):
            src = os.path.join(VILLAGE, f"{stem}_iso_{dir_name}.png")
            if not os.path.exists(src):
                continue
            im = Image.open(src).convert("RGBA")
            im = quantize(im, BUILDING_COLORS)
            im, bbox = trim(im)
            # Anchor: the building's ground footprint sits at the bottom of the
            # sprite, horizontally centred. Store the trim offset so the game
            # can place it exactly on its tile.
            key = f"{stem}_{dir_name}"
            save(im, os.path.join(OUT, "buildings", f"{key}.png"))
            manifest[key] = {
                "w": im.width,
                "h": im.height,
                "ox": bbox[0],
                "oy": bbox[1],
                "cw": im.width,
                "ch": im.height,
                "type": stem,
                "dir": dir_name,
            }
    return manifest


# --------------------------------------------------------------------------
# Vehicles
# --------------------------------------------------------------------------
def build_cars():
    manifest = OrderedDict()
    if not os.path.isdir(CARS):
        print("  ! cars pack missing, skipping")
        return manifest

    for fn in sorted(os.listdir(CARS)):
        if not fn.endswith(".png"):
            continue
        name = fn[:-4]
        # camper-van_iso_E -> (camper-van, E)
        if "_iso_" not in name:
            continue
        stem, direction = name.rsplit("_iso_", 1)
        if direction not in ("E", "N", "NE", "NW", "S", "SE", "SW", "W"):
            continue
        im = Image.open(os.path.join(CARS, fn)).convert("RGBA")
        im = quantize(im, CAR_COLORS)
        im, bbox = trim(im)
        key = f"{stem}_{direction}"
        save(im, os.path.join(OUT, "cars", f"{key}.png"))
        manifest[key] = {
            "w": im.width,
            "h": im.height,
            "ox": bbox[0],
            "oy": bbox[1],
            "type": stem,
            "dir": direction,
        }
    return manifest


# --------------------------------------------------------------------------
# Characters
# --------------------------------------------------------------------------
# The pack ships a single teen character. For a city of hundreds of residents
# we recolour the sprite: the quantized palette splits cleanly into hair,
# skin, shirt, trousers and outline, and each region is remapped to a new
# colour so every resident looks distinct but stays in the same art style.
#
# Region detection works on the ORIGINAL (anti-aliased) colour by classifying
# each pixel by its position in the reference sprite's colour space:
#   - shirt   : the large mid-tone mass in the upper body
#   - trousers: the large light mass in the lower body
#   - hair    : the darkest mass at the top
#   - skin    : warm mid-tones on the face/arms
#   - shoes   : the darkest mass at the bottom
#   - outline : near-black pixels anywhere
def classify_regions(path):
    """Return {region_name: [colors...]} for one reference character sprite.

    IMPORTANT: the image is quantized first, because that is the image that
    actually gets recoloured. Classifying the anti-aliased original would
    produce colour keys that never match the quantized pixels.

    Segmentation is spatial, not by colour thresholds: the sprite's own
    layout tells us what each colour belongs to. The head mass is hair, the
    torso block is the shirt, the legs below it are trousers, the exposed
    face/arms are skin, and the darkest pixels are the outline. A positional
    guess alone mislabels the blue shirt as trousers because the shirt and
    the legs share a row range, so each colour is assigned by where the
    majority of its pixels actually sit.
    """
    im = quantize(Image.open(path).convert("RGBA"), CHAR_COLORS)
    w, h = im.size
    px = im.load()

    # Collect opaque pixels per colour with their positions.
    by_color = {}
    for y in range(h):
        for x in range(w):
            r, g, b, a = px[x, y]
            if a < 128:
                continue
            by_color.setdefault((r, g, b), []).append((x, y))

    # Vertical profile of opaque pixels: the sprite's silhouette in rows.
    row_opaque = [0] * h
    for x, y in (p for pts in by_color.values() for p in pts):
        row_opaque[y] += 1
    top = next((y for y in range(h) if row_opaque[y] > 0), 0)
    bottom = next((y for y in range(h - 1, -1, -1) if row_opaque[y] > 0), h - 1)
    span = max(1, bottom - top)

    def lum(c):
        return 0.299 * c[0] + 0.587 * c[1] + 0.114 * c[2]

    def sat(c):
        return max(c) - min(c)

    # Horizontal bounds of the silhouette, used to spot the arms: exposed
    # skin sits at the outer edges of the body.
    all_xs = [x for pts in by_color.values() for x, _ in pts]
    min_x, max_x = min(all_xs), max(all_xs)

    # The head is the narrow top of the silhouette. Find the neck as the
    # narrowest row between the top and the widest row: the head sits above
    # it, the shoulders below it.
    widest = max(range(top, bottom + 1), key=lambda y: row_opaque[y])
    neck = top
    neck_w = row_opaque[top]
    for y in range(top, widest + 1):
        if row_opaque[y] <= neck_w:
            neck_w = row_opaque[y]
            neck = y
    # Skip the single-pixel row at the very top of the hair.
    while neck < widest and row_opaque[neck + 1] <= row_opaque[neck] * 1.15:
        neck += 1

    # Trousers start where the silhouette narrows again after the torso.
    waist = widest
    for y in range(widest, bottom + 1):
        if row_opaque[y] < row_opaque[widest] * 0.72:
            waist = y
            break

    head_frac = (neck - top) / span
    waist_frac = (waist - top) / span

    # For each colour, find the band where most of its pixels live, then use
    # luminance and saturation to separate materials within a band.
    out = {k: [] for k in ("outline", "hair", "skin", "shirt", "trousers", "shoes")}
    for color, pts in by_color.items():
        in_head = sum(1 for _, y in pts if (y - top) / span <= head_frac)
        in_torso = sum(
            1
            for _, y in pts
            if head_frac < (y - top) / span <= waist_frac
        )
        in_legs = sum(1 for _, y in pts if (y - top) / span > waist_frac)
        total = len(pts)
        L = lum(color)

        if L < 62:
            out["outline"].append(color)
        elif in_head / total > 0.55:
            # Head band: hair is dark, face is light.
            if L < 140:
                out["hair"].append(color)
            else:
                out["skin"].append(color)
        elif in_torso / total > 0.55:
            # Torso band: the arms show skin and sit at the outer edges of
            # the silhouette, while the shirt is the central mass. Use the
            # horizontal spread of the colour's pixels to tell them apart.
            xs = [x for x, _ in pts]
            left = min(xs)
            right = max(xs)
            touching_edge = left <= min_x + 2 or right >= max_x - 2
            if L > 150 and touching_edge:
                out["skin"].append(color)
            else:
                out["shirt"].append(color)
        elif in_legs / total > 0.55:
            if L < 82:
                out["shoes"].append(color)
            else:
                out["trousers"].append(color)
        else:
            # Mixed: pick the band with the most pixels.
            best = max(
                ("hair", in_head), ("shirt", in_torso), ("trousers", in_legs)
            )
            if best[1] == in_head:
                out["hair" if L < 140 else "skin"].append(color)
            elif best[1] == in_torso:
                out["shirt"].append(color)
            else:
                out["trousers"].append(color)

    # Keep a spread of distinct tones per region so shading gradients survive
    # the recolour instead of collapsing to one flat colour.
    result = {}
    for name, cols in out.items():
        if not cols:
            continue
        cnt = Counter(cols)
        chosen = []
        for col, _ in cnt.most_common(64):
            if all(
                sum(abs(col[i] - c[i]) for i in range(3)) > 40 for c in chosen
            ):
                chosen.append(col)
            if len(chosen) >= 6:
                break
        if chosen:
            result[name] = chosen
    return result


def recolor(img, regions, ramp):
    """Apply a region->colour ramp to a sprite.

    ramp maps region name to a list of colours, dark to light. Each source
    colour in a region is matched to the nearest ramp entry by luminance so
    the original shading survives.
    """
    px = img.load()
    w, h = img.size
    # Build a lookup: source colour -> new colour
    mapping = {}
    for name, cols in regions.items():
        target = ramp.get(name)
        if not target or not cols:
            continue
        t_lums = [0.299 * c[0] + 0.587 * c[1] + 0.114 * c[2] for c in target]
        for col in cols:
            lum = 0.299 * col[0] + 0.587 * col[1] + 0.114 * col[2]
            best = min(range(len(target)), key=lambda i: abs(t_lums[i] - lum))
            mapping[col] = target[best]
    for y in range(h):
        for x in range(w):
            r, g, b, a = px[x, y]
            if a == 0:
                continue
            key = (r, g, b)
            if key in mapping:
                nr, ng, nb = mapping[key]
                px[x, y] = (nr, ng, nb, a)
    return img


def shade(base, factor):
    """Multiply a colour by a factor, clamped."""
    return tuple(max(0, min(255, int(c * factor))) for c in base)


def build_characters(variants=12):
    """Generate recoloured character sprites.

    The reference sprite for each direction is recoloured into several
    distinct appearances (skin tone, hair colour, outfit colour). The game
    assigns each resident a variant index.
    """
    manifest = OrderedDict()
    if not os.path.isdir(CHARS):
        print("  ! character pack missing, skipping")
        return manifest

    # Appearance palettes. Each is (skin, hair, shirt, trousers) as a base
    # colour; shading is derived so the ramp stays internally consistent.
    SKIN_TONES = [
        (0xF2, 0xC6, 0xA0),
        (0xE0, 0xA8, 0x7C),
        (0xC8, 0x8A, 0x60),
        (0xA6, 0x6C, 0x48),
        (0x7E, 0x50, 0x34),
        (0x5C, 0x3A, 0x28),
    ]
    HAIR_COLORS = [
        (0x2B, 0x1D, 0x14),
        (0x5A, 0x3A, 0x22),
        (0x8A, 0x5A, 0x2E),
        (0xC9, 0xA2, 0x4A),
        (0x9A, 0x9A, 0x9A),
        (0x8A, 0x2B, 0x1F),
        (0x5B, 0x2E, 0x4A),
        (0x2F, 0x4A, 0x6B),
    ]
    SHIRT_COLORS = [
        (0x4A, 0x90, 0xD9),
        (0xD9, 0x53, 0x4F),
        (0x5C, 0xB8, 0x5C),
        (0xF0, 0xAD, 0x4E),
        (0x9B, 0x59, 0xB6),
        (0xE8, 0xE8, 0xE8),
        (0x2C, 0x3E, 0x50),
        (0xE6, 0x7E, 0x22),
        (0x17, 0xA2, 0xA2),
        (0xE0, 0x6C, 0x75),
        (0x7F, 0x8C, 0x9E),
        (0xC8, 0x9B, 0x6B),
    ]
    TROUSER_COLORS = [
        (0x3B, 0x4A, 0x66),
        (0x5A, 0x4A, 0x3A),
        (0x2E, 0x3A, 0x30),
        (0x6B, 0x6B, 0x72),
        (0x8A, 0x6A, 0x4A),
        (0x40, 0x40, 0x4A),
        (0x7A, 0x5A, 0x6A),
        (0xD8, 0xD2, 0xC4),
    ]

    directions = ["S", "SE", "E", "NE", "N", "NW", "W", "SW"]
    anims = ["idle", "run"]

    for dir_name in directions:
        for anim in anims:
            # Only the first frame of each animation is recoloured per variant;
            # the full run cycle is recoloured using the same ramp so the
            # animation stays consistent frame to frame.
            files = sorted(
                f for f in os.listdir(CHARS)
                if f.endswith(f"_{anim}_{dir_name}_" + f[:-4][-2:] + ".png")
                and f"_{anim}_{dir_name}_" in f
            )
            files = sorted(
                f for f in os.listdir(CHARS)
                if f"_{anim}_{dir_name}_" in f and f.endswith(".png")
            )
            if not files:
                continue

            # Use the first frame as the region reference.
            ref_path = os.path.join(CHARS, files[0])
            regions = classify_regions(ref_path)
            if not regions:
                print(f"  ! no regions for {anim}_{dir_name}")
                continue

            for v in range(variants):
                skin = SKIN_TONES[v % len(SKIN_TONES)]
                hair = HAIR_COLORS[(v * 3 + 1) % len(HAIR_COLORS)]
                shirt = SHIRT_COLORS[(v * 5 + 2) % len(SHIRT_COLORS)]
                trouser = TROUSER_COLORS[(v * 3) % len(TROUSER_COLORS)]

                ramp = {
                    "skin": [shade(skin, 0.78), shade(skin, 0.9), skin, shade(skin, 1.08)],
                    "hair": [shade(hair, 0.7), shade(hair, 0.88), hair, shade(hair, 1.1)],
                    "shirt": [shade(shirt, 0.72), shade(shirt, 0.87), shirt, shade(shirt, 1.08)],
                    "trousers": [
                        shade(trouser, 0.74),
                        shade(trouser, 0.88),
                        trouser,
                        shade(trouser, 1.08),
                    ],
                    "shoes": [(0x3A, 0x2C, 0x24), (0x4A, 0x3A, 0x30)],
                    "outline": [(0x2B, 0x2B, 0x38), (0x38, 0x38, 0x48)],
                }

                frames = []
                for fn in files:
                    im = Image.open(os.path.join(CHARS, fn)).convert("RGBA")
                    im = quantize(im, CHAR_COLORS)
                    im = recolor(im, regions, ramp)
                    im, bbox = trim(im)
                    frames.append((fn, im, bbox))

                key = f"{anim}_{dir_name}_v{v:02d}"
                manifest[key] = {
                    "frames": [],
                    "w": frames[0][1].width,
                    "h": frames[0][1].height,
                    "type": "character",
                }
                # All frames of one animation share a canvas so the game can
                # index them by a single frame size.
                cw = max(f[1].width for f in frames)
                ch = max(f[1].height for f in frames)
                for idx, (fn, im, bbox) in enumerate(frames):
                    canvas = Image.new("RGBA", (cw, ch), (0, 0, 0, 0))
                    canvas.paste(im, (0, 0))
                    save(canvas, os.path.join(OUT, "characters", f"{key}_{idx:02d}.png"))
                    manifest[key]["frames"].append(
                        {"w": cw, "h": ch, "ox": bbox[0], "oy": bbox[1]}
                    )
    return manifest


def main():
    print("Living World asset pipeline")
    if os.path.isdir(OUT):
        for sub in ("buildings", "cars", "characters", "tiles", "sprites"):
            p = os.path.join(OUT, sub)
            if os.path.isdir(p):
                shutil.rmtree(p)
            os.makedirs(p, exist_ok=True)

    print("- buildings & props")
    buildings = build_buildings()
    print(f"  {len(buildings)} building facades")

    print("- vehicles")
    cars = build_cars()
    print(f"  {len(cars)} vehicle sprites")

    print("- characters")
    characters = build_characters()
    print(f"  {len(characters)} character animations")

    manifest = {
        "buildings": buildings,
        "cars": cars,
        "characters": characters,
    }
    with open(os.path.join(OUT, "manifest.json"), "w") as f:
        json.dump(manifest, f, indent=1)
    print(f"- manifest written to assets/manifest.json")


if __name__ == "__main__":
    main()
