#!/usr/bin/env python3
"""
mkmap.py — generateur/convertisseur de heightmaps pour dos-bump

Usage:
    python mkmap.py generate <type> [<texte>] <sortie> [scale]
        generateur procedural, texte optionnel en relief par-dessus
        texte="" ou absent = fond seul

    python mkmap.py text <texte> <sortie> [scale]
        alias : fond eau + texte (compatibilite ascendante)

    python mkmap.py convert  <entree> <sortie>
        convertit une image grayscale

La sortie peut etre un .PNG ou un .RAW (format natif dos-bump).

Types disponibles :
    plasma   bruit fractal multi-octaves
    marble   bruit fractal avec distorsion turbulente
    water    eau/marbre haute frequence (style MAP4.RAW)
    ripples  ondes concentriques depuis le centre
    ridges   cretes lineaires croisees

scale = facteur de supersampling (defaut 4). Necessite Pillow pour PNG/texte.
"""

import sys
import math
import struct


W, H = 320, 200


# ---- sortie --------------------------------------------------------------- #

def write_raw(path, pixels):
    """format maison : 2 octets largeur + 2 octets hauteur + pixels bruts"""
    with open(path, "wb") as f:
        f.write(struct.pack("<HH", W, H))
        f.write(bytes(pixels))


def write_output(path, data):
    """data peut etre bytes/bytearray (320x200) ou une PIL Image (taille quelconque)"""
    if path.lower().endswith(".png"):
        try:
            from PIL import Image
        except ImportError:
            print("Pillow requis pour sortie PNG : pip install Pillow")
            sys.exit(1)
        if isinstance(data, Image.Image):
            data.save(path)
        else:
            Image.frombytes("L", (W, H), bytes(data)).save(path)
    else:
        # RAW : doit etre 320x200
        if hasattr(data, "resize"):   # PIL Image
            from PIL import Image
            data = bytes(data.resize((W, H), Image.LANCZOS).getdata())
        write_raw(path, data)


# ---- fonctions de bruit --------------------------------------------------- #

def _frac_plasma_v(nx, ny, seed=0):
    """
    bruit fractal : 6 octaves, chaque octave fait tourner la direction des ondes
    de 0.7 rad pour eviter le biais directionnel du plasma basique.
    Utilise en interne par marble/water.
    """
    s     = seed * 1.7
    v     = 0.0
    amp   = 1.0
    freq  = 1.0
    total = 0.0
    for i in range(6):
        f     = freq * 0.02
        angle = i * 0.7 + s * 0.2
        v += amp * (
            math.sin(nx * f * math.cos(angle)        + ny * f * math.sin(angle))
          + math.sin(nx * f * math.cos(angle + 2.09) + ny * f * math.sin(angle + 2.09))
          + math.sin(nx * f * math.cos(angle + 4.19) + ny * f * math.sin(angle + 4.19)
                     + s * freq * 0.9)
        )
        total += amp * 3
        amp  *= 0.55
        freq *= 2.0
    return v / total


def _plasma_v(nx, ny, seed=0):
    """
    plasma demo-scene : 6 ondes a frequences variees.
    Frequences 2x plus elevees qu'un simple plasma pour des gradients nets,
    visibles en bump mapping. Phases decorrelees (nombre d'or, e) contre annulation.
    """
    ph = (seed * 1.7) % (2 * math.pi)
    cx, cy = W / 2.0, H / 2.0
    d  = math.sqrt((nx - cx) ** 2 + (ny - cy) ** 2)
    v  = (  math.sin(nx * 0.032               + ph)          * 1.0
          + math.sin(ny * 0.044               + ph * 1.618)  * 1.0
          + math.sin((nx + ny) * 0.024        + ph * 2.718)  * 0.8
          + math.sin((nx - ny * 0.6) * 0.022  + ph * 0.5)   * 0.8
          + math.sin(d * 0.036                + ph * 4.236)  * 0.6
          + math.sin(nx * 0.018 + ny * 0.025  + ph * 1.0)   * 0.6
        ) / 4.8
    return v


def _marble_v(nx, ny, seed=0):
    """sinus distordu par turbulence fractale : veines de marbre"""
    turb = _frac_plasma_v(nx, ny, seed + 1) * 28.0
    return math.sin((nx * 0.025 + turb) * math.pi)


