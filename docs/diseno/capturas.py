"""Fotos y cuadros de la interfaz real de Re-Sonar, con datos de ejemplo. Uso: bash build.sh; python3 docs/diseno/capturas.py  (necesita google-chrome y playwright)"""
import os, json, re
from playwright.sync_api import sync_playwright
D = os.path.dirname(os.path.abspath(__file__)); RA = os.path.dirname(os.path.dirname(D)); T = os.path.join(D, 'tmp'); os.makedirs(T, exist_ok=True)
MOCK = '''const MINI=document.documentElement?.classList.contains('mini')||location.hash==='#mini';window.sent=[];window.st={t:'st',rutas:true,d:[{id:'o1',n:'Auriculares USB',in:false,def:true,v:78,m:false},{id:'o2',n:'Altavoces',in:false,def:false,v:60,m:false},{id:'o3',n:'GameDAC Gen 2',in:false,def:false,v:60,m:false},{id:'i1',n:'Micrófono USB',in:true,def:true,v:88,m:false}],a:{'spotify.exe':{n:'Spotify',out:true,in:false,v:54},'fortniteclient-win64-shipping.exe':{n:'Fortnite',out:true,in:false,v:72},'steam.exe':{n:'Steam',out:true,in:false,v:100},'discord.exe':{n:'Discord',out:true,in:true,v:62,mic:'i1'},'chrome.exe':{n:'Google Chrome',out:true,in:false,v:80},'vlc.exe':{n:'VLC',out:true,in:false,v:70},'sistema':{n:'Sonidos de Windows',out:true,in:false,v:100}}};
window.mock=m=>{sent.push(m);if(m.t==='listo'){recv({t:'cfg',c:{mics:[{id:'i1',n:MIC}],flo:MINI?{menu:true}:{},opt:{tema:TEMA,idioma:LANG}},nuevo:false});recv(JSON.parse(JSON.stringify(st)));recv({t:'bat',l:[{n:'Auriculares',t:'dia',p:78,c:false},{n:'Mouse',t:'mou',p:41,c:false},{n:'Control',t:'man',p:65,c:false}]});let t=0;setInterval(()=>{t+=.033;const a={},p=i=>Math.round(700*Math.abs(Math.sin(t*(2+i*.7))*Math.sin(t*1.3+i))+90);Object.keys(st.a).forEach((x,i)=>a[x]=[p(i),p(i+.2)]);recv({t:'lv',a,d:{o1:[p(1),p(1.2)],i1:[p(2),p(2)]}})},33)}};'''
def html():
    s = open(os.path.join(RA, 'out/ui.html'), encoding='utf8').read().replace("send({t:'listo'})}", "window.__x={PIN,C:()=>C,EX};send({t:'listo'})}", 1); f = os.path.join(T, 'ui.html'); open(f, 'w', encoding='utf8').write(s); open(os.path.join(T, 'mini.html'), 'w', encoding='utf8').write(s.replace('<html', '<html class="mini"', 1)); return 'file://' + f
def pagina(b, L='es', tema='OLED', esc=1.6, w=1280, h=800, mini=False):
    p = b.new_page(viewport={'width': w, 'height': h}, device_scale_factor=esc); p.clock.install(); D0 = {'es': ('Auriculares USB', 'Altavoces', 'Micrófono USB', 'Mi micrófono'), 'en': ('USB headset', 'Speakers', 'USB microphone', 'My microphone')}[L]
    m = MOCK.replace('MIC}]', repr(D0[3]) + '}]').replace('TEMA', repr(tema)).replace('LANG', repr(L)).replace("'Auriculares USB'", repr(D0[0])).replace("n:'Altavoces'", 'n:' + repr(D0[1])).replace("'Micrófono USB'", repr(D0[2])).replace("n:'Auriculares',", "n:'PRO X 2',")
    p.add_init_script(m); u = html(); p.goto(u.replace('ui.html', 'mini.html') + '#mini' if mini else u); p.clock.run_for(1500); p.evaluate("recv({t:'vidrio',v:true})"); p.wait_for_timeout(250); p.clock.run_for(700); return p
clic = lambda p, s: (p.evaluate("s=>document.querySelector(s).click()", s), p.clock.run_for(500))
def foto(p, n): p.clock.run_for(300); p.wait_for_timeout(220); p.screenshot(path=f'{T}/{n}.png', omit_background=True)
def modos(p, L):
    clic(p, '[data-dtb=rueda]')
    for k in ('cable', 'suelto'): p.evaluate("k=>recv({t:'dacs',uso:k,hay:true,gg:false,lat:2,mic:8,gan:2,tras:1,bri:7,apag:2,modo:1,vol:70,j:60,c:100})", k); clic(p, f'.usg [data-uso={k}]'); p.clock.run_for(9000); foto(p, f'modo-{k}-{L}')
