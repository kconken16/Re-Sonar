"""El sonido de apertura y los sonidos del instalador, con instrumentos grabados de verdad (nada sintetizado).
Grabaciones CC0: https://github.com/sgossner/VSCO-2-CE (orquesta y piano) y https://github.com/sfzinstruments/virtuosity_drums (bateria).
Uso: python3 sonidos.py CARPETA_CON_LAS_DOS   -> ../../inst/son/abrir.wav y los .mp3 del instalador. La musica del video esta en phonk.py"""
import os, re, subprocess, sys, wave, numpy as np
from functools import lru_cache
from scipy.signal import butter, fftconvolve, resample_poly, sosfilt
R = 48000; D = os.path.dirname(os.path.abspath(__file__)); LIB = sys.argv[1] if len(sys.argv) > 1 else '/tmp/lib'; V, B = LIB + '/VSCO-2-CE', LIB + '/virtuosity_drums/Samples'; rg = np.random.default_rng(5)
SEM = dict(zip('C C# D D# E F F# G G# A A# B'.split(), range(12)))
@lru_cache(None)
def lee(f):
    x = np.frombuffer(subprocess.run(['ffmpeg', '-v', 'error', '-i', f, '-f', 'f32le', '-ac', '2', '-ar', str(R), '-'], capture_output=True, check=True).stdout, '<f4').reshape(-1, 2).astype(float)
    a = np.abs(x).max(1); i = np.argmax(a > a.max() * .03); return x[max(0, i - 96):]   # sin el silencio de antes
def tono(x, semi):   # cambia el tono como una cinta
    if abs(semi) < .01: return x
    k = 2 ** (semi / 12); n = int(len(x) / k); q = np.arange(n) * k; i = np.arange(len(x)); return np.stack([np.interp(q, i, x[:, c]) for c in (0, 1)], 1)
INS = {'spic': ('Strings/Cello Section/spic', '_v2_', 0), 'spicp': ('Strings/Cello Section/spic', '_v1_', 0), 'cel': ('Strings/Cello Section/susvib', '_v3_', 0), 'celp': ('Strings/Cello Section/susvib', '_v1_', 0), 'trem': ('Strings/Cello Section/trem', '_v2_', 0), 'cb': ('Strings/Solo Contrabass/Spic', '_v', 0), 'pizz': ('Strings/Solo Contrabass/Pizz', '_v', 0), 'cbs': ('Strings/Solo Contrabass/SusVib', '_v3_', 0), 'vla': ('Strings/Viola Section/spic', '_v2_', 0), 'vln': ('Strings/Violin Section/susVib', '_v2', 0), 'pf': ('Keys/Upright Nr1', '_f_', 0), 'pm': ('Keys/Upright Nr1', '_mf_', 0), 'pp': ('Keys/Upright Nr1', '_pp_', 0), 'cor': ('Brass/F Horn/sus', '_v3_', 0)}
@lru_cache(None)
def mapa(i):
    d, v, _ = INS[i]; m = {}
    for f in sorted(os.listdir(f'{V}/{d}')):
        g = re.search(r'_([A-G]#?)(\d)_', f)
        if g and f.endswith('.wav') and v in f: m.setdefault(SEM[g[1]] + 12 * int(g[2]), []).append(f'{V}/{d}/{f}')
    return m
OCT = {k: 12 if k[0] == 'p' and k != 'pizz' else 24 for k in INS}   # cada carpeta numera las octavas a su manera
afina = OCT.get
rr = {}
def nota(i, n, d=None, v=1., suelta=.12):   # n en numero MIDI
    m = mapa(i); a = afina(i); k = min(m, key=lambda q: (abs(q + a - n), q)); L = m[k]; rr[i, k] = rr.get((i, k), -1) + 1; x = tono(lee(L[rr[i, k] % len(L)]), n - k - a + rg.normal() * .03)
    if d: c = int((d + suelta) * R); x = x[:c].copy(); s = min(len(x), int(suelta * R)); x[-s:] *= np.linspace(1, 0, s)[:, None] ** 1.5
    return x / max(1e-6, np.abs(x[:R]).max()) * v
def golpe(f, v=1., semi=0., d=None):
    x = tono(lee(f), semi); x = x[:int(d * R)] if d else x; x = x.copy(); s = min(len(x), int(.03 * R)); x[-s:] *= np.linspace(1, 0, s)[:, None]; return x / np.abs(x).max() * v
VB = V + '/VSCO 1 Percussion/drums/bass'; VP = V + '/Percussion'
gran = lambda v=1., k=1, semi=0: golpe(f'{VB}/bdrum_fff_{k}.wav', v, semi)
timb = lambda v=1., k=1, n=3, semi=0: golpe(f'{VP}/Timpani/Timpani{n}_Hit_v3_rr{k}_Sum.wav', v, semi)
def bat(p, v, *mics):   # la misma nota tomada por varios microfonos a la vez, como en un estudio
    xs = [(lee(f'{B}/{m}/{p.replace("@", m)}'), g) for m, g in mics]; n = max(len(x) for x, _ in xs); y = np.zeros((n, 2))
    for x, g in xs: y[:len(x)] += x * g / np.abs(x).max()
    return y / np.abs(y).max() * v
