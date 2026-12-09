#!/usr/bin/env python3
"""Sprites de las especies propias (Bumpy y su linea) en el formato TPK2 de PMD.

Si hay un pack de animaciones (tools/custom/<pack>/animations.json + sheets/<Accion>.png,
una tira horizontal por accion) se usa tal cual: las 12 acciones con sus tiempos.
Si no, y hay una hoja de idle en pixel art (tools/custom/<slug>_idle_sheet.png: frames
cuadrados en fila, fondo transparente) se usa tal cual: sus frames son la accion
Idle y el resto de acciones se derivan de ella. Si no, parte de la ilustracion
(tools/custom/<slug>.png, fondo liso o degradado), la recorta, la reduce a pixel
art y genera las mismas acciones que
pack_pmd.py (Idle, Walk, Sleep, Eat, Hurt, Attack, Pose, Hop, Nod, DeepBreath,
Sit) con animaciones sencillas. Tambien la version shiny (llamas azules).

  python3 tools/custom_mons.py            # todas las de CUSTOM_ART
  python3 tools/custom_mons.py preview    # ademas tools/custom/preview.png

Navidad: la cuidadora de la Guarderia sale de tools/custom/caretaker_pack/
(mismo formato: animations.json + sheets/<Accion>.png; basta con Idle, Pose y
Nod) y se escribe como p255.bin. Sin pack, la placa dibuja una figurita.
"""
import os, struct, sys, colorsys
import numpy as np
from PIL import Image
from scipy import ndimage as ndi

HERE = os.path.dirname(os.path.abspath(__file__))
ART = os.path.join(HERE, 'custom')
OUT = os.path.join(HERE, 'sdcard', 'mons')

# dex -> (ilustracion, alto del sprite en px, la ilustracion mira a la derecha?)
CUSTOM_ART = {
    252: ('bumpy.png', 32, True),
    253: ('bumpy_2.png', 40, True),
    254: ('bumpy_3.png', 48, True),
}
MAX_COLORS = 24        # solo para las ilustraciones reducidas
SHEETS = {252: 'bumpy_idle_sheet.png', 253: 'bumpy_2_idle_sheet.png', 254: 'bumpy_3_idle_sheet.png'}
PACKS = {252: 'bumpy_pack/stage_1', 253: 'bumpy_pack/stage_2', 254: 'bumpy_pack/stage_3'}
CARETAKER_PACK = 'caretaker_pack'   # -> p255.bin (sin version shiny)
CARETAKER_DEX = 255
SHEET_MS = 160         # ms por frame del idle dibujado a mano


# ---------- recorte ----------
def segment(im, T=26):
    im = im.astype(float)
    H, W, _ = im.shape
    L = im[:, :8].mean(1); R = im[:, -8:].mean(1)
    t = np.linspace(0, 1, W)[None, :, None]
    bg = L[:, None, :] * (1 - t) + R[:, None, :] * t
    diff = np.linalg.norm(im - bg, axis=2)
    ratio = (im + 1) / (bg + 1)
    shade = (ratio.std(2) < 0.05) & (ratio.mean(2) > 0.6) & (ratio.mean(2) < 1.0)
    lab, n = ndi.label((diff < T) | shade)
    keep = set(np.unique(np.r_[lab[0], lab[-1], lab[:, 0], lab[:, -1]])) - {0}
    idx = np.arange(1, n + 1)
    for i, a, m in zip(idx, ndi.sum(np.ones_like(diff), lab, idx), ndi.median(diff, lab, idx)):
        if a > 1500 and m < 20:
            keep.add(i)   # fondo encerrado entre las patas
    fg = ~np.isin(lab, list(keep))
    fg = biggest(ndi.binary_opening(fg, iterations=2))
    holes = ndi.binary_fill_holes(fg) & ~fg
    hl, hn = ndi.label(holes)
    hs = ndi.sum(holes, hl, range(1, hn + 1))
    fg |= np.isin(hl, [i + 1 for i, v in enumerate(hs) if v < 1500])
    # sombra del suelo: rosa apagado en la franja baja
    ys = np.where(fg.any(1))[0]
    y0 = int(ys[0] + (ys[-1] - ys[0]) * 0.72)
    mx, mn = im.max(2), im.min(2)
    sat = (mx - mn) / (mx + 1)
    sh = (sat > 0.25) & (sat < 0.58) & (im[:, :, 1] > 70) & (im[:, :, 0] > im[:, :, 1]) & (mx < 215)
    sh[:y0] = False
    return biggest(ndi.binary_opening(fg & ~sh, iterations=2))


