# NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
# SPDX-License-Identifier: AGPL-3.0-only
"""The pictures on the two covers, composed in layers at 300 dpi; run cover.py, not this file.

The user manual: the editor's window playing a preset, in front of the four waveforms morphing into
each other, with the visualizer's landscape below. Volume 2: the window on a sawtooth, FM curves and
equations of the book, and below them the sawtooth's harmonics, depth being frequency, with their
sum as the front line.

The windows and the landscape are renders of the built synth (docs/images/captures/cover-*.webp, see
README.md here). Everything else is drawn from formulas. The picture is a raster; on the cover's SVG
the words lie over it as outlines, so they print sharp.
"""
import base64
import io
import pathlib

import numpy as np
from PIL import Image, ImageChops, ImageDraw, ImageFilter
import cover as C
import matplotlib.pyplot as plt
from matplotlib.colors import to_rgb
from matplotlib.textpath import TextPath
plt.rcParams["mathtext.fontset"] = "stix"
ART = pathlib.Path(__file__).resolve().parent.parent / "images" / "captures"
W, H = 2480, 3507
MM = 300 / 25.4
W_PT, H_PT = C.W_MM / 25.4 * 72, C.H_MM / 25.4 * 72
TEAL, VIOLET = "#2ff3e0", "#9c6cff"


def px(mm):
    return int(round(mm * MM))


def Y(mm):                                          # page mm (up) -> pixel (down)
    return int(round(H - mm * MM))


def layer():
    fig = plt.figure(figsize=(C.W_MM / 25.4, C.H_MM / 25.4))
    ax = fig.add_axes([0, 0, 1, 1])
    ax.set_xlim(0, C.W_MM)
    ax.set_ylim(0, C.H_MM)
    ax.axis("off")
    fig.patch.set_alpha(0)
    ax.patch.set_alpha(0)
    return fig, ax


def grab(fig):
    fig.set_dpi(300)
    fig.canvas.draw()
    im = Image.fromarray(np.asarray(fig.canvas.buffer_rgba()).copy())
    plt.close(fig)
    return im if im.size == (W, H) else im.resize((W, H), Image.LANCZOS)