bombo = lambda v, k: bat(f'kick/@_kick_snoff_vl{4 if v > .7 else 3}_rr{k % 4 + 1}.flac', v, ('kickmic', 1), ('room', .7))
caja = lambda v, k: bat(f'snare/@_snare_center_vl{int(10 + v * 18) + k % 2}.flac', v, ('snaremic', .8), ('oh', .5), ('room', .8))
plato = lambda v, k: bat(f'hh/@_hh_closed_vl{3 if v > .5 else 2}_rr{k % 4 + 1}.flac', v, ('oh', 1))
def filtro(x, t, f): return sosfilt(butter(2, f, t, fs=R, output='sos'), x, axis=0)
def sala(x, seg=2.6, pre=.022, luz=5200):   # sala grande: ruido que se apaga antes en los agudos
    n = int(seg * R); t = np.arange(n) / R; g = rg.normal(size=(n, 2)); ir = filtro(g, 'low', 900) * np.exp(-t * 6.9 / seg)[:, None] * 1.5 + filtro(g, 'low', luz) * np.exp(-t * 6.9 / (seg * .45))[:, None]; ir /= np.sqrt((ir ** 2).sum(0)); p = int(pre * R)
    return np.stack([np.concatenate([np.zeros(p), fftconvolve(x[:, c], ir[:, c])])[:len(x)] for c in (0, 1)], 1)
def eq(x, P):   # curva de ecualizacion: (Hz, dB)
    L = 1 << int(np.ceil(np.log2(len(x)))); q = np.fft.rfftfreq(L, 1 / R); g = 10 ** (np.interp(np.log2(np.maximum(q, 1)), [np.log2(a) for a, _ in P], [b for _, b in P]) / 20); return np.stack([np.fft.irfft(np.fft.rfft(x[:, c], L) * g, L)[:len(x)] for c in (0, 1)], 1)
class Mesa:
    def __init__(s, dur): s.n = int(dur * R); s.p = {}
    def pon(s, pista, t, x, pan=0.):
        d = s.p.setdefault(pista, np.zeros((s.n, 2))); i = int(round(t * R)); j = max(0, -i); i = max(0, i); x = x[j:j + max(0, s.n - i)]; d[i:i + len(x)] += x * [min(1, 1 - pan), min(1, 1 + pan)]
def acaba(x, pico=.89, rms=None):   # comprime suave y limita, como un master normal
    x = filtro(x, 'high', 28); e = np.sqrt(np.maximum(1e-9, sosfilt(butter(1, 6, 'low', fs=R, output='sos'), (x ** 2).mean(1)))); u = np.percentile(e, 80); g = np.minimum(1, (u / np.maximum(e, 1e-6)) ** .35); x = x * g[:, None]
    if rms: x = x * (rms / np.sqrt((x ** 2).mean()))
    a = np.abs(x).max(1); w = int(.004 * R); from_ = np.lib.stride_tricks.sliding_window_view(np.pad(a, (w, w)), 2 * w + 1).max(1); g = np.minimum(1, pico / np.maximum(from_, 1e-6)); k = np.hanning(2 * w + 1); g = np.convolve(np.pad(g, (w, w), 'edge'), k / k.sum(), 'valid'); return np.clip(x * g[:, None], -pico, pico)
def guarda(x, f, sr=R):
    if sr != R: x = resample_poly(x, sr, R, axis=0)
    with wave.open(f, 'wb') as w: w.setnchannels(2); w.setsampwidth(2); w.setframerate(sr); w.writeframes((np.clip(x, -1, 1) * 32767).astype('<i2').tobytes())
