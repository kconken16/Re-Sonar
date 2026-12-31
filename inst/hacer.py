import base64,re
ui=open('ui/index.html',encoding='utf8').read(); s=open('inst/instalar.html',encoding='utf8').read()
i=ui.index('const LOGOS='); j=ui.index('LOGO=',i); fin=ui.index('\n',j); logos=ui[i:fin]
s=s.replace('"@LOGOS@"',logos).replace('@@F@@','data:font/woff2;base64,'+base64.b64encode(open('ui/letras/quicksand-latin-wght-normal.woff2','rb').read()).decode())
for k in ('ping','sube','boom','senal','falta'): s=s.replace('@@'+k.upper()+'@@',base64.b64encode(open('inst/son/'+k+'.mp3','rb').read()).decode())
for k in '1': s=s.replace('@@L'+k+'@@','data:font/woff2;base64,'+base64.b64encode(open('inst/son/l'+k+'.woff2','rb').read()).decode())
open('out/instalar.html','w',encoding='utf8').write(s)
