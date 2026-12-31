"""Los fondos: paisajes hechos de sonido. El sol suelta anillos como un sonar, los edificios son barras de ecualizador y el bosque sube y baja como una onda"""
import math, random
def rgb(c): return [int(c[i:i + 2], 16) for i in (1, 3, 5)]
def mez(a, b, k): return '#' + ''.join(f'{round(x + (y - x) * k):02x}' for x, y in zip(rgb(a), rgb(b)))
def ruido(r, n, oct=5, asp=.5):   # una linea natural: varias ondas al azar sumadas
    y = [0.] * n
    for o in range(oct):
        m = 2 ** (o + 1) + 1; v = [r.uniform(-1, 1) for _ in range(m + 1)]
        for i in range(n): t = i / (n - 1) * (m - 1); j = int(t); f = t - j; f = f * f * (3 - 2 * f) if o < 2 else f; y[i] += (v[j] * (1 - f) + v[j + 1] * f) * asp ** o
    return y
def onda(x, r0):   # envolvente de voz: silabas y silencios
    return max(.06, abs(math.sin(x * 2.1 + r0) * .55 + math.sin(x * 5.3 + r0 * 2) * .3 + math.sin(x * 13.1 + r0) * .22))
def escena(w, h, c, sol=(.7, .3, .12), hor=.7, sem=3, estrellas=0, nubes=0, montes=3, alto=.2, ciudad=False, agua=False, bosque=True, dunas=False, anillos=7, ex=''):
    """c: cielo arriba, cielo junto al sol, sol, monte lejano, monte cercano, primer plano, luces"""
    ci, cs, so, m1, m2, pp, lu = c; r = random.Random(sem); X, Y, R = w * sol[0], h * sol[1], h * sol[2]; H = h * hor; o = [f'<rect width="{w}" height="{h}" fill="{ci}"/>']
    for i in range(anillos, 0, -1): o.append(f'<circle cx="{X:.0f}" cy="{Y:.0f}" r="{R * (1 + .62 * i + .07 * i * i):.0f}" fill="{mez(cs, ci, (i / (anillos + 1)) ** .8)}"/>')
    for _ in range(estrellas):
        x, y, q = r.uniform(0, w), r.uniform(0, H * .8) , r.random()
        if math.hypot(x - X, y - Y) > R * 1.6: o.append(f'<circle cx="{x:.0f}" cy="{y:.0f}" r="{1 + 1.7 * q * q:.1f}" fill="{lu}" opacity="{.35 + .6 * q:.2f}"/>')
    o.append(f'<circle cx="{X:.0f}" cy="{Y:.0f}" r="{R:.0f}" fill="{so}"/>')
    for i in range(nubes):   # tiras finas, unas delante del sol
        x, y = (X + r.uniform(-2.4, 1.2) * R if i < 3 else r.uniform(-.05, .9) * w), (Y + r.uniform(-.35, .8) * R if i < 3 else r.uniform(.08, .8) * H); L = r.uniform(.12, .26) * w; f = mez(cs, so, .38 if i < 3 else .16); e = h * .011
        for j, (a, b) in enumerate(((0, 1), (.16, .62), (-.12, .5))): o.append(f'<rect x="{x + a * L:.0f}" y="{y + (j - 1) * e * 1.9:.0f}" width="{L * b:.0f}" height="{e * 2:.0f}" rx="{e:.0f}" fill="{f}"/>')
    n = 220
    for k in range(montes):   # montes, mas claros los de lejos
        t = (k + 1) / montes; base = H - h * alto * (1 - t) * .85; f = mez(mez(m1, cs, .3), m2, t); y = ruido(r, n, 3 if dunas else 6, .42 if dunas else .52); lo = min(y); hi = max(y); P = [(w * i / (n - 1), base - h * alto * (.95 - .4 * t) * (v - lo) / (hi - lo)) for i, v in enumerate(y)]
        o.append(f'<path d="M0 {h}L' + 'L'.join(f'{x:.0f} {v:.1f}' for x, v in P) + f'L{w} {h}z" fill="{f}"/>')
    if ciudad:   # cada edificio es una barra de ecualizador
        for pl, (al, f, q) in enumerate(((.42, mez(m2, cs, .16), .5), (.3, pp, 1))):
            x = -10.
            while x < w + 10:
                b = r.choice((26, 32, 40, 48)) * (h / 800) * (1.05 if pl else .85); a = h * al * ciudad * (.22 + .78 * onda(x / w * 3.2 + pl, 1.7 + sem)) ; top = H - a; o.append(f'<rect x="{x:.0f}" y="{top:.0f}" width="{b:.0f}" height="{a + 2:.0f}" rx="2" fill="{f}"/>')
                ce = h * .0125; m = int(a / (ce * 1.65)); enc = r.randint(int(m * .35), max(1, m)) if m > 0 else 0
                for i in range(m):
                    if pl and r.random() < .9 or not pl and r.random() < .35:
                        v = i / max(1, m); on = i < enc; g = lu if v < .62 else so if v < .85 else cs; o.append(f'<rect x="{x + b * .17:.1f}" y="{H - (i + 1) * ce * 1.65:.1f}" width="{b * .66:.1f}" height="{ce:.1f}" rx="1" fill="{mez(f, g, (.92 if on else .1) if pl else .2)}"/>')
                if r.random() < .16 and a > h * .2: o.append(f'<path d="M{x + b / 2:.0f} {top:.0f}v{-h * .05:.0f}" stroke="{f}" stroke-width="3"/><circle cx="{x + b / 2:.0f}" cy="{top - h * .05:.0f}" r="3.500" fill="{cs}"/>')
                x += b + r.choice((3, 5, 9)) * h / 800
    if agua:
        ag = mez(ci, m2, .55); o.append(f'<rect y="{H:.0f}" width="{w}" height="{h - H:.0f}" fill="{ag}"/>')
        for i in range(26):   # el reflejo del sol, cortado por las olas
            y = H + 5 + (h - H) * (i / 26) ** 1.25; a = R * (1.15 - .5 * abs(math.sin(i * 1.9 + sem))) * (1 + i * .02); d = R * .22 * math.sin(i * 2.7); o.append(f'<rect x="{X - a + d:.0f}" y="{y:.0f}" width="{2 * a:.0f}" height="{3 + i * .22:.1f}" rx="3" fill="{mez(ag, so, .75 - i * .018)}"/>')
        for _ in range(46): y = H + 6 + (h - H) * r.random(); L = w * r.uniform(.02, .09); o.append(f'<rect x="{r.uniform(-.02, 1) * w:.0f}" y="{y:.0f}" width="{L:.0f}" height="{2.500 + 2.500 * (y - H) / (h - H):.1f}" rx="2" fill="{mez(ag, cs, .3)}"/>')
    if bosque:   # pinos: la fila entera es la forma de onda de una voz
        for pl, (yb, a0, f) in enumerate(((1 - .1 * bosque, .15 * bosque, mez(pp, m2, .5)), (1.0, .2 * bosque, pp))):
            y = ruido(r, 80, 2, .4); suelo = lambda x: h * yb - h * .035 * y[min(79, max(0, int(x / w * 79)))]; o.append(f'<path d="M0 {h}L' + 'L'.join(f'{w * i / 79:.0f} {suelo(w * i / 79):.0f}' for i in range(80)) + f'L{w} {h}z" fill="{f}"/>'); x = -8.; d = []
            while x < w + 8:
                a = h * a0 * (.3 + .9 * onda(x / w * 4.4 + pl * 1.6, sem)) * r.uniform(.82, 1.1); b = a * .19 + 5; s = suelo(x) + 5; d.append(f'M{x:.0f} {s - a:.0f}' + ''.join(f'L{x + b * (.36 + .22 * i):.1f} {s - a * (.72 - .24 * i):.0f}L{x + b * (.2 + .2 * i):.1f} {s - a * (.72 - .24 * i):.0f}' for i in range(3)) + f'L{x + b:.1f} {s:.0f}L{x - b:.1f} {s:.0f}' + ''.join(f'L{x - b * (.2 + .2 * i):.1f} {s - a * (.72 - .24 * i):.0f}L{x - b * (.36 + .22 * i):.1f} {s - a * (.72 - .24 * i):.0f}' for i in (2, 1, 0)) + 'z'); x += b * r.uniform(1.05, 1.5)
            o.append(f'<path d="{"".join(d)}" fill="{f}"/>')
    return f'<svg style="position:absolute;inset:0;{ex}" width="{w}" height="{h}" viewBox="0 0 {w} {h}">{"".join(o)}</svg>'
