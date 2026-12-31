"""Colores y equipos de sonido dibujados que usan las imagenes y el video. Color plano, sin degradados"""
import math
BOT, SEN, AMB, ROJ, ALU, NOC, MEN, TIN, HUE = '#0f4332', '#2ee07f', '#ffb627', '#d5301e', '#cbd2d3', '#141a33', '#bfe6d0', '#0b1511', '#eef4ee'   # botella, senal, ambar, rojo de pico, aluminio, noche, menta, tinta, hueso
def svg(l, t, w, h, vb, c, ex=''): return f'<svg style="position:absolute;left:{l}px;top:{t}px;{ex}" width="{w}" height="{h}" viewBox="{vb}" fill="none">{c}</svg>'
def cono(l, t, d, p, ex=''):   # altavoz de frente. p: aro, tornillos, goma, brillo de la goma, cono, linea, tapa, brillo de la tapa
    a, s, g, gb, c, li, q, qb = p; at = lambda r, n, o=0: ''.join(f'<circle cx="{200 + r * math.cos(6.28319 * (i + o) / n):.1f}" cy="{200 + r * math.sin(6.28319 * (i + o) / n):.1f}" r="5.500" fill="{s}"/>' for i in range(n))
    return svg(l, t, d, d, '0 0 400 400', f'<circle cx="200" cy="200" r="199" fill="{a}"/>{at(187, 8, .5)}<circle cx="200" cy="200" r="174" fill="{g}"/><circle cx="200" cy="200" r="160" stroke="{gb}" stroke-width="9"/><circle cx="200" cy="200" r="145" fill="{c}"/>' + ''.join(f'<circle cx="200" cy="200" r="{r}" stroke="{li}" stroke-width="2"/>' for r in (128, 111, 94, 77)) + f'<circle cx="200" cy="200" r="56" fill="{q}"/><path d="M164 190a38 38 0 0 1 30-28" stroke="{qb}" stroke-width="8" stroke-linecap="round"/>', ex)
def perilla(l, t, d, cu, ma, ra, k=.68, n=31, ex=''):   # cuerpo, marca, rayas
    r = ''.join((lambda a, v: f'<path d="M{200 + 168 * math.cos(a):.1f} {200 + 168 * math.sin(a):.1f}L{200 + (194 if i % 5 == 0 else 184) * math.cos(a):.1f} {200 + (194 if i % 5 == 0 else 184) * math.sin(a):.1f}" stroke="{ra}" stroke-opacity="{1 if v else .3}" stroke-width="5" stroke-linecap="round"/>')(math.radians(135 + 270 * i / (n - 1)), i / (n - 1) <= k) for i in range(n)); a = math.radians(135 + 270 * k)
    return svg(l, t, d, d, '0 0 400 400', r + f'<circle cx="200" cy="200" r="146" fill="{cu}"/><circle cx="200" cy="200" r="120" stroke="{ra}" stroke-opacity=".16" stroke-width="3"/><path d="M{200 + 70 * math.cos(a):.1f} {200 + 70 * math.sin(a):.1f}L{200 + 124 * math.cos(a):.1f} {200 + 124 * math.sin(a):.1f}" stroke="{ma}" stroke-width="15" stroke-linecap="round"/>', ex)
