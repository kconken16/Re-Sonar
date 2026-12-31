"""La musica del video: phonk en re menor a 120, escrito sobre los cortes de video.py. Al desenchufar el cable (31.95) la musica se apaga con el; despues entra la apertura del programa.
Uso: python3 phonk.py CARPETA_DE_GRABACIONES   -> tmp/musica.wav"""
import sys
from sonidos import *
OSC = False; T, FIN, CORTE = 41.5, 36., 31.95; P = .125
e = lambda d: np.arange(int(d * R)) / R; st = lambda x, pan=0.: np.stack([x * min(1, 1 - pan), x * min(1, 1 + pan)], 1); hz = lambda n: 440 * 2 ** ((n - 69) / 12)
def cuadra(f, t): return sum(np.sin(2 * np.pi * f * h * t) / h for h in range(1, 40, 2) if f * h < 17000)
CEN = f'{VP}/Cowbell1_Hit_v3_rr1_Sum.wav'
@lru_cache(None)
def cencerro(n, d):   # el 808 de toda la vida (dos cuadradas a una quinta torcida) con el golpe de un cencerro de verdad encima
    t = e(d); f = hz(n); x = cuadra(f, t) * .6 + cuadra(f * 1.4826, t) * .42; x = x * (np.exp(-t * 38) * .8 + np.exp(-t * (7 if d > .3 else 11)) * .6) * np.minimum(1, t * 900) * np.minimum(1, (d - t) * 90)
    x = st(np.tanh(2.6 * x)); x = filtro(filtro(x, 'high', 420), 'low', 5200 if OSC else 8200); g = golpe(CEN, .55, 0, .09); x[:len(g)] += g[:len(x)]; return x / np.abs(x).max()
def ocho(n, d, n2=None, dr=5.):   # el bajo: seno que cae, saturado hasta que se oye en un celular
    t = e(d); a = np.full(len(t), float(n)); a += (0 if n2 is None else (n2 - n) * np.clip((t - d * .5) / (d * .3), 0, 1)); f = hz(a) * (1 + 1.6 * np.exp(-t * 45)); p = 2 * np.pi * np.cumsum(f) / R
    x = np.tanh(dr * (np.sin(p) + .22 * np.sin(2 * p)) * np.exp(-t * .9)); x = st(x); y = filtro(x, 'low', 210) * .8 + 1.5 * filtro(filtro(x, 'high', 210), 'low', 2600 if OSC else 3800); return y * (np.minimum(1, t * 500) * np.minimum(1, (d - t) * 60))[:, None]
def pum(v=1.): t = e(.34); x = np.tanh(3.2 * np.sin(2 * np.pi * (49 * t + 190 / 34 * (1 - np.exp(-34 * t)))) * np.exp(-t * 8.5)); y = st(x); k = lee(f'{B}/kickmic/kick/kickmic_kick_snoff_vl4_rr1.flac')[:len(y)]; y[:len(k)] += filtro(k / np.abs(k).max(), 'high', 900) * .8; return y * v * np.minimum(1, (.34 - t) * 80)[:, None]
def palma(v=1., i=0):
    t = e(.32); r = rg.normal(size=(len(t), 2)); en = sum((t >= q) * np.exp(-np.maximum(0, t - q) * (210 if q < .025 else 17)) for q in (0, .010, .019, .028)); x = filtro(filtro(r, 'high', 900), 'low', 9000) * en[:, None]; c = caja(1., i)[:len(x)]; x = x / np.abs(x).max(); x[:len(c)] += c * .7; return np.tanh(1.8 * x) * v
def ch(v, d=.05): t = e(d); x = filtro(rg.normal(size=(len(t), 2)), 'high', 8000); return x / np.abs(x).max() * np.exp(-t * (75 if d < .1 else 13))[:, None] * v * np.minimum(1, (d - t) * 200)[:, None]
def viento(d, v): t = e(d) / d; r = rg.normal(size=(len(t), 2)); return (filtro(filtro(r, 'high', 500), 'low', 6000) * (t ** 2.6)[:, None]) * v * .3
RA = [(0, 74), (3, 74), (4, 77), (6, 75), (8, 74), (11, 69), (12, 72), (14, 70)]; RB = [(0, 74), (3, 74), (4, 77), (6, 75), (8, 81), (10, 80), (12, 77), (14, 75)]
GAN = [   # el gancho: cuatro compases, el ultimo contesta al primero
    [(0, 74), (2, 74), (3, 77), (5, 74), (6, 72), (8, 74), (10, 81), (11, 79), (13, 77), (14, 75)], [(0, 74), (2, 74), (3, 77), (5, 74), (6, 72), (8, 69), (11, 72), (14, 73)],
    [(0, 74), (2, 74), (3, 77), (5, 74), (6, 82), (8, 81), (10, 77), (11, 74), (13, 77), (14, 79)], [(0, 76), (3, 79), (6, 76), (8, 75), (10, 75), (12, 75), (13, 73), (14, 72)]]