def cuerpo(ver):   # las notas como salen en GitHub: la imagen de cada idioma lleva detras el color de la version
    a, b = open(os.path.join(D, 'notas.md'), encoding='utf8').read().split('\n---\n'); c = re.search(r"^COLOR = '(.+?)'", open(os.path.join(D, 'generar.py'), encoding='utf8').read(), re.M)[1]; i = lambda s: f'![Re-Sonar {ver}](https://raw.githubusercontent.com/kconken16/Re-Sonar/v{ver}-beta/docs/novedades{s}.png{c})\n\n'
    return i('') + a.strip() + '\n\n---\n' + i('-es') + b.strip()
def aviso(p, L):   # la ventana que anuncia una version, con las notas de verdad (notas.md)
    ver = re.search(r"VER = '([^']+)'", open(os.path.join(D, 'generar.py'), encoding='utf8').read())[1]; p.route('https://raw.githubusercontent.com/**', lambda r: r.fulfill(path=os.path.join(os.path.dirname(D), r.request.url.split('/docs/')[1].split('#')[0]))); p.evaluate("([v,n])=>recv({t:'act',e:2,v,n})", [ver, cuerpo(ver)]); p.clock.run_for(1200); p.wait_for_timeout(700); foto(p, f'update-{L}')
    p.add_style_tag(content='.mo3.fn{background:none!important}'); p.locator('.mv3').screenshot(path=f'{T}/pop-{L}.png', omit_background=True); clic(p, '.nvx'); p.evaluate("recv({t:'act',e:0})"); p.clock.run_for(400)
def botones(b, L):   # el interruptor de la barra izquierda, de cerca
    p = pagina(b, L, 'Cristal', 5); p.add_style_tag(content='#rail .uso{padding:9px 7px 11px!important;border-radius:20px;background:#0d1230}')
    for k in ('cable', 'suelto'): p.evaluate("k=>recv({t:'dacs',uso:k,hay:true,gg:false,lat:2,mic:8,gan:2,tras:1,bri:7,apag:2,modo:1,vol:70,j:100,c:100})", k); clic(p, f'#rail [data-uso={k}]'); p.clock.run_for(9000); p.wait_for_timeout(200); p.locator('#rail .uso').screenshot(path=f'{T}/boton-{k}-{L}.png', omit_background=True)
    p.close()
def todas(b):
    for L in ('en', 'es'):
        botones(b, L)
        for t in ('Cristal', 'OLED'):
            p = pagina(b, L, t); foto(p, f'mezcla-{t}-{L}'); (clic(p, '#rail [data-go=ajustes]'), p.evaluate("recv({t:'vidrio',v:true,ver:'%s'});recv({t:'act',e:6})" % re.search(r"VER = '([^']+)'", open(os.path.join(D, 'generar.py'), encoding='utf8').read())[1]), p.clock.run_for(500), foto(p, f'sobre-{L}'), clic(p, '#rail [data-go=mezcla]')) if t == 'Cristal' else None; clic(p, '#tabs button[data-act=mas], #rail .mz') if 0 else None
            if t == 'Cristal':
                aviso(p, L)
                clic(p, 'section .hd[data-go="ch:juego"]'); clic(p, '[data-plan]:nth-of-type(8)'); foto(p, f'canal-{L}')
                clic(p, '#tabs [data-go="mic:i1"]'); clic(p, '[data-mr]'); p.clock.run_for(5300); clic(p, '[data-plan]:nth-of-type(6)'); foto(p, f'micro-{L}')
                clic(p, '#rail [data-go=audif]'); clic(p, '[data-go=dac]'); foto(p, f'dac-{L}'); modos(p, L)
            p.close()
        for t in ('Cristal', 'OLED'): p = pagina(b, L, t, 2, 400, 560, True); h = p.evaluate("document.querySelector('.mn').offsetHeight+18"); p.set_viewport_size({'width': 400, 'height': int(h)}); p.clock.run_for(300); foto(p, f'mini-{t}-{L}'); p.close()
