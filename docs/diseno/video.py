"""Anuncio de Re-Sonar, 1920x1080 a 30 cuadros. Uso: capturas.py y despues video.py en|es   (necesita google-chrome, playwright, numpy y ffmpeg). Con "ver" solo guarda unos cuadros"""
import os, sys, json, subprocess, wave, numpy as np
# Los cuadros ka*.jpg y kb*.jpg de tmp salen de los videos del programa y del DAC real, que no se suben
from playwright.sync_api import sync_playwright
import generar as G
T, L = G.T, sys.argv[1]; FPS = 30
DU = [2.75, 2.5, 4.5, 2.5, 3.5, 2.5, 2.5, 1.0, 2.75, 2.25, 2.25, 2.0, 1.75]; ST = [0]   # lo que dura cada escena
for d in DU: ST.append(ST[-1] + d)
FIN = ST[-1] + 2.4; DUR = FIN + 3.6; x = G.X['' if L == 'en' else '-es']
TX = dict(es=dict(a='¿Todavía con esto?', b=['Tu sonido.', 'Tus aparatos.', 'Sin límites.'], c='Cada app en su sitio', d='Todos a la vez', e='El menú rápido', e2='En cualquier monitor', f='Que te oigan como suenas', g='Tu GameDAC Gen 2, con vida', h='8D. 3D. Bajo fuerte.', i='Cristal', j='OLED', r='No es un dibujo.', r2='GameDAC Gen 2 de verdad', k='Cada parche te llega solo', k2='Nuevo update', k3='Actualizado', l='Despídete de Sonar', l2='Ya no lo necesitarás nunca más.', m="Ta' el hueso.", n='Gratis en GitHub', ap=['Altavoces', 'GameDAC', 'Bluetooth', 'USB']),
          en=dict(a='Still using this?', b=['Your sound.', 'Your devices.', 'No limits.'], c='Every app in its place', d='All at once', e='The quick menu', e2='On any monitor', f='Sound the way you sound', g='Your GameDAC Gen 2, alive', h='8D. 3D. Heavy bass.', i='Glass', j='OLED', r='This is not a render.', r2='A real GameDAC Gen 2', k='Every patch comes to you', k2='New update', k3='Updated', l='Say goodbye to Sonar', l2='You will never need it again.', m="It's a bonezazo.", n='Free on GitHub', ap=['Speakers', 'GameDAC', 'Bluetooth', 'USB']))[L]
