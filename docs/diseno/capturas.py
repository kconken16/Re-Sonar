"""Fotos y cuadros de la interfaz real de Re-Sonar, con datos de ejemplo. Uso: bash build.sh; python3 docs/diseno/capturas.py  (necesita google-chrome y playwright)"""
import os, json
from playwright.sync_api import sync_playwright
D = os.path.dirname(os.path.abspath(__file__)); RA = os.path.dirname(os.path.dirname(D)); T = os.path.join(D, 'tmp'); os.makedirs(T, exist_ok=True)
MOCK = '''window.sent=[];window.st={t:'st',rutas:true,d:[{id:'o1',n:'Auriculares USB',in:false,def:true,v:78,m:false},{id:'o2',n:'Altavoces',in:false,def:false,v:60,m:false},{id:'o3',n:'GameDAC Gen 2',in:false,def:false,v:60,m:false},{id:'i1',n:'Micrófono USB',in:true,def:true,v:88,m:false}],a:{'spotify.exe':{n:'Spotify',out:true,in:false,v:54},'fortniteclient-win64-shipping.exe':{n:'Fortnite',out:true,in:false,v:72},'steam.exe':{n:'Steam',out:true,in:false,v:100},'discord.exe':{n:'Discord',out:true,in:true,v:62,mic:'i1'},'chrome.exe':{n:'Google Chrome',out:true,in:false,v:80},'vlc.exe':{n:'VLC',out:true,in:false,v:70},'sistema':{n:'Sonidos de Windows',out:true,in:false,v:100}}};
window.mock=m=>{sent.push(m);if(m.t==='listo'){recv({t:'cfg',c:{mics:[{id:'i1',n:'Mi micrófono'}],opt:{tema:'OLED'}},nuevo:false});recv(JSON.parse(JSON.stringify(st)));recv({t:'bat',l:[{n:'Auriculares',t:'dia',p:78,c:false},{n:'Mouse',t:'mou',p:41,c:false},{n:'Control',t:'man',p:65,c:false}]});let t=0;setInterval(()=>{t+=.033;const a={},p=i=>Math.round(700*Math.abs(Math.sin(t*(2+i*.7))*Math.sin(t*1.3+i))+90);Object.keys(st.a).forEach((x,i)=>a[x]=[p(i),p(i+.2)]);recv({t:'lv',a,d:{o1:[p(1),p(1.2)],i1:[p(2),p(2)]}})},33)}};'''
def html():
    s = open(os.path.join(RA, 'out/ui.html'), encoding='utf8').read().replace("send({t:'listo'})}", "window.__x={PIN,C:()=>C};send({t:'listo'})}", 1); f = os.path.join(T, 'ui.html'); open(f, 'w', encoding='utf8').write(s); return 'file://' + f
def pagina(b, esc=1, w=1280, h=800):
    p = b.new_page(viewport={'width': w, 'height': h}, device_scale_factor=esc); p.clock.install(); p.add_init_script(MOCK); p.goto(html()); p.clock.run_for(1500); p.wait_for_timeout(300); p.clock.run_for(600); return p
def fotos(b):
    p = pagina(b, 1.6); f = lambda n: (p.clock.run_for(700), p.wait_for_timeout(260), p.screenshot(path=f'{T}/{n}.png')); f('mezcla')
    p.locator('#rail [data-go="addons"]').click(); [p.evaluate(f"document.querySelector('.ads [data-flo={k}]').click()") for k in ('bat', 'menu')]; f('addons'); p.locator('#tabs [data-go="ch:musica"]').click(); f('canal'); p.locator('#tabs [data-go="mic:i1"]').click(); p.locator('[data-mr]').click(); p.clock.run_for(5300); p.locator('[data-plan]').nth(5).click(); f('micro')
    p.locator('#rail [data-go="audif"]').click(); f('audif'); p.locator('#rail [data-go="sonidos"]').click(); f('sonidos'); p.locator('#rail [data-go="escenas"]').click(); f('escenas'); p.locator('#rail [data-go="dac"]').click(); f('dac')
    p.evaluate("document.querySelector('#rail [data-go=mezcla]').click()"); p.clock.run_for(300); p.evaluate("document.querySelector('[data-cal]').click()"); p.clock.run_for(5200); f('calibra')
    p.close()