m = Mesa(T); BAJ = [26, 26, 34 - 12 + 0, 24]   # re, re, si bemol, do
bombos = []
def riff(t, k, v, oct=0, d=.24, doble=False):
    for i, n in GAN[k % 4]:
        x = cencerro(n + oct, d); a = v * (1 if i in (0, 3, 6, 8, 11) else .8); m.pon('cen', t + i * P, x * a, -.08); m.pon('cen', t + i * P + .1875, x * a * .15, .6)
        if doble: m.pon('cen', t + i * P + .011, tono(x, .16) * a * .5, .75); m.pon('cen', t + i * P + .017, tono(x, -.16) * a * .5, -.75)   # tres cencerros un poco desafinados: mas ancho
def bateria(t, v, lleno, k):
    for i in ((0, 6, 8, 14) if lleno and not OSC else (0, 6, 10)): m.pon('bom', t + i * P, pum(v)); bombos.append(t + i * P)
    for i in (4, 12): m.pon('pal', t + i * P, palma(v * .9, k))
    if lleno and k % 2: m.pon('pal', t + 15 * P, palma(v * .35, k + 1))
    for i in range(16):
        if OSC and i % 2: continue
        m.pon('hat', t + i * P, ch(v * (.75 if i % 4 == 2 else .32 + .1 * rg.random())), .18)
    if lleno:
        for i in (2, 6, 10, 14): m.pon('hat', t + i * P, ch(v * .42, .19), -.2)
        for q in (13.5, 14.5): m.pon('hat', t + q * P, ch(v * .3), .3)
def bajo(t, n, v, lleno):
    n = n if n >= 24 else n + 12
    for i, d, n2 in (((0, .68, None), (6, .22, None), (8, .68, None), (14, .24, n + 5)) if lleno and not OSC else ((0, .72, None), (6, .46, None), (10, .72, n + 3 if n == 26 else None))): m.pon('baj', t + i * P, ocho(n, d, n2, 7 if lleno else 5) * v)
def funk(t, n, v, k):   # la segunda caida: bajo y bombo juntos en 3-3-4-2-4, el patron del phonk brasileno
    n = n if n >= 24 else n + 12
    for i, d in ((0, .34), (3, .34), (6, .46), (10, .22), (12, .46)): m.pon('baj', t + i * P, ocho(n if i != 10 else n + 7, d, n - 5 if i == 12 and k % 2 else None, 10) * v); m.pon('bom', t + i * P, pum(v * (1 if i in (0, 6, 12) else .8))); bombos.append(t + i * P)
    for i in (4, 12): m.pon('pal', t + i * P, palma(v, k))
    for i in (7, 9, 15): m.pon('pal', t + i * P, palma(v * .28, k + i))
    for i in range(16): m.pon('hat', t + i * P, ch(v * (.8 if i % 4 == 2 else .4), .19 if i % 4 == 2 else .05), .2 if i % 2 else -.2)
