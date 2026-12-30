"""Portadas de YouTube (1920x1080, menos de 2 MB). Uso: capturas.py y despues youtube.py [carpeta]"""
import os, sys
from generar import *
TX = {'': ('Bye,', 'Free for Windows 11'), '-es': ('Chao,', 'Gratis para Windows 11')}
def youtube(x, a, b):
    return fondo(SOL) + f'''<style>.v{{left:640px;top:62px;width:1120px;transform:perspective(1700px) rotateY(-17deg) rotateX(4deg) rotate(2deg);transform-origin:0 50%}}
.a,.s{{position:absolute;font:700 190px/1 Q;letter-spacing:-.06em}}.a{{left:50px;top:26px}}.s{{left:44px;top:214px;font-size:262px;transform:rotate(9deg);transform-origin:0 50%;color:#fff;text-shadow:0 14px 0 #7d0f45,0 34px 60px #2a033a99}}
.l{{position:absolute;left:56px;bottom:44px;display:flex;align-items:center;gap:22px}}.l b{{font:700 66px/1 Q;letter-spacing:-.05em;display:block}}.l i{{font:700 30px/1 Q;letter-spacing:-.02em;font-style:normal;display:block;margin-top:9px}}</style>
<div class="w g v">{img('mezcla-Cristal', x)}</div><div style="position:absolute;inset:0;background:linear-gradient(90deg,#c2215fe6 22%,#c2215f8c 46%,transparent 66%)"></div>
<div class="a">{a}</div><div class="s">Sonar</div>
<div class="l">{LOGO(116)}<div><b>Re-Sonar</b><i>{b}</i></div></div>'''
sal = sys.argv[1] if len(sys.argv) > 1 else T
with sync_playwright() as pw:
    b = pw.chromium.launch(executable_path='/usr/bin/google-chrome', args=['--no-sandbox', '--allow-file-access-from-files']); p = b.new_page(device_scale_factor=1.5)
    for S, x in X.items():
        foto(p, youtube(x, *TX[S]), 1280, 720, None); f = f'{sal}/Portada YouTube {"ES" if S else "EN"}.jpg'; p.screenshot(path=f, type='jpeg', quality=93); print(f, os.path.getsize(f) // 1024, 'KB')
    b.close(); os.remove(f'{D}/_t.html')