def html():
    m = lambda n: f'tmp/{n}-{L}.png'
    return f'''<!doctype html><meta charset="utf-8"><style>{G.CSS}body{{width:1920px;height:1080px;background:#000}}.s{{position:absolute;inset:0;overflow:hidden;display:none}}.t{{position:absolute;font:700 120px/.95 Q;letter-spacing:-.055em;white-space:nowrap}}.c{{left:0;right:0;text-align:center}}.w{{will-change:transform}}canvas{{position:absolute;inset:0}}
#s0{{background:#101012}}#caja{{position:absolute;left:610px;top:360px;width:700px;height:260px;border-radius:26px;background:#3a3b40;color:#8b8d95;font:600 150px/250px Q;text-align:center;letter-spacing:-.04em}}#lg{{position:absolute;left:800px;top:330px}}</style>
<div class="s" id="s0"><div class="t c" id="q0" style="top:180px;font-size:74px;color:#77787f">{TX['a']}</div><div id="caja">Sonar</div><div id="lg">{G.LOGO(320, '#000')}</div></div>
<div class="s" id="s1"><div class="t c" id="q1" style="top:400px;font-size:250px"></div></div>
<div class="s" id="s2" style="background:{G.SOL}"><div class="t c" id="q2" style="top:56px">{TX['c']}</div><div class="w" id="w2" style="left:290px;top:230px;width:1340px;background:#1a0b2e40;box-shadow:0 0 0 2px #ffffff52,0 60px 120px -30px #1a0730cc"><img id="i2"></div></div>
<div class="s" id="s3" style="background:#1b1140">{''.join(f'<div class="dv" style="position:absolute;left:{120 + i * 430}px;top:330px;width:390px;height:390px;border-radius:70px;background:{c};color:#120a2c;font:700 54px/1 Q;letter-spacing:-.04em;display:grid;place-content:center;justify-items:center;gap:34px"><svg width="150" height="150" viewBox="0 0 24 24" fill="none" stroke="#120a2c" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round">{k}</svg>{n}</div>' for i, (n, c, k) in enumerate(zip(TX['ap'], ['#b98cff', '#ff8a4d', '#7f95ff', '#2ee07f'], ['<path d="M3.500 9.500v5H7l5 4v-13l-5 4zM15.500 9a4.500 4.500 0 0 1 0 6M18.500 6a9 9 0 0 1 0 12"/>', '<rect x="2" y="6" width="20" height="12" rx="3"/><circle cx="17.500" cy="12" r="2"/><path d="M5 9.500h7v5H5z"/>', '<path d="M7 4a3 3 0 1 0 0 6a3 3 0 0 0 0-6M7 10v9M17 4a3 3 0 1 0 0 6a3 3 0 0 0 0-6M17 10v9"/>', '<path d="M4 14v-2a8 8 0 0 1 16 0v2M4 14h4v6H6a2 2 0 0 1-2-2zM20 14h-4v6h2a2 2 0 0 0 2-2z"/>'])))}<div class="t c" id="q3" style="top:120px">{TX['d']}</div></div>
<div class="s" id="s4" style="background:{G.NOCHE}"><div class="t" id="q4" style="left:110px;top:120px;font-size:150px">{TX['e']}</div><div class="t" id="q4b" style="left:118px;top:290px;font-size:64px">{TX['e2']}</div><div id="m4" style="position:absolute;left:110px;top:470px;width:900px;height:510px;border-radius:26px;background:#07050e;padding:14px"><div style="position:relative;width:100%;height:100%;border-radius:14px;overflow:hidden">{G.JUEGO}</div></div><div class="w" id="w4" style="left:1190px;top:90px;width:590px;border-radius:40px;background:#140c2a88;box-shadow:0 0 0 2px #ffffff52,0 60px 120px -30px #000c"><img src="{m('mini-Cristal')}"></div></div>
<div class="s" id="s5" style="background:{G.MAR}"><div class="t c" id="q5" style="top:110px">{TX['f']}</div><canvas id="c5" width="1920" height="1080"></canvas></div>
<div class="s" id="s6" style="background:#0b2b6b"><div class="t c" id="q6" style="top:70px;font-size:110px">{TX['g']}</div><div id="d6" style="position:absolute;left:300px;top:260px;width:1320px;height:640px;border-radius:80px;background:#16181d;box-shadow:0 60px 120px -30px #000"><canvas id="c6" width="1024" height="512" style="inset:auto;left:56px;top:64px;width:1024px;height:512px;border-radius:26px;background:#000"></canvas><div id="r6" style="position:absolute;right:44px;top:232px;width:176px;height:176px;border-radius:50%;background:#30333b"><i style="position:absolute;left:82px;top:16px;width:12px;height:42px;border-radius:6px;background:#ffd15c"></i></div></div></div>
<div class="s" id="sa"><img id="ia" style="position:absolute;width:1920px;height:1080px"></div><div class="s" id="sb"><img id="ib" style="position:absolute;width:1920px;height:1080px"><div style="position:absolute;inset:0;background:linear-gradient(0deg,#000d,#0000 46%)"></div><div class="t" id="qb" style="left:90px;bottom:170px;font-size:150px">{TX['r']}</div><div class="t" id="qbb" style="left:100px;bottom:80px;font-size:64px;color:#d6ecff">{TX['r2']}</div></div>
<div class="s" id="s7" style="background:{G.FUEGO}"><canvas id="c7" width="1920" height="1080"></canvas><div class="t c" id="q7" style="top:90px;font-size:140px">{TX['h']}</div></div>
<div class="s" id="s8"><div id="a8" style="position:absolute;inset:0;background:{G.SOL}"><div class="t" style="left:100px;top:70px;font-size:150px">{TX['i']}</div><div class="w" style="left:290px;top:270px;width:1340px;background:#1a0b2e40;box-shadow:0 0 0 2px #ffffff52"><img src="{m('mezcla-Cristal')}"></div></div><div id="b8" style="position:absolute;inset:0;background:#000"><div class="t" style="right:100px;top:70px;font-size:150px">{TX['j']}</div><div class="w" style="left:290px;top:270px;width:1340px;box-shadow:0 0 0 2px #2b2c30"><img src="{m('mezcla-OLED')}"></div></div></div>
<div class="s" id="s9" style="background:#6a35ff"><div class="t c" id="q9" style="top:200px">{TX['k']}</div><div id="b9" style="position:absolute;left:560px;top:480px;width:800px;height:190px;border-radius:60px;background:#2ee07f;color:#06170d;overflow:hidden;font:700 78px/190px Q;letter-spacing:-.04em;text-align:center"><i style="position:absolute;inset:0;background:#fff8;width:0"></i><span style="position:relative"></span></div><svg id="p9" style="position:absolute;width:90px" viewBox="0 0 24 30"><path d="M2 2v22l6-5 4 9 4-2-4-8h8z" fill="#fff" stroke="#000" stroke-width="2" stroke-linejoin="round"/></svg></div>
<div class="s" id="s10" style="background:#ff3d2e"><div class="t c" id="q10" style="top:360px;font-size:190px">{TX['l']}</div><div class="t c" id="q10b" style="top:620px;font-size:70px">{TX['l2']}</div></div>
<div class="s" id="s11"><canvas id="c11" width="1920" height="1080"></canvas><div id="f11" style="position:absolute;inset:0;display:grid;place-content:center;justify-items:center"><div id="l11">{G.LOGO(340, '#000')}</div><div id="n11" style="font:700 200px/1.1 Q;letter-spacing:-.055em">Re-Sonar</div><div id="h11" style="font:600 54px/1.3 Q;letter-spacing:-.02em;color:#a6ffd0">{TX['m']}</div><div id="g11" style="font:600 36px/1.8 Q;color:#8d8e96">{TX['n']}</div></div></div><div id="fl" style="position:absolute;inset:0;background:#fff;opacity:0"></div>
<script>const $=q=>document.querySelector(q),cl=v=>v<0?0:v>1?1:v,sal=k=>1-Math.pow(1-cl(k),4),ent=k=>Math.pow(cl(k),3),reb=k=>{{k=cl(k);return k===0?0:1-Math.pow(2,-9*k)*Math.cos(k*9.5)}},T=(e,s)=>{{$(e).style.transform=s}},O=(e,v)=>{{$(e).style.opacity=v}},DA={open(T + '/dac.json').read()};
const FR=[];for(let i=0;i<82;i++){{const m=new Image();m.src='tmp/a{L}'+String(i).padStart(4,'0')+'.png';FR.push(m)}}const KA=[],KB=[];for(let i=1;i<={len([q for q in os.listdir(T) if q[:2] == 'ka'])};i++){{const m=new Image();m.src='tmp/ka'+String(i).padStart(3,'0')+'.jpg';KA.push(m)}}for(let i=1;i<={len([q for q in os.listdir(T) if q[:2] == 'kb'])};i++){{const m=new Image();m.src='tmp/kb'+String(i).padStart(3,'0')+'.jpg';KB.push(m)}}window.listo=Promise.all([...FR,...KA,...KB,...document.images].map(m=>m.decode?.().catch(()=>0)));
const ES={json.dumps([[a, b] for a, b in zip(ST, ST[1:] + [99])])},CO=['#b98cff','#ff8a4d','#7f95ff','#ff74b3','#2ee07f','#ffd15c'],pop=(e,t,d=.5)=>{{const k=reb(t/d);T(e,`translateY(${{(1-k)*70}}px) scale(${{.8+.2*k}})`);O(e,cl(t/.1))}};
window.cuadro=t=>{{let n=ES.findIndex(([a,b])=>t>=a&&t<b);document.querySelectorAll('.s').forEach((s,i)=>s.style.display=i===n?'block':'none');const u=t-ES[n][0],q=ES[n][1]-t;let fl=n&&n<13&&n!==1?Math.max(0,.55-u*5):0;
if(n===0){{O('#q0',cl(u/.4)*(u<2?1:0));const g=u-2,y=1+u*.03;if(g<0){{T('#caja',`scale(${{y}})`);T('#lg',`translateX(${{-1500+1180*ent((u-1.55)/.45)}}px) rotate(${{-30*(1-ent((u-1.55)/.45))}}deg)`)}}else{{T('#caja',`translate(${{g*3300}}px,${{-1300*g+1500*g*g}}px) rotate(${{g*900}}deg)`);T('#lg',`translateX(${{-320+320*sal(g/.5)}}px) scale(${{1+.22*Math.exp(-g*7)}})`);fl=Math.max(0,.95-g*7)}}O('#lg',u>1.5?1:0);$('#s0').style.background=g>=0?'#2ee07f':'#101012';$('#s0').style.transform=g>=0?`translate(${{Math.sin(g*90)*26*Math.exp(-g*7)}}px,${{Math.cos(g*70)*18*Math.exp(-g*7)}}px)`:''}}
if(n===1){{const i=Math.min(2,Math.floor(u/.75)),v=u-i*.75;$('#q1').textContent={json.dumps(TX['b'])}[i];$('#s1').style.background=['#ff3d77','#ffcf33','#6a35ff'][i];$('#q1').style.color=i===1?'#241a00':'#fff';T('#q1',`scale(${{1+1.1*Math.exp(-v*16)+v*.05}})`)}}
if(n===2){{pop('#q2',u);const k=sal(u/.8);T('#w2',`perspective(1900px) translateY(${{(1-k)*700}}px) rotateX(${{(1-k)*38}}deg) scale(${{1+u*.012}})`);const f=FR[Math.min(81,Math.max(0,Math.floor((u-.5)*20.5)))];if($('#i2').src!==f.src)$('#i2').src=f.src}}
if(n===3){{pop('#q3',u-1.4);O('#q3',u>1.4?1:0);document.querySelectorAll('.dv').forEach((d,i)=>{{const v=u-.05-i*.3,k=reb(v/.6);d.style.transform=`scale(${{v<0?0:k*(1+.05*Math.sin(Math.max(0,u-1.4)*12.56+i))}}) rotate(${{(1-cl(v/.3))*-24}}deg)`}})}}
if(n===4){{pop('#q4',u);pop('#q4b',u-.35);const k=sal(u/.7);T('#m4',`translateY(${{(1-k)*600}}px)`);const j=sal((u-.6)/.8);T('#w4',`perspective(1600px) translate(${{(1-j)*900}}px,${{Math.sin(u*2.2)*10}}px) rotateY(${{(1-j)*-60-6+u*2.5}}deg)`)}}
if(n===5){{pop('#q5',u);const g=$('#c5').getContext('2d');g.clearRect(0,0,1920,1080);const lim=cl((u-1.1)/.5);for(let i=0;i<96;i++){{const s=Math.sin(i*.33+u*5)*Math.sin(i*.11-u*2.300),ru=Math.abs(Math.sin(i*127.1+Math.floor(u*15)*31.7)*43758.5%1),h=20+230*Math.max(0,s)+(1-lim)*140*ru;g.fillStyle=lim>.5?'#fff':'#ffffff8c';g.beginPath();g.roundRect(130+i*17.4,640-h,10,h*2,5);g.fill()}}}}
if(n===6){{pop('#q6',u);const k=sal(u/.7);T('#d6',`perspective(2000px) translateY(${{(1-k)*800}}px) rotateX(${{(1-k)*-40}}deg)`);const N=['mezcla','chatmix','radar','vu','todo'],v=Math.max(0,u-.3)/.44,d=DA[N[Math.min(4,Math.floor(v))]][Math.floor(v%1*17)],g=$('#c6').getContext('2d');g.fillStyle='#000';g.fillRect(0,0,1024,512);g.fillStyle='#d6ecff';for(let i=0;i<8192;i++)if(d[i]==='1')g.fillRect((i&127)*8,(i>>7)*8,7,7);T('#r6',`rotate(${{Math.floor(v)*42+42*sal(v%1*3)}}deg)`)}}
if(n===7||n===8){{const K=n===7?KA:KB,e=n===7?'#ia':'#ib';let i=$(e);const f=K[Math.min(K.length-1,Math.floor(u*30))];if(i.src!==f.src){{const c=f.cloneNode();c.id=i.id;c.style.cssText=i.style.cssText;i.replaceWith(c);i=c}}i.style.transform=`scale(${{1.04+.5*Math.exp(-u*11)}})`;if(n===8){{pop('#qb',u-.35);pop('#qbb',u-.85)}}}}
if(n===9){{pop('#q7',u);const g=$('#c7').getContext('2d');g.clearRect(0,0,1920,1080);const X=960,Y=660,B=[];for(let i=0;i<8;i++){{const a=u*3.6+i*.785;B.push([Math.sin(a),a,i])}}g.lineWidth=5;for(const r of[260,430,600]){{g.strokeStyle='#ffffff55';g.beginPath();g.ellipse(X,Y,r,r*.36,0,0,7);g.stroke()}}B.sort((a,b)=>a[0]-b[0]);let pu=0;for(const[z,a,i]of B){{if(!pu&&z>0){{pu=1;const h=g.createRadialGradient(X-40,Y-70,10,X,Y,130);h.addColorStop(0,'#fff');h.addColorStop(1,'#d9c8ff');g.fillStyle=h;g.beginPath();g.ellipse(X,Y-20,96,122,0,0,7);g.fill()}}const r=430+(i%2)*170,s=30+z*14;g.fillStyle=CO[i%6];g.beginPath();g.arc(X+Math.cos(a)*r,Y+z*r*.36,s,0,7);g.fill();g.strokeStyle='#fff';g.lineWidth=5;g.stroke()}}}}
if(n===10){{const k=ent((u-.85)/.32);$('#b8').style.clipPath=`polygon(${{100-k*130}}% 0,100% 0,100% 100%,${{130-k*130}}% 100%)`;if(u>1.17)fl=0;T('#a8',`scale(${{1+u*.02}})`)}}
if(n===11){{pop('#q9',u);const k=sal((u-.1)/.5),ap=u>.8&&u<.92?.94:1;T('#b9',`scale(${{reb((u-.1)/.5)*ap}})`);$('#b9 i').style.width=cl((u-.92)/.4)*100+'%';$('#b9 span').textContent=u>1.32?{json.dumps(TX['k3'])}:{json.dumps(TX['k2'])};T('#p9',`translate(${{1700-660*sal((u-.25)/.5)}}px,${{1000-400*sal((u-.25)/.5)}}px) scale(${{ap}})`)}}
if(n===12){{T('#q10',`scale(${{1+.9*Math.exp(-u*14)}})`);O('#q10b',u>.4?1:0);T('#q10b',`scale(${{1+.5*Math.exp(-(u-.4)*14)}})`)}}
if(n===13){{const g=$('#c11').getContext('2d');g.globalAlpha=1;g.fillStyle='#000';g.fillRect(0,0,1920,1080);const F={FIN - ST[13]},j=u-F;
if(u<F-.35){{const k=cl(u/(F-.45)),R=560*(1-ent(k))+3;for(let i=0;i<70;i++)for(let h=0;h<9;h++){{const b=Math.max(0,u-h*.014),kk=cl(b/(F-.45)),rr=(560*(1-ent(kk))+3)*(.35+.65*((i*37%70)/70)),an=i*2.39996+b*1.2+Math.pow(b,3)*1.9;g.globalAlpha=(1-h/9)*cl(u/.25);g.fillStyle=CO[i%6];g.beginPath();g.arc(960+Math.cos(an)*rr,540+Math.sin(an)*rr,Math.max(1.500,(5+i%4*2.200)*(1-h/12)*(1-kk*.5)),0,7);g.fill()}}g.globalAlpha=1;if(k>.75){{const q=(k-.75)*4,h=g.createRadialGradient(960,540,0,960,540,160*q);h.addColorStop(0,'#fff');h.addColorStop(1,'#fff0');g.fillStyle=h;g.fillRect(0,0,1920,1080)}}}}
O('#f11',j>=0?1:0);if(j>=0){{fl=Math.max(0,1-j*3.2);for(let r=0;r<4;r++){{const a=j-r*.16;if(a>0&&a<1.8){{g.globalAlpha=(1-a/1.8)*.8;g.strokeStyle=r%2?'#a6ffd0':'#2ee07f';g.lineWidth=14*(1-a/1.8)+1;g.beginPath();g.arc(960,440,120+sal(a/1.8)*1250,0,7);g.stroke()}}}}for(let i=0;i<70;i++){{const a=i*2.39996,r=sal(j/1.3)*(300+i*13);g.globalAlpha=Math.max(0,1-j/1.3);g.fillStyle=CO[i%6];g.beginPath();g.arc(960+Math.cos(a)*r,440+Math.sin(a)*r,8,0,7);g.fill()}}g.globalAlpha=1;T('#l11',`scale(${{1+1.3*Math.exp(-j*9)}})`);O('#n11',cl((j-.25)/.15));T('#n11',`scale(${{1+.5*Math.exp(-Math.max(0,j-.25)*12)}})`);O('#h11',cl((j-1.15)/.12));T('#h11',`scale(${{1+.6*Math.exp(-Math.max(0,j-1.15)*14)}})`);O('#g11',cl((j-1.8)/.4))}}}}
O('#fl',fl);}}</script>'''
def sonido(sal):
    R = 48000; N = int(DUR * R); m = np.zeros((N, 2)); rg = np.random.default_rng(7); mt = np.zeros((N, 2))
    def pon(t, s, v=1, pan=0, d=m): i = int(t * R); s = s[:max(0, N - i)]; d[i:i + len(s), 0] += s * v * min(1, 1 - pan); d[i:i + len(s), 1] += s * v * min(1, 1 + pan)
    e = lambda d: np.arange(int(d * R)) / R; paso = lambda s, k: np.convolve(s, np.ones(k) / k, 'same')
    def bombo(d=.42, f=46, a=150): t = e(d); return np.sin(2 * np.pi * (f * t + a / 28 * (1 - np.exp(-28 * t)))) * np.exp(-t * 8) + .35 * rg.normal(size=len(t)) * np.exp(-t * 260)
    def boom(d=3.4): t = e(d); s = np.sin(2 * np.pi * (31 * t + 90 / 14 * (1 - np.exp(-14 * t)))) * np.exp(-t * 1.35); return np.tanh(1.8 * s) + .5 * paso(rg.normal(size=len(t)), 60) * np.exp(-t * 2.2) * 4
    def ping(f=1180, d=1.6): t = e(d); return (np.sin(2 * np.pi * f * t) + .35 * np.sin(2 * np.pi * f * 2.01 * t)) * np.exp(-t * 4.2) * np.minimum(1, t * 300)
    def aire(d=.5, sube=True): t = e(d); r = rg.normal(size=len(t)); k = t / d; s = paso(r, 9) - paso(r, 60); return s * (k ** 2.2 if sube else (1 - k) ** 2) * 2
    def plato(d=.06): t = e(d); r = rg.normal(size=len(t)); return (r - paso(r, 5)) * np.exp(-t * 90)
    def palma(d=.22): t = e(d); r = rg.normal(size=len(t)); return (paso(r, 3) - paso(r, 30)) * np.exp(-t * 22)
    def nota(f, d, br=5): t = e(d); return sum(np.sin(2 * np.pi * f * h * t) / h for h in (1, 2, 3)) * np.exp(-t * br) * np.minimum(1, t * 400)
    # Musica de trailer a 120, en re menor: metales graves, cuerdas en tension, tambores grandes. Crece por capas y se corta en seco
    nt = lambda n: 73.416 * 2 ** (n / 12)   # 0 = re2
    def sierra(f, d, arm, brillo, det=.004): t = e(d); return sum(np.sin(2 * np.pi * f * (1 + q) * h * t + h * o) / h * np.exp(-h * f / brillo) for h in range(1, arm + 1) for q, o in ((-det, 0), (det * .8, 1.3), (0, 2.6))) / 3
    def metal(n, d=2.4, v=1): t = e(d); s = sum(sierra(nt(k), d, 22, b) * a for k, b, a in ((n - 12, 700, 1), (n, 1300, .8), (n + 7, 1300, .45), (n + 12, 1700, .3))); return np.tanh(2.4 * v * s * np.minimum(1, t * 22) * (np.exp(-t * 1.25) + .25 * np.exp(-t * .5))) * np.minimum(1, (d - t) * 5)
    def cuerda(n, d=.2, br=2600): t = e(d); return sierra(nt(n), d, 14, br, .006) * np.exp(-t * 11) * np.minimum(1, t * 260)
    def taiko(d=1.0, f=62): t = e(d); return np.tanh(1.7 * np.sin(2 * np.pi * (f * t + 70 / 22 * (1 - np.exp(-22 * t)))) * np.exp(-t * 4.6)) + paso(rg.normal(size=len(t)), 12) * np.exp(-t * 38) * 1.4
    def caja(d=.34): t = e(d); r = rg.normal(size=len(t)); return (r - paso(r, 22)) * np.exp(-t * 17) * .55 + np.sin(2 * np.pi * (172 * t + 80 / 45 * (1 - np.exp(-45 * t)))) * np.exp(-t * 17)
    def sub(n, d): t = e(d); return np.tanh(2 * np.sin(2 * np.pi * nt(n) * t + 1.5 * np.exp(-t * 26)) * np.exp(-t * 1.5)) * np.minimum(1, t * 200) * np.minimum(1, (d - t) * 30)
    def coro(ns, d): t = e(d); return sum(sierra(nt(n), d, 6, 1500, .007) for n in ns) / len(ns) * np.minimum(1, t * 2.2) * np.minimum(1, (d - t) * 2.2)
    # sala grande: cola de ruido que se apaga
    def sala(x, seg=2.6): n = int(seg * R); t = np.arange(n) / R; o = np.zeros_like(x); L2 = 1 << int(np.ceil(np.log2(len(x) + n))); return np.stack([np.fft.irfft(np.fft.rfft(x[:, c], L2) * np.fft.rfft(paso(rg.normal(size=n), 5) * np.exp(-t * 2.5) * np.minimum(1, t * 90), L2), L2)[:len(x)] for c in (0, 1)], 1) * .02
    # ecualizar: puntos (frecuencia, dB) unidos en escala musical
    def eq(x, P): L2 = 1 << int(np.ceil(np.log2(len(x)))); q = np.fft.rfftfreq(L2, 1 / R); g = 10 ** (np.interp(np.log2(np.maximum(q, 1)), [np.log2(a) for a, _ in P], [b for _, b in P]) / 20); return np.stack([np.fft.irfft(np.fft.rfft(x[:, c], L2) * g, L2)[:len(x)] for c in (0, 1)], 1)
    seco, mus = np.zeros((N, 2)), np.zeros((N, 2)); b0, b1 = ST[2], ST[12]
    # inicio: nota grave que crece, un latido y la patada
    t = e(1.95); pon(0, (np.sin(2 * np.pi * nt(-12) * t) + .6 * np.sin(2 * np.pi * nt(-12) * 1.012 * t)) * .22 * (t / 1.95) ** 1.3); pon(0, coro([0, 1], 1.95), .16 * 1.2, 0, mus)
    for q, v in ((.35, .35), (.6, .22), (1.2, .5), (1.45, .32)): pon(q, taiko(.7, 48), v)
    pon(1.45, aire(.55), .6, -.4); pon(2.0, boom(1.5), 1); pon(2.0, metal(0, 1.0), .75, 0, mus); pon(2.0, taiko(), .9); pon(2.05, aire(.6, False), .4, .6)
    for q in range(3): pon(ST[1] + q * .75, taiko(.8, 56), 1.05, 0, seco); pon(ST[1] + q * .75, metal([0, 3, 7][q], .74), .6, 0, mus); pon(ST[1] + q * .75, caja(), .4, 0, seco)
    pon(ST[2] - .5, aire(.5), .5)
    ACO = [(0, (12, 15, 19)), (-4, (8, 15, 20)), (3, (10, 15, 19)), (-2, (10, 14, 17))]; OST = [0, 0, 7, 0, 3, 0, 7, 8, 0, 0, 7, 0, 10, 8, 7, 3]
    c = 0
    while b0 + c * 2 < b1:
        o = b0 + c * 2; ra, ac = ACO[c % 4]; f = min(1, .5 + c * .06)   # f: cuanta fuerza lleva
        pon(o, coro([n + 12 for n in ac], 2.1), .2 * f + .05 * (c > 6), -.25, mus); pon(o, coro(ac, 2.1), .24 * f, .25, mus)
        for q in range(16):
            tt = o + q * .125
            if tt >= b1 - .01: break
            n = OST[q]; n = n if ra == 0 else {0: ra, 3: ac[1] - 12, 7: ra + 7, 8: ra + 8 if ra < 0 else ra + 7, 10: ra + 12}[n]
            pon(tt, cuerda(n + 12, .2, 2200 + 200 * c), (.36 if q % 4 == 0 else .22) * f, .5 if q % 2 else -.5, mus)
            if c >= 4: pon(tt, cuerda(n + 24, .16, 3800), .13 * f, -.6 if q % 2 else .6, mus)
            if q in (0, 6, 10) or (c >= 6 and q in (3, 14)): pon(tt, taiko(.9, 58 if q == 0 else 66), (.95 if q == 0 else .55) * f, 0, seco)
            if q == 8 and c >= 1: pon(tt, caja(), .85 * f, 0, seco); pon(tt, palma(.3), .4 * f, 0, seco)
            if c >= 3 and (q % 2 == 0): pon(tt, plato(.035), .1, .3 if q % 4 else -.3, seco)
            if c >= 3 and c % 2 and q >= 13: [pon(tt + z * .0417, plato(.02), .1, .4 * (z - 1), seco) for z in range(3)]
        pon(o, sub(ra - 12, .9), .55, 0, seco); pon(o + 1.25, sub(ra - 12, .7), .42, 0, seco)
        if c % 2 == 0 or c >= 6: pon(o, metal(ra, 1.9), .4 * f, 0, mus)
        c += 1
    # redoble que sube antes de despedir a Sonar
    q = 0.
    while q < 1.5: pon(b1 - 1.5 + q, taiko(.4, 70 + 40 * q), .2 + .45 * q, .4 * np.sin(q * 20), seco); q += .125 if q < .75 else .0625
    pon(b1 - 1.6, aire(1.6), .55); i = int(b1 * R); seco[i:] = 0; mus[i:] = 0
    hu = np.ones(N)
    for q in np.arange(b0, b1, 2.): i = int(q * R); t = e(.4); hu[i:i + len(t)] = np.minimum(hu[i:i + len(t)], .45 + .55 * np.clip(t / .3, 0, 1))
    mus = eq(mus, [(20, -40), (60, -16), (110, -6), (200, 0), (450, 6), (1000, 12), (2500, 17), (6000, 18), (12000, 8)]) * 1.5; seco = eq(seco, [(20, -14), (34, -4), (60, -3), (120, -2), (300, 1), (1500, 6), (4000, 9), (12000, 7)]) * 1.1
    m = eq(m, [(20, -14), (34, -5), (60, -3), (150, 0), (600, 5), (2500, 9), (9000, 7)]); m += seco + mus * hu[:, None] + sala(mus + seco * .4)
    m *= .62; base = m; m = np.zeros((N, 2)); pon.__defaults__ = (1, 0, m)
    # golpes de cada escena
    for q in range(2, 12): pon(ST[q] - .35, aire(.36), .3); pon(ST[q], taiko(1.1, 50), .55)
    for q in range(4): pon(ST[3] + .05 + q * .3, taiko(.5, 80 + q * 14), .5, [-.6, -.2, .2, .6][q])
    pon(ST[4] + .6, aire(.4), .3, .7); pon(ST[7], caja(), .5); pon(ST[8], boom(1.8), .8); pon(ST[8], metal(-4, 2.2), .55); pon(ST[8] + .35, taiko(), .7); pon(ST[8] + .85, taiko(.7, 70), .5)
    t = e(2.1); an = np.sin(2 * np.pi * 1.146 * t); s = paso(rg.normal(size=len(t)), 14) * .5; i = int(ST[9] * R); m[i:i + len(t), 0] += s * (.5 - .5 * an) * .45; m[i:i + len(t), 1] += s * (.5 + .5 * an) * .45
    pon(ST[10] + .95, aire(.25), .45); pon(ST[10] + 1.17, boom(1.0), .6); pon(ST[11] + .8, plato(.03), .7); pon(ST[11] + 1.32, ping(880, .7), .14)
    pon(ST[12], coro([-12, 0, 7, 12], 1.75), .9); pon(ST[12], boom(1.7), 1.05); pon(ST[12], metal(0, 1.7), 1.3); pon(ST[12], taiko(1.2, 48), 1); pon(ST[12] + .4, taiko(1.2, 44), .9); pon(ST[12] + .4, metal(-5, 1.3), .7)
    # final: los puntos aceleran y suben, silencio total, y el golpe
    a0 = ST[13]; d = FIN - .38 - a0; t = e(d); k = t / d; f = nt(-12) * 2 ** (4.2 * k ** 2.2); ph = 2 * np.pi * np.cumsum(f) / R; s = (np.sin(ph) * .2 + np.sin(ph * 1.5) * .1 * k + .55 * paso(rg.normal(size=len(t)), 6) * k ** 2) * (.12 + .88 * k ** 1.7); g = np.sin(2 * np.pi * np.cumsum(.6 + 9 * k ** 2.5) / R); i = int(a0 * R); m[i:i + len(t), 0] += s * (.6 - .4 * g); m[i:i + len(t), 1] += s * (.6 + .4 * g); pon(a0, coro([0, 1, 7, 8], d) * k ** 1.5, .5)
    b = 0.
    while b < d: pon(a0 + b, taiko(.3, 60 + 60 * b / d), .15 + .5 * (b / d) ** 1.6, .5 * np.sin(b * 9)); b += max(.05, .5 * (1 - b / d) ** 1.1)
    i = int(a0 * R); m[i:] *= 2.4; m = eq(m, [(20, -12), (34, -5), (60, -2), (150, 2), (500, 7), (1500, 10), (4000, 9), (12000, 6)]) * .8 + base; m[int((FIN - .33) * R):] = 0; z = np.zeros((N, 2))
    pon(FIN, boom(3.5), 1.3, 0, z); pon(FIN, taiko(1.6, 42), 1.2, 0, z); pon(FIN, metal(0, 3.4, 1.3), 1.05, 0, z); pon(FIN, metal(12, 2.6), .4, 0, z); pon(FIN, aire(1.4, False), .4, 0, z); pon(FIN + .2, coro([12, 15, 19, 24], 3.0), .4, 0, z)
    pon(FIN + 1.15, taiko(1.3, 46), 1, 0, z); pon(FIN + 1.15, caja(), .5, 0, z); pon(FIN + .3, ping(1174.7, 2), .1, .3, z); pon(FIN + 1.8, ping(1174.7, 1.8), .06, -.4, z)
    z = .62 * eq(z, [(20, -12), (34, -4), (60, -2), (150, 0), (400, 5), (1200, 10), (3500, 14), (9000, 10)]); z = z + sala(z * .8); z[:int(FIN * R)] = 0; m += z
    # un poco de compresion para que pegue parejo
    en = np.sqrt(np.convolve((m ** 2).mean(1), np.ones(2400) / 2400, 'same')) + 1e-6; m *= np.minimum(1.6, (.24 / en) ** .4)[:, None]
    n = int(.6 * R); m[-n:] *= np.linspace(1, 0, n)[:, None]; m = np.tanh(m * 1.05); m *= .74 / np.abs(m).max()
    w = wave.open(sal, 'wb'); w.setnchannels(2); w.setsampwidth(2); w.setframerate(R); w.writeframes((m * 32767).astype('<i2').tobytes()); w.close()
