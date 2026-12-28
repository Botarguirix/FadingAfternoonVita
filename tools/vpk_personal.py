#!/usr/bin/env python3
"""Hace tu VPK personal de Fading Afternoon Vita a partir del VPK publicado.

Uso:  python vpk_personal.py "<carpeta del juego en Steam>" [FadingVita.vpk]

Comprueba que tu version del juego es la admitida y deja FadingVita_personal.vpk junto a tu VPK.
Si hay una carpeta "imagenes" al lado, usa las que encuentre: icon0.png (128x128), pic0.png (960x544),
bg.png (840x500), startup.png (280x158) y carga.png (960x544). Con Pillow instalado vale cualquier
imagen; sin el, tienen que ser PNG de 8 bits (paleta) y de ese tamano exacto.
El VPK no lleva datos ni codigo del juego. No necesita VitaSDK.
"""
import hashlib, io, os, re, struct, sys, zipfile

ADMITIDAS = {"5efe323afef920131dd2c48b152d72c5f63fd0f5d504994d840241c76e14ccc4": "Steam 1.0.0.0 (build 21324752)"}
NECESARIOS = ["data.win", "options.ini", "texgroup_spring_0.yytex"]
IMAGENES = {"icon0.png": ("sce_sys/icon0.png", 128, 128), "pic0.png": ("sce_sys/pic0.png", 960, 544),
            "bg.png": ("sce_sys/livearea/contents/bg.png", 840, 500),
            "startup.png": ("sce_sys/livearea/contents/startup.png", 280, 158),
            "carga.png": ("carga/fondo.png", 960, 544)}


def prepara(ruta, ancho, alto):
    try:
        from PIL import Image, ImageOps
    except ImportError:
        d = open(ruta, "rb").read()
        if d[:8] != b"\x89PNG\r\n\x1a\n" or struct.unpack(">II", d[16:24]) != (ancho, alto) or d[24:26] != b"\x08\x03":
            sys.exit(f"{ruta}: tiene que ser un PNG de 8 bits con paleta de {ancho}x{alto} (o instala Pillow).")
        return d
    im = ImageOps.fit(Image.open(ruta).convert("RGB"), (ancho, alto), Image.LANCZOS)
    b = io.BytesIO()
    im.quantize(256, method=Image.MEDIANCUT, dither=Image.FLOYDSTEINBERG).save(b, "PNG")
    return b.getvalue()


def main():
    if len(sys.argv) not in (2, 3):
        sys.exit(__doc__)
    aqui = os.path.dirname(os.path.abspath(__file__))
    juego = sys.argv[1]
    vpk = sys.argv[2] if len(sys.argv) == 3 else os.path.join(aqui, "FadingVita.vpk")
    if not os.path.isfile(vpk):
        sys.exit(f"No encuentro el VPK publicado: {vpk}")
    for n in NECESARIOS:
        if not os.path.isfile(os.path.join(juego, n)):
            sys.exit(f"Falta {n} en {juego}")
    h = hashlib.sha256()
    with open(os.path.join(juego, "data.win"), "rb") as f:
        for trozo in iter(lambda: f.read(1 << 20), b""):
            h.update(trozo)
    version = ADMITIDAS.get(h.hexdigest())
    if not version:
        sys.exit(f"Version no admitida (SHA-256 de data.win: {h.hexdigest()}).\nHace falta: {', '.join(ADMITIDAS.values())}")
    print("Juego comprobado:", version)

    nuevas = {}
    for n, (dentro, an, al) in IMAGENES.items():
        ruta = os.path.join(aqui, "imagenes", n)
        if os.path.isfile(ruta):
            nuevas[dentro] = prepara(ruta, an, al)
    salida = os.path.splitext(os.path.abspath(vpk))[0] + "_personal.vpk"
    with zipfile.ZipFile(vpk) as z, zipfile.ZipFile(salida, "w", zipfile.ZIP_DEFLATED) as s:
        for i in z.infolist():
            d = nuevas.get(i.filename)
            if d is None:
                d = z.read(i)
            if nuevas and i.filename == "sce_sys/livearea/contents/template.xml":
                # otro numero de version para que la consola refresque la LiveArea
                d = re.sub(rb'content-rev="(\d+)"', lambda m: b'content-rev="%d"' % (int(m[1]) + 1), d)
            s.writestr(i, d)
    print("\nVPK:", salida)
    print("Imagenes tuyas:", ", ".join(sorted(nuevas)) or "ninguna (quedan las del VPK publicado)")
    print("No lleva datos ni codigo del juego.")
    print("Copia a ux0:data/fading/ en la Vita:", ", ".join(NECESARIOS))


if __name__ == "__main__":
    main()