def impacto(t, v): m.pon('imp', t, gran(v, 1)); m.pon('imp', t, ocho(26, 1.3, 21, 8) * v * .8); m.pon('imp', t, palma(v * .8, 1)); m.pon('bom', t, pum(v)); bombos.append(t)
# 0 a 2: el cencerro detras de una puerta. 2: el golpe. 3, 4 y 5: una palabra, un golpe
for i, n in GAN[0]: m.pon('puer', i * P, cencerro(n - (12 if OSC else 0), .24) * .9)
m.pon('imp', .6, viento(1.4, .8)); impacto(2, 1)
for t, n in ((3, 26), (4, 27), (5, 24)): m.pon('imp', t, ocho(n, .8, None, 8) * .95); m.pon('bom', t, pum(1)); m.pon('pal', t, palma(.8, 1)); bombos.append(t); [m.pon('cen', t + i * P, cencerro(74 + n - 26 + a - (12 if OSC else 0), .2) * .8) for i, a in ((0, 0), (3, 0), (6, 3))]
for i in range(4): m.pon('pal', 5.5 + i * P, palma(.25 + i * .17, i))
for k in range(6): t = 6 + 2 * k; bateria(t, .92, k >= 2, k); bajo(t, BAJ[k % 4], .9, k >= 2); riff(t, k, .82)
for i in range(8): m.pon('pal', 17 + i * P, palma(.12 + i * .06, i))
# 18 a 22: se vacia para la pantalla; el DAC de verdad entra solo y se frena todo antes de caer
for k in range(2): [m.pon('puer', 18 + 2 * k + i * P, cencerro(n - (12 if OSC else 0), .24) * .85) for i, n in GAN[k] if 18 + 2 * k + i * P < 21]
for t in (18, 19, 20): m.pon('bom', t, pum(.6)); bombos.append(t); m.pon('baj', t, ocho(26, .6, None, 3) * .5)
for i in range(6): m.pon('hat', 18.25 + i * .5, ch(.4), .2)
m.pon('imp', 20.4, viento(1.55, 1.1)); [m.pon('pal', 21 + q, palma(.2 + q * .7, int(q * 16))) for q in (.0, .25, .5, .625, .75, .8125, .875)]
impacto(22, 1); m.pon('hat', 22, ch(.9, .9))
for k in range(5):
    t = 22 + 2 * k; funk(t, BAJ[k % 4], 1, k); riff(t, k, .9, doble=True)
    if not OSC: riff(t, k, .22, 12)
    if k % 2 == 0: m.pon('hat', t, ch(.55, .8))
    if OSC: [m.pon('cor', t - .05, nota('cel', n, 1.9, .5, .3), p) for n, p in ((50, -.4), (57, .4), (62 if k % 2 == 0 else 60, 0))]
if OSC: [m.pon('cor', 10 + 2 * k - .05, nota('cel', n, 1.9, .36, .3), p) for k in range(4) for n, p in ((50, -.4), (57, .4))]
N = dict(cen=.8 if not OSC else .8, puer=.27, bom=.62, pal=.62, hat=.34, baj=.3, imp=.45, cor=.75); EN = dict(cen=.16 if not OSC else .4, puer=.45, pal=.16, imp=.18, cor=.5, hat=.04)
d = np.ones(m.n)   # todo se aparta cuando pega el bombo: el bombeo del phonk
for b in bombos: i = int(b * R); q = e(.26); c = 1 - .72 * np.exp(-q * 15) * np.minimum(1, q * 400); c = c[:m.n - i]; d[i:i + len(c)] = np.minimum(d[i:i + len(c)], c)
y = np.zeros((m.n, 2)); r = np.zeros((m.n, 2))
for k, x in m.p.items():
    x = (filtro(filtro(x, 'low', 850), 'low', 1300) * 2.2 if k == 'puer' else x) * N[k]; x = x if k in ('bom', 'pal') else x * (d[:, None] if k != 'imp' else 1); y += x; r += filtro(x, 'high', 260) * EN.get(k, 0)
y += sala(r, 1.5, .012, 7000) * d[:, None]; y = np.tanh((1.5 if OSC else 1.9) * y / np.percentile(np.abs(y), 99.7)); y = eq(y, ((20, -9), (36, -5), (55, 0), (120, 0), (300, 0), (800, 1.5), (2500, 3.5), (8000, 5), (16000, 4)))
# el cable se suelta: la cinta se frena
i = int(CORTE * R); n = int(.42 * R); v = np.linspace(1, 0, n) ** .8; q = i + np.cumsum(v); q = np.minimum(q, m.n - 1); s = np.stack([np.interp(q, np.arange(m.n), y[:, c]) for c in (0, 1)], 1) * np.linspace(1, .0, n)[:, None] ** .6; y[i:i + n] = s; y[i + n:] = 0
y = acaba(y, .89, .2 if OSC else .23); f = Mesa(T); firma(f, FIN - 3.02, fin='grave'); f = eq(mezcla(f, niveles(f), {**ENV, 'Fperc': .7}), CURVA_A); y += f * .62 / np.abs(f).max(); y = np.clip(y, -.95, .95) * .66; k = int(1.4 * R); y[-k:] *= np.linspace(1, 0, k)[:, None] ** 1.5; guarda(y, f'{D}/tmp/musica.wav')