def demo(b):
    """Recorrido: cada paso mueve el mouse de verdad. Guarda los cuadros y donde estaba el mouse"""
    p = pagina(b); N = []; pos = [640, 500]; paso = 0
    def cuadro(n=1):
        for _ in range(n): p.clock.run_for(72); f = f'{T}/d{len(N):04}.jpg'; p.screenshot(path=f, type='jpeg', quality=92); N.append((paso, *pos))
    def ir(x, y, n):
        x0, y0 = pos
        for i in range(1, n + 1): k = i / n; k = k * k * (3 - 2 * k); pos[:] = [x0 + (x - x0) * k, y0 + (y - y0) * k]; p.mouse.move(*pos); cuadro()
    caja = lambda s: p.locator(s).first.bounding_box(); medio = lambda c, q=.5: (c['x'] + c['width'] / 2, c['y'] + c['height'] * q)
    c = caja('[data-f="ch:musica"]'); ir(*medio(c, .46), 9); p.mouse.down(); ir(c['x'] + c['width'] / 2, c['y'] + c['height'] * .78, 9); ir(c['x'] + c['width'] / 2, c['y'] + c['height'] * .2, 11); p.mouse.up(); cuadro(4)
    paso = 1; c = caja('[data-ap="vlc.exe"]'); ir(c['x'] + 40, c['y'] + 15, 9); p.mouse.down(); ir(*medio(caja('[data-box="ch:musica"]'), .5), 14); cuadro(2); p.mouse.up(); cuadro(9)
    paso = 2; c = caja('section:has([data-f="ch:juego"]) select'); ir(*medio(c), 10); cuadro(3); p.locator('section:has([data-f="ch:juego"]) select').select_option('o3'); cuadro(8); c = caja('section:has([data-f="ch:musica"]) select'); ir(*medio(c), 8); p.locator('section:has([data-f="ch:musica"]) select').select_option('o2'); cuadro(11)
    paso = 3; c = caja('[data-cal]'); ir(*medio(c), 10); p.mouse.down(); p.mouse.up(); cuadro(7); p.clock.run_for(2300); cuadro(16); p.clock.run_for(6600); cuadro(14); p.evaluate("document.querySelector('[data-calok]').click()"); cuadro(2)
    paso = 4; c = caja('#rail [data-go="dac"]'); ir(*medio(c), 9); p.mouse.down(); p.mouse.up(); cuadro(6)
    for k in ('chatmix', 'radar', 'vu'): c = caja(f'[data-dn="{k}"]'); ir(*medio(c), 7); p.mouse.down(); p.mouse.up(); cuadro(12)
    json.dump(N, open(f'{T}/demo.json', 'w')); print('cuadros', len(N)); p.close()
def pixeles(b):
    """Las pantallas del DAC a 128x64, cuadro a cuadro"""
    p = pagina(b); o = p.evaluate('''async()=>{const r={};const c=document.createElement('canvas');c.width=128;c.height=64;const g=c.getContext('2d',{willReadFrequently:true});for(const k of ['mezcla','chatmix','todo','radar','vu','hora','bateria','cancion','vis','pc','estrellas','micro']){r[k]=[];for(let i=0;i<22;i++){g.setTransform(1,0,0,1,0,0);g.fillStyle='#000';g.fillRect(0,0,128,64);g.fillStyle=g.strokeStyle='#fff';g.lineWidth=1;__x.PIN[k](g,4+i*.08);const d=g.getImageData(0,0,128,64).data;let s='';for(let q=0;q<8192;q++)s+=d[q*4]>118?'1':'0';r[k].push(s)}}return r}'''); json.dump(o, open(f'{T}/dac.json', 'w')); p.close()
if __name__ == '__main__':
    with sync_playwright() as pw:
        b = pw.chromium.launch(executable_path='/usr/bin/google-chrome', args=['--no-sandbox']); fotos(b); pixeles(b); demo(b); b.close()