def faders(l, t, w, h, vals, ri, ca, ma, ex=''):   # rieles de consola: riel, tapa, marca
    s = w / len(vals); c = ''
    for i, v in enumerate(vals):
        x = s * (i + .5); y = 60 + (h - 120) * (1 - v); c += ''.join(f'<path d="M{x - 34:.0f} {60 + (h - 120) * j / 10:.0f}h{20 if j % 5 else 26}M{x + (14 if j % 5 else 8):.0f} {60 + (h - 120) * j / 10:.0f}h{20 if j % 5 else 26}" stroke="{ri}" stroke-width="3"/>' for j in range(11)) + f'<rect x="{x - 5:.0f}" y="20" width="10" height="{h - 40}" rx="5" fill="{ri}"/><rect x="{x - 32:.0f}" y="{y - 54:.0f}" width="64" height="108" rx="10" fill="{ca}"/><path d="M{x - 32:.0f} {y:.0f}h64" stroke="{ma}" stroke-width="7"/><path d="M{x - 20:.0f} {y - 30:.0f}h40M{x - 20:.0f} {y - 18:.0f}h40M{x - 20:.0f} {y + 18:.0f}h40M{x - 20:.0f} {y + 30:.0f}h40" stroke="#fff" stroke-opacity=".13" stroke-width="4"/>'
    return svg(l, t, w, h, f'0 0 {w} {h}', c, ex)
def microf(l, t, h, cu, re, aro, luz, ex=''):   # microfono de estudio en su arana
    m = ''.join(f'<path d="M{x} 40V206" stroke="{cu}" stroke-width="3"/>' for x in range(96, 206, 13)) + ''.join(f'<path d="M70 {y}H230" stroke="{cu}" stroke-width="3"/>' for y in range(52, 206, 13))
    return svg(l, t, h * 300 / 560, h, '0 0 300 560', f'<path d="M22 250v90a128 128 0 0 0 256 0v-90" stroke="{aro}" stroke-width="15" stroke-linecap="round"/><path d="M150 468v76" stroke="{aro}" stroke-width="20"/><rect x="72" y="540" width="156" height="20" rx="10" fill="{aro}"/><rect x="66" y="16" width="168" height="396" rx="82" fill="{cu}"/><path d="M76 200V98a74 74 0 0 1 148 0V200z" fill="{re}"/><clipPath id="mc"><path d="M76 200V98a74 74 0 0 1 148 0V200z"/></clipPath><g clip-path="url(#mc)">{m}</g><path d="M66 216h168" stroke="{re}" stroke-width="12"/><circle cx="150" cy="290" r="17" fill="{luz}"/><path d="M118 346h64" stroke="{re}" stroke-opacity=".5" stroke-width="7" stroke-linecap="round"/>', ex)
def ondas(w, h, fondo, sol, capas, sx=.72, sy=.32, r=.2, f=0):   # paisaje hecho con ondas de sonido: sirve de fondo de pantalla para el tema Cristal
    o = f'<rect width="{w}" height="{h}" fill="{fondo}"/><circle cx="{w * sx:.0f}" cy="{h * sy:.0f}" r="{h * r:.0f}" fill="{sol}"/>'; n = len(capas)
    for i, c in enumerate(capas):
        b = h * (.5 + .5 * (i + .15) / n); am = h * .2 * (1 - .42 * i / n); pt = []
        for j in range(161): u = j / 160; e = .35 + .65 * abs(math.sin(u * 3.1 + i * 1.3)); pt.append(f'{u * w:.0f} {b - am * e * (.62 * math.sin(u * (13 + i * 3) + i * 2.1 + f) + .38 * math.sin(u * (29 + i * 5) + i - f * 1.6)):.1f}')
        o += f'<path d="M0 {h}L{"L".join(pt)}L{w} {h}z" fill="{c}"/>'
    return f'<svg style="position:absolute;inset:0" width="{w}" height="{h}" viewBox="0 0 {w} {h}">{o}</svg>'
PAISAJE = ('#f4633a', '#ffd9a0', ['#d23c4c', '#8f2550', '#4d1747', '#22102f'])
CV, CR, CA = ('#0b3426', '#1f6b51', '#08261c', '#175540', '#0d3c2c', '#15533e', SEN, '#c9ffe0'), ('#a92113', '#e8604d', '#7d160b', '#c23a29', '#981c10', '#b83022', HUE, '#fff'), ('#e79a08', '#8a5a00', '#1b1710', '#3a3222', '#29231a', '#3b3324', AMB, '#fff0c9')