# cielo, junto al sol, sol, monte lejos, monte cerca, primer plano, luces
CIUDAD = ('#0a2a2a', '#1f7a5e', '#d9ffe6', '#13504a', '#0c3536', '#051a1b', '#2ee07f')
OCASO = ('#3b1550', '#f2553d', '#ffd48a', '#a5305a', '#4c1749', '#1d0a26', '#ffe3b0')
DESIERTO = ('#f0922b', '#ffc04a', '#fff0c2', '#d9641f', '#8e2f1d', '#3d120f', '#fff0c2')
NIEBLA = ('#7fc4b4', '#c9ecd9', '#fbfff4', '#5aa79b', '#2a6d6b', '#0e3638', '#ffffff')
MARN = ('#0c1740', '#2f56b0', '#e9f1ff', '#1f3b86', '#122457', '#070d28', '#cfe0ff')
ALBA = ('#8fb1cf', '#f3cfc0', '#fff6e6', '#7690b8', '#43577f', '#18223c', '#ffffff')
ROJO = ('#6d0f1f', '#e0392b', '#ffb37a', '#8d1a26', '#4b0a18', '#1f040b', '#ffd2a8')
VALLE = ('#0e8a5f', '#8fe9ae', '#fbffe0', '#22996c', '#0c5743', '#06281f', '#ffffff')
NEGRO = ('#000000', '#000000', '#000000', '#000000', '#000000', '#000000', '#2ee07f')