def _water_v(nx, ny, seed=0):
    """eau/marbre haute frequence tres distordu — meme ambiance que MAP4.RAW :
    ~10 cycles sur la largeur, turbulence forte qui fait serpenter les veines"""
    s    = seed * 1.3
    turb = _frac_plasma_v(nx, ny, seed + 7) * 55.0
    v = (math.sin((nx * 0.065 + turb) * math.pi + s)
       + math.sin((ny * 0.090 + nx * 0.030 + turb * 0.75) * math.pi + s * 1.4)) / 2.0
    return v


def _pyramids_v(nx, ny, seed=0):
    """grille de pyramides 4 faces en damier bosse/creux.
    Cellule paire = pyramide (pic), cellule impaire = creux (fosse).
    min(tx, ty) = 0 aux frontieres → pas de discontinuite entre cellules."""
    T    = W / 7.0                           # ~7 pyramides sur la largeur
    ph   = (seed * 1.7) % T
    u    = (nx + ph)         / T
    v_   = (ny + ph * 0.7)   / T
    tx   = 1.0 - abs(2.0 * (u  % 1.0) - 1.0)   # tent [0,1]
    ty   = 1.0 - abs(2.0 * (v_ % 1.0) - 1.0)
    sign = 1 - 2 * ((int(u) + int(v_)) % 2)     # +1 bosse, -1 creux
    return sign * min(tx, ty)                    # range [-1, 1]


def _ripples_v(nx, ny, seed=0):
    """ondes concentriques : centre au pic (pierre dans l'eau),
    ~5 anneaux visibles, decalage de phase par seed."""
    d  = math.sqrt((nx - W / 2.0)**2 + (ny - H / 2.0)**2)
    ph = (seed * 1.7) % (2 * math.pi)
    return math.sin(d * 0.28 + math.pi / 2 + ph)


def _rasterize(pixel_fn, seed=0, w=W, h=H):
    """rasterise pixel_fn(nx, ny) en coordonnees normalisees [0,W]x[0,H]"""
    pixels = bytearray(w * h)
    for y in range(h):
        for x in range(w):
            nx = x * W / w
            ny = y * H / h
            v  = pixel_fn(nx, ny, seed)
            pixels[y * w + x] = max(0, min(255, int((v + 1.0) * 127.5)))
    return pixels


# ---- generateurs publics -------------------------------------------------- #

def _to_pil(px, w, h):
    from PIL import Image
    return Image.frombytes("L", (w, h), bytes(px))

def gen_plasma(seed=0, scale=4):   return _to_pil(_rasterize(_plasma_v,   seed, w=W*scale, h=H*scale), W*scale, H*scale)
def gen_marble(seed=0, scale=4):   return _to_pil(_rasterize(_marble_v,   seed, w=W*scale, h=H*scale), W*scale, H*scale)
def gen_water(seed=0,  scale=4):   return _to_pil(_rasterize(_water_v,    seed, w=W*scale, h=H*scale), W*scale, H*scale)
def gen_ripples(seed=0, scale=4):  return _to_pil(_rasterize(_ripples_v,  seed, w=W*scale, h=H*scale), W*scale, H*scale)
def gen_pyramids(seed=0, scale=4): return _to_pil(_rasterize(_pyramids_v, seed, w=W*scale, h=H*scale), W*scale, H*scale)

GENERATORS = {
    "plasma":   gen_plasma,
    "marble":   gen_marble,
    "water":    gen_water,
    "ripples":  gen_ripples,
    "pyramids": gen_pyramids,
}


# ---- generateur texte (necessite Pillow) ---------------------------------- #

_FONT_CANDIDATES = [
    # macOS
    "/System/Library/Fonts/Helvetica.ttc",
    "/Library/Fonts/Arial Bold.ttf",
    "/System/Library/Fonts/Supplemental/Arial Bold.ttf",
    # Linux
    "/usr/share/fonts/truetype/liberation/LiberationSans-Bold.ttf",
    "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf",
    "/usr/share/fonts/truetype/ubuntu/Ubuntu-B.ttf",
    # Windows
    "C:/Windows/Fonts/arialbd.ttf",
    "C:/Windows/Fonts/arial.ttf",
]


def _find_font(size):
    from PIL import ImageFont
    for path in _FONT_CANDIDATES:
        try:
            return ImageFont.truetype(path, size)
        except (IOError, OSError):
            continue
    return ImageFont.load_default()