def biggest(m):
    lab, n = ndi.label(m)
    if n == 0:
        return m
    s = ndi.sum(m, lab, range(1, n + 1))
    return lab == (np.argmax(s) + 1)


# ---------- pixel art ----------
def pixelate(path, height):
    rgb = np.asarray(Image.open(path).convert('RGB'))
    fg = segment(rgb)
    ys, xs = np.where(fg)
    rgb = rgb[ys.min():ys.max() + 1, xs.min():xs.max() + 1]
    a = fg[ys.min():ys.max() + 1, xs.min():xs.max() + 1].astype(float)
    h0, w0 = a.shape
    inner = height - 2                      # 1px de contorno arriba y abajo
    w = max(1, round(w0 * inner / h0))
    k = h0 / inner                          # pixeles de origen por pixel final
    # suaviza la textura fina antes de reducir (si no, sale ruido de pixeles)
    rgbf = ndi.gaussian_filter(rgb.astype(float) * a[..., None], (k * 0.25, k * 0.25, 0))
    af = ndi.gaussian_filter(a, k * 0.25)
    pre = np.dstack([np.clip(rgbf, 0, 255), af * 255]).astype(np.uint8)
    small = np.asarray(Image.fromarray(pre, 'RGBA').resize((w, inner), Image.BOX)).astype(float)
    al = small[..., 3] / 255
    col = np.where(al[..., None] > 0, small[..., :3] / np.maximum(al[..., None], 1e-6), 0)
    mask = biggest(al > 0.5)
    col = np.clip(col, 0, 255)
    col = np.clip(col + 0.7 * (col - ndi.gaussian_filter(col, (0.8, 0.8, 0))), 0, 255)  # nitidez: ojos y bordes
    col = np.clip((col - 128) * 1.1 + 128, 0, 255)
    # lienzo con 1px de margen y contorno exterior oscuro (estilo PMD)
    H2, W2 = inner + 2, w + 2
    m2 = np.zeros((H2, W2), bool); m2[1:-1, 1:-1] = mask
    c2 = np.zeros((H2, W2, 3)); c2[1:-1, 1:-1] = col
    ring = ndi.binary_dilation(m2) & ~m2
    img = np.zeros((H2, W2, 4), np.uint8)
    img[..., :3] = c2.astype(np.uint8)
    img[ring, :3] = (74, 30, 46)            # granate muy oscuro
    img[..., 3] = (m2 | ring) * 255
    return img


def shiny(img):
    """Llamas azules: gira el tono de los rosas/naranjas saturados."""
    out = img.copy()
    for y in range(img.shape[0]):
        for x in range(img.shape[1]):
            if not img[y, x, 3]:
                continue
            r, g, b = img[y, x, :3] / 255
            h, s, v = colorsys.rgb_to_hsv(r, g, b)
            if s > 0.5 and v > 0.62 and (h > 0.85 or h < 0.17):    # llamas: rosa, magenta, naranja, amarillo
                h = (h + 0.55) % 1.0                  # -> azul / cian
                out[y, x, :3] = [int(c * 255) for c in colorsys.hsv_to_rgb(h, s, v)]
    return out


# ---------- animaciones ----------
def canvas(w, h):
    return np.zeros((h, w, 4), np.uint8)