def sky(seed, glows):
    yy, xx = np.mgrid[0:H // 4, 0:W // 4].astype("f4")
    yy = (1 - yy / (H // 4)) * C.H_MM
    xx = xx / (W // 4) * C.W_MM
    a = np.zeros((H // 4, W // 4, 3), "f4") + np.array(to_rgb("#04060d"))
    for x, y, rx, ry, col, s in glows:
        a += s * np.exp(-((xx - x) / rx) ** 2 - ((yy - y) / ry) ** 2)[:, :, None] * np.array(to_rgb(col))
    a = np.asarray(Image.fromarray((np.clip(a, 0, 1) * 255).astype("u1")).resize((W, H), Image.BICUBIC)).astype("f4")
    r = np.random.default_rng(seed)
    a += r.normal(0, 1.1, (H, W, 1))                  # dither: no banding in print
    im = Image.fromarray(np.clip(a, 0, 255).astype("u1"))
    fig, ax = layer()
    n = 260
    ax.scatter(r.uniform(0, 210, n), r.uniform(90, 297, n), s=r.exponential(.5, n), c="#cfeaff", alpha=.45, lw=0)
    s = grab(fig)
    im.paste(s, (0, 0), s)
    return im


def warp(img, quad):
    """img onto the page so that its corners land on quad (tl, tr, br, bl; pixels)."""
    w, h = img.size
    A = []
    b = []
    for (x, y), (u, v) in zip(quad, ((0, 0), (w, 0), (w, h), (0, h))):
        A += [[x, y, 1, 0, 0, 0, -u * x, -u * y], [0, 0, 0, x, y, 1, -v * x, -v * y]]
        b += [u, v]
    k = np.linalg.solve(np.array(A, float), np.array(b, float))
    return img.transform((W, H), Image.PERSPECTIVE, k, Image.BICUBIC)


def gui(name):
    im = Image.open(ART / name).convert("RGBA")
    w, h = im.size
    m = Image.new("L", (w, h), 0)
    ImageDraw.Draw(m).rounded_rectangle((2, 2, w - 3, h - 3), w // 80, fill=255)
    im.putalpha(m)
    return im


def place(page, name, quad, rim=TEAL, glow="#19e6ff"):
    q = [(px(x), Y(y)) for x, y in quad]
    g = warp(gui(name), q)
    al = g.getchannel("A")
    small = al.resize((W // 8, H // 8))
    for rad, s, col in ((34, .55, glow), (12, .5, glow), (4, .5, rim)):
        b = small.filter(ImageFilter.GaussianBlur(rad)).resize((W, H), Image.BICUBIC)
        add(page, Image.composite(Image.new("RGB", (W, H), col), Image.new("RGB", (W, H)), b.point(lambda v, s=s: int(v * s))))
    page.paste(g, (0, 0), g)
    fig, ax = layer()
    p = quad + quad[:1]
    for lw, a in ((9, .07), (4.5, .16), (1.3, .95)):
        ax.plot([x for x, _ in p], [y for _, y in p], color=rim, lw=lw, alpha=a, solid_joinstyle="round")
    r = grab(fig)
    page.paste(r, (0, 0), r)


def add(page, rgb):
    page.paste(ImageChops.screen(page, rgb))


def scan(page):
    a = np.asarray(page).astype("f4")
    d = np.ones(H, "f4")
    d[(np.arange(H) % 9) < 2] = .90
    page.paste(Image.fromarray((a * d[:, None, None]).astype("u1")))


def text(title, subtitle, version, date):
    """The words of the front cover, clear behind."""
    fig, ax = layer()
    C.draw_title(fig, ax, 105, 271)
    C.glow(ax, [20, 190], [254.5, 254.5], C.PHOSPHOR_GLOW, lw=.5, alpha=.7, zorder=40)
    C.glow_text(ax, 20, 245.5, f"> {title}", C.CYAN, 34 if len(title) < 16 else 32, C.VT323, halo=C.CYAN, ha="left", va="center")
    C.glow_text(ax, 20, 236.3, subtitle, "#9fd8c4", 9.2, C.PLEX, ha="left", va="center")
    C.glow_text(ax, 16, 17, f"VERSION {version}  ·  {date.upper()}", C.CYAN, 9, C.PLEX_SEMI, halo=C.CYAN, ha="left", va="center")
    C.draw_project_line(fig, ax, 194, 17)
    return fig


def manual(bare=False):
    page = sky(3, [(105, 165, 95, 60, "#3a1a78", .38), (105, 120, 130, 26, "#c02a90", .22), (105, 270, 90, 30, "#0b4a44", .35)])
    # the four shapes, from sine to sawtooth, stream across the page and through the window
    fig, ax = layer()
    x = np.linspace(-4, 214, 1500)
    n = 34
    for r in range(n):
        u = r / (n - 1) * 3
        k = min(int(u), 2)
        f = u - k
        f = f * f * (3 - 2 * f)
        ph = (x - 105) / 62
        w = (1 - f) * C.wave(k, ph) + f * C.wave(k + 1, ph)
        d = np.abs(x - 105) / 105
        spread = .55 + .45 * d ** 1.5
        y = 173 + (46 - 92 * r / (n - 1)) * spread * 1.12 + w * 4.6 * (.35 + .65 * d)
        col = C.mix(C.CYAN, C.MAGENTA, u / 1.5) if u < 1.5 else C.mix(C.MAGENTA, C.AMBER, (u - 1.5) / 1.5)
        st = r % 11 == 0
        C.glow(ax, x, y, col, lw=1.3 if st else .6, alpha=1 if st else .6)
    art = grab(fig)
    page.paste(art, (0, 0), art)
    if not bare:
        place(page, "cover-window.webp", [(26, 229), (184, 229), (193, 116), (17, 116)])
    land = Image.open(ART / "cover-landscape.webp").convert("RGBA")
    land = land.resize((W, 1730), Image.LANCZOS)
    page.paste(land, (0, Y(121.5) - 173), land)
    a = np.asarray(page).astype("f4")
    k = np.clip((np.arange(H) - Y(40)) / (Y(8) - Y(40)), 0, 1)[:, None, None]
    page.paste(Image.fromarray((a * (1 - .75 * k)).astype("u1")))
    scan(page)
    return page


def book(bare=False):
    page = sky(8, [(150, 190, 70, 60, "#5a1a80", .42), (40, 120, 100, 40, "#0c4a66", .40), (105, 60, 120, 30, "#0b4a44", .30)])
    fig, ax = layer()
    # an FM wave at RATIO 2 against itself a quarter cycle later: one closed curve for each INDEX from 0.5 to 3.1
    t = np.linspace(0, 1, 2400)
    for i in range(46):
        index = .5 + 2.6 * i / 45
        c = C.mix(C.CYAN, VIOLET, i / 22) if i < 23 else C.mix(VIOLET, C.MAGENTA, (i - 23) / 22)

        def s(t):
            return np.sin(2 * np.pi * t + index * np.sin(4 * np.pi * t + .6))

        last = i == 45
        C.glow(ax, 152 + 45 * s(t), 181 + 45 * s(t + .25), c, lw=1.1 if last else .42, alpha=.95 if last else .42)
    # equations of the book, as if written on the glass
    eq = [(16, 225.5, r"$y[n]=\sum_k\; b_k\,x[n-k]\;-\;\sum_k\; a_k\,y[n-k]$", 13), (150, 231.5, r"$e^{j\beta\sin\varphi}=\sum_n\; J_n(\beta)\,e^{jn\varphi}$", 12),
          (152, 128, r"$f_a=|k f_0-mF_s|$", 13), (139, 117, r"$H(z)=\dfrac{1}{1-g\,z^{-\tau}}$", 15)]
    for x, y, s, z in ([] if bare else eq):
        ax.text(x, y, s, color="#8ff0d8", fontsize=z, alpha=.8, va="center", zorder=60)
    art = grab(fig)
    page.paste(art, (0, 0), art)
    if not bare:
        place(page, "cover-window-saw.webp", [(12, 219), (136, 210), (136, 134), (12, 121)], rim=C.MAGENTA, glow="#b03ad0")
    # the sawtooth and its harmonics: depth is frequency, and the front line is their sum
    fig, ax = layer()
    N = 26
    t = np.linspace(0, 2, 1200)

    def P(x, y, z):                                   # x, y page units at the front; z 0..1 to the back
        s = 1 / (1 + 1.15 * z)
        return 105 + (x - 105) * s + 34 * (1 - s), 142 - (142 - 62) * s + y * s

    X = -24 + 224 * t / 2 * 1.12
    for g in range(0, 9):
        gx = -24 + g * 31.4
        a, b = P(gx, 0, .06), P(gx, 0, 1)
        ax.plot([a[0], b[0]], [a[1], b[1]], color=C.PHOSPHOR_GLOW, lw=.5, alpha=.16)
    for k in range(N, 0, -1):
        z = .06 + .94 * (k - 1) / (N - 1)
        u = (k - 1) / (N - 1)
        y = -25 * np.sin(2 * np.pi * k * t) / k ** .8
        c = C.mix(C.CYAN, VIOLET, u * 2) if u < .5 else C.mix(VIOLET, C.MAGENTA, u * 2 - 1)
        px_, py_ = P(X, y, z)
        zo = 10 + 2 * (N - k)
        ax.fill_between(px_, py_, P(X, 0 * t - 34, z)[1], color="#060912", alpha=.50, lw=0, zorder=zo)
        C.glow(ax, px_, py_, c, lw=.95 - .35 * u, alpha=.95 - .35 * u, zorder=zo + 1)
    s = -sum(np.sin(2 * np.pi * k * t) / k for k in range(1, N + 1)) * 2 / np.pi
    qx, qy = P(X, 15 * s, -.10)
    for i in range(40):                               # the ground under the sum fades out
        ax.fill_between(qx, qy - 1.0 * i, qy - 1.0 * (i + 1), color=C.mix("#0d4a48", "#04060d", i / 39), alpha=.93, lw=0, zorder=80)
    ax.fill_between(qx, qy - 40, -5, color="#04060d", lw=0, zorder=80)
    for w, a in [(3 + 2.2 * j, .075 - .006 * j) for j in range(11)]:
        ax.plot(qx, qy, color=TEAL, lw=w, alpha=a, zorder=82)
    ax.plot(qx, qy, color="#b8fff6", lw=2.0, zorder=83)
    art = grab(fig)
    page.paste(art, (0, 0), art)
    scan(page)
    return page


# the sheet for a printer: back cover, spine and front cover, with 3 mm of bleed on every side
PAGE_MM = .06                                     # thickness a printed page (half a leaf) adds: an estimate
BLEED = 3


def smooth(x, a, b):
    u = np.clip((x - a) / (b - a), 0, 1)
    return u * u * (3 - 2 * u)


def spine(w_mm, volume, title, accent):
    """The spine's words, clear behind: read from top to bottom, as on English books."""
    fig = plt.figure(figsize=(C.H_MM / 25.4, w_mm / 25.4))
    ax = fig.add_axes([0, 0, 1, 1])
    ax.set_xlim(0, C.H_MM)
    ax.set_ylim(0, w_mm)
    ax.axis("off")
    fig.patch.set_alpha(0)
    ax.patch.set_alpha(0)
    m = w_mm / 2
    big = min(w_mm * 2.55, 33)
    x = 15 + w_mm
    def put(x, s, col, size, fp, ha="left"):
        cap = TextPath((0, 0), "N", size=size, prop=fp).get_extents()      # capitals centred on the spine
        t = C.glow_text(ax, x, m - (cap.y0 + cap.y1) / 2 * 25.4 / 72, s, col, size, fp, halo=col, ha=ha, va="baseline")
        fig.canvas.draw()
        return t.get_window_extent().transformed(ax.transData.inverted()).x1
    x = put(x, "NEONSYNTH", C.PHOSPHOR, big, C.VT323) + 5
    x = put(x, f"> {title}", accent, big * .8, C.VT323) + 6
    end = C.H_MM - 15 - w_mm * .7
    put(end, f"VOL. {volume}", "#9fd8c4", 8.5, C.PLEX_SEMI, "right")
    fig.set_dpi(300)
    fig.canvas.draw()
    im = Image.fromarray(np.asarray(fig.canvas.buffer_rgba()).copy())
    plt.close(fig)
    im = im.resize((H, px(w_mm)), Image.LANCZOS).transpose(Image.Transpose.ROTATE_270)
    n = px(w_mm * .74)
    ic = Image.open(C.ICON).convert("RGB").resize((n, n), Image.LANCZOS)
    k = np.hypot(*(np.mgrid[0:n, 0:n] - (n - 1) / 2))
    al = Image.fromarray((np.clip(C.ICON_RING * 1.03 * n - k, 0, 1) * 255).astype("u1"))
    im.paste(ic, ((im.width - n) // 2, px(12)), al)
    fig, ax = layer()
    C.draw_project_line(fig, ax, 194, 17)
    g = grab(fig)      # its logo alone
    cols = np.asarray(g)[:, :, 3].any(0)
    a = int(np.argmax(cols))
    b = a + int(np.argmin(cols[a:]))
    g = g.crop((a, 0, b, H))
    g = g.crop(g.getbbox())
    n = px(w_mm * .58)
    g = g.resize((n, round(n * g.height / g.width)), Image.LANCZOS)
    im.alpha_composite(g, ((im.width - n) // 2, H - px(12) - g.height))
    return im


def sheet(path, kind, words, spine_mm):
    from pypdf import PdfWriter                      # from docs/requirements-manual.txt; only the sheet needs it
    from pypdf.generic import RectangleObject
    draw = {"manual": manual, "book": book}[kind]
    front = draw()
    t = grab(text(*words))
    front.paste(t, (0, 0), t)
    front = np.asarray(front).astype("f4")
    bare = np.asarray(draw(bare=True)).astype("f4")
    w = px(spine_mm)
    b = px(BLEED)
    left = b + W + w
    # the art runs on over the spine as its mirror image, and the window's glow fades out on the way
    # (stretched a little towards the far edge, so that one page's width of art covers spine, back and bleed)
    n = np.arange(left)[::-1].astype("f4")
    u = n - n * n * (left - W) / (left - 1) ** 2
    i = np.minimum(u.astype(int), W - 2)
    q = (u - i)[None, :, None]
    f, s = ((1 - q) * a[:, i] + q * a[:, i + 1] for a in (front, bare))
    k = smooth(left - np.arange(left), 0, w)[None, :, None]
    art = f * (1 - k) + s * k
    x = np.arange(left)
    e = px(2.2)                  # the spine is darker, with soft edges that forgive the fold
    d = 1 - .90 * smooth(x, left - w - e // 2, left - w + e) * (1 - smooth(x, left - e, left + e // 2))
    page = np.concatenate([art * d[None, :, None], front], 1)
    page = Image.fromarray(np.pad(page, ((b, b), (0, b), (0, 0)), "reflect").astype("u1"))
    t = spine(spine_mm, 1 if kind == "manual" else 2, words[0], C.CYAN if kind == "manual" else C.MAGENTA)
    page.paste(t, (b + W, b), t)
    width, height = (n / 300 * 72 for n in page.size)
    m = BLEED / 25.4 * 72
    pdf = io.BytesIO()
    page.save(pdf, "PDF", resolution=300, quality=95)
    writer = PdfWriter(clone_from=pdf)
    p = writer.pages[0]
    p.bleedbox = RectangleObject((0, 0, width, height))
    p.trimbox = RectangleObject((m, m, width - m, height - m))
    writer.write(path)
    return spine_mm


def cover(out, kind, words):
    """out/cover.svg, the picture with the words over it as outlines, and out/cover.png at 150 dpi."""
    page = {"manual": manual, "book": book}[kind]()
    jpg = io.BytesIO()
    page.save(jpg, "JPEG", quality=93, subsampling=0)
    svg = io.StringIO()
    fig = text(*words)
    fig.savefig(svg, format="svg", metadata={"Date": None, "Creator": None}, transparent=True)
    head, mark, rest = svg.getvalue().partition('<g id="figure_1">')
    assert mark, "matplotlib's SVG has no figure_1 group to put the picture in"
    image = (f'<image width="{W_PT:.4f}" height="{H_PT:.4f}" preserveAspectRatio="none" '
             f'xlink:href="data:image/jpeg;base64,{base64.b64encode(jpg.getvalue()).decode()}"/>')
    (out / "cover.svg").write_text(head + mark + "\n  " + image + rest, encoding="utf-8")
    t = grab(fig)
    page.paste(t, (0, 0), t)
    page.resize((W // 2, round(H / 2)), Image.LANCZOS).save(out / "cover.png", dpi=(150, 150), optimize=True)