def gen_bg_with_text(bg_name, text="", seed=None, scale=4):
    """
    fond procedural + texte en relief optionnel.
    bg_name : cle de GENERATORS.
    text    : chaine a graver en relief, "" = fond seul.
    seed    : derive du texte si absent (ou bg_name si pas de texte).
    retourne une PIL Image scale*320 x scale*200.
    """
    from PIL import Image, ImageDraw, ImageFilter, ImageChops

    if seed is None:
        src = text if text else bg_name
        seed = sum(ord(c) * (i + 1) for i, c in enumerate(src)) % 9973

    sw, sh = W * scale, H * scale

    from PIL import Image, ImageOps
    bg = GENERATORS[bg_name](seed=seed, scale=scale)
    bg = ImageOps.autocontrast(bg)   # garantit plage 0-255 meme si le seed est terne

    if not text:
        return bg

    # cap a 200 pour que le texte (255) gagne toujours dans la fusion max()
    bg = bg.point(lambda v: int(v * 200 // 255))

    # 2. calque texte : police grasse, taille auto
    txt_layer = Image.new("L", (sw, sh), 0)
    draw      = ImageDraw.Draw(txt_layer)

    font_size = sh // 3
    font      = _find_font(font_size)
    bbox      = draw.textbbox((0, 0), text, font=font)
    tw        = bbox[2] - bbox[0]
    while tw > sw * 0.88 and font_size > 12:
        font_size = int(font_size * 0.88)
        font      = _find_font(font_size)
        bbox      = draw.textbbox((0, 0), text, font=font)
        tw        = bbox[2] - bbox[0]

    th = bbox[3] - bbox[1]
    tx = (sw - tw) // 2 - bbox[0]
    ty = (sh - th) // 2 - bbox[1]

    stroke = max(1, scale * 2)
    draw.text((tx, ty), text, fill=255, font=font,
              stroke_width=stroke, stroke_fill=255)
    txt_layer = txt_layer.filter(ImageFilter.GaussianBlur(radius=scale * 0.3))

    # 3. fusion max() : le texte (255) gagne toujours sur le fond (≤200)
    return ImageChops.lighter(bg, txt_layer)


def gen_text(text, seed=None, scale=4):
    """alias historique : fond eau + texte"""
    return gen_bg_with_text("water", text=text, seed=seed, scale=scale)


# ---- convertisseur -------------------------------------------------------- #

def convert(src_path, dst_path):
    """convertit n'importe quelle image en heightmap grayscale"""
    try:
        from PIL import Image
    except ImportError:
        print("Pillow requis : pip install Pillow")
        sys.exit(1)
    img = Image.open(src_path).convert("L")
    write_output(dst_path, img)
    print(f"converti {src_path} -> {dst_path}  ({img.width}x{img.height})")


# ---- main ----------------------------------------------------------------- #

def usage():
    print(__doc__)
    sys.exit(1)


if __name__ == "__main__":
    if len(sys.argv) < 2:
        usage()

    cmd = sys.argv[1]

    if cmd == "generate":
        # generate <bg> [<texte>] <sortie> [scale]
        # si argv[3] se termine par .png/.raw c'est la sortie, sinon c'est le texte
        rest = sys.argv[2:]          # [bg, ...]
        if len(rest) < 2:
            usage()
        bg_name = rest[0]
        if bg_name not in GENERATORS:
            print(f"type inconnu : {bg_name}  (disponibles : {', '.join(GENERATORS)})")
            sys.exit(1)
        rest = rest[1:]              # [texte?, sortie, scale?]
        # detecte si premier arg est un texte ou une sortie
        def _is_output(s): return s.lower().endswith((".png", ".raw"))
        if _is_output(rest[0]):
            text, rest = "", rest    # pas de texte
        else:
            text, rest = rest[0], rest[1:]
        if len(rest) < 1:
            usage()
        out   = rest[0]
        scale = int(rest[1]) if len(rest) >= 2 else 4
        img = gen_bg_with_text(bg_name, text=text, scale=scale)
        write_output(out, img)
        label = f"'{text}' sur {bg_name}" if text else bg_name
        print(f"genere {label} (scale={scale}) -> {out}")

    elif cmd == "text":
        if len(sys.argv) not in (4, 5):
            usage()
        text  = sys.argv[2]
        out   = sys.argv[3]
        scale = int(sys.argv[4]) if len(sys.argv) == 5 else 4
        write_output(out, gen_text(text, scale=scale))
        print(f"genere texte '{text}' (scale={scale}) -> {out}")

    elif cmd == "convert":
        if len(sys.argv) != 4:
            usage()
        convert(sys.argv[2], sys.argv[3])

    else:
        usage()
