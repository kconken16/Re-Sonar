"""Anuncio de Re-Sonar, 1920x1080 a 30 cuadros. Uso: capturas.py y despues video.py en|es   (necesita google-chrome, playwright, numpy y ffmpeg). Con "ver" solo guarda unos cuadros"""
import os, sys, json, subprocess, wave, numpy as np
# Los cuadros ka*.jpg y kb*.jpg de tmp salen de los videos del programa y del DAC real, que no se suben
from playwright.sync_api import sync_playwright
import generar as G
T, L = G.T, sys.argv[1]; FPS = 30
DU = [2.75, 2.5, 4.5, 2.5, 3.5, 2.5, 2.5, 1.0, 2.75, 2.25, 2.25, 2.0, 1.75]; ST = [0]   # lo que dura cada escena
for d in DU: ST.append(ST[-1] + d)
FIN = ST[-1] + 3.2; DUR = FIN + 3.6; x = G.X['' if L == 'en' else '-es']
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
if(u<F-1.15){{const k=cl(u/(F-1.2)),R=560*(1-ent(k))+3;for(let i=0;i<70;i++)for(let h=0;h<9;h++){{const b=Math.max(0,u-h*.014),kk=cl(b/(F-1.2)),rr=(560*(1-ent(kk))+3)*(.35+.65*((i*37%70)/70)),an=i*2.39996+b*1.2+Math.pow(b,3)*1.9;g.globalAlpha=(1-h/9)*cl(u/.25);g.fillStyle=CO[i%6];g.beginPath();g.arc(960+Math.cos(an)*rr,540+Math.sin(an)*rr,Math.max(1.500,(5+i%4*2.200)*(1-h/12)*(1-kk*.5)),0,7);g.fill()}}g.globalAlpha=1;if(k>.75){{const q=(k-.75)*4,h=g.createRadialGradient(960,540,0,960,540,160*q);h.addColorStop(0,'#fff');h.addColorStop(1,'#fff0');g.fillStyle=h;g.fillRect(0,0,1920,1080)}}}}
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
    # Dembow oscuro a 120, en fa menor: bombo seco, 808 distorsionado que resbala, casi sin melodia. En el DAC real se vacia todo; despues cae lo mas duro
    nt = lambda n: 43.654 * 2 ** (n / 12)   # 0 = fa1
    def eq(x, P): L2 = 1 << int(np.ceil(np.log2(len(x)))); q = np.fft.rfftfreq(L2, 1 / R); g = 10 ** (np.interp(np.log2(np.maximum(q, 1)), [np.log2(a) for a, _ in P], [b for _, b in P]) / 20); return np.stack([np.fft.irfft(np.fft.rfft(x[:, c], L2) * g, L2)[:len(x)] for c in (0, 1)], 1)
    def sala(x, seg, cae): n = int(seg * R); t = np.arange(n) / R; L2 = 1 << int(np.ceil(np.log2(len(x) + n))); return np.stack([np.fft.irfft(np.fft.rfft(x[:, c], L2) * np.fft.rfft(paso(rg.normal(size=n), 3) * np.exp(-t * cae), L2), L2)[:len(x)] for c in (0, 1)], 1) * .022
    def kick(d=.3): t = e(d); return np.tanh(2.6 * np.sin(2 * np.pi * (47 * t + 210 / 38 * (1 - np.exp(-38 * t)))) * np.exp(-t * 9)) + (rg.normal(size=len(t)) * .5 + np.sin(2 * np.pi * 3200 * t)) * np.exp(-t * 420) * .5
    def caja(d=.26): t = e(d); r = rg.normal(size=len(t)); return np.tanh(1.6 * (np.sin(2 * np.pi * (205 * t + 110 / 55 * (1 - np.exp(-55 * t)))) * np.exp(-t * 26) + (r - paso(r, 14)) * np.exp(-t * 20) * .75))
    def clap(d=.3): t = e(d); r = rg.normal(size=len(t)); v = sum((t >= q) * np.exp(-np.maximum(0, t - q) * (190 if q < .024 else 19)) for q in (0, .009, .018, .027)); return (paso(r, 3) - paso(r, 26)) * v * .8
    def rim(d=.06): t = e(d); return (np.sin(2 * np.pi * 1850 * t) + .6 * np.sin(2 * np.pi * 2710 * t)) * np.exp(-t * 110)
    def hat(d=.045, k=95): t = e(d); r = rg.normal(size=len(t)); return (r - paso(r, 4)) * np.exp(-t * k)
    def ocho(n, d, n2=None, dr=3.4): t = e(d); fr = nt(n) * (nt(n2 if n2 is not None else n) / nt(n)) ** np.clip((t - d * .45) / (d * .3), 0, 1); p = 2 * np.pi * np.cumsum(fr) / R; x = np.sin(p + 1.6 * np.exp(-t * 40)); return (np.tanh(dr * x * np.exp(-t * 1.1)) * .75 + .3 * np.tanh(9 * np.sin(p) * np.exp(-t * 2.4))) * np.minimum(1, t * 300) * np.minimum(1, (d - t) * 45)
    def filo(n, d, ab=1500): t = e(d); p = [2 * np.pi * nt(n) * (1 + q) * t for q in (-.008, 0, .009)]; return np.tanh(2.2 * sum(sum(np.sin(h * a + h) / h * np.exp(-h * nt(n) / (ab * (.35 + np.exp(-t * 14)))) for h in range(1, 26)) for a in p) / 3) * np.minimum(1, t * 400) * np.minimum(1, (d - t) * 70)
    def campana(n, d=1.1): t = e(d); f = nt(n); return (np.sin(2 * np.pi * f * t + 3.2 * np.exp(-t * 7) * np.sin(2 * np.pi * f * 1.414 * t)) + .4 * np.sin(2 * np.pi * f * 2 * t) * np.exp(-t * 8)) * np.exp(-t * 4.2) * np.minimum(1, t * 700)
    def voz(n, d=.17): t = e(d); f = nt(n) * (1 + .12 * np.exp(-t * 30)); p = 2 * np.pi * np.cumsum(f) / R; return sum(np.sin(h * p) * sum(a * np.exp(-((h * nt(n) - F) / w) ** 2) for F, w, a in ((620, 130, 1), (1750, 200, .6), (2600, 260, .3))) for h in range(1, 24)) * np.minimum(1, t * 90) * np.exp(-t * 11)
    def taco(d=.5): t = e(d); return np.tanh(2 * (np.sin(2 * np.pi * (92 * t + 30 / 30 * (1 - np.exp(-30 * t)))) * np.exp(-t * 17) + .5 * np.sin(2 * np.pi * 311 * t) * np.exp(-t * 48) + .3 * np.sin(2 * np.pi * 787 * t) * np.exp(-t * 90)))   # golpe seco, de puerta pesada
    def suena(n): return np.frombuffer(subprocess.run(['ffmpeg', '-v', 'error', '-i', f'{G.DOC}/../inst/son/{n}.mp3', '-f', 'f32le', '-ac', '2', '-ar', str(R), '-'], capture_output=True, check=True).stdout, '<f4').reshape(-1, 2).astype(float)
    def pega(t, x, v, d): i = int(t * R); x = x[:N - i]; d[i:i + len(x)] += x * v
    dr, ba, me = np.zeros((N, 2)), np.zeros((N, 2)), np.zeros((N, 2)); golpes = []
    def K(t, v=1): pon(t, kick(), v, 0, dr); golpes.append(t)
    def compas(o, nivel, fin):   # nivel 1: seco. 2: con motivo. 3: todo
        for q in range(16):
            tt = o + q * .125
            if tt >= fin - .01: return
            if q % 4 == 0: K(tt, 1 if q % 8 == 0 else .82)
            if nivel == 3 and q in (7, 15): K(tt, .5)
            if q in (3, 6, 11, 14): pon(tt, caja(), .72 if q in (3, 11) else .9, 0, dr); pon(tt, clap(), .5 if q in (6, 14) else .22, 0, dr); pon(tt, rim(), .12, .45, dr)
            if nivel >= 2 and q % 2 == 0: pon(tt, hat(), .2 if q % 4 else .12, .3, dr)
            if nivel == 3 and q % 2: pon(tt, hat(.03, 130), .11, -.4, dr)
            if nivel == 3 and q in (9, 13): [pon(tt + z * .0313, hat(.02, 150), .12, .5 - z * .3, dr) for z in range(4)]
    LIN = [[(0, 3, 0, None), (3, 3, 0, None), (6, 5, 0, -4), (11, 2, -4, None), (13, 3, -4, 1)], [(0, 3, 1, None), (3, 3, 1, None), (6, 4, 1, 0), (10, 3, 0, None), (14, 2, 7, 0)]]
    def bajo(o, k, fin, v=1):
        for q, l, n, n2 in LIN[k % 2]:
            if o + q * .125 < fin - .05: pon(o + q * .125, ocho(n, min(l * .125 + .04, fin - o - q * .125), n2), .62 * v, 0, ba)
    MOT = [(0, 36), (3, 37), (6, 36), (11, 31), (14, 32)]
    def motivo(o, k, fin, v=1):
        for z, (q, n) in enumerate(MOT):
            if o + q * .125 < fin - .05 and not (k % 2 and z > 2): pon(o + q * .125, campana(n), .17 * v, [-.4, .3, 0, .5, -.5][z], me)
    # 2 a 5.25: la patada y las tres frases, ya con el ritmo entero
    K(2.0, 1.35); pon(2.0, ocho(0, .72, -12, 4.5), 1.0, 0, ba); pon(2.0, caja(), .9, 0, dr); pon(2.0, taco(), 1.1, 0, dr)
    for q in range(3): o = ST[1] + q * .75; K(o, 1.15); pon(o, ocho([0, 1, -4][q], .5, [None, None, 0][q], 4.2), .9, 0, ba); pon(o, clap(), .45, 0, dr); pon(o + .375, caja(), .85, 0, dr); pon(o + .5625, rim(), .3, -.3, dr); pon(o + .25, hat(), .16, .3, dr); pon(o + .5, hat(), .16, -.3, dr)
    pon(ST[2] - .25, caja(), .6, .2, dr); pon(ST[2] - .125, caja(), .8, -.2, dr)
    # 5.25 a 18.25: entra seco y suma
    o, k = ST[2], 0
    while o < ST[6] - .1: compas(o, 1 if k < 2 else 2, ST[6]); bajo(o, k, ST[6], .85 if k < 2 else 1); k >= 1 and motivo(o, k, ST[6], .8 if k < 3 else 1); k >= 3 and pon(o + 1.75, voz(24), .3, .4, me); k % 4 == 3 and pon(o + 1.5, aire(.5), .3); o += 2; k += 1
    # 18.25 a 20.75: se tensa. Solo la caja, cada vez mas junta, y el filo subiendo
    a, b = ST[6], ST[8]; q = 0.
    pon(a, ocho(0, 1.2, -12), .8, 0, ba); K(a, 1.1)
    while a + q < ST[7]: p = q / (ST[7] - a); pon(a + q, caja(.14), .3 + .6 * p, .3 * np.sin(q * 11), dr); q += .25 if p < .4 else .125 if p < .8 else .0625
    t = e(ST[7] - a); p = t / t[-1]; f = nt(12) * 2 ** (2 * p ** 2); g = 2 * np.pi * np.cumsum(f) / R; pon(a, np.tanh(2 * sum(np.sin(h * g) / h * np.exp(-h / (2 + 16 * p ** 2)) for h in range(1, 18))) * (.05 + .3 * p ** 1.6), 1, 0, me); pon(ST[7] - 1.2, aire(1.2), .5)
    # app: dos golpes y se calla
    K(ST[7], 1.2); pon(ST[7], clap(), .8, 0, dr); pon(ST[7], ocho(0, .3), .8, 0, ba); pon(ST[7] + .375, caja(), .9, 0, dr); pon(ST[7] + .55, aire(.42), .45)
    # DAC real: serio. Un 808 largo, dos notas y espacio
    o = ST[8]; K(o, 1.25); pon(o, ocho(-12, 1.9, None, 2.6), 1.05, 0, ba); pon(o, boom(2.2), .5); pon(o, campana(24, 2.4), .34, 0, me); pon(o + .85, campana(25, 2), .26, .35, me); pon(o + 1.35, kick(), .4, 0, dr); pon(o + 1.5, kick(), .55, 0, dr); pon(o + 2.0, clap(), .7, 0, dr); pon(o + 2.0, aire(.75), .6)
    for z in range(6): pon(o + 2.25 + z * .0833, caja(.1), .3 + z * .1, 0, dr)
    # 24.5 a 31: todo
    o, k, b = ST[9], 0, ST[12]; pon(o, boom(1.6), .8); pon(o, clap(), .9, 0, dr); pon(o, hat(1.4, 3.2), .28, 0, me); pon(o, campana(24, 2), .3, 0, me)
    while o < b - .05:
        compas(o, 3, b - .25); bajo(o, k, b - .25, 1.12); motivo(o, 0, b - .25, 1.15)
        for q, n in ((0, 12), (3, 12), (6, 13), (8, 12), (11, 8), (14, 7)):
            if o + q * .125 < b - .3: pon(o + q * .125, filo(n, .15, 2600), .2, .55 if q % 2 else -.55, me); pon(o + q * .125, filo(n + 12, .12, 3600), .07, -.5 if q % 2 else .5, me)
        for q in (2, 10): o + q * .125 < b - .3 and pon(o + q * .125, voz(24 if q == 2 else 25), .34, .5 if q == 2 else -.5, me)
        o += 2; k += 1
    # Despidete: dos golpes solos
    for q, n in ((0, 0), (.4, -4)): K(b + q, 1.3); pon(b + q, ocho(n, .38 if q == 0 else 1.25, None if q == 0 else -12, 4.5), 1.05, 0, ba); pon(b + q, clap(), .95, 0, dr); pon(b + q, caja(), .7, 0, dr); pon(b + q, campana(36 + (n and 1), 1.6), .3, 0, me)
    # 0 a 2: el mismo ritmo, pero encerrado: sin graves, en mono y aspero, como una bocina barata. Al final se frena
    x = np.zeros((N, 2)); a, b = int(10.0 * R), int(11.62 * R); w = (dr * .9 + ba * .8 + me * 1.6)[a:b].mean(1); v = np.ones(int(1.95 * R)); k = int(1.42 * R); v[k:] = np.linspace(1, 0, len(v) - k) ** 1.4; q = np.minimum(np.cumsum(v), len(w) - 2); w = np.interp(q, np.arange(len(w)), w); x[:len(w)] = w[:, None]
    x = eq(x, [(20, -60), (260, -40), (480, -4), (900, 0), (2300, 0), (3300, -22), (6000, -50)]); g = np.repeat(np.tanh(x[::6] * 3), 6, 0)[:N]; g = np.round(g * 22) / 22; x = eq(g, [(20, -60), (300, -26), (520, 0), (2600, 0), (4200, -30), (9000, -60)]); x *= np.interp(np.arange(N) / R, [0, 1.8, 1.92], [1, 1, 0])[:, None]; x[:int(.02 * R)] = 0; m += x * .34
    hu = np.ones(N)
    for q in golpes: i = int(q * R); t = e(.24); l = min(len(t), N - i); hu[i:i + l] = np.minimum(hu[i:i + l], .22 + .78 * np.clip(t[:l] / .2, 0, 1) ** 1.3)
    me = me + sala(me, 1.8, 3.2) * 1.3; eco = np.zeros_like(me)
    for dl, v in ((.375, .3), (.75, .14)): k = int(dl * R); eco[k:] += me[:-k, ::-1] * v
    for x in (me, eco): x[int((ST[7] + .3) * R):int(ST[8] * R)] *= .15
    dr = dr + sala(dr, .5, 11) * .8; ba = eq(ba, [(20, -20), (36, -2), (60, 0), (140, 0), (400, 3), (1200, 5), (4000, 2), (9000, -8)])
    m += dr * .92 + (ba * .82 + (me + eco) * 1.25) * hu[:, None]
    # efectos de la imagen, discretos
    for q in (2, 3, 4, 5, 6, 9, 10, 11): pon(ST[q] - .3, aire(.3), .26)
    for q in range(4): pon(ST[3] + .05 + q * .3, rim(), .4, [-.6, -.2, .2, .6][q])
    pon(ST[4] + .6, aire(.4), .3, .7); pon(ST[10] + .95, aire(.25), .45); pon(ST[11] + .8, hat(.03), .8); pon(ST[11] + 1.32, campana(48, .6), .16)
    # final: los puntos ruedan como bolitas, cada vez mas rapido, con pulso grave debajo. Oscuro: un solo ping. Y el golpe de Re-Sonar, limpio
    a0 = ST[13]; d = FIN - 1.17 - a0; b, z = 0., 0
    def bolita(f, d=.09): t = e(d); return np.sin(2 * np.pi * f * t) * np.exp(-t * 75) + .5 * np.sin(2 * np.pi * f * 2.76 * t) * np.exp(-t * 140)
    while b < d - .02: p = b / d; pon(a0 + b, bolita([523, 622, 466, 698][z % 4] * (1 + .25 * p)), .16 + .26 * p, .75 * np.sin(z * 1.9)); z % (4 if p < .75 else 8) == 0 and pon(a0 + b, kick(.2), .38 + .32 * p); b += max(.019, .25 * (1 - p) ** 1.7); z += 1
    m = eq(m, [(20, -18), (32, -3), (55, 0), (130, -1), (320, -1), (900, 2), (2500, 4), (6000, 4), (14000, 2)]); i = int((a0 + d) * R); n = int(.03 * R); m[i:i + n] *= np.linspace(1, 0, n)[:, None]; m[i + n:] = 0; z = np.zeros((N, 2))
    pg, bo = suena('ping'), suena('boom'); pega(FIN - .95, pg, .3 / np.abs(pg).max(), z); s = np.zeros((N, 2)); pega(FIN, bo, 1.1 / np.abs(bo).max(), s); pon(FIN, taco(), .8, 0, s); pon(FIN, ocho(-12, 2.2, None, 1.8), .85, 0, s)
    pon(FIN + 1.15, taco(), .5, 0, s); pon(FIN + 1.15, kick(), .5, 0, s); pon(FIN + 1.34, taco(), .34, 0, s); z += s; m += z; m *= .72
    en = np.sqrt(np.convolve((m ** 2).mean(1), np.ones(4800) / 4800, 'same')) + 1e-6; m *= np.minimum(1.35, (.26 / en) ** .3)[:, None]; m *= np.interp(np.arange(N) / R, [0, ST[2] - .02, ST[2], ST[6], ST[7], ST[9] - .02, ST[9], FIN - .1, FIN], [1, 1, .8, .82, .95, .95, 1.08, 1.08, 1.1])[:, None]
    n = int(1.1 * R); m[-n:] *= np.linspace(1, 0, n)[:, None]; m = np.tanh(m * 1.05); m *= .74 / np.abs(m).max()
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