def firma(m, t0, pre='F', fin='todo', solo='123'):   # fin: todo, golpe (sin instrumentos) o grave (el golpe y una nota de piano)
    """La apertura: dos notas de piano con cuerda pulsada (los dos pings del logo), las cuerdas crecen y todo cae junto en 3.02"""
    G = 3.02
    for q, t, a, v in (('1', .02, (50, 57), .34), ('2', 1.42, (53, 60), .42)):   # solo: que partes suenan (el instalador las usa sueltas)
        if q not in solo: continue
        for n in a: m.pon(pre + 'piano', t0 + t, nota('pp', n, 2.6, v, 1.2), -.12)
        m.pon(pre + 'bajo', t0 + t, nota('pizz', 38, 1.4, v * .9, .5))
    dur = G - 1.5; k = np.linspace(0, 1, int(dur * R))
    for n, p in ((38, 0), (45, -.3), (50, .3), (57, .15)): x = nota('trem', n, dur, 1, .02)[:len(k)]; x = x * (k[:len(x)] ** 2.4)[:, None] * .5; '2' in solo and m.pon(pre + 'cuer', t0 + 1.5, x, p)
    if '3' not in solo: return
    m.pon(pre + 'perc', t0 + G, timb(.62, 1, 2)); m.pon(pre + 'perc', t0 + G, gran(.7, 1)); 
    if fin != 'todo':
        m.pon(pre + 'perc', t0 + G, golpe(f'{VB}/bdrum_fff_2.wav', .6, -5))   # el mismo bombo de orquesta, mas grave: alarga la cola
        if fin == 'grave': m.pon(pre + 'piano', t0 + G, nota('pf', 26, 3.4, .75, 1.8)); m.pon(pre + 'piano', t0 + G, nota('pm', 38, 3., .4, 1.8))
        return
    m.pon(pre + 'bajo', t0 + G, nota('pizz', 38, 2, .6, 1.)); m.pon(pre + 'bajo', t0 + G, nota('cbs', 38, 2.3, .55, 2.2))
    for n, v in ((26, .7), (38, .6), (50, .42), (57, .4), (64, .34), (65, .26)): m.pon(pre + 'piano', t0 + G, nota('pf' if n < 45 else 'pm', n, 3.6, v, 1.6), -.08)
    for n, p, v in ((50, -.3, .4), (57, .25, .36), (62, .1, .24)): x = nota('cel', n, 1.9, v, 2.6); a = min(len(x), int(.09 * R)); x[:a] *= np.linspace(0, 1, a)[:, None]; m.pon(pre + 'cuer', t0 + G, x, p)
    m.pon(pre + 'piano', t0 + G + 1.1, nota('pp', 69, 2.4, .2, 1.4), .2)   # la ultima onda del logo
def mezcla(m, niv, env):
    y = np.zeros((m.n, 2)); r = np.zeros((m.n, 2))
    for k, x in m.p.items(): g, e, hp = niv[k[-4:] if k not in niv else k], env.get(k, .3), {'bajo': 30, 'perc': 30, 'bomb': 32}.get(k.lstrip('F'), 70); x = filtro(x, 'high', hp) * g; y += x; r += filtro(x, 'high', 160) * e
    return y + sala(r)
CURVA = ((20, 3), (55, 5), (90, 2), (180, -3), (400, -2), (900, 1.5), (2200, 6), (5000, 10), (9000, 13), (16000, 13)); CURVA_A = ((20, 2), (60, 3), (120, 0), (250, -2.5), (700, 0), (2000, 5), (5000, 8), (12000, 8))
NIV = dict(ost=.62, bajo=.6, bomb=.95, caja=.62, plat=.3, perc=.8, larg=.6, pian=.62, piano=.7, cuer=.62)
ENV = dict(ost=.42, bajo=.08, bomb=.05, caja=.3, plat=.12, perc=.35, larg=.55, pian=.45, Fpiano=.5, Fcuer=.6, Fperc=.4, Fbajo=.12)
def niveles(m): return {k: NIV[k.lstrip('F')] for k in m.p}
def instalador(ref):   # las partes de la apertura, sueltas, para que el instalador las toque cuando pasa cada cosa
    def saca(n, f, ini, dur, cola=.5, gan=1.): x = Mesa(8.5); f(x); y = eq(mezcla(x, niveles(x), {**ENV, 'Fperc': .7}), CURVA_A) * ref * gan; y = y[int(ini * R):int((ini + dur) * R)]; k = int(cola * R); y[-k:] *= np.linspace(1, 0, k)[:, None] ** 1.5; guarda(y, '/tmp/_s.wav'); subprocess.run(['ffmpeg', '-y', '-loglevel', 'error', '-i', '/tmp/_s.wav', '-b:a', '160k', f'{D}/../../inst/son/{n}.mp3'], check=True)
    saca('ping', lambda x: firma(x, 0, fin='grave', solo='1'), 0, 4, 1.5); saca('sube', lambda x: firma(x, 0, fin='grave', solo='2'), 1.42, 1.9, .3); saca('boom', lambda x: firma(x, 0, fin='grave', solo='3'), 3.0, 5, 1.5)
    saca('senal', lambda x: [x.pon('Fpiano', .01, nota('pp', n, .9, v, .9)) for n, v in ((74, .3), (81, .12))], 0, 2.6, 1.2); saca('falta', lambda x: [x.pon('Fpiano', .01, nota('pp', n, 1.2, .4, .9)) for n in (38, 39)], 0, 2.6, 1.2)
if __name__ == '__main__':
    m = Mesa(8.5); firma(m, 0, fin='grave'); y = eq(mezcla(m, niveles(m), {**ENV, 'Fperc': .7}), CURVA_A); n = int(1.6 * R); y[-n:] *= np.linspace(1, 0, n)[:, None] ** 1.5; ref = .38 / np.abs(y).max() * 1.33; y *= ref / 1.33; y = np.clip(y, -1, 1); guarda(y, f'{D}/../../inst/son/abrir.wav'); instalador(ref)
