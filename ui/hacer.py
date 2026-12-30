import base64
L=lambda p:open(p,encoding='utf8').read()
s=L('ui/index.html').replace('/*@EXTRA_JS@*/',L('ui/extra.js')+'\n'+L('ui/extra2.js')+'\n'+L('ui/pixeles.js')+L('ui/extra3.js')+L('ui/idioma.js')).replace('/*@EXTRA_CSS@*/',L('ui/extra.css'))
s=s.replace('@@F@@','data:font/woff2;base64,'+base64.b64encode(open('ui/letras/quicksand-latin-wght-normal.woff2','rb').read()).decode())
open('out/ui.html','w',encoding='utf8').write(s)