def alta(b):   # la interfaz a 2,5 veces su tamano, para las imagenes en perspectiva
    for L in ('en', 'es'):
        p = pagina(b, L, 'OLED', 2.5); foto(p, f'h-mezcla-{L}'); clic(p, 'section .hd[data-go="ch:juego"]'); clic(p, '[data-plan]:nth-of-type(8)'); foto(p, f'h-canal-{L}')
        clic(p, '#tabs [data-go="mic:i1"]'); clic(p, '[data-mr]'); p.clock.run_for(5300); clic(p, '[data-plan]:nth-of-type(6)'); foto(p, f'h-micro-{L}'); clic(p, '#rail [data-go=audif]'); clic(p, '[data-go=dac]'); foto(p, f'h-dac-{L}')
        clic(p, '[data-dtb=rueda]')
        for k in ('cable', 'suelto'): p.evaluate("k=>recv({t:'dacs',uso:k,hay:true,gg:false,lat:2,mic:8,gan:2,tras:1,bri:7,apag:2,modo:1,vol:70,j:60,c:100})", k); clic(p, f'.usg [data-uso={k}]'); p.clock.run_for(9000); foto(p, f'h-modo-{k}-{L}')
        clic(p, '#rail [data-go=mezcla]') if p.query_selector('#rail [data-go=mezcla]') else None; aviso2(p, L); p.close()
def aviso2(p, L):
    ver = re.search(r"VER = '([^']+)'", open(os.path.join(D, 'generar.py'), encoding='utf8').read())[1]; p.route('https://raw.githubusercontent.com/**', lambda r: r.fulfill(path=os.path.join(os.path.dirname(D), r.request.url.split('/docs/')[1].split('#')[0]))); p.evaluate("([v,n])=>recv({t:'act',e:2,v,n})", [ver, cuerpo(ver)]); p.clock.run_for(1500); p.wait_for_timeout(700); p.clock.run_for(800); p.locator('.mv3').screenshot(path=f'{T}/h-pop-{L}.png', omit_background=True)
def arrastra(b):
    """La mezcla en movimiento, transparente: subir una barra, pasar una app de canal y elegir otro aparato"""
    for L in ('en', 'es'):
        p = pagina(b, L, 'Cristal', 1); N = []; pos = [640, 560]; paso = 0
        def cuadro(n=1):
            for _ in range(n): p.clock.run_for(80); p.screenshot(path=f'{T}/a{L}{len(N):04}.png', omit_background=True); N.append((paso, *pos))
        def ir(x, y, n):
            x0, y0 = pos
            for i in range(1, n + 1): k = i / n; k = k * k * (3 - 2 * k); pos[:] = [x0 + (x - x0) * k, y0 + (y - y0) * k]; p.mouse.move(*pos); cuadro()
        caja = lambda s: p.locator(s).first.bounding_box(); medio = lambda c, q=.5: (c['x'] + c['width'] / 2, c['y'] + c['height'] * q)
        c = caja('[data-f="ch:musica"]'); ir(*medio(c, .46), 7); p.mouse.down(); ir(*medio(c, .8), 7); ir(*medio(c, .15), 9); p.mouse.up(); cuadro(3)
        paso = 1; c = caja('[data-ap="vlc.exe"]'); ir(c['x'] + 40, c['y'] + 15, 8); p.mouse.down(); ir(*medio(caja('[data-box="ch:musica"]')), 12); cuadro(2); p.mouse.up(); cuadro(6)
        paso = 2
        for a, d in (('ch:juego', 'o3'), ('ch:musica', 'o2')): s = f'section:has([data-f="{a}"]) select'; ir(*medio(caja(s)), 8); p.locator(s).select_option(d); cuadro(6)
        json.dump(N, open(f'{T}/a{L}.json', 'w')); print(L, len(N)); p.close()
def pixeles(b):
    """Las pantallas del DAC a 128x64, cuadro a cuadro"""
    p = pagina(b); o = p.evaluate('''async()=>{const r={};const c=document.createElement('canvas');c.width=128;c.height=64;const g=c.getContext('2d',{willReadFrequently:true});for(const k of ['mezcla','chatmix','todo','radar','vu','hora','bateria','cancion','vis','pc','estrellas','micro']){r[k]=[];for(let i=0;i<22;i++){g.setTransform(1,0,0,1,0,0);g.fillStyle='#000';g.fillRect(0,0,128,64);g.fillStyle=g.strokeStyle='#fff';g.lineWidth=1;__x.PIN[k](g,4+i*.08);const d=g.getImageData(0,0,128,64).data;let s='';for(let q=0;q<8192;q++)s+=d[q*4]>118?'1':'0';r[k].push(s)}}return r}'''); json.dump(o, open(f'{T}/dac.json', 'w')); p.close()
if __name__ == '__main__':
    with sync_playwright() as pw:
        b = pw.chromium.launch(executable_path='/usr/bin/google-chrome', args=['--no-sandbox']); todas(b); pixeles(b); arrastra(b); b.close()