def paste(dst, src, x, y):
    h, w = src.shape[:2]
    H, W = dst.shape[:2]
    x0, y0 = max(0, x), max(0, y)
    x1, y1 = min(W, x + w), min(H, y + h)
    if x1 <= x0 or y1 <= y0:
        return dst
    s = src[y0 - y:y1 - y, x0 - x:x1 - x]
    m = s[..., 3] > 0
    dst[y0:y1, x0:x1][m] = s[m]
    return dst


def squash(img, fy):
    h, w = img.shape[:2]
    nh = max(1, round(h * fy))
    return np.asarray(Image.fromarray(img, 'RGBA').resize((w, nh), Image.NEAREST))


def stretch_w(img, fx):
    h, w = img.shape[:2]
    return np.asarray(Image.fromarray(img, 'RGBA').resize((max(1, round(w * fx)), h), Image.NEAREST))


def flash(img, k=0.6):
    o = img.copy()
    o[..., :3] = (o[..., :3] * (1 - k) + 255 * k).astype(np.uint8)
    return o


def frame_on(img, W, H, dx=0, dy=0):
    """img apoyado en el suelo (abajo), centrado, con desplazamiento."""
    c = canvas(W, H)
    h, w = img.shape[:2]
    return paste(c, img, (W - w) // 2 + dx, H - h + dy)


def bob_top(img, px):
    """sube/baja la mitad de arriba (respirar / asentir) sin mover las patas."""
    h = img.shape[0]
    cut = int(h * 0.55)
    top, bot = img[:cut], img[cut:]
    c = canvas(img.shape[1], h + abs(px))
    paste(c, bot, 0, c.shape[0] - bot.shape[0])
    paste(c, top, 0, c.shape[0] - bot.shape[0] - cut + (0 if px < 0 else px) - (px if px > 0 else 0) + (px if px < 0 else 0))
    return c


def load_sheet(path):
    """Frames de una hoja horizontal de frames cuadrados, recortados todos al
    mismo rectangulo (asi no bailan) y con alfa binario."""
    a = np.asarray(Image.open(path).convert('RGBA')).copy()
    fh = a.shape[0]
    n = a.shape[1] // fh
    a[..., 3] = np.where(a[..., 3] > 127, 255, 0)
    frames = [a[:, i * fh:(i + 1) * fh] for i in range(n)]
    union = np.any([f[..., 3] > 0 for f in frames], axis=0)
    ys, xs = np.where(union)
    return [f[ys.min():ys.max() + 1, xs.min():xs.max() + 1] for f in frames]


def load_pack(folder):
    """Las 12 acciones de un pack: [(id, [frames RGBA], [ms])] ordenadas por id."""
    import json
    meta = json.load(open(os.path.join(folder, 'animations.json'), encoding='utf-8'))
    acts = []
    for name, m in meta.items():
        sheet = np.asarray(Image.open(os.path.join(folder, 'sheets', name + '.png')).convert('RGBA')).copy()
        sheet[..., 3] = np.where(sheet[..., 3] > 127, 255, 0)
        w, h, n = m['width'], m['height'], m['frames']
        assert sheet.shape[:2] == (h, w * n), f'{folder}/{name}: tamano de hoja'
        frames = [sheet[:, i * w:(i + 1) * w] for i in range(n)]
        acts.append((m['action_id'], frames, list(m['durations_ms'])))
    return sorted(acts, key=lambda a: a[0])


def actions(img, idle=None):
    h, w = img.shape[:2]
    W, H = w + 8, h + 6
    A = []
    # 0 Idle: respira (la parte de arriba sube 1px)
    if idle:   # idle dibujado a mano: se usa tal cual
        A.append((0, [frame_on(f, W, H) for f in idle], [SHEET_MS] * len(idle)))
    else:
        A.append((0, [frame_on(img, W, H), frame_on(img, W, H, dy=0), frame_on(squash(img, (h - 1) / h), W, H), frame_on(squash(img, (h - 1) / h), W, H)], [420, 200, 420, 200]))
    # 1/2 Walk: botecitos (con los frames del idle si los hay, para que se mueva)
    src = idle if idle else [img] * 4
    for aid, flip in ((1, True), (2, False)):
        fr = [frame_on(f[:, ::-1] if flip else f, W, H, dy=(-1 if i % 2 else 0)) for i, f in enumerate(src)]
        A.append((aid, fr, [110] * len(fr)))
    # 3 Sleep: tumbado (aplastado) respirando
    lying = squash(img, 0.62)
    A.append((3, [frame_on(lying, W, H), frame_on(squash(img, 0.58), W, H)], [700, 817]))
    # 4 Eat: cabeza abajo / arriba
    eat_dn = squash(img, (h - 2) / h)
    A.append((4, [frame_on(eat_dn, W, H), frame_on(img, W, H), frame_on(eat_dn, W, H), frame_on(img, W, H)], [140, 187, 140, 187]))
    # 5 Hurt: retrocede y destella
    A.append((5, [frame_on(flash(img), W, H, dx=-2), frame_on(img, W, H, dx=-1)], [70, 187]))
    # 6 Attack: embiste
    A.append((6, [frame_on(img, W + 12, H, dx=d) for d in (-2, -3, 2, 5, 6, 4, 1, 0)], [93, 93, 70, 70, 70, 93, 93, 93]))
    # 7 Pose: saltito de orgullo
    A.append((7, [frame_on(img, W, H + 4, dy=d) for d in (0, -3, -4, -2, 0)], [187, 70, 70, 70, 187]))
    # 8 Hop: salto alto
    hop = [0, -6, -12, -16, -18, -18, -16, -12, -6, 0]
    A.append((8, [frame_on(img, W, H + 20, dy=d) for d in hop], [70, 70, 70, 70, 93, 93, 70, 70, 70, 70]))
    # 9 Nod: asiente
    A.append((9, [frame_on(img, W, H), frame_on(squash(img, (h - 2) / h), W, H), frame_on(img, W, H)], [140, 187, 140]))
    # 10 DeepBreath: se hincha y suelta
    big = squash(stretch_w(img, 1.06), (h + 2) / h)
    A.append((10, [frame_on(img, W + 4, H + 4), frame_on(big, W + 4, H + 4), frame_on(big, W + 4, H + 4), frame_on(img, W + 4, H + 4)], [280, 420, 280, 233]))
    # 11 Sit
    sit = squash(img, 0.85)
    A.append((11, [frame_on(sit, W, H), frame_on(sit, W, H), frame_on(sit, W, H)], [187, 187, 187]))
    return A


# ---------- TPK2 ----------
def rgb565(r, g, b):
    return (r >> 3) << 11 | (g >> 2) << 5 | (b >> 3)


def quantize_all(acts, n=MAX_COLORS):
    allpx = np.concatenate([f[f[..., 3] > 0][:, :3] for _, fr, _ in acts for f in fr])
    uniq = np.unique(allpx, axis=0)
    if len(uniq) <= 254:          # pixel art: paleta exacta (0xFF = transparente)
        return uniq.astype(int)
    pimg = Image.fromarray(allpx.reshape(-1, 1, 3).astype(np.uint8), 'RGB').quantize(n, method=Image.Quantize.MEDIANCUT)
    pal = np.array(pimg.getpalette()[:n * 3]).reshape(-1, 3)
    return pal


def write_tpk2(path, acts, ncolors=MAX_COLORS):
    pal = quantize_all(acts, ncolors)
    packed = []
    for aid, frames, ms in acts:
        hh, ww = frames[0].shape[:2]
        data = bytearray()
        for f in frames:
            rgb = f[..., :3].reshape(-1, 3).astype(int)
            d = ((rgb[:, None, :] - pal[None, :, :]) ** 2).sum(2).argmin(1)
            d[f[..., 3].reshape(-1) == 0] = 0xFF
            data += bytes(d.astype(np.uint8))
        packed.append((aid, ww, hh, len(frames), ms, bytes(data)))
    with open(path, 'wb') as f:
        f.write(b'TPK2')
        f.write(struct.pack('<BH', len(packed), len(pal)))
        for r, g, b in pal:
            f.write(struct.pack('<H', rgb565(int(r), int(g), int(b))))
        for aid, w, h, nf, ms, data in packed:
            assert w < 256 and h < 256
            f.write(struct.pack('<4B', aid, w, h, nf))
            f.write(struct.pack(f'<{nf}H', *ms))
            f.write(data)
    return pal


def main():
    os.makedirs(OUT, exist_ok=True)
    prev = []
    for dex, (fn, height, faces_right) in CUSTOM_ART.items():
        pack = os.path.join(ART, PACKS.get(dex, ''))
        if PACKS.get(dex) and os.path.exists(os.path.join(pack, 'animations.json')):
            acts = load_pack(pack)
            for sh in (False, True):
                a2 = [(i, [shiny(f) for f in fr] if sh else fr, ms) for i, fr, ms in acts]
                path = os.path.join(OUT, f"p{'s' if sh else ''}{dex:03d}.bin")
                pal = write_tpk2(path, a2, 254)
                print(f"  -> {os.path.basename(path)}: pack, {len(a2)} acciones, "
                      f"{sum(len(f) for _, f, _ in a2)} frames, {len(pal)} colores, {os.path.getsize(path) / 1024:.0f} KB")
                prev.append(a2[0][1][0])
            continue
        sheet = os.path.join(ART, SHEETS.get(dex, ''))
        idle = load_sheet(sheet) if SHEETS.get(dex) and os.path.exists(sheet) else None
        img = idle[0] if idle else pixelate(os.path.join(ART, fn), height)
        if not faces_right:
            img = img[:, ::-1]
            idle = [f[:, ::-1] for f in idle] if idle else None
        for sh in (False, True):
            im = shiny(img) if sh else img
            idl = [shiny(f) for f in idle] if (idle and sh) else idle
            path = os.path.join(OUT, f"p{'s' if sh else ''}{dex:03d}.bin")
            pal = write_tpk2(path, actions(im, idl), 254 if idle else MAX_COLORS)
            print(f"  -> {os.path.basename(path)}: {im.shape[1]}x{im.shape[0]}, {len(pal)} colores, {os.path.getsize(path) / 1024:.0f} KB")
            prev.append(im)
    care = os.path.join(ART, CARETAKER_PACK)
    if os.path.exists(os.path.join(care, 'animations.json')):
        acts = load_pack(care)
        path = os.path.join(OUT, f"p{CARETAKER_DEX:03d}.bin")
        pal = write_tpk2(path, acts, 254)
        print(f"  -> {os.path.basename(path)}: cuidadora, {len(acts)} acciones, {len(pal)} colores, "
              f"{os.path.getsize(path) / 1024:.0f} KB")
        prev.append(acts[0][1][0])
    if 'preview' in sys.argv:
        sc = 6
        W = sum(p.shape[1] for p in prev) * sc + 20 * len(prev)
        Hh = max(p.shape[0] for p in prev) * sc + 20
        o = Image.new('RGBA', (W, Hh), (34, 34, 40, 255))
        x = 10
        for p in prev:
            im = Image.fromarray(p, 'RGBA').resize((p.shape[1] * sc, p.shape[0] * sc), Image.NEAREST)
            o.paste(im, (x, Hh - 10 - im.height), im)
            x += im.width + 20
        o.save(os.path.join(ART, 'preview.png'))
        print('preview:', os.path.join(ART, 'preview.png'))


if __name__ == '__main__':
    main()