if __name__ == '__main__':
    f = f'{G.D}/_v{L}.html'; open(f, 'w', encoding='utf8').write(html()); N = int(DUR * FPS); ver = 'ver' in sys.argv
    with sync_playwright() as pw:
        b = pw.chromium.launch(executable_path='/usr/bin/google-chrome', args=['--no-sandbox', '--allow-file-access-from-files']); p = b.new_page(viewport={'width': 1920, 'height': 1080}); er = []; p.on('pageerror', lambda e: er.append(str(e))); p.goto('file://' + f); p.evaluate('Promise.all([document.fonts.load("700 50px Q"),listo])'); p.wait_for_timeout(300)
        if ver:
            for i, t in enumerate([ST[2] + 2, ST[6] + 1.2, ST[7] + .1, ST[7] + .7, ST[8] + .9, ST[8] + 2.4, ST[9] + 1, ST[12] + 1, FIN + 2.5]): p.evaluate(f'cuadro({t})'); p.wait_for_timeout(60); p.screenshot(path=f'{T}/ver{i:02}.jpg', type='jpeg', quality=85)
            print(er)
        elif 'son' in sys.argv: pass
        else:
            v = f'{T}/v{L}.tmp.mp4'; ff = subprocess.Popen(['ffmpeg', '-y', '-loglevel', 'error', '-f', 'image2pipe', '-c:v', 'mjpeg', '-framerate', str(FPS), '-i', '-', '-c:v', 'libx264', '-crf', '20', '-preset', 'medium', '-pix_fmt', 'yuv420p', v], stdin=subprocess.PIPE)
            for i in range(N): p.evaluate(f'cuadro({i / FPS})'); ff.stdin.write(p.screenshot(type='jpeg', quality=92))
            ff.stdin.close(); assert ff.wait() == 0; sonido(f'{T}/v{L}.wav'); sal = f'{G.DOC}/video{"" if L == "en" else "-es"}.mp4'
            subprocess.run(['ffmpeg', '-y', '-loglevel', 'error', '-i', v, '-i', f'{T}/v{L}.wav', '-map', '0:v', '-map', '1:a', '-c:v', 'copy', '-c:a', 'aac', '-b:a', '192k', '-movflags', '+faststart', sal], check=True); print(sal, os.path.getsize(sal) // 1024, 'KB', er)
        b.close(); os.remove(f)
